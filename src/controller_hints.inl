static const uint8_t* ControllerForPlayer(int player) {
    auto* driver = static_cast<uint8_t*>(InputDriver());
    if (!driver || player < 0 || player > 1) return nullptr;
    const unsigned slot = *reinterpret_cast<unsigned*>(driver + 0x448 + player * sizeof(unsigned));
    if (slot >= 11) return nullptr;
    auto* device = reinterpret_cast<uint8_t**>(driver + 0x41c)[slot];
    if (Readable(device, 0x244) && *reinterpret_cast<uint32_t*>(device) == game::kKeyboardDeviceVtbl + g_delta)
        device = *reinterpret_cast<uint8_t**>(device + 0x240);
    if (!Readable(device, 0x285) || *reinterpret_cast<uint32_t*>(device) != game::kGamepadDeviceVtbl + g_delta ||
        !device[0x284]) return nullptr;
    return device;
}

// Read the packet forwarded to this player's XInput slot. The engine's
// internal action bytes can include keyboard aliases and remapped directions.
static volatile LONG g_controllerButtons[XUSER_MAX_COUNT] = {-1, -1, -1, -1};

static void UpdateControllerButtons(DWORD index, const XINPUT_GAMEPAD* pad) {
    if (index >= XUSER_MAX_COUNT) return;
    int shortcuts = -1;
    if (pad) {
        shortcuts = 0;
        if (pad->wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) shortcuts |= 1;
        if (pad->bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD) shortcuts |= 2;
        if (pad->bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD) shortcuts |= 4;
        if (pad->wButtons & XINPUT_GAMEPAD_Y) shortcuts |= 8;
        if (pad->wButtons & XINPUT_GAMEPAD_X) shortcuts |= 16;
        if (pad->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) shortcuts |= 32;
    }
    InterlockedExchange(&g_controllerButtons[index], shortcuts);
}

static int __cdecl LuaCollectionButtons(void* L) {
    const int player = LuaArgInt(L, 1);
    DWORD index = XUSER_MAX_COUNT;
    if (g_shareSingleGamepad) {
        const auto owner = GamepadOwnerSlot();
        if (DWORD(player) == owner) index = owner;
    } else if (const auto* device = ControllerForPlayer(player)) {
        index = *reinterpret_cast<const DWORD*>(device + 0x280);
    }
    const int buttons = index < XUSER_MAX_COUNT ? InterlockedCompareExchange(&g_controllerButtons[index], 0, 0) : -1;
    LuaPushNum(L, buttons);
    return 1;
}

static int __cdecl LuaSharedView(void* L) {
    const auto* count = At<const unsigned*>(game::kViewCount);
    const bool shared = coop::shared.owner && Readable(count, sizeof *count) && *count == 1 &&
                        coop::shared.owner == GamePlayers();
    LuaPushNum(L, shared ? 1 : 0);
    return 1;
}

static int __cdecl LuaPartnerSku(void* L) {
    const int player = LuaArgInt(L, 1);
    LuaPushNum(L, g_p2Wanted && (player == 0 || player == 1) ? (player == 0 ? g_p2Tag : g_p1Tag) : 0);
    return 1;
}

static void RegisterControllerUI(void* L) {
    auto push = At<void(__cdecl*)(void*, const char*)>(game::kLuaPushString);
    auto closure = At<void(__cdecl*)(void*, int(__cdecl*)(void*), int)>(game::kLuaPushCClosure);
    auto store = At<void(__cdecl*)(void*, int)>(game::kLuaSetTable);
    push(L, "SSMod_CollectionButtons");
    closure(L, &LuaCollectionButtons, 0);
    store(L, game::kLuaGlobalsIndex);
    push(L, "SSMod_SharedView");
    closure(L, &LuaSharedView, 0);
    store(L, game::kLuaGlobalsIndex);
    push(L, "SSMod_PartnerSku");
    closure(L, &LuaPartnerSku, 0);
    store(L, game::kLuaGlobalsIndex);
}
