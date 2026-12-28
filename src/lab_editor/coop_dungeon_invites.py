"""Show portal invitations on the receiving local player's viewport."""

from build_toybox_test import EVENT_BUS, FRONTEND_LAYER, GAME_PLAYERS, GET_IMAGE_BASE, GET_TICK_COUNT_IAT, PRIMARY_PLAYER, ZONE_MANAGER, rva
from coop_arenas_discs import WORLD_PROPERTY_INTEGER
from coop_camera import ACTIVE_VIEWPORT_COUNT, BRAVE_PLAYSET_ID, CAMERA_TICK, KYLN_PLAYSET_ID, PLAYER_VIEWPORT, PLAYSET_UNIQUE_ID
from coop_collection_native import PEER
from coop_menu_input import ACTIVITY_MANAGER, COMPARE_STRINGS, FIND_ACTIVITY_BY_ID, MATCH_TRAVEL_ACTIVITY


CAPTURE_DUNGEON_INVITE = 0x6000
FIND_PENDING_DUNGEON_INVITE = 0x6120
VIEW_DUNGEON_INVITE = 0x6280
ROUTE_DUNGEON_NOTICE = 0x6700
TICK_PRIMARY_INVITE_NOTICE = 0x6AD0
PRIMARY_INVITE_NOTICE = 0x6BF0
RECORD_PRIMARY_INVITE_SCREEN = 0x98C0

PRIMARY_RESPONSE_ID = 4
PRIMARY_READY_ID = 8
PRIMARY_RETRY_AFTER = 12
PRIMARY_OPENING_ID = 16
DUNGEON_INVITE_STATE_SIZE = PRIMARY_OPENING_ID + 4
PRIMARY_RESPONSE_DELAY_MS = 200
SHOW_HOST_LOBBY = 0xB64E30
SHOW_CHALLENGE_INFO = 0xB4AE30
VIEW_INVITES = 0xB53450
GET_ENTITY = 0x783CE0
UPDATE_INVITE_PERCEPTION = 0xB37EC0
DISPATCH_PERCEPTION = 0x6CDF20
PERCEPTION_ENTER = 0x166880C
PERCEPTION_EXIT = 0x166881C
ACTIVITY_INVITE = 0x166882C
POST_HUD_NOTICE = 0xB5D3B0
ACTIVITY_INVITE_SCREEN_EVENT = 0x1668F50
SCREEN_MANAGER = 0x1AB4354
SHOW_SCREEN = 0x1217DC0
DUNGEON_INVITE_CALLS = (
    (0xD6F6A4, SHOW_HOST_LOBBY, CAPTURE_DUNGEON_INVITE),
    (0xB3C69D, UPDATE_INVITE_PERCEPTION, ROUTE_DUNGEON_NOTICE),
    (0xC44B86, POST_HUD_NOTICE, PRIMARY_INVITE_NOTICE),
    (0xB4AF87, SHOW_SCREEN, RECORD_PRIMARY_INVITE_SCREEN),
)
DUNGEON_INVITE_POINTERS = ((0x166684C, VIEW_INVITES, VIEW_DUNGEON_INVITE),)


def dungeon_invite_hooks(code_rva, state_rva):
    base = code_rva + GET_IMAGE_BASE
    pending = state_rva
    players = rva(GAME_PLAYERS)

    # The activity and its door callback are already registered when the
    # host lobby opens. Restore the recipient's viewport first so the lobby
    # is submitted to the host's own screen queue.
    capture = f"""
        push ebx
        push esi
        push ecx
        mov esi, dword ptr [esp + 36]
        test esi, esi
        js show_lobby
        call {base}
        call {code_rva + PEER}
        cmp eax, 4
        jae show_lobby
        mov ecx, dword ptr [ebx + {players}]
        cmp dword ptr [ecx + 0x98], 2
        jne show_lobby
        mov ecx, dword ptr [ebx + {rva(ZONE_MANAGER)}]
        test ecx, ecx
        jz show_lobby
        mov eax, dword ptr [ecx + 0x168]
        test eax, eax
        jz show_lobby
        push 0
        push 0
        push eax
        lea edx, [ebx + {rva(PLAYSET_UNIQUE_ID)}]
        push edx
        call {rva(WORLD_PROPERTY_INTEGER)}
        cmp eax, {KYLN_PLAYSET_ID}
        je record_invite
        cmp eax, {BRAVE_PLAYSET_ID}
        jne show_lobby
    record_invite:
        inc esi
        mov dword ptr [ebx + {pending}], esi
        call {code_rva + CAMERA_TICK}
    show_lobby:
        pop ecx
        push dword ptr [esp + 32]
        push dword ptr [esp + 32]
        push dword ptr [esp + 32]
        push dword ptr [esp + 32]
        push dword ptr [esp + 32]
        push dword ptr [esp + 32]
        call {rva(SHOW_HOST_LOBBY)}
        pop esi
        pop ebx
        ret 24
    """

    # Return ID + 1 in EAX, the recipient slot in EDX and its avatar in ECX.
    # Resolve the current activity every time. Records can be freed on cancel
    # or as a world unloads.
    find = f"""
        push esi
        push edi
        push ebp
        mov esi, dword ptr [ebx + {pending}]
        test esi, esi
        jz no_invite
        call {code_rva + PEER}
        cmp eax, 4
        jae clear_invite
        mov edi, eax
        mov ecx, dword ptr [ebx + {players}]
        cmp dword ptr [ecx + 0x98], 2
        jne clear_invite
        call {rva(PRIMARY_PLAYER)}
        cmp eax, 4
        jae clear_invite
        mov ebp, eax
        mov ecx, dword ptr [ebx + {rva(ACTIVITY_MANAGER)}]
        test ecx, ecx
        jz clear_invite
        lea eax, [esi - 1]
        push eax
        call {rva(FIND_ACTIVITY_BY_ID)}
        test eax, eax
        jz clear_invite
        call {code_rva + MATCH_TRAVEL_ACTIVITY}
        jne clear_invite
        mov ecx, dword ptr [ebx + {players}]
        mov ecx, dword ptr [ecx + 0xe8]
        imul edx, ebp, 0x48
        mov edx, dword ptr [ecx + edx + 0x40]
        cmp dword ptr [eax], edx
        je match_recipient
        imul edx, edi, 0x48
        mov edx, dword ptr [ecx + edx + 0x40]
        cmp dword ptr [eax], edx
        jne clear_invite
        xchg edi, ebp
    match_recipient:
        test byte ptr [eax + ebp*4 + 0x30], 8
        jnz clear_invite
        test byte ptr [eax + edi*4 + 0x30], 12
        jnz clear_invite
        imul edx, edi, 0x48
        mov ecx, dword ptr [ecx + edx + 0x40]
        test ecx, ecx
        jz clear_invite
        cmp dword ptr [eax + edi*4 + 0x10], ecx
        jne clear_invite
        mov eax, esi
        mov edx, edi
        jmp invite_found
    clear_invite:
        mov dword ptr [ebx + {pending}], 0
    no_invite:
        xor eax, eax
    invite_found:
        pop ebp
        pop edi
        pop esi
        ret
    """

    # The HUD's View Invites action supplies the actor that pressed the
    # button. Open the portal confirmation only for the pending recipient.
    view = f"""
        push ebx
        push esi
        push ecx
        call {base}
        call {code_rva + FIND_PENDING_DUNGEON_INVITE}
        test eax, eax
        jz stock_view
        mov esi, edx
        push ecx
        push dword ptr [esp + 24]
        call {rva(GET_ENTITY)}
        add esp, 4
        pop edx
        test eax, eax
        jz stock_view
        cmp dword ptr [eax + 4], edx
        jne stock_view
        push edx
        push esi
        call {rva(SHOW_CHALLENGE_INFO)}
        add esp, 8
        pop ecx
        pop esi
        pop ebx
        ret 12
    stock_view:
        pop ecx
        pop esi
        pop ebx
        jmp {rva(VIEW_INVITES)}
    """

    return (
        (CAPTURE_DUNGEON_INVITE, capture),
        (FIND_PENDING_DUNGEON_INVITE, find),
        (VIEW_DUNGEON_INVITE, view),
    )


def dungeon_invite_notice_hook(code_rva):
    # Stock binds View Invites to a nearby interactable if there is one.
    # Bind this portal invitation to its recipient's avatar so the prompt
    # and the button still work near companions and other interactables.
    return ROUTE_DUNGEON_NOTICE, f"""
        push ebx
        push esi
        push edi
        push ecx
        call {code_rva + GET_IMAGE_BASE}
        mov esi, dword ptr [esp + 20]
        cmp dword ptr [esi + 4], 0
        je stock_notice
        call {code_rva + FIND_PENDING_DUNGEON_INVITE}
        test eax, eax
        jz stock_notice
        cmp edx, dword ptr [esp + 24]
        jne stock_notice
        mov edi, ecx
        mov eax, dword ptr [esi]
        cmp eax, edi
        je notice_done
        mov ecx, dword ptr [ebx + {rva(EVENT_BUS)}]
        test ecx, ecx
        jz stock_notice
        test eax, eax
        jz show_notice
        push eax
        push eax
        lea edx, [ebx + {rva(ACTIVITY_INVITE)}]
        push edx
        lea edx, [ebx + {rva(PERCEPTION_EXIT)}]
        push edx
        call {rva(DISPATCH_PERCEPTION)}
    show_notice:
        mov dword ptr [esi], edi
        mov ecx, dword ptr [ebx + {rva(EVENT_BUS)}]
        push edi
        push edi
        lea edx, [ebx + {rva(ACTIVITY_INVITE)}]
        push edx
        lea edx, [ebx + {rva(PERCEPTION_ENTER)}]
        push edx
        call {rva(DISPATCH_PERCEPTION)}
    notice_done:
        pop ecx
        pop edi
        pop esi
        pop ebx
        ret 8
    stock_notice:
        pop ecx
        pop edi
        pop esi
        pop ebx
        jmp {rva(UPDATE_INVITE_PERCEPTION)}
    """


def primary_invite_notice_hooks(code_rva, state_rva):
    base = code_rva + GET_IMAGE_BASE
    response_id = state_rva + PRIMARY_RESPONSE_ID
    ready_id = state_rva + PRIMARY_READY_ID
    retry_after = state_rva + PRIMARY_RETRY_AFTER
    opening_id = state_rva + PRIMARY_OPENING_ID

    # Open the stock confirmation when the guest invites the primary player.
    # The HUD banner can be lost during the shared-to-split transition.
    # Wait for the recipient's viewport and menus to be ready, and retry
    # failed screen creation until the activity is answered or cancelled.
    tick = f"""
        push esi
        push edi
        push ebp
        call {code_rva + FIND_PENDING_DUNGEON_INVITE}
        mov esi, eax
        mov edi, edx
        mov ebp, ecx
        test esi, esi
        jz clear_response
        mov ecx, dword ptr [ebx + {rva(GAME_PLAYERS)}]
        call {rva(PRIMARY_PLAYER)}
        cmp eax, edi
        jne clear_response
        cmp esi, dword ptr [ebx + {response_id}]
        je tick_done
        cmp dword ptr [ebx + {rva(ACTIVE_VIEWPORT_COUNT)}], 2
        jne reset_ready
        mov ecx, dword ptr [ebx + {rva(GAME_PLAYERS)}]
        push 0
        push edi
        call {rva(PLAYER_VIEWPORT)}
        cmp eax, 2
        jae reset_ready
        cmp dword ptr [ebx + {rva(SCREEN_MANAGER)}], 0
        je reset_ready
        mov ecx, dword ptr [ebx + {rva(FRONTEND_LAYER)}]
        test ecx, ecx
        jz reset_ready
        bt dword ptr [ecx + 0xaf8], edi
        jc reset_ready
        call dword ptr [ebx + {rva(GET_TICK_COUNT_IAT)}]
        cmp esi, dword ptr [ebx + {ready_id}]
        je check_retry
        mov dword ptr [ebx + {ready_id}], esi
        jmp schedule_retry
    check_retry:
        mov edx, eax
        sub edx, dword ptr [ebx + {retry_after}]
        js tick_done
        add eax, {PRIMARY_RESPONSE_DELAY_MS}
        mov dword ptr [ebx + {retry_after}], eax
        mov dword ptr [ebx + {opening_id}], esi
        push ebp
        push edi
        call {rva(SHOW_CHALLENGE_INFO)}
        add esp, 8
        mov dword ptr [ebx + {opening_id}], 0
        jmp tick_done
    schedule_retry:
        add eax, {PRIMARY_RESPONSE_DELAY_MS}
        mov dword ptr [ebx + {retry_after}], eax
        jmp tick_done
    clear_response:
        mov dword ptr [ebx + {response_id}], 0
    reset_ready:
        mov dword ptr [ebx + {ready_id}], 0
    tick_done:
        pop ebp
        pop edi
        pop esi
        ret
    """

    # Keep ordinary notices and the guest's working notice on the stock path.
    # Only skip a duplicate perception callback for the primary recipient.
    stock_notice = f"""
        push ebx
        push esi
        push ecx
        call {base}
        call {code_rva + FIND_PENDING_DUNGEON_INVITE}
        test eax, eax
        jz dispatch_stock_notice
        cmp edx, dword ptr [esp + 24]
        jne dispatch_stock_notice
        mov esi, edx
        mov ecx, dword ptr [ebx + {rva(GAME_PLAYERS)}]
        call {rva(PRIMARY_PLAYER)}
        cmp eax, esi
        jne dispatch_stock_notice
        lea eax, [ebx + {rva(ACTIVITY_INVITE_SCREEN_EVENT)}]
        push eax
        push dword ptr [esp + 20]
        call {rva(COMPARE_STRINGS)}
        add esp, 8
        test eax, eax
        jne dispatch_stock_notice
        pop ecx
        pop esi
        pop ebx
        ret 16
    dispatch_stock_notice:
        pop ecx
        pop esi
        pop ebx
        jmp {rva(POST_HUD_NOTICE)}
    """

    # ChallengeInfo normally returns no status to its callers. Record a
    # successful screen submission only while the tick is opening this reply.
    record_response = f"""
        push ebx
        push ecx
        call {base}
        cmp dword ptr [ebx + {opening_id}], 0
        je ordinary_show
        pop ecx
        push dword ptr [esp + 8]
        call {rva(SHOW_SCREEN)}
        test al, al
        jz record_done
        mov edx, dword ptr [ebx + {opening_id}]
        mov dword ptr [ebx + {response_id}], edx
    record_done:
        pop ebx
        ret 4
    ordinary_show:
        pop ecx
        pop ebx
        jmp {rva(SHOW_SCREEN)}
    """
    return (
        (TICK_PRIMARY_INVITE_NOTICE, tick),
        (PRIMARY_INVITE_NOTICE, stock_notice),
        (RECORD_PRIMARY_INVITE_SCREEN, record_response),
    )
