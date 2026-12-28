"""Select the Lab's local minigame hooks for the v2.0 DLL."""

from build_toybox_test import GET_IMAGE_BASE
import build_collection_assets as ui
import coop_arenas_discs as arenas
import coop_defend as defend
import coop_dungeon_invites as invites
import coop_menu_input as menus


TICK = 0x8A0
PENDING_INVITE = 0x8C0
CURSOR_SCOPE = 0x600
INVITE_STATE = 0x620

ARENA_HOOKS = (
    arenas.CHECK_COOP_WORLD,
    arenas.JOIN_WORLD_TYPE,
    arenas.LOCAL_COMBAT_PAIR,
    arenas.ARENA_TEAM_RELATION,
    arenas.ARENA_FRIENDLY_TARGET,
    arenas.ARENA_FRIENDLY_FIRE,
)

CALLS = (
    tuple(call for call in arenas.ARENA_DISC_CALLS if call[2] in ARENA_HOOKS)
    + invites.DUNGEON_INVITE_CALLS
    + defend.DEFEND_CALLS
)
MENU_POINTERS = menus.GUEST_ACTIONS + tuple(
    (address, target, offset) for address, target, offset, _ in menus.CURSOR_DRIVER_METHODS
)
POINTERS = invites.DUNGEON_INVITE_POINTERS + MENU_POINTERS
INLINE = defend.DEFEND_INLINE_CALLS


def functions(code_rva, state_rva):
    base = code_rva + GET_IMAGE_BASE
    invite_state = state_rva + INVITE_STATE
    menu_offsets = {offset for _, _, offset in MENU_POINTERS}
    menu_offsets.update((menus.ACCEPT_LOCAL_TRAVEL, menus.MATCH_TRAVEL_ACTIVITY))
    hooks = {
        offset: source
        for offset, source in arenas.arenas_and_discs_hooks(code_rva, state_rva)
        if offset in ARENA_HOOKS
    }
    hooks.update(
        (offset, source)
        for offset, source in menus.menu_input_hooks(code_rva, state_rva + CURSOR_SCOPE)
        if offset in menu_offsets
    )
    hooks.update(invites.dungeon_invite_hooks(code_rva, invite_state))
    hooks.update((invites.dungeon_invite_notice_hook(code_rva),))
    hooks.update(invites.primary_invite_notice_hooks(code_rva, invite_state))
    hooks.update(defend.defend_hooks(code_rva))
    hooks[TICK] = f"""
        push ebx
        call {base}
        call {code_rva + invites.TICK_PRIMARY_INVITE_NOTICE}
        pop ebx
        ret
    """
    hooks[PENDING_INVITE] = f"""
        push ebx
        call {base}
        call {code_rva + invites.FIND_PENDING_DUNGEON_INVITE}
        test eax, eax
        jz done
        cmp edx, dword ptr [esp + 8]
        je done
        xor eax, eax
    done:
        pop ebx
        ret
    """
    return hooks


def challenge_info(source):
    source = ui.route_challenge_input_by_player(source)
    return ui.use_screen_cursor_requests(source.replace(
        "VirtualReader_GetCurrentAvatarSku(player, -8)",
        "SSMod_PendingDungeonInvite(player)",
    ))


def local_guest_game_tabs(source):
    # The DLL keeps its own VirtualReader profile, disc, and focus code.
    original = "function VirtualReader:BuildPlaysetList()\n"
    source = ui.replace_once(source, original, """local function IsMinigameGuest(self)
  local player = self.InstanceData and self.InstanceData.playerNum
  return platform == "TARGET_WIN32" and player ~= nil and player >= 0
    and tonumber(Players_NumLocalPlayers()) == 2 and tonumber(Players_NumPlayers()) == 2
    and not Players_IsPlayerFirstLocalPlayer(player)
end

""" + original)
    for method in ("BuildPlaysetList", "BuildToyBoxGameList", "LoadTBXGame", "LaunchTBXGame", "PurchaseMetaGame"):
        args = "id" if method == "PurchaseMetaGame" else ""
        signature = f"function VirtualReader:{method}({args})\n"
        source = ui.replace_once(source, signature, signature + "  if IsMinigameGuest(self) then return end\n")
    signature = "function VirtualReader:TabChanged(option)\n"
    source = ui.replace_once(source, signature, signature + """  if IsMinigameGuest(self) and (option == PLAYSET_LIST or option == TOYBOX_GAMES_LIST) then
    return
  end
""")
    signature = "function VirtualReader:TabChangedHelper(difference)\n"
    return ui.replace_once(source, signature, signature + """  if IsMinigameGuest(self) then
    local count, index = 3, 1
    for i = 1, count do
      if VirtualReader.ReaderTabs[i] == self.listMode then
        index = i
        break
      end
    end
    self:TabChanged(VirtualReader.ReaderTabs[(index + difference - 1) % count + 1])
    return
  end
""")


LUA_PATCHES = (
    ("basemenu.lua", 'CreateClass("BaseMenu", nil)', ui.add_screen_cursor_requests),
    ("challengeinfo.lua", 'CreateClass("ChallengeInfo", Screen)', challenge_info),
    ("challengeadvertisement.lua", 'CreateClass("ChallengeAdvertisement", Screen)', ui.enable_local_multiplayer_challenges),
    ("challengelobby.lua", 'CreateClass("ChallengeLobby", Screen)', ui.use_screen_cursor_requests),
    ("challengeresults.lua", 'CreateClass("ChallengeResults", BaseMenu)', ui.use_screen_cursor_requests),
    ("igp_popup.lua", 'CreateClass("IGP_Popup", popupBase)', lambda source: ui.use_screen_cursor_requests(
        ui.show_guest_minigame_figure_warning(source)
    )),
    ("virtualreader.lua", 'CreateClass("VirtualReader", Screen)', local_guest_game_tabs),
)
