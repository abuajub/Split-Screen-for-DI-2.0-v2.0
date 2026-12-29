#include "editor_controls.inl"

namespace editor {
#include "editor_native_data.inl"

struct Edit { const char* before; const char* after; };
struct Script { const char* name; std::string_view signature; const Edit* edits; size_t count; };
#include "editor_lua_data.inl"

using LoadLua = int(__cdecl*)(void*, const char*, size_t, const char*);
static LoadLua loadLua;
static uint8_t* code;
static bool joiningGuest;

template <class T> static T& State(unsigned offset) {
    return *reinterpret_cast<T*>(code + kEditorState + offset);
}

static void* Zone() {
    void* zones = coop::Global<void*>(coop::kZoneManager);
    return zones ? coop::Field<void*>(zones, 0x168) : nullptr;
}

static int Owner() {
    if (!code) return -1;
    void* players = State<void*>(kEditorOwner);
    if (!players || players != GamePlayers() || State<void*>(kEditorZone) != Zone()) return -1;
    return State<int>(kEditorSlot);
}

static bool OwnsView() {
    return Owner() >= 0;
}

static bool BlocksJoin() {
    return code && reinterpret_cast<int(__cdecl*)()>(code + kBlocksJoin)();
}

static void SetJoiningGuest(bool joining) {
    joiningGuest = joining;
    if (code) *reinterpret_cast<unsigned*>(code + kMinigameJoinState) = joining;
}

static void Tick() {
    if (!code) return;
    reinterpret_cast<void(__cdecl*)()>(code + kTick)();
    if (void* driver = InputDriver()) reinterpret_cast<void(__cdecl*)(void*)>(code + kMouseInput)(driver);
    reinterpret_cast<void(__cdecl*)()>(code + kMinigameTick)();
}

static void __cdecl ReleaseGameplayCamera() {
    void* players = GamePlayers();
    if (players && coop::shared.owner == players) coop::SetSharedRequest(players, false);
}

static int __cdecl GuestJoining(void* players) {
    if (joiningGuest) return 1;
    if (!coop::LocalPair(players)) return 0;
    void* entries = coop::Field<void*>(players, 0xe8);
    if (!Readable(entries, 0x90)) return 1;
    void* avatar = coop::Field<void*>(entries, 0x88);
    if (!avatar || coop::Field<uint8_t>(entries, 0x60)) return 1;
    return reinterpret_cast<int(__cdecl*)(int, void*)>(code + kGuestSpawn)(1, avatar);
}

static const uint8_t* __cdecl Controller(int player) {
    if (g_shareSingleGamepad && DWORD(player) != GamepadOwnerSlot()) return nullptr;
    return ControllerForPlayer(player);
}

static int __cdecl GuestSlot() {
    return coop::LocalPair(GamePlayers()) ? 1 : -1;
}

static bool UsesMouse(int player) {
    if (player != 0) return false;
    if (!Controller(player)) return true;
    void* driver = InputDriver();
    if (g_shareSingleGamepad && g_p2Wanted) return true;
    return reinterpret_cast<bool(__thiscall*)(void*)>(InputVf(driver, 0xb4))(driver);
}

static int __cdecl ButtonMode(int player) {
    return UsesMouse(player) ? kKeyboardIcons : kGamepadIcons;
}

static int LabelDevice(const char* key) {
    if (!key || !OwnsView()) return -1;
    if (*key == '@') ++key;
    for (const char* label : kButtonLabels) {
        if (!strcmp(key, label)) return State<unsigned>(kEditorIconMode) == kGamepadIcons ? 1 : 0;
    }
    return -1;
}

static int PushBool(void* L, bool value) {
    At<void(__cdecl*)(void*, int)>(0x469ca0)(L, value);
    return 1;
}

static int __cdecl LuaToolWheelMouse(void* L) {
    return PushBool(L, UsesMouse(LuaArgInt(L, 1)));
}

static int __cdecl LuaSharedEditor(void* L) {
    const int player = LuaArgInt(L, 1);
    return PushBool(L, player >= 0 && Owner() == player && coop::Global<int>(game::kViewCount) == 1);
}

static int __cdecl LuaPendingDungeonInvite(void* L) {
    const int player = LuaArgInt(L, 1);
    const int invite = code ? reinterpret_cast<int(__cdecl*)(int)>(code + kPendingDungeonInvite)(player) : 0;
    At<void(__cdecl*)(void*, int)>(game::kLuaPushInteger)(L, invite);
    return 1;
}

static void RegisterLua(void* L) {
    const auto push = At<void(__cdecl*)(void*, const char*)>(game::kLuaPushString);
    const auto closure = At<void(__cdecl*)(void*, int(__cdecl*)(void*), int)>(game::kLuaPushCClosure);
    const auto store = At<void(__cdecl*)(void*, int)>(game::kLuaSetTable);
    push(L, "SSMod_ToolWheelMouse");
    closure(L, &LuaToolWheelMouse, 0);
    store(L, game::kLuaGlobalsIndex);
    push(L, "SSMod_SharedEditor");
    closure(L, &LuaSharedEditor, 0);
    store(L, game::kLuaGlobalsIndex);
    push(L, "SSMod_PendingDungeonInvite");
    closure(L, &LuaPendingDungeonInvite, 0);
    store(L, game::kLuaGlobalsIndex);
}

static bool ApplyLuaEdits(std::string& source, const Script& script) {
    for (size_t i = 0; i < script.count; ++i) {
        const auto& edit = script.edits[i];
        const size_t size = strlen(edit.before);
        const size_t found = source.find(edit.before);
        if (found == std::string::npos || source.find(edit.before, found + size) != std::string::npos) return false;
        source.replace(found, size, edit.after);
    }
    return true;
}

static int __cdecl LoadEditorLua(void* L, const char* contents, size_t size, const char* chunk) {
    if (!code || !contents || !size) return loadLua(L, contents, size, chunk);
    if (settings::LoadSettingsLua(loadLua, L, contents, size, chunk)) return 0;
    if (contents[0] == '\x1b') return loadLua(L, contents, size, chunk);
    const std::string_view original(contents, size);
    for (const auto& script : kScripts) {
        if (original.find(script.signature) == std::string_view::npos) continue;
        std::string patched(original);
        for (size_t offset = 0; (offset = patched.find("\r\n", offset)) != std::string::npos; ++offset)
            patched.erase(offset, 1);
        if (!ApplyLuaEdits(patched, script)) {
            Log("SKIP editor Lua: unexpected source in %s", script.name);
            break;
        }
        RegisterLua(L);
        const int top = At<int(__cdecl*)(void*)>(game::kLuaGetTop)(L);
        const int result = loadLua(L, patched.data(), patched.size(), chunk);
        if (!result) {
            Log("Editor Lua: %s", script.name);
            return 0;
        }
        const auto error = At<const char*(__cdecl*)(void*, int, size_t*)>(game::kLuaToLString)(L, -1, nullptr);
        Log("SKIP editor Lua: could not load %s (%s)", script.name, error ? error : "?");
        At<void(__cdecl*)(void*, int)>(game::kLuaSetTop)(L, top);
        break;
    }
    return loadLua(L, contents, size, chunk);
}

static LoadLua InstallLuaLoader() {
    constexpr uint8_t expected[] = {0x83,0xec,0x08,0x8b,0x44,0x24,0x10};
    constexpr uint8_t mask[] = {1,1,1,1,1,1,1};
    auto* entry = At<uint8_t*>(game::kLuaLoadBuffer);
    constexpr size_t jumpSize = 5;
    const HMODULE literalCrab = GetModuleHandleW(L"LiteralCrab.asi");
    if (literalCrab && Readable(entry, sizeof expected) && entry[0] == 0xe9 &&
        !memcmp(entry + jumpSize, expected + jumpSize, sizeof expected - jumpSize)) {
        uint32_t displacement;
        memcpy(&displacement, entry + 1, sizeof displacement);
        const auto nextInstruction = reinterpret_cast<uintptr_t>(entry + jumpSize);
        const uintptr_t target = nextInstruction + displacement;
        MEMORY_BASIC_INFORMATION region{};
        if (VirtualQuery(reinterpret_cast<void*>(target), &region, sizeof region) &&
            region.AllocationBase == literalCrab && region.State == MEM_COMMIT && region.Type == MEM_IMAGE &&
            (region.Protect == PAGE_EXECUTE || region.Protect == PAGE_EXECUTE_READ ||
             region.Protect == PAGE_EXECUTE_READWRITE || region.Protect == PAGE_EXECUTE_WRITECOPY)) {
            DWORD protection;
            if (!VirtualProtect(entry, jumpSize, PAGE_EXECUTE_READWRITE, &protection)) return nullptr;
            // Keep LiteralCrab's handler and trampoline in the call chain.
            displacement = reinterpret_cast<uintptr_t>(&LoadEditorLua) - nextInstruction;
            memcpy(entry + 1, &displacement, sizeof displacement);
            VirtualProtect(entry, jumpSize, protection, &protection);
            FlushInstructionCache(GetCurrentProcess(), entry, jumpSize);
            Log("Editor Lua loader chained with LiteralCrab");
            return reinterpret_cast<LoadLua>(target);
        }
    }
    return reinterpret_cast<LoadLua>(HookInline(game::kLuaLoadBuffer, (void*)&LoadEditorLua,
                                               "Editor Lua loader", expected, mask, sizeof expected, sizeof expected));
}

constexpr uint32_t kLoadDefinitionCall = 0x125554c, kLoadDefinition = 0x124bb70;
static void __fastcall LoadScreenDefinition(void* screen, void*, void* classRef, void* name, int player) {
    coop::Method<void>(kLoadDefinition, screen, classRef, name, player);
    auto* definition = static_cast<uint8_t*>(screen);
    const auto* type = coop::Field<const char*>(screen, 0xc);
    const int owner = coop::Field<int>(screen, 0x34);
    if (!type || unsigned(owner) >= 2) return;
    if (strcmp(type, "ToolSelect")) {
        if (code && !strcmp(type, "RibbonToyBox"))
            reinterpret_cast<void(__cdecl*)(void*)>(code + kScreenDefinition)(screen);
        return;
    }
    const char* path = UsesMouse(owner) ? "WeaponWheel/WeaponWheel_togo" : "WeaponWheel/WeaponWheel";
    for (int offset : {0x18, 0x1c, 0x20}) coop::Method<void>(0x418d50, definition + offset, path);
}

struct Patch {
    uint8_t* address;
    unsigned size;
    uint8_t bytes[16];
    DWORD protection;
};

static Patch CallPatch(uint32_t address, unsigned size, const void* target) {
    Patch patch{At<uint8_t*>(address), size, {}, 0};
    memset(patch.bytes, 0x90, size);
    patch.bytes[0] = 0xe8;
    const uint32_t relative = reinterpret_cast<uintptr_t>(target) - reinterpret_cast<uintptr_t>(patch.address + 5);
    memcpy(patch.bytes + 1, &relative, 4);
    return patch;
}

static bool PreparePatches(uint8_t* memory, Patch* patches) {
    for (const auto& branch : kBranches) {
        auto* address = At<uint8_t*>(branch.address);
        auto* target = memory + branch.offset;
        if (branch.pointer) {
            const auto original = At<void*>(branch.original);
            if (!Readable(address, 4) || memcmp(address, &original, 4)) {
                Log("SKIP editor: incompatible binding %08x", branch.address);
                return false;
            }
            *patches = {address, 4, {}, 0};
            memcpy(patches->bytes, &target, 4);
        } else {
            if (!coop::MatchesCall({branch.address, branch.original, nullptr})) {
                Log("SKIP editor: incompatible call %08x", branch.address);
                return false;
            }
            *patches = CallPatch(branch.address, 5, target);
        }
        ++patches;
    }
    for (const auto& item : kInline) {
        auto* address = At<const uint8_t*>(item.address);
        if (!Readable(address, item.size) || memcmp(address, item.original, item.size)) {
            Log("SKIP editor: incompatible instructions %08x", item.address);
            return false;
        }
        *patches++ = CallPatch(item.address, item.size, memory + item.offset);
    }
    if (!coop::MatchesCall({kLoadDefinitionCall, kLoadDefinition, nullptr})) return false;
    *patches++ = CallPatch(kLoadDefinitionCall, 5, reinterpret_cast<const void*>(&LoadScreenDefinition));
    if (!coop::MatchesCall({editor_controls::kReadTableCall, editor_controls::kReadAsset, nullptr})) return false;
    *patches = CallPatch(editor_controls::kReadTableCall, 5, reinterpret_cast<const void*>(&editor_controls::ReadTable));
    return true;
}

static void Install() {
    if (!coop::cameraInstalled) {
        Log("SKIP editor: camera update callback unavailable");
        return;
    }
    constexpr unsigned allocationSize = kStateOffset + 0x1000;
    auto* memory = static_cast<uint8_t*>(VirtualAlloc(nullptr, allocationSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!memory) return;
    memset(memory, 0xcc, kStateOffset);
    for (const auto& chunk : kChunks) memcpy(memory + chunk.offset, chunk.data, chunk.size);
    const uint32_t shift = reinterpret_cast<uintptr_t>(memory) - reinterpret_cast<uintptr_t>(At<void*>(0x400000)) - kCodeRva;
    for (const auto& relocation : kRelocations) {
        uint32_t value;
        memcpy(&value, memory + relocation.offset, sizeof value);
        value += relocation.direction == 1 ? shift : -shift;
        memcpy(memory + relocation.offset, &value, sizeof value);
    }
    const uintptr_t bridges[] = {
        reinterpret_cast<uintptr_t>(&ReleaseGameplayCamera), reinterpret_cast<uintptr_t>(&GuestJoining),
        reinterpret_cast<uintptr_t>(&Controller), reinterpret_cast<uintptr_t>(&GuestSlot),
        reinterpret_cast<uintptr_t>(&ButtonMode),
    };
    memcpy(memory + kBridge, bridges, sizeof bridges);

    Patch patches[sizeof kBranches / sizeof kBranches[0] + sizeof kInline / sizeof kInline[0] + 2]{};
    DWORD previous;
    if (!PreparePatches(memory, patches) || !VirtualProtect(memory, kStateOffset, PAGE_EXECUTE_READ, &previous)) {
        VirtualFree(memory, 0, MEM_RELEASE);
        Log("SKIP editor: incompatible executable or code allocation");
        return;
    }
    FlushInstructionCache(GetCurrentProcess(), memory, kStateOffset);

    // Acquire every patch page before publishing any native edit.
    size_t prepared = 0;
    for (auto& patch : patches) {
        if (!VirtualProtect(patch.address, patch.size, PAGE_EXECUTE_READWRITE, &patch.protection)) break;
        ++prepared;
    }
    if (prepared == sizeof patches / sizeof patches[0]) {
        loadLua = InstallLuaLoader();
        if (loadLua) {
            for (const auto& patch : patches) {
                memcpy(patch.address, patch.bytes, patch.size);
                FlushInstructionCache(GetCurrentProcess(), patch.address, patch.size);
            }
            code = memory;
        }
    }
    while (prepared) {
        const auto& patch = patches[--prepared];
        VirtualProtect(patch.address, patch.size, patch.protection, &previous);
    }
    if (!code) {
        VirtualFree(memory, 0, MEM_RELEASE);
        Log("SKIP editor: could not install all hooks");
        return;
    }
    Log("Toy Box editor, ToolSelect and minigame hooks installed (%u native sites)", unsigned(sizeof patches / sizeof patches[0]));
}
} // namespace editor
