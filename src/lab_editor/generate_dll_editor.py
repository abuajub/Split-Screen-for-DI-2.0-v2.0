"""Generate the x86 trampolines and Lua edits used by the v2.0 DLL."""

import argparse
from difflib import SequenceMatcher
from pathlib import Path
from zipfile import ZipFile

CODE_RVA = 0x02000000
STATE_OFFSET = 0xA000
EDITOR_STATE_OFFSET = STATE_OFFSET + 0x400
BRIDGE_OFFSET = STATE_OFFSET + 0x500
TICK = 0x800
BLOCKS_JOIN = 0x820
SCREEN_DEFINITION = 0x840
MOUSE_INPUT = 0x860
GUEST_SPAWN = 0x880


def editor_functions(code_rva):
    import build_toybox_test as game
    import coop_camera as camera
    import coop_collection_native as collection
    import coop_editor as editor
    import coop_guest_join as guest
    import coop_menu_input as menus
    import coop_single_pad as pad
    import generate_dll_minigames as minigames

    state = code_rva + STATE_OFFSET
    editor_state = code_rva + EDITOR_STATE_OFFSET
    bridge = code_rva + BRIDGE_OFFSET
    base = code_rva + game.GET_IMAGE_BASE
    hooks = dict(editor.shared_editor_hooks(code_rva, state, editor_state))
    del hooks[editor.EDITOR_BUTTON_ICONS], hooks[editor.EDITOR_BUTTON_LABELS]
    menu_hooks = dict(menus.menu_input_hooks(code_rva, state))
    hooks[menus.EDITOR_CURSOR_OWNER] = menu_hooks[menus.EDITOR_CURSOR_OWNER]
    site, source = menus.editor_mouse_hook(code_rva)
    hooks[site] = source
    site, source = guest.guest_spawn_hook()
    hooks[site] = source
    hooks[menus.QUEUE_MENU_BUTTON_IF_BOUND] = menu_hooks[menus.QUEUE_MENU_BUTTON_IF_BOUND]

    # The DLL already manages pending Start presses and its own shared camera.
    hooks[editor.QUEUE_JOIN_ON_EDITOR_OPEN] = "ret"
    open_editor = hooks[editor.OPEN_SHARED_EDITOR]
    before = f"""
        cmp dword ptr [ebx + {state + camera.SHARED_SCREEN_OWNER}], esi
        jne check_viewports
        call {code_rva + camera.CAMERA_TICK}
    check_viewports:"""
    if open_editor.count(before) != 1:
        raise ValueError("Unexpected shared-camera handoff in Lab editor")
    hooks[editor.OPEN_SHARED_EDITOR] = open_editor.replace(before, f"\n        call {code_rva + camera.CAMERA_TICK}")

    hooks[game.GET_IMAGE_BASE] = f"""
        call image_anchor
    image_anchor:
        pop ebx
        sub ebx, {base + 5}
        ret
    """

    # These bridges preserve the register conventions used by the Lab hooks.
    hooks[camera.CAMERA_TICK] = f"jmp dword ptr [ebx + {bridge}]"
    hooks[editor.JOIN_BLOCKS_EDITOR] = f"push esi\ncall dword ptr [ebx + {bridge + 4}]\nadd esp, 4\nret"
    hooks[menus.READ_MENU_GAMEPAD] = f"push eax\ncall dword ptr [ebx + {bridge + 8}]\nadd esp, 4\nret"
    hooks[pad.FIND_PRIMARY_INPUT] = f"jmp {code_rva + menus.READ_MENU_GAMEPAD}"
    hooks[collection.PEER] = f"jmp dword ptr [ebx + {bridge + 12}]"
    hooks[editor.REMEMBER_EDITOR_ICONS] = f"""
        push ebp
        call dword ptr [ebx + {bridge + 16}]
        add esp, 4
        mov dword ptr [ebx + {editor_state + editor.EDITOR_ICON_MODE}], eax
        ret
    """
    for offset, target in ((TICK, editor.TICK_SHARED_EDITOR), (BLOCKS_JOIN, editor.EDITOR_BLOCKS_JOIN)):
        hooks[offset] = f"push ebx\ncall {base}\ncall {code_rva + target}\npop ebx\nret"
    hooks[SCREEN_DEFINITION] = f"""
        push ebx
        push esi
        mov esi, dword ptr [esp + 12]
        call {base}
        call {code_rva + editor.EDITOR_SCREEN_DEFINITION}
        pop esi
        pop ebx
        ret
    """
    hooks[MOUSE_INPUT] = f"""
        push ebx
        push esi
        mov esi, dword ptr [esp + 12]
        call {base}
        call {code_rva + menus.EDITOR_MOUSE_INPUT}
        pop esi
        pop ebx
        ret
    """
    hooks[GUEST_SPAWN] = f"""
        push ebx
        call {base}
        mov eax, dword ptr [esp + 8]
        mov edx, dword ptr [esp + 12]
        call {code_rva + guest.IS_GUEST_SPAWNING}
        pop ebx
        ret
    """
    for offset, source in minigames.functions(code_rva, state).items():
        if offset in hooks:
            raise ValueError(f"Duplicate native hook at {offset:#x}")
        hooks[offset] = source
    return hooks


def assemble_editor():
    from capstone import CS_ARCH_X86, CS_MODE_32, Cs
    from keystone import KS_ARCH_X86, KS_MODE_32, Ks

    assembler = Ks(KS_ARCH_X86, KS_MODE_32)
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    shift = 0x01020304
    original = editor_functions(CODE_RVA)
    moved = editor_functions(CODE_RVA + shift)
    relocations = []
    chunks = {}

    for offset, source in sorted(original.items()):
        address = CODE_RVA + offset
        code, _ = assembler.asm(source, address, as_bytes=True)
        moved_code, _ = assembler.asm(moved[offset], address + shift, as_bytes=True)
        if code != moved_code:
            restored = bytearray(code)
            for insn in decoder.disasm(code, address):
                local = insn.address - address
                for slot, size in ((insn.disp_offset, insn.disp_size), (insn.imm_offset, insn.imm_size)):
                    if size != 4:
                        continue
                    start = local + slot
                    left = int.from_bytes(code[start:start + 4], "little")
                    right = int.from_bytes(moved_code[start:start + 4], "little")
                    difference = (right - left) & 0xffffffff
                    if difference in (shift, (-shift) & 0xffffffff):
                        relocations.append((offset + start, 1 if difference == shift else -1))
                        restored[start:start + 4] = moved_code[start:start + 4]
            if restored != moved_code:
                raise ValueError(f"Unrecognized relocation at {offset:#x}")
        if chunks:
            last = next(reversed(chunks))
            if last + len(chunks[last]) > offset:
                raise ValueError(f"Overlapping native hooks at {last:#x} and {offset:#x}")
        chunks[offset] = code
    if offset + len(code) > STATE_OFFSET:
        raise ValueError("Editor code overlaps its state")
    return chunks, relocations


def write_native(destination):
    import coop_arenas_discs as arenas
    import coop_editor as editor
    import coop_menu_input as menus
    import generate_dll_minigames as minigames

    chunks, relocations = assemble_editor()
    lines = [
        "// Generated by lab_editor/generate_dll_editor.py.",
        f"constexpr uint32_t kCodeRva = 0x{CODE_RVA:x};",
        f"constexpr unsigned kStateOffset = 0x{STATE_OFFSET:x}, kEditorState = 0x{EDITOR_STATE_OFFSET:x}, "
        f"kBridge = 0x{BRIDGE_OFFSET:x};",
        f"constexpr unsigned kEditorOwner = {editor.EDITOR_PLAYERS}, kEditorZone = {editor.EDITOR_ZONE}, "
        f"kEditorSlot = {editor.EDITOR_SLOT}, kEditorIconMode = {editor.EDITOR_ICON_MODE};",
        f"constexpr unsigned kTick = 0x{TICK:x}, kBlocksJoin = 0x{BLOCKS_JOIN:x}, "
        f"kScreenDefinition = 0x{SCREEN_DEFINITION:x}, kMouseInput = 0x{MOUSE_INPUT:x}, kGuestSpawn = 0x{GUEST_SPAWN:x};",
        f"constexpr unsigned kMinigameTick = 0x{minigames.TICK:x}, kPendingDungeonInvite = 0x{minigames.PENDING_INVITE:x};",
        f"constexpr unsigned kMinigameJoinState = kStateOffset + {arenas.JOINING_COOP_WORLD};",
        f"constexpr unsigned kKeyboardIcons = {editor.EDITOR_KEYBOARD_ICONS}, kGamepadIcons = {editor.EDITOR_GAMEPAD_ICONS};",
        "constexpr const char* kButtonLabels[] = {",
    ]
    lines += [f'    "{label}",' for label in editor.RIBBON_BUTTON_LABELS]
    lines.append("};")
    for offset, code in chunks.items():
        lines.append(f"constexpr uint8_t code_{offset:x}[] = {{")
        for start in range(0, len(code), 16):
            lines.append("    " + ", ".join(f"0x{byte:02x}" for byte in code[start:start + 16]) + ",")
        lines.append("};")
    lines.append("constexpr struct { unsigned offset; const uint8_t* data; size_t size; } kChunks[] = {")
    lines += [f"    {{0x{offset:x}, code_{offset:x}, sizeof code_{offset:x}}}," for offset in chunks]
    lines += ["};", "constexpr struct { unsigned offset; int direction; } kRelocations[] = {"]
    for start in range(0, len(relocations), 5):
        lines.append("    " + ", ".join(f"{{0x{offset:x}, {direction}}}" for offset, direction in relocations[start:start+5]) + ",")
    lines += ["};", "constexpr struct { uint32_t address, original; unsigned offset; bool pointer; } kBranches[] = {"]
    extra_calls = (
        (0xef546c, menus.GET_EDITOR_SERVICE, menus.EDITOR_CURSOR_OWNER),
        (0xb2e59a, menus.QUEUE_MENU_BUTTON, menus.QUEUE_MENU_BUTTON_IF_BOUND),
    )
    for pointer, addresses in (
        (False, editor.EDITOR_CALLS + extra_calls + minigames.CALLS),
        (True, editor.EDITOR_POINTERS + minigames.POINTERS),
    ):
        for address, original, offset in addresses:
            lines.append(f"    {{0x{address:x}, 0x{original:x}, 0x{offset:x}, {str(pointer).lower()}}},")
    lines += ["};", "constexpr struct { uint32_t address; unsigned offset, size; uint8_t original[16]; } kInline[] = {"]
    for address, original, offset in editor.EDITOR_INLINE_CALLS + minigames.INLINE:
        data = ", ".join(f"0x{byte:02x}" for byte in original)
        lines.append(f"    {{0x{address:x}, 0x{offset:x}, {len(original)}, {{{data}}}}},")
    lines.append("};")
    destination.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def editor_lua_patches():
    import build_collection_assets as lab

    def tool_select(text):
        result = lab.equip_tools_for_screen_player(text, True)
        return result.replace("VirtualReader_GetCurrentAvatarSku(self.InstanceData.playerNum, -4) == 1",
                              "SSMod_ToolWheelMouse(self.InstanceData.playerNum)")

    def cached_tool_select(text):
        result = lab.set_cached_input_mode(text, True)
        start = result.index("  VirtualReader = {")
        end = result.index("  },", start) + 4
        original_start = text.index("  VirtualReader = {")
        original_end = text.index("  },", original_start) + 4
        return result[:start] + text[original_start:original_end] + result[end:]

    def shared_editor(transform):
        def patch(text):
            result = transform(text)
            for player in ("player", "playerNum", "self.InstanceData.playerNum"):
                result = result.replace(f"VirtualReader_GetCurrentAvatarSku({player}, -10) == 1",
                                        f"SSMod_SharedEditor({player})")
                result = result.replace(f"VirtualReader_GetCurrentAvatarSku({player}, -10) ~= 1",
                                        f"not SSMod_SharedEditor({player})")
            return result
        return patch

    def skip_skill_release(text):
        return lab.replace_once(text, '    body = "@Scn_PurchaseGridItem",\n    list = "ButtonYes,ButtonNo",',
                                '    body = "@Scn_PurchaseGridItem",\n    list = "ButtonYes,ButtonNo",\n'
                                '    skipToyBoxButtonRelease = platform == "TARGET_WIN32",')

    return (
        ("toolselect.lua", 'CreateClass("ToolSelect", Screen)', tool_select),
        ("toolselectgrid.lua", 'CreateClass("ToolSelectGrid", MenuBase)', lab.route_tool_grid_selection),
        ("cachedscreendata.lua", '  ToolSelect = {', cached_tool_select),
        ("ribbontoybox.lua", 'CreateClass("RibbonToyBox", RibbonBase)', shared_editor(lab.use_shared_editor_ui)),
        ("containerbase.lua", 'CreateClass("CointainerBase", screenBase)', shared_editor(lab.layout_shared_editor)),
        ("hud_perf_meters.lua", "function hud_perf_meters:InitMovieValues()", shared_editor(lab.layout_shared_editor_meter)),
        ("popup_base.lua", "function popup_base:SetUsingTable(t)", lab.honor_popup_editor_release_option),
        ("skilltreegrid.lua", '    body = "@Scn_PurchaseGridItem",', skip_skill_release),
    )


def raw_string(value):
    if ')ssmod"' in value:
        raise ValueError("A Lua patch contains the raw string delimiter")
    return 'R"ssmod(' + value + ')ssmod"'


def write_lua(archive, destination):
    import generate_dll_minigames as minigames

    lines = ["// Generated by lab_editor/generate_dll_editor.py."]
    patches = []
    with ZipFile(archive) as stock:
        for name, signature, transform in editor_lua_patches() + minigames.LUA_PATCHES:
            original = stock.read(name).decode("utf-8").replace("\r\n", "\n")
            updated = transform(original)
            before, after = original.splitlines(keepends=True), updated.splitlines(keepends=True)
            matcher = SequenceMatcher(None, before, after, autojunk=False)
            label = name.removesuffix(".lua")
            lines.append(f"constexpr Edit edits_{label}[] = {{")
            reconstructed = original
            for group in matcher.get_grouped_opcodes(3):
                old = "".join(before[group[0][1]:group[-1][2]])
                new = "".join(after[group[0][3]:group[-1][4]])
                if reconstructed.count(old) != 1:
                    raise ValueError(f"Non-unique Lua edit in {name}: {old[:80]!r}")
                reconstructed = reconstructed.replace(old, new, 1)
                lines.append(f"    {{{raw_string(old)}, {raw_string(new)}}},")
            if reconstructed != updated or signature not in original:
                raise ValueError(f"Lua edits did not reproduce {name}")
            lines.append("};")
            patches.append(f'    {{"{name}", {raw_string(signature)}, edits_{label}, sizeof edits_{label} / sizeof(Edit)}},')
    lines += ["constexpr Script kScripts[] = {", *patches, "};"]
    destination.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def write_settings(destination):
    from build_collection_assets import replace_once

    scripts = (("SettingsMenu", "InGameSettingsMenu", "settingsmenu.lua"),
               ("SettingsLanguage", "MenuBase", "settingslanguage.lua"),
               ("SettingsControls", "SettingsBase", "settingsbindings.lua"))
    lines = ["// Generated by lab_editor/generate_dll_editor.py.", "constexpr SettingsScript kSettingsScripts[] = {"]
    for name, parent, filename in scripts:
        custom = Path(__file__).with_name(filename).read_text(encoding="utf-8")
        if name == "SettingsLanguage":
            # The standalone Lab EXE uses its existing native callback.
            custom = replace_once(custom, "UI_ApplyLanguageChange(choice.id)", "SSMod_SaveLanguage(choice.id)")
            custom = "if SSMod_HasLanguageSettings() then\n" + custom + "\nend"
        wrapper = (
            "local original = ...\n"
            "return function(...)\n"
            "  setfenv(original, getfenv(1))\n"
            "  local result = original(...)\n"
            + custom + "\n  return result\nend\n"
        )
        signature = f'CreateClass("{name}", {parent})'
        lines.append(f'    {{"@Presentation/{name}.lua", {raw_string(signature)}, {raw_string(wrapper)}}},')
    lines.append("};")
    destination.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("presentation", type=Path, help="stock assets/presentation/presentation.zip")
    parser.add_argument("--tools", type=Path, help="Lab's local Keystone and Capstone modules")
    options = parser.parse_args()
    if options.tools is not None:
        import sys
        sys.path.insert(0, str(options.tools.resolve()))
    source = Path(__file__).resolve().parent.parent
    write_native(source / "editor_native_data.inl")
    write_lua(options.presentation, source / "editor_lua_data.inl")
    write_settings(source / "settings_lua_data.inl")


if __name__ == "__main__":
    main()
