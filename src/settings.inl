namespace settings {
constexpr int kDesktop = 0, kPadP1 = 1, kPadP2 = 2;
constexpr int kPadCount = 15;
constexpr int kNoInput = -1, kCancel = -2, kDisconnected = -3;
constexpr int kClearKeyDown = -4, kClearPadButtonDown = -5;
constexpr int kClearKey = 4, kClearPadButton = 2; // E and X
constexpr const wchar_t* kBindingKeys[] = {L"KeyboardMouse", L"GamepadP1", L"GamepadP2"};

struct Language { const wchar_t* setting; const char* id; };
constexpr Language kLanguages[] = {
    {L"EnglishNTSC", "EnglishNTSC"}, {L"FrenchPAL", "FrenchPAL"}, {L"German", "German"},
    {L"SpanishNTSC", "SpanishNTSC"}, {L"BrazilianPortuguese", "BrazilianPortuguese"}, {L"Russian", "Russian"},
};
static wchar_t iniPath[MAX_PATH];
static const char* startupLanguage;
static bool languageInstalled, desktopInstalled;

static const char* __fastcall StartupLanguage(void* steam, void*) {
    if (startupLanguage) return startupLanguage;
    return At<const char*(__thiscall*)(void*)>(0x485e70)(steam);
}

constexpr WORD kPadButtons[kPadCount] = {
    XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y,
    XINPUT_GAMEPAD_LEFT_SHOULDER, XINPUT_GAMEPAD_RIGHT_SHOULDER, 0, 0,
    XINPUT_GAMEPAD_LEFT_THUMB, XINPUT_GAMEPAD_RIGHT_THUMB, XINPUT_GAMEPAD_DPAD_UP,
    XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_RIGHT, XINPUT_GAMEPAD_BACK,
};
constexpr int kLeftTrigger = 6, kRightTrigger = 7;
constexpr const char* kPadNames[kPadCount] = {
    "A", "B", "X", "Y", "LB", "RB", "LT", "RT", "LS", "RS", "D-Pad Up", "D-Pad Down", "D-Pad Left", "D-Pad Right", "Back",
};

// Indices are the PC input driver's key IDs. Empty entries preserve navigation,
// wheel scrolling and the mod's debug shortcuts.
constexpr std::string_view kDesktopNames[] = {
    // 0–25
    "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
    "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z",
    // 26–47
    "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "Space",
    "~", "-", "+", "[", "]", "/", ";", "'", ".", ",", "\\",
    // 48–66
    "", "Backspace", "Tab", "", "Insert", "Delete", "Home", "End", "Page Up", "Page Down",
    "Up", "Down", "Left", "", "Right", "Num *", "Num +", "Num -", "Num /",
    // 67–81
    "Num 0", "Num 1", "Num 2", "Num 3", "Num 4", "Num 5", "Num 6", "Num 7", "Num 8", "Num 9",
    "Num .", "Num Enter", "", "", "",
    // 82–104
    "F1", "F2", "", "", "", "", "", "", "", "", "", "F12",
    "LMB", "MMB", "RMB", "", "", "LShift", "LCtrl", "LAlt", "RShift", "RCtrl", "RAlt",
};
constexpr int kKeyCount = _countof(kDesktopNames);
static_assert(kKeyCount == 105 && kDesktopNames[22] == "W" && kDesktopNames[94] == "LMB");

using Layout = std::array<uint8_t, kKeyCount>;
static Layout layouts[3];
static SRWLOCK layoutLock = SRWLOCK_INIT;
static volatile LONG changed[3]{};
static volatile LONG captureGroup = -1;

static bool ValidGroup(int group) { return unsigned(group) < _countof(layouts); }
static int ButtonCount(int group) { return group == kDesktop ? kKeyCount : kPadCount; }

static bool Bindable(int group, int button) {
    if (!ValidGroup(group) || unsigned(button) >= unsigned(ButtonCount(group))) return false;
    return group != kDesktop || !kDesktopNames[button].empty();
}

static Layout DefaultLayout() {
    Layout layout{};
    for (int i = 0; i < kKeyCount; ++i) layout[i] = uint8_t(i);
    return layout;
}

static void PublishLayout(int group, const Layout& layout) {
    AcquireSRWLockExclusive(&layoutLock);
    layouts[group] = layout;
    InterlockedExchange(&changed[group], layout != DefaultLayout());
    ReleaseSRWLockExclusive(&layoutLock);
}

static Layout ReadLayout(int group) {
    AcquireSRWLockShared(&layoutLock);
    const auto layout = layouts[group];
    ReleaseSRWLockShared(&layoutLock);
    return layout;
}

static bool DecodeLayout(int group, const wchar_t* value, Layout& layout) {
    bool seen[kKeyCount]{};
    for (int i = 0; i < ButtonCount(group); ++i) {
        wchar_t* end;
        const long input = wcstol(value, &end, 10);
        if (end == value || input < 0 || input >= ButtonCount(group) || seen[input] ||
            (input != i && (!Bindable(group, i) || !Bindable(group, int(input))))) return false;
        const wchar_t separator = i + 1 == ButtonCount(group) ? L'\0' : L',';
        if (*end != separator) return false;
        seen[input] = true;
        layout[i] = uint8_t(input);
        value = end + 1;
    }
    return true;
}

static int CaptureGroup() { return InterlockedCompareExchange(&captureGroup, -1, -1); }

static int DesktopButton(int key) {
    if (unsigned(key) >= kKeyCount || !InterlockedCompareExchange(&changed[kDesktop], 0, 0)) return key;
    AcquireSRWLockShared(&layoutLock);
    const int physical = layouts[kDesktop][key];
    ReleaseSRWLockShared(&layoutLock);
    return physical;
}

using DesktopQuery = bool(__fastcall*)(void*, void*, int);
static DesktopQuery desktopQueries[3];
static void(__fastcall* clearKey)(void*, void*, int);
namespace action_bindings {
static bool keyboardReady;
static int VirtualAction(int id);
static int MovementAction(int key);
static bool QueryKeys(void*, int, DesktopQuery);
static void ClearKeys(void*, int);
}

template <int query>
static bool __fastcall ReadKey(void* driver, void*, int key) {
    if (CaptureGroup() >= 0) return false;
    const int action = action_bindings::VirtualAction(key);
    if (action >= 0) return action_bindings::QueryKeys(driver, action, desktopQueries[query]);
    if (query == 2 && g_keyboardMovement && action_bindings::keyboardReady) {
        const int movement = action_bindings::MovementAction(key);
        if (movement >= 0) {
            // The game checks WASD and then the matching arrow. Both slots
            // were already sampled for the first of those checks.
            return key < 58 && action_bindings::QueryKeys(driver, movement, desktopQueries[query]);
        }
    }
    return desktopQueries[query](driver, nullptr, DesktopButton(key));
}

static void __fastcall ClearKey(void* driver, void*, int key) {
    // During capture the physical state is still needed by the input prompt.
    if (CaptureGroup() >= 0) return;
    const int action = action_bindings::VirtualAction(key);
    if (action >= 0) action_bindings::ClearKeys(driver, action);
    else clearKey(driver, nullptr, DesktopButton(key));
}

static bool InstallDesktop() {
    constexpr uint32_t offsets[] = {0x38, 0x40, 0x44};
    constexpr uint32_t originals[] = {0x4a0580, 0x4a05b0, 0x4a1950};
    const DesktopQuery p2Queries[] = {&ReadAvatarKey<0x4a0580>, &ReadAvatarKey<0x4a05b0>, &ReadAvatarKey<0x4a1950>};
    const DesktopQuery hooks[] = {&ReadKey<0>, &ReadKey<1>, &ReadKey<2>};
    auto* table = At<void**>(game::kInputDriverVtbl);
    if (!Readable(table, 0x48) || table[0x3c / 4] != At<void*>(0x4a05a0)) return false;
    for (int i = 0; i < 3; ++i) {
        const auto actual = reinterpret_cast<DesktopQuery>(table[offsets[i] / 4]);
        if (actual != At<DesktopQuery>(originals[i]) && actual != p2Queries[i]) return false;
        desktopQueries[i] = actual;
    }
    clearKey = At<decltype(clearKey)>(0x4a05a0);
    for (int i = 0; i < 3; ++i) PatchPtr(table + offsets[i] / 4, reinterpret_cast<void*>(hooks[i]));
    PatchPtr(table + 0x3c / 4, reinterpret_cast<void*>(&ClearKey));
    return true;
}

static DWORD PadIndex(int player) {
    if (g_shareSingleGamepad) return DWORD(player) == GamepadOwnerSlot() ? DWORD(player) : XUSER_MAX_COUNT;
    if (const auto* device = ControllerForPlayer(player)) return *reinterpret_cast<const DWORD*>(device + 0x280);
    if (player == 0) return kP1Gamepad;
    return g_p2Wanted && g_p2Device >= 1 ? DWORD(g_p2Device) : XUSER_MAX_COUNT;
}

static BYTE PadValue(const XINPUT_GAMEPAD& pad, int button) {
    if (button == kLeftTrigger) return pad.bLeftTrigger;
    if (button == kRightTrigger) return pad.bRightTrigger;
    return pad.wButtons & kPadButtons[button] ? 255 : 0;
}

static void MapGamepad(DWORD index, XINPUT_GAMEPAD& pad) {
    const bool p1 = InterlockedCompareExchange(&changed[kPadP1], 0, 0);
    const bool p2 = InterlockedCompareExchange(&changed[kPadP2], 0, 0);
    if (!p1 && !p2) return;
    int group;
    if (p2 && index == PadIndex(1)) group = kPadP2;
    else if (p1 && index == PadIndex(0)) group = kPadP1;
    else return;

    const auto layout = ReadLayout(group);
    const auto physical = pad;
    for (int i = 0; i < kPadCount; ++i) {
        const BYTE value = PadValue(physical, layout[i]);
        if (i == kLeftTrigger) pad.bLeftTrigger = value;
        else if (i == kRightTrigger) pad.bRightTrigger = value;
        else if (value > XINPUT_GAMEPAD_TRIGGER_THRESHOLD) pad.wButtons |= kPadButtons[i];
        else pad.wButtons &= ~kPadButtons[i];
    }
}

static XINPUT_STATE ReadCapturePad(int group, DWORD& status) {
    EnsureXInput();
    XINPUT_STATE sample{};
    status = ERROR_DEVICE_NOT_CONNECTED;
    for (int attempt = 0; attempt < 2; ++attempt) {
        const DWORD index = PadIndex((group - kPadP1 + attempt) % 2);
        if (index >= XUSER_MAX_COUNT) continue;
        status = ReadGamepad(index, &sample);
        if (status == ERROR_SUCCESS) break;
    }
    return sample;
}

static int ReadPhysicalInput(int group) {
    auto* driver = InputDriver();
    const auto keyDown = At<DesktopQuery>(0x4a1950);
    if (driver && keyDown(driver, nullptr, 48)) return kCancel; // Escape
    const bool clearKeyDown = driver && keyDown(driver, nullptr, kClearKey);
    if (group == kDesktop) {
        if (!driver) return kDisconnected;
        if (clearKeyDown) return kClearKeyDown;
        for (int i = 0; i < kKeyCount; ++i)
            if (Bindable(group, i) && keyDown(driver, nullptr, i)) return i;
        return kNoInput;
    }
    DWORD status;
    const auto sample = ReadCapturePad(group, status);
    if (status != ERROR_SUCCESS) return kDisconnected;
    if (sample.Gamepad.wButtons & XINPUT_GAMEPAD_START) return kCancel;
    if (sample.Gamepad.wButtons & XINPUT_GAMEPAD_X) return kClearPadButtonDown;
    if (clearKeyDown) return kClearKeyDown;
    for (int i = 0; i < kPadCount; ++i)
        if (PadValue(sample.Gamepad, i) > XINPUT_GAMEPAD_TRIGGER_THRESHOLD) return i;
    return kNoInput;
}

#include "action_bindings.inl"

static void Install(const wchar_t* path) {
    wcscpy(iniPath, path);
    wchar_t value[512];
    for (int group = kDesktop; group <= kPadP2; ++group) {
        auto layout = DefaultLayout();
        if (GetPrivateProfileStringW(L"Bindings", kBindingKeys[group], L"", value, _countof(value), iniPath) &&
            !DecodeLayout(group, value, layout)) {
            Log("Settings: invalid binding layout %ls", kBindingKeys[group]);
            layout = DefaultLayout();
        }
        PublishLayout(group, layout);
    }
    GetPrivateProfileStringW(L"Language", L"Locale", L"", value, _countof(value), iniPath);
    for (const auto& language : kLanguages)
        if (!wcscmp(value, language.setting)) startupLanguage = language.id;
    languageInstalled = HookInputCall(0x108dcd7, 0x485e70, reinterpret_cast<void*>(&StartupLanguage));
    desktopInstalled = InstallDesktop();
    action_bindings::Install();
    Log("Settings: language %s, keyboard and mouse %s", languageInstalled ? "ready" : "unavailable",
        desktopInstalled ? "ready" : "unavailable");
}

static int PushBool(void* L, bool value) {
    At<void(__cdecl*)(void*, int)>(0x469ca0)(L, value);
    return 1;
}

static int __cdecl LuaHasLanguage(void* L) { return PushBool(L, languageInstalled); }

static int __cdecl LuaSaveLanguage(void* L) {
    const char* value = At<const char*(__cdecl*)(void*, int, size_t*)>(game::kLuaToLString)(L, 1, nullptr);
    if (languageInstalled && value) {
        for (const auto& language : kLanguages)
            if (!strcmp(value, language.id))
                return PushBool(L, WritePrivateProfileStringW(L"Language", L"Locale", language.setting, iniPath));
    }
    return PushBool(L, false);
}

static const char* DesktopName(int button) {
    return kDesktopNames[button].data();
}

static int __cdecl LuaReadInput(void* L) {
    const int group = CaptureGroup();
    LuaPushNum(L, ValidGroup(group) ? ReadPhysicalInput(group) : kDisconnected);
    return 1;
}

static int __cdecl LuaStartCapture(void* L) {
    const int group = LuaArgInt(L, 1);
    const bool ready = ValidGroup(group) && (group != kDesktop || desktopInstalled) &&
                       ReadPhysicalInput(group) != kDisconnected;
    if (ready) InterlockedExchange(&captureGroup, group);
    return PushBool(L, ready);
}

static int __cdecl LuaEndCapture(void*) {
    InterlockedExchange(&captureGroup, -1);
    return 0;
}

static int __cdecl LuaHasActionBindings(void* L) {
    return PushBool(L, LuaArgInt(L, 1) ? action_bindings::padReady : action_bindings::keyboardReady);
}

static int __cdecl LuaActionInfo(void* L) {
    const int i = LuaArgInt(L, 1);
    const bool pad = LuaArgInt(L, 2) != 0;
    if (!action_bindings::HasAction(i, pad)) return 0;
    const auto& def = action_bindings::definitions[i];
    const auto value = action_bindings::Read(i, pad);
    const auto push = At<void(__cdecl*)(void*, const char*)>(game::kLuaPushString);
    LuaPushNum(L, def.category);
    push(L, LuaArgInt(L, 3) ? def.russian : def.english);
    for (int slot = 0; slot < (pad ? 1 : 2); ++slot) {
        const int button = action_bindings::Slot(value, slot);
        push(L, button < 0 ? "" : pad ? kPadNames[button] : DesktopName(button));
    }
    return pad ? 3 : 4;
}

static int __cdecl LuaActionCount(void* L) {
    LuaPushNum(L, action_bindings::count);
    return 1;
}

static int __cdecl LuaSetAction(void* L) {
    const int action = LuaArgInt(L, 1), slot = LuaArgInt(L, 3), captured = LuaArgInt(L, 4);
    const bool pad = LuaArgInt(L, 2) != 0;
    int input = captured;
    if (!pad && captured == kClearKeyDown) input = kClearKey;
    if (pad && captured == kClearPadButtonDown) input = kClearPadButton;
    if (!action_bindings::HasAction(action, pad) || unsigned(slot) >= (pad ? 1u : 2u) ||
        (input != action_bindings::unbound && !Bindable(pad ? kPadP1 : kDesktop, input))) return PushBool(L, false);
    const auto current = action_bindings::Read(action, pad);
    int other = action_bindings::Slot(current, 1 - slot);
    if (input != action_bindings::unbound && other == input) other = action_bindings::Slot(current, slot);
    const auto value = slot == 0 ? action_bindings::Pack(input, other) : action_bindings::Pack(other, input);
    return PushBool(L, action_bindings::Save(action, pad, value));
}

static int __cdecl LuaResetActions(void* L) {
    return PushBool(L, action_bindings::Reset(LuaArgInt(L, 1) != 0, LuaArgInt(L, 2)));
}

static void RegisterLua(void* L) {
    const auto push = At<void(__cdecl*)(void*, const char*)>(game::kLuaPushString);
    const auto closure = At<void(__cdecl*)(void*, int(__cdecl*)(void*), int)>(game::kLuaPushCClosure);
    const auto store = At<void(__cdecl*)(void*, int)>(game::kLuaSetTable);
    const struct { const char* name; int(__cdecl* function)(void*); } bindings[] = {
        {"SSMod_HasLanguageSettings", &LuaHasLanguage}, {"SSMod_SaveLanguage", &LuaSaveLanguage},
        {"SSMod_StartBindingCapture", &LuaStartCapture}, {"SSMod_ReadBindingInput", &LuaReadInput},
        {"SSMod_EndBindingCapture", &LuaEndCapture},
        {"SSMod_HasActionBindings", &LuaHasActionBindings}, {"SSMod_ActionInfo", &LuaActionInfo},
        {"SSMod_ActionCount", &LuaActionCount}, {"SSMod_SetAction", &LuaSetAction},
        {"SSMod_ResetActions", &LuaResetActions},
    };
    for (const auto& binding : bindings) {
        push(L, binding.name);
        closure(L, binding.function, 0);
        store(L, game::kLuaGlobalsIndex);
    }
}

using LoadBuffer = int(__cdecl*)(void*, const char*, size_t, const char*);
struct SettingsScript { const char* sourceName; std::string_view signature; const char* wrapper; };
#include "settings_lua_data.inl"

static bool MatchScript(std::string_view source, const SettingsScript& script) {
    if (source.front() != '\x1b') return source.find(script.signature) != std::string_view::npos;
    // Lua 5.1 bytecode in the stock PC archive starts with a 12-byte header and a
    // length-prefixed source name. Use the name to select the same extension.
    constexpr char header[] = "\x1bLua\x51\0";
    if (source.size() < 16 || memcmp(source.data(), header, sizeof header - 1) ||
        (source[6] != 0 && source[6] != 1) || source[8] != 4) return false;
    uint32_t nameLength;
    memcpy(&nameLength, source.data() + 12, sizeof nameLength);
    if (source[6] == 0) nameLength = _byteswap_ulong(nameLength);
    return nameLength == strlen(script.sourceName) + 1 && nameLength <= source.size() - 16 &&
           !_strnicmp(source.data() + 16, script.sourceName, nameLength);
}

static bool LoadSettingsLua(LoadBuffer load, void* L, const char* contents, size_t size, const char* chunk) {
    for (const auto& script : kSettingsScripts) {
        if (!MatchScript({contents, size}, script)) continue;
        const int top = At<int(__cdecl*)(void*)>(game::kLuaGetTop)(L);
        const auto call = At<int(__cdecl*)(void*, int, int, int)>(game::kLuaPCall);
        RegisterLua(L);
        if (!load(L, script.wrapper, strlen(script.wrapper), script.sourceName) &&
            !load(L, contents, size, chunk) && !call(L, 1, 1, 0)) {
            Log("Settings Lua: %s", script.sourceName);
            return true;
        }
        const char* error = At<const char*(__cdecl*)(void*, int, size_t*)>(game::kLuaToLString)(L, -1, nullptr);
        Log("SKIP settings Lua: %s (%s)", script.sourceName, error ? error : "?");
        At<void(__cdecl*)(void*, int)>(game::kLuaSetTop)(L, top);
        break;
    }
    return false;
}
} // namespace settings
