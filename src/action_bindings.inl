// Gameplay bindings are shared by players using the same device type. The
// game's own action filters still decide when a binding can fire.
namespace action_bindings {
enum Category { Character, Flight, Car, Plane };
enum Action {
    Forward, Backward, Left, Right, Jump, Interact, Attack, Block, Item, Ability, Wheel,
    Ascend, Descend, FlyFaster, Land, CarGas, CarTurbo, CarBrake, CarLeft, CarRight, Drift, CarJump,
    CarFire, ExitVehicle, PlaneGas, PlaneLeft, PlaneRight, NoseUp, NoseDown, PlaneFire, BarrelRoll, AirBrake,
    Aim, DropItem, PrevTool, NextTool, PowerDiscUp, PowerDiscDown, ResetCamera, MouseCursor, FlightTurn,
    CarLookBack, Horn, QuickTurn, CarPrevWeapon, CarNextWeapon, ExitPlane, PlanePrevWeapon, PlaneNextWeapon, Headlights,
};
constexpr int unbound = -1;
struct Definition {
    Category category;
    const wchar_t* setting;
    const char* english;
    const char* russian;
    int first, second, pad;
    bool optionalPad = false;
};
constexpr Definition definitions[] = {
    {Character, L"Forward", "Move forward", "Вперёд", 22, 58, unbound},
    {Character, L"Backward", "Move backward", "Назад", 18, 59, unbound},
    {Character, L"Left", "Move left", "Влево", 0, 60, unbound},
    {Character, L"Right", "Move right", "Вправо", 3, 62, unbound},
    {Character, L"Jump", "Jump", "Прыжок", 36, unbound, 0},
    {Character, L"Interact", "Interact", "Взаимодействие", 4, unbound, 2},
    {Character, L"Attack", "Attack", "Атака", 94, unbound, 3},
    {Character, L"Block", "Block / dodge", "Блок / уклонение", 100, unbound, 1},
    {Character, L"Item", "Use item", "Использовать предмет", 96, unbound, 7},
    {Character, L"Ability", "Special ability", "Способность", 5, unbound, 5},
    {Character, L"Wheel", "Item wheel", "Колесо предметов", 16, 95, 4},
    {Flight, L"Ascend", "Take off / ascend", "Взлёт / набор высоты", 36, unbound, 0},
    {Flight, L"Descend", "Descend", "Снижение", 100, unbound, unbound},
    {Flight, L"FlyFaster", "Accelerate in flight", "Ускорение в полёте", 99, unbound, 6},
    {Flight, L"Land", "Cancel flight", "Завершить полёт", 17, unbound, 1},
    {Car, L"CarGas", "Accelerate", "Газ", 22, 58, 7},
    {Car, L"CarTurbo", "Turbo boost", "Ускоритель", 5, unbound, unbound, true},
    {Car, L"CarBrake", "Brake / reverse", "Тормоз / задний ход", 18, 59, 6},
    {Car, L"CarLeft", "Steer left", "Поворот влево", 0, 60, unbound},
    {Car, L"CarRight", "Steer right", "Поворот вправо", 3, 62, unbound},
    {Car, L"Drift", "Drift", "Дрифт", 96, unbound, 6},
    {Car, L"CarJump", "Vehicle jump", "Прыжок машины", 36, unbound, 0},
    {Car, L"CarFire", "Vehicle weapon", "Оружие машины", 94, unbound, 3},
    {Car, L"ExitVehicle", "Exit vehicle", "Выйти из транспорта", 17, unbound, 1},
    {Plane, L"PlaneGas", "Throttle", "Тяга", 22, 58, 7},
    {Plane, L"PlaneLeft", "Steer left", "Поворот влево", 0, 60, unbound},
    {Plane, L"PlaneRight", "Steer right", "Поворот вправо", 3, 62, unbound},
    {Plane, L"NoseUp", "Pitch up", "Поднять нос", 22, 58, unbound},
    {Plane, L"NoseDown", "Pitch down / descend", "Опустить нос / снижение", 101, unbound, unbound},
    {Plane, L"PlaneFire", "Aircraft weapon", "Оружие самолёта / вертолёта", 94, unbound, 3},
    {Plane, L"BarrelRoll", "Barrel roll", "Бочка", 36, unbound, 0},
    {Plane, L"AirBrake", "Brake in guided flight", "Тормоз в полёте по маршруту", 100, unbound, unbound, true},
    {Character, L"Aim", "Aim / strafe", "Прицеливание / движение боком", 99, unbound, 6},
    {Character, L"DropItem", "Drop item", "Бросить предмет", 17, unbound, 1},
    {Character, L"PrevTool", "Previous item", "Предыдущий предмет", 27, unbound, 12},
    {Character, L"NextTool", "Next item", "Следующий предмет", 28, unbound, 13},
    {Character, L"PowerDiscUp", "Power disc (upper)", "Верхний диск силы", 29, unbound, 10},
    {Character, L"PowerDiscDown", "Power disc (lower)", "Нижний диск силы", 30, unbound, 11},
    {Character, L"ResetCamera", "Reset camera", "Сброс камеры", 2, unbound, 9},
    {Character, L"MouseCursor", "Toggle mouse cursor", "Включить / выключить курсор", 12, unbound, unbound},
    {Flight, L"FlightTurn", "Turn around in flight", "Разворот в полёте", 5, unbound, 5},
    {Car, L"CarLookBack", "Look back", "Посмотреть назад", 100, unbound, 1},
    {Car, L"Horn", "Horn", "Клаксон", 94, unbound, 3},
    {Car, L"QuickTurn", "Quick turn", "Быстрый разворот", 23, unbound, 5},
    {Car, L"CarPrevWeapon", "Previous weapon", "Предыдущее оружие", 27, unbound, 12},
    {Car, L"CarNextWeapon", "Next weapon", "Следующее оружие", 28, unbound, 13},
    {Plane, L"ExitPlane", "Exit aircraft", "Выход из самолёта / вертолёта", 17, unbound, 1},
    {Plane, L"PlanePrevWeapon", "Previous weapon", "Предыдущее оружие", 27, unbound, 12},
    {Plane, L"PlaneNextWeapon", "Next weapon", "Следующее оружие", 28, unbound, 13},
    {Car, L"Headlights", "Toggle headlights", "Включить / выключить фары", 16, unbound, 8},
};
constexpr int count = _countof(definitions);
static_assert(count <= 100); // SSMB names contain at most two decimal digits.
constexpr int virtualBase = 0x5300;
constexpr wchar_t keyboardSection[] = L"KeyboardActions", gamepadSection[] = L"GamepadActions";
static uint16_t bindings[count]{};
static uint16_t padBindings[count]{};
static SRWLOCK actionLock = SRWLOCK_INIT;
static bool padReady;
static int VirtualAction(int id) {
    return unsigned(id - virtualBase) < count ? id - virtualBase : -1;
}

static uint16_t Pack(int a, int b = unbound) {
    return uint16_t(uint8_t(a + 1) | (uint16_t(uint8_t(b + 1)) << 8));
}

static int Slot(uint16_t pair, int slot) { return int(uint8_t(pair >> (8 * slot))) - 1; }

static uint16_t Default(int action, bool pad, bool legacy) {
    const auto& def = definitions[action];
    if (pad) return Pack(legacy && def.pad >= 0 ? ReadLayout(kPadP1)[def.pad] : def.pad);
    return Pack(legacy ? DesktopButton(def.first) : def.first, legacy ? DesktopButton(def.second) : def.second);
}

static bool HasAction(int action, bool pad) {
    return unsigned(action) < count && (!pad || definitions[action].pad != unbound || definitions[action].optionalPad);
}

static uint16_t Read(int action, bool pad) {
    AcquireSRWLockShared(&actionLock);
    const auto pair = pad ? padBindings[action] : bindings[action];
    ReleaseSRWLockShared(&actionLock);
    return pair;
}

static const wchar_t* Section(bool pad) { return pad ? gamepadSection : keyboardSection; }

static bool Save(int action, bool pad, uint16_t pair) {
    wchar_t value[16];
    swprintf(value, _countof(value), L"%d,%d", Slot(pair, 0), Slot(pair, 1));
    AcquireSRWLockExclusive(&actionLock);
    const bool saved = WritePrivateProfileStringW(Section(pad), definitions[action].setting, value, iniPath);
    if (saved) (pad ? padBindings : bindings)[action] = pair;
    ReleaseSRWLockExclusive(&actionLock);
    return saved;
}

static bool Reset(bool pad, int category) {
    if (category < Character || category > Plane) return false;
    std::array<uint16_t, count> updated{};
    std::wstring section;
    AcquireSRWLockExclusive(&actionLock);
    auto* layout = pad ? padBindings : bindings;
    for (int i = 0; i < count; ++i) {
        if (!HasAction(i, pad)) continue;
        updated[i] = definitions[i].category == category ? Default(i, pad, false) : layout[i];
        section += definitions[i].setting;
        section += L'=';
        section += std::to_wstring(Slot(updated[i], 0));
        section += L',';
        section += std::to_wstring(Slot(updated[i], 1));
        section += L'\0';
    }
    const bool saved = WritePrivateProfileSectionW(Section(pad), section.c_str(), iniPath);
    if (saved) std::copy(updated.begin(), updated.end(), layout);
    ReleaseSRWLockExclusive(&actionLock);
    return saved;
}

static void Load() {
    for (bool pad : {false, true}) {
        for (int i = 0; i < count; ++i) {
            auto& pair = (pad ? padBindings : bindings)[i];
            pair = Default(i, pad, true);
            if (!HasAction(i, pad)) continue;
            wchar_t value[16], suffix;
            int first, second;
            if (GetPrivateProfileStringW(Section(pad), definitions[i].setting, L"", value, _countof(value), iniPath) &&
                swscanf(value, L"%d,%d%c", &first, &second, &suffix) == 2 &&
                (first == unbound || Bindable(pad ? kPadP1 : kDesktop, first)) &&
                (second == unbound || (!pad && Bindable(kDesktop, second)))) pair = Pack(first, second);
        }
    }
}

static bool QueryKeys(void* driver, int id, DesktopQuery query) {
    const auto pair = Read(id, false);
    for (int slot = 0; slot < 2; ++slot) {
        const int key = Slot(pair, slot);
        if (key != unbound && query(driver, nullptr, key)) return true;
    }
    return false;
}

static void ClearKeys(void* driver, int action) {
    const auto pair = Read(action, false);
    for (int slot = 0; slot < 2; ++slot) {
        const int key = Slot(pair, slot);
        if (key != unbound) clearKey(driver, nullptr, key);
    }
}

static int MovementAction(int key) {
    if (key == 22 || key == 58) return Forward;
    if (key == 18 || key == 59) return Backward;
    if (key == 0 || key == 60) return Left;
    if (key == 3 || key == 62) return Right;
    return -1;
}

static int virtualIds[count];
static const int* __fastcall InputId(void* map, void*, const char* name, int size) {
    // Control names we add to the game's table use a private prefix and a
    // decimal action index. All stock names use the original lookup.
    if (size >= 5 && size <= 6 && !memcmp(name, "SSMB", 4)) {
        int action = 0;
        for (int i = 4; i < size; ++i) {
            if (name[i] < '0' || name[i] > '9') return nullptr;
            action = 10 * action + name[i] - '0';
        }
        return action < count ? &virtualIds[action] : nullptr;
    }
    return At<const int*(__thiscall*)(void*, const char*, int)>(0x12df790)(map, name, size);
}

static LONG volatile livePad[XUSER_MAX_COUNT]{};
static void RecordPad(DWORD index, const XINPUT_GAMEPAD* pad) {
    if (index >= XUSER_MAX_COUNT) return;
    const DWORD value = pad ? DWORD(pad->wButtons) | (DWORD(pad->bLeftTrigger) << 16) |
                              (DWORD(pad->bRightTrigger) << 24) : 0;
    InterlockedExchange(&livePad[index], static_cast<LONG>(value));
}

static float PadAction(int action, const InputWatchMapper* mapper) {
    if (!mapper || unsigned(mapper->player) > 1 || CaptureGroup() >= 0) return 0.0f;
    const DWORD index = PadIndex(mapper->player);
    if (index >= XUSER_MAX_COUNT) return 0.0f;
    const DWORD snapshot = static_cast<DWORD>(InterlockedCompareExchange(&livePad[index], 0, 0));
    const int button = Slot(Read(action, true), 0);
    if (button < 0) return 0.0f;
    XINPUT_GAMEPAD pad{};
    pad.wButtons = WORD(snapshot);
    pad.bLeftTrigger = BYTE(snapshot >> 16);
    pad.bRightTrigger = BYTE(snapshot >> 24);
    return PadValue(pad, button) / 255.0f;
}

using PadWatcher = InputWatchResult*(__fastcall*)(void*, void*, InputWatchResult*, float, const InputWatchMapper*);
static PadWatcher formerPadWatcher[2];
template <bool analog>
static InputWatchResult* __fastcall WatchPad(void* watch, void*, InputWatchResult* out, float elapsed,
                                             const InputWatchMapper* mapper) {
    const int action = VirtualAction(coop::Field<int>(watch, 0x30));
    if (action < 0) return formerPadWatcher[analog](watch, nullptr, out, elapsed, mapper);
    const float pressure = PadAction(action, mapper);
    const bool down = pressure > XINPUT_GAMEPAD_TRIGGER_THRESHOLD / 255.0f;
    out->active = analog || down;
    out->value = analog ? pressure : down ? 1.0f : 0.0f;
    return out;
}

static void Install() {
    Load();
    for (int i = 0; i < count; ++i) virtualIds[i] = virtualBase + i;
    keyboardReady = desktopInstalled && HookInputCall(0x12f6c60, 0x12df790, (void*)&InputId);
    auto* button = At<void**>(0x1726fb8);
    auto* analog = At<void**>(0x1726fa8);
    if (!Readable(button, 4) || !Readable(analog, 4) ||
        (*button != At<void*>(0x12dd3d0) && *button != (void*)&WatchGamepadInput<0x12dd3d0, false>) ||
        (*analog != At<void*>(0x12dd3b0) && *analog != (void*)&WatchGamepadInput<0x12dd3b0, true>)) return;
    if (!HookInputCall(0x12f6ba0, 0x12df790, (void*)&InputId) ||
        !HookInputCall(0x12f6c00, 0x12df790, (void*)&InputId)) return;
    formerPadWatcher[0] = reinterpret_cast<PadWatcher>(*button);
    formerPadWatcher[1] = reinterpret_cast<PadWatcher>(*analog);
    PatchPtr(button, (void*)&WatchPad<false>);
    PatchPtr(analog, (void*)&WatchPad<true>);
    padReady = true;
}

// Avatar input tables store string offsets and row IDs as big-endian words.
// Append one primitive per configurable action and reuse the stock contexts.
namespace table {
constexpr uint32_t empty = 0xffbaddef;
constexpr size_t sheetBase = 12;
constexpr unsigned cols = 23, rowSize = cols * 4;
enum Column { Id = 1, Factor = 10, Context = 8, Control = 9, Type = 11, Input = 13, Name = 20 };
using Row = std::array<uint32_t, cols>;

static uint32_t Word(const uint8_t* p) {
    uint32_t value;
    memcpy(&value, p, 4);
    return _byteswap_ulong(value);
}

static void Write(uint8_t* p, uint32_t value) {
    value = _byteswap_ulong(value);
    memcpy(p, &value, 4);
}

struct Sheet {
    std::vector<Row> rows;
    std::string pool;
    size_t poolStart{};
    size_t stockRowsOffset{};
    unsigned lastId{};

    std::string_view Text(unsigned offset) const {
        if (offset >= pool.size()) return {};
        const size_t length = pool.find('\0', offset);
        return length == std::string::npos ? std::string_view{} :
            std::string_view(pool.data() + offset, length - offset);
    }

    Row* Find(std::string_view name) {
        for (size_t i = 2; i < rows.size(); ++i)
            if (Text(rows[i][Name]) == name) return &rows[i];
        return nullptr;
    }

    unsigned AddText(std::string_view text) {
        const unsigned offset = unsigned(pool.size());
        pool.append(text);
        pool.push_back('\0');
        return offset;
    }

    unsigned AddRow(Row row, std::string_view name) {
        row[Id] = ++lastId;
        row[Name] = AddText(name);
        rows.push_back(row);
        return row[Id];
    }

    bool Load(const uint8_t* data, size_t size) {
        if (size < 36 || memcmp(data, "XLDB", 4) || Word(data + 4) != 2 || Word(data + 8) != 1 ||
            Word(data + 16) != cols || Word(data + 20) || Word(data + 24) != 24) return false;
        const size_t count = Word(data + 12);
        poolStart = sheetBase + Word(data + 28);
        stockRowsOffset = sheetBase + Word(data + 32);
        if (count < 3 || poolStart < 59 || stockRowsOffset <= poolStart || stockRowsOffset > size ||
            size - stockRowsOffset != count * rowSize) return false;
        pool.assign(reinterpret_cast<const char*>(data + poolStart), stockRowsOffset - poolStart);
        rows.resize(count);
        for (size_t i = 0; i < count; ++i)
            for (size_t c = 0; c < cols; ++c) rows[i][c] = Word(data + stockRowsOffset + rowSize * i + 4 * c);
        for (size_t i = 2; i < count; ++i) if (rows[i][Id] != empty) lastId = (std::max)(lastId, rows[i][Id]);
        return lastId < 65000 && Text(rows[1][Name]) == "Name" && Text(rows[1][Input]) == "Input1" &&
               Text(rows[1][Control]) == "Control" && Text(rows[1][Type]) == "ControlType";
    }

    std::vector<uint8_t> Serialize(const uint8_t* source) {
        pool.resize((pool.size() + 3) & ~size_t(3), '\0');
        const size_t rowsOffset = poolStart + pool.size();
        std::vector<uint8_t> data(rowsOffset + rows.size() * rowSize);
        memcpy(data.data(), source, poolStart);
        memcpy(data.data() + poolStart, pool.data(), pool.size());
        Write(data.data() + 12, unsigned(rows.size()));
        Write(data.data() + 32, unsigned(rowsOffset - sheetBase));
        for (size_t i = 0; i < rows.size(); ++i)
            for (size_t c = 0; c < cols; ++c) Write(data.data() + rowsOffset + rowSize * i + 4 * c, rows[i][c]);
        return data;
    }
};

static void Inputs(Row& row, unsigned first, unsigned second = empty) {
    row[Input] = first;
    row[Input + 1] = second;
    row[Input + 2] = row[Input + 3] = empty;
}

struct Replace { Action action; const char* row; unsigned retainedInputs = 0; const char* guard = nullptr; };
constexpr Replace keyboardEdits[] = {
    {Forward, "Move_Forward_Win32"}, {Backward, "Move_Down_Filter"}, {Left, "Move_Left_Win32"}, {Right, "Move_Right_Win32"},
    {Jump, "JUMP_filter_Win32"}, {Interact, "INTERACT_KEY_filter_Win32"},
    {Block, "BLOCK_filter_Win32"}, {Item, "USE_ITEM_filter_Win32", 1}, {Ability, "USE_POWERUP_filter_Win32"},
    {Wheel, "WEAPON_WHEEL_filter_Win32"}, {Descend, "Fly_Descend_Filter"},
    {CarTurbo, "Turbo_Filter_Win32"}, {CarBrake, "BRAKE_filter_Win32"}, {Drift, "DRIFT_CTRL2_filter_Win32"},
    {CarJump, "VEHICLE_JUMP_filter_Win32"},
    {PlaneGas, "HELI_THROTTLE1_filter_Win32"}, {PlaneGas, "HELI_THROTTLE2_filter_Win32"},
    {PlaneFire, "HELI_ATTACK1_filter_Win32"}, {PlaneFire, "HELI_ATTACK2_filter_Win32"},
    {NoseDown, "HELI_DESCEND1_filter_Win32"}, {NoseDown, "HELI_DESCEND2_filter_Win32"},
    {PlaneLeft, "HELI_STRAFE2_LEFT_filter_Win32"}, {PlaneRight, "HELI_STRAFE2_RIGHT_filter_Win32"},
    {PlaneLeft, "SPLINE_FLY_HORIZONTAL_LEFT_filter_Win32"},
    {PlaneRight, "SPLINE_FLY_HORIZONTAL_RIGHT_filter_Win32"}, {NoseUp, "SPLINE_FLY_VERTICAL_UP_filter_Win32"},
    {NoseDown, "SPLINE_FLY_VERTICAL_DOWN_filter_Win32"}, {BarrelRoll, "SPLINE_FLY_BARREL_ROLL"}, {AirBrake, "SPLINE_FLY_BRAKE"},
    {Aim, "TARGET_filter_Win32"}, {DropItem, "DROP_filter_Win32"},
    {PrevTool, "CycleToolLeft_filter", 0, "_TD_QUICKSEL"}, {NextTool, "CycleToolRight_filter", 0, "_TD_QUICKSEL"},
    {PowerDiscUp, "USE_POWERDISC_UP_filter_Win32"}, {PowerDiscDown, "USE_POWERDISC_filter_Win32"},
    {ResetCamera, "CAM_RESET_filter_Win32"}, {MouseCursor, "ToggleMousePointer_Filter_Win32"},
    {FlightTurn, "IronManFlight_TurnAround", 0, "!TUT_DISABLE_USE_POWERUP & !SPECTATOR_DISABLE"},
    {CarLookBack, "CAM_REVERSE_filter_Win32"},
    {QuickTurn, "QUICK_180_filter_Win32"}, {Headlights, "Toggle_Headlights_Filter"},
};
constexpr Replace padEdits[] = {
    {Jump, "JUMP_filter_X360"}, {Interact, "INTERACT_filter_X360"}, {Attack, "USE_PROP_filter_X360"},
    {Block, "BLOCK_filter_X360"}, {Item, "USE_ITEM_filter_X360"}, {CarBrake, "BRAKE_filter_X360"},
    {CarJump, "VEHICLE_JUMP_filter_X360"},
    {PlaneGas, "HELI_THROTTLE2_filter_X360"}, {PlaneGas, "HELI_THROTTLE3_filter_X360"},
    {PlaneFire, "HELI_ATTACK4_filter_X360"}, {PlaneFire, "HELI_ATTACK5_filter_X360"},
    {PlaneFire, "HELI_ATTACK6_filter_X360"},
    {BarrelRoll, "SPLINE_FLY_BARREL_ROLL"},
    {Aim, "TARGET_filter_X360"},
    {PrevTool, "CycleToolLeft_filter", 0, "_TD_QUICKSEL"}, {NextTool, "CycleToolRight_filter", 0, "_TD_QUICKSEL"},
    {PowerDiscUp, "USE_POWERDISC_UP_filter_X360"}, {PowerDiscDown, "USE_POWERDISC_filter_X360"},
    {ResetCamera, "CAM_RESET_filter_X360"},
    {FlightTurn, "IronManFlight_TurnAround", 0, "!TUT_DISABLE_USE_POWERUP & !SPECTATOR_DISABLE & !ORBITCAMERA"},
    {CarLookBack, "CAM_REVERSE_filter_X360"}, {Headlights, "Toggle_Headlights_Filter"},
};

static std::vector<uint8_t> Patch(const uint8_t* data, size_t size, bool pad) {
    Sheet sheet;
    if (!sheet.Load(data, size)) return {};
    const auto* primitive = sheet.Find(pad ? "A_Button_X360" : "W_Key_Win32");
    const auto* analog = sheet.Find("RT_Analog_X360");
    const auto* vanillaFilter = sheet.Find(pad ? "JUMP_filter_X360" : "JUMP_filter_Win32");
    const auto* vanillaCombo = sheet.Find(pad ? "HELI_ELEVATOR2_filter_X360" : "Move_Forward_Win32");
    if (!primitive || (pad && !analog) || !vanillaFilter || !vanillaCombo ||
        sheet.Text((*primitive)[Type]) != (pad ? "Button" : "Key") || !sheet.Text((*primitive)[Context]).empty() ||
        sheet.Text((*vanillaFilter)[Type]) != "Filter" || sheet.Text((*vanillaCombo)[Type]) != "Combo Any") return {};

    const Row base = *primitive, analogBase = pad ? *analog : base;
    Row filter = *vanillaFilter, combo = *vanillaCombo;
    combo[Context] = base[Context];
    combo[Factor] = 0x3f800000;
    unsigned input[count]{};
    for (int i = 0; i < count; ++i) {
        if (!HasAction(i, pad)) continue;
        const bool pressure = pad && (i == CarGas || i == PlaneGas || i == CarBrake || i == Drift);
        Row row = pressure ? analogBase : base;
        const auto name = "SSMB" + std::to_string(i);
        row[Control] = sheet.AddText(name);
        input[i] = sheet.AddRow(row, name);
    }

    const auto guard = [&](Row& row, const char* context) {
        const auto original = sheet.Text(row[Context]);
        const auto joined = original.empty() ? std::string(context) :
            "(" + std::string(original) + ") & (" + context + ")";
        row[Context] = sheet.AddText(joined);
    };
    const auto apply = [&](const Replace* edits, size_t size) {
        for (size_t i = 0; i < size; ++i) {
            auto* row = sheet.Find(edits[i].row);
            if (!row || !input[edits[i].action]) return false;
            if (edits[i].guard) guard(*row, edits[i].guard);
            Inputs(*row, input[edits[i].action], edits[i].retainedInputs ? (*row)[Input + 1] : empty);
        }
        return true;
    };
    if (pad ? !apply(padEdits, _countof(padEdits)) : !apply(keyboardEdits, _countof(keyboardEdits))) return {};
    if (!pad) {
        auto* melee = sheet.Find("USE_PROP_filter_Win32");
        auto* meleeInputs = sheet.Find("USE_PROP_inputs_Win32");
        if (!melee || (meleeInputs && (*melee)[Input] != (*meleeInputs)[Id])) return {};
        if (meleeInputs) Inputs(*meleeInputs, input[Attack], (*meleeInputs)[Input + 1]);
        else Inputs(*melee, input[Attack]);
    }

    unsigned next = 0;
    const auto insert = [&](Row row) { return sheet.AddRow(row, "SSMBFilter" + std::to_string(next++)); };

    // Copy a shared filter before redirecting one of its consumers. This keeps
    // the native conditions without remapping the other consumers.
    const auto throughFilter = [&](const char* name, const char* filterName, unsigned binding) {
        const auto* source = sheet.Find(filterName);
        if (!sheet.Find(name) || !source || sheet.Text((*source)[Type]) != "Filter" ||
            (*source)[Input] == empty || (*source)[Input + 1] != empty || !binding) return false;
        Row branch = *source;
        Inputs(branch, binding);
        const unsigned id = insert(branch);
        Inputs(*sheet.Find(name), id);
        return true;
    };
    const char* exitFilter = pad ? "EXIT_filter_X360" : "EXIT_filter_Win32";
    const char* actionFilter = pad ? "ACTION_filter_X360" : "ACTION_filter_Win32";
    const char* attackFilter = pad ? "ATTACK_filter_X360" : "ATTACK_filter_Win32";
    if (!throughFilter("IronManFlightCancel_filter", exitFilter, input[Land]) ||
        !throughFilter("IronManSuperman_filter", actionFilter, input[FlyFaster]) ||
        !throughFilter("IronManSupermanStop_filter", actionFilter, input[FlyFaster]) ||
        !throughFilter("Honk_filter", attackFilter, input[Horn])) return {};
    if (pad && (!throughFilter("DROP_filter_X360", exitFilter, input[DropItem]) ||
                !throughFilter("DRIFT_filter_X360", "BRAKE_filter_X360", input[Drift]) ||
                !throughFilter("USE_POWERUP_filter_X360", "OrbitCameraFilter_RB_Biped_X360", input[Ability]) ||
                !throughFilter("WEAPON_WHEEL_filter_X360", "OrbitCameraFilter_LB_Biped_X360", input[Wheel]) ||
                !throughFilter("QUICK_180_filter_X360", "OrbitCameraFilter_RB_Vehicle_X360", input[QuickTurn]))) return {};

    // A flying avatar enters hover through the special-jump sequence. Keep
    // that sequence on Jump, and let the dedicated Ascend button drive it
    // wherever the avatar's flight contexts are active.
    const auto* specialJump = sheet.Find("SPECIAL_JUMP");
    const auto* jumpStop = sheet.Find("JumpStop_Filter");
    if (!specialJump || !jumpStop || (*specialJump)[Input] == empty ||
        (*jumpStop)[Input] != (*specialJump)[Input]) return {};
    const unsigned stockJump = (*specialJump)[Input];
    Row flightOnly = filter;
    flightOnly[Context] = sheet.AddText("Allow_IronManFlight | IMHoverContext | IMFlightContext");
    Inputs(flightOnly, input[Ascend]);
    const unsigned guardedAscend = insert(flightOnly);
    Row jumpOrAscend = combo;
    Inputs(jumpOrAscend, stockJump, guardedAscend);
    const unsigned specialInput = insert(jumpOrAscend);
    Inputs(*sheet.Find("SPECIAL_JUMP"), specialInput);
    Inputs(*sheet.Find("JumpStop_Filter"), specialInput);

    // These routes already have their own flight-only contexts. A stock
    // jump still reaches them even if Ascend is assigned a different key.
    Inputs(jumpOrAscend, stockJump, input[Ascend]);
    const unsigned hoverInput = insert(jumpOrAscend);
    for (const auto* name : {"IronManHoverGainAlt_filter", "IronManHover_filter",
                             "SplitToHoverFilter", "IronManHoverFromRecover_filter"}) {
        auto* row = sheet.Find(name);
        if (!row || (*row)[Input] != stockJump) return {};
        Inputs(*row, hoverInput);
    }

    const auto addButton = [&](const char* name, Action action) {
        const auto* original = sheet.Find(name);
        if (!original || (*original)[Input] == empty || (*original)[Input + 1] != empty) return false;
        Row either = combo;
        Inputs(either, (*original)[Input], input[action]);
        const unsigned combined = insert(either);
        Inputs(*sheet.Find(name), combined);
        return true;
    };

    const auto splitInput = [&](Action car, Action plane, const char* groundContext, const char* airContext) {
        Row branch = filter;
        branch[Context] = sheet.AddText(groundContext);
        Inputs(branch, input[car]);
        const unsigned ground = insert(branch);
        branch[Context] = sheet.AddText(airContext);
        Inputs(branch, input[plane]);
        const unsigned air = insert(branch);
        Row combined = combo;
        Inputs(combined, ground, air);
        return insert(combined);
    };
    const auto split = [&](const char* name, Action car, Action plane, const char* context = nullptr) {
        if (!sheet.Find(name)) return false;
        const unsigned id = splitInput(car, plane, "!BiPlane_Control", "BiPlane_Control");
        auto& target = *sheet.Find(name);
        if (context) guard(target, context);
        Inputs(target, id);
        return true;
    };

    // Keep the stock exit context and DISMOUNT threshold on this route.
    // The shared EXIT and DISMOUNT rows also serve other actions, such as riding.
    const auto* vehicleDismount = sheet.Find("Dismount_filter");
    const auto* dismount = sheet.Find("DISMOUNT");
    const auto* exit = sheet.Find(exitFilter);
    if (!vehicleDismount || !dismount || !exit ||
        (*vehicleDismount)[Input] != (*dismount)[Id] || (*dismount)[Input] != (*exit)[Id]) return {};
    Row vehicleExitKey = *exit, vehicleExitButton = *dismount;
    constexpr char aircraftContext[] =
        "BiPlane_Control | Helicopter_Control1 | Helicopter_Control2 | Helicopter_Control3";
    const auto groundContext = "!(" + std::string(aircraftContext) + ")";
    const unsigned vehicleInput = splitInput(ExitVehicle, ExitPlane, groundContext.c_str(), aircraftContext);
    Inputs(vehicleExitKey, vehicleInput);
    Inputs(vehicleExitButton, insert(vehicleExitKey));
    const unsigned vehicleExit = insert(vehicleExitButton);
    Inputs(*sheet.Find("Dismount_filter"), vehicleExit);

    const unsigned fireInput = splitInput(CarFire, PlaneFire, "!BiPlane_Control", "BiPlane_Control");
    if (!throughFilter("CATTACK", attackFilter, fireInput) ||
        !split(pad ? "THROTTLE_CTRL_filter_X360" : "THROTTLE_CONTROL_filter_Win32", CarGas, PlaneGas) ||
        !split("ToggleWeaponBack_filter", CarPrevWeapon, PlanePrevWeapon, "_TD_QUICKSEL") ||
        !split("ToggleWeaponFwd_filter", CarNextWeapon, PlaneNextWeapon, "_TD_QUICKSEL")) return {};
    if (pad && (!addButton("TURBO_CONTROL", CarTurbo) || !addButton("SPLINE_FLY_BRAKE", AirBrake))) return {};
    if (!pad) {
        if (!split("STEER_LEFT_filter_Win32", CarLeft, PlaneLeft) ||
            !split("STEER_RIGHT_filter_Win32", CarRight, PlaneRight)) return {};
        const auto* reverse1 = sheet.Find("HELI_THROTTLE1_Back_filter_Win32");
        const auto* reverse2 = sheet.Find("HELI_THROTTLE2_Back_filter_Win32");
        const auto* downArrow = sheet.Find("DOWN_Key_Win32");
        const auto* keyChord = sheet.Find("TOY_LT_Filter_Win32");
        if (!reverse1 || !reverse2 || !downArrow || !keyChord ||
            (*reverse1)[Input + 1] != (*downArrow)[Id] || (*reverse2)[Input + 1] != (*downArrow)[Id] ||
            sheet.Text((*keyChord)[Type]) != "Combo All") return {};
        // The down arrow can also command reverse thrust. Give the assigned
        // descent key priority while leaving the independent S input active.
        Row reverseArrow = *keyChord;
        Inputs(reverseArrow, (*downArrow)[Id], 0u - input[NoseDown]);
        const unsigned reverseArrowId = insert(reverseArrow);
        (*sheet.Find("HELI_THROTTLE1_Back_filter_Win32"))[Input + 1] = reverseArrowId;
        (*sheet.Find("HELI_THROTTLE2_Back_filter_Win32"))[Input + 1] = reverseArrowId;

        const auto* planePitch = sheet.Find("PlanePitch_filter");
        const auto* sharedPitch = sheet.Find("PITCH");
        const auto* pitchAxis = sheet.Find("PITCH_filter_Win32");
        const auto* pitchUp = sheet.Find("PITCH_UP_filter_Win32");
        const auto* pitchDown = sheet.Find("PITCH_DOWN_filter_Win32");
        if (!planePitch || !sharedPitch || !pitchAxis || !pitchUp || !pitchDown ||
            (*planePitch)[Input] != (*sharedPitch)[Id] || (*sharedPitch)[Input] != (*pitchAxis)[Id] ||
            (*pitchAxis)[Input] != (*pitchUp)[Id] || (*pitchAxis)[Input + 1] != (*pitchDown)[Id]) return {};

        // Use the original signed pitch axis for the biplane while keeping
        // the shared PITCH input available to the other vehicle actions.
        Row axis = *pitchAxis, up = *pitchUp, down = *pitchDown;
        Inputs(up, input[NoseUp]);
        Inputs(down, input[NoseDown]);
        const unsigned upId = insert(up);
        const unsigned downId = insert(down);
        Inputs(axis, upId, downId);
        if (!throughFilter("PlanePitch_filter", "PITCH", insert(axis))) return {};
    }
    return sheet.Serialize(data);
}
} // namespace table
} // namespace action_bindings
