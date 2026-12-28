// Runtime ports of the Lab's simulation-clock and shared-camera changes.
namespace coop {
template<class T> static T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(object) + offset);
}
template<class T> static T& Global(uint32_t address) { return *At<T*>(address); }
template<class R, class... Args> static R Method(uint32_t address, void* self, Args... args) {
    return At<R(__thiscall*)(void*, Args...)>(address)(self, args...);
}

constexpr uint32_t kZoneManager = 0x1a877cc, kFrontEnd = 0x1ab493c, kEventBus = 0x1a45000;
constexpr uint32_t kWorldClock = 0x1a440a0, kClockStep = 0x6bdb1c;
constexpr uint32_t kFindScreen = 0x1240c40, kCollectionName = 0x15bf18c, kReviveName = 0x1667424;
constexpr uint32_t kEditorName = 0x15bf19c;
constexpr uint32_t kPrimaryPlayer = 0x109a5f0, kInFrontEnd = 0x12343c0;
constexpr uint32_t kViewports = 0x1ab75b4, kCameraManager = 0x1ab7710, kGetRig = 0x1469a40;
constexpr uint32_t kPushCamera = 0x12ee310, kPopCamera = 0x12ea100;
constexpr uint32_t kViewportPush = 0x14712c0, kViewportPop = 0x14712d0;
constexpr uint32_t kFocalPoint = 0x146c390, kTargetTransform = 0x1313e90, kInvertTransform = 0x40f7f0;
constexpr uint32_t kPlayerViewport = 0x109a400, kSimpleCameraCounts = 0x1a601c4;
constexpr uint32_t kAddSharedScreen = 0x10b9200, kRemoveSharedScreen = 0x10b9250;
constexpr uint32_t kRequestName = 0x16fff3c, kStringInit = 0x416d50, kStringRelease = 0x416c70;
constexpr uint32_t kAvatarEntity = 0x783ce0, kFindComponent = 0x6de640, kWorldPosition = 0x142c530;
constexpr uint32_t kTransformType = 0x1ab7308, kDungeonCameraType = 0x1ab5370;
constexpr uint32_t kWorldBool = 0x10b4a70, kWorldInt = 0x10b4b10, kTransition = 0x15de498;
constexpr uint32_t kIsDungeonHub = 0x166abf0, kPlaysetId = 0x17009a4, kActivityManager = 0x1a60178;
constexpr uint32_t kFixedCamera = 0x17288ec;
constexpr unsigned kMergeDistance = 12, kSplitDistance = 18, kTopDown = 1, kDungeon = 4;

struct Camera {
    uint32_t rig = 0;
    unsigned preset = 0;
};
struct DungeonCamera {
    uint32_t rig = 0;
    void* component = nullptr;
};
struct Vector { float x, y, z; };
struct SharedCamera {
    void* owner = nullptr;
    void* viewport = nullptr;
    void* target = nullptr;
    void* topDownEye = nullptr;
    bool pushed = false;
    uint32_t rig = 0;
    Vector midpoint{};
    void* hub = nullptr;
};
static Camera simple[4];
static DungeonCamera dungeon[4];
static SharedCamera shared;
static bool cameraInstalled = false;
static bool clockInstalled = false;

static bool LocalPair(void* players) {
    return players && Field<int>(players, 0x98) == 2 && Field<int>(players, 0x9c) == 2;
}

static bool IsScreenOpen(const char* name, int players) {
    void* screenManager = Global<void*>(kFrontEnd);
    if (!screenManager) return false;
    for (int player = 0; player < players; ++player) {
        if (Method<void*>(kFindScreen, screenManager, name, player, 0)) return true;
    }
    return false;
}

static bool IsScreenOpen(uint32_t name, int players) {
    return IsScreenOpen(At<const char*>(name), players);
}

static bool IsCharacterScreenOpen(int players) {
    return IsScreenOpen(kCollectionName, players) || IsScreenOpen(kReviveName, players);
}

extern "C" __attribute__((used)) void __stdcall SSModFreezeClock(void* clock) {
    if (clock != At<void*>(kWorldClock)) return;
    void* players = GamePlayers();
    if (!players) return;
    int count = Field<int>(players, 0x98);
    if (count < 1 || count > 2 || count != Field<int>(players, 0x9c) ||
        At<bool(__cdecl*)()>(kInFrontEnd)() || !IsCharacterScreenOpen(count)) return;
    // Keep UI/realtime clocks running, and let normal pause state resume on its own.
    Field<uint32_t>(clock, 0x10) = 0;
    Field<uint32_t>(clock, 0x28) = 0;
}

extern "C" __attribute__((naked)) void SSModWorldClockStep() {
    asm volatile(
        "pushf\n\tpush %ecx\n\tpush %edx\n\tpush %esi\n\t"
        "call _SSModFreezeClock@4\n\tpop %edx\n\tpop %ecx\n\tpopf\n\t"
        "mov 0x18(%esi), %eax\n\tmov 0x10(%esi), %ecx\n\tret");
}

static void* Component(void* actor, uint32_t type) {
    return At<void*(__cdecl*)(void*, unsigned)>(kFindComponent)(actor, Global<uint16_t>(type));
}

static bool Position(void* avatar, Vector& position) {
    void* entity = At<void*(__cdecl*)(void*)>(kAvatarEntity)(avatar);
    if (!entity) return false;
    void* transform = Component(Field<void*>(entity, 4), kTransformType);
    return transform && Method<void*>(kWorldPosition, transform, &position);
}

static void* Viewport(unsigned player) {
    void* list = Global<void*>(kViewports);
    return list && player < Global<unsigned>(game::kViewCount) ? Field<void*>(list, 0xc + 0x10 * player) : nullptr;
}

static void* Rig(uint32_t id) {
    void* manager = Global<void*>(kCameraManager);
    return manager && id ? Method<void*>(kGetRig, manager, id) : nullptr;
}

static void BindSharedView(Camera camera) {
    void* view = Viewport(0);
    if (view == shared.viewport && camera.rig == shared.rig) return;

    uint32_t oldRig = shared.rig;
    bool pop = shared.pushed && view == shared.viewport;
    shared.rig = 0;
    shared.viewport = shared.target = shared.topDownEye = nullptr;
    shared.pushed = false;
    if (pop) Method<void>(kViewportPop, view, oldRig);

    if (!view || Global<int>(game::kViewCount) != 1) return;
    void* rig = Rig(camera.rig);
    void* stack = Field<void*>(view, 0x160);
    if (!rig || !stack) return;

    shared.viewport = view;
    shared.rig = camera.rig;
    shared.target = static_cast<uint8_t*>(rig) + 0x78;
    if (camera.preset == kTopDown && Field<void*>(rig, 0) == At<void*>(kFixedCamera))
        shared.topDownEye = static_cast<uint8_t*>(rig) + 0x838;

    for (void* entry = Field<void*>(stack, 0x14); entry; entry = Field<void*>(entry, 0)) {
        if (Field<uint32_t>(entry, 0xc) == camera.rig) return;
    }
    shared.pushed = Method<bool>(kViewportPush, view, camera.rig, 15);
    if (!shared.pushed) {
        shared.rig = 0;
        shared.viewport = shared.target = shared.topDownEye = nullptr;
    }
}

static void SetSharedRequest(void* players, bool enabled) {
    uint32_t name = 0;
    Method<void>(kStringInit, &name, At<const char*>(kRequestName));
    if (enabled) {
        shared.owner = players;
        Method<void>(kAddSharedScreen, players, &name, 0);
    } else {
        BindSharedView({});
        shared.owner = nullptr;
        Method<void>(kRemoveSharedScreen, players, &name);
    }
    Method<void>(kStringRelease, &name);
}

static bool PendingInvite(void* first, void* second, unsigned firstSlot, unsigned secondSlot) {
    void* manager = Global<void*>(kActivityManager);
    if (!manager) return false;
    void** list = Field<void**>(manager, 4);
    unsigned count = Field<unsigned>(manager, 8);
    if (!list || count > 0x10000) return false;
    for (unsigned index = 0; index != count; ++index) {
        void* activity = list[index];
        if (!activity || Field<unsigned>(activity, 8) - 2 > 1) continue;
        void* host = Field<void*>(activity, 0);
        unsigned recipient = host == first ? secondSlot : firstSlot;
        if (host != first && host != second) continue;
        if (Field<void*>(activity, 0x10 + 4 * recipient) == (host == first ? second : first) &&
            !(Field<uint8_t>(activity, 0x30 + 4 * recipient) & 12)) return true;
    }
    return false;
}

static uint32_t HubViewportRig(unsigned index) {
    void* view = Viewport(index);
    void* stack = view ? Field<void*>(view, 0x160) : nullptr;
    void* top = stack ? Field<void*>(stack, 0x14) : nullptr;
    return top && Field<unsigned>(top, 8) <= 15 ? Field<uint32_t>(top, 0xc) : 0;
}

static bool SelectCamera(void* zones, void* zone, unsigned first, unsigned second,
                         void* firstAvatar, void* secondAvatar, Camera& selected) {
    int playset = Method<int>(kWorldInt, zones, At<const char*>(kPlaysetId), zone, 0, 0);
    bool dungeonPlayset = playset == 7 || playset == 9; // Kyln and Brave.
    if (dungeonPlayset && Method<bool>(kWorldBool, zones, At<const char*>(kIsDungeonHub), zone, 0, 0)) {
        if (Global<int>(game::kViewCount) == 1) {
            if (shared.hub != zone || !shared.rig) return false;
            selected = {shared.rig, kDungeon};
        } else {
            uint32_t firstRig = HubViewportRig(0);
            void* firstType = Rig(firstRig);
            void* secondType = Rig(HubViewportRig(1));
            if (!firstType || !secondType || Field<void*>(firstType, 0) != Field<void*>(secondType, 0)) return false;
            shared.hub = zone;
            selected = {firstRig, kDungeon};
        }
        return true;
    }

    shared.hub = nullptr;
    const auto live = [](unsigned slot, void* avatar) {
        const auto& camera = dungeon[slot];
        return camera.rig && camera.component == Component(avatar, kDungeonCameraType) ? camera.rig : 0;
    };
    uint32_t firstRig = live(first, firstAvatar), secondRig = live(second, secondAvatar);
    if (firstRig || secondRig) {
        selected = {firstRig, kDungeon};
        return firstRig && secondRig && dungeonPlayset;
    }

    auto counts = At<int*>(kSimpleCameraCounts);
    if (counts[first] <= 0) simple[first] = {};
    if (counts[second] <= 0) simple[second] = {};
    selected = simple[first];
    return selected.rig && simple[second].rig && selected.preset == simple[second].preset &&
           selected.preset >= kTopDown && selected.preset <= kDungeon &&
           (selected.preset != kDungeon || dungeonPlayset);
}

static bool TrySharedCamera(void* players) {
    if (!LocalPair(players) || !Global<void*>(kEventBus) || editor::OwnsView()) return false;
    void* zones = Global<void*>(kZoneManager);
    void* zone = zones ? Field<void*>(zones, 0x168) : nullptr;
    void* roster = Field<void*>(players, 0xe8);
    if (!zone || !roster || Method<bool>(kWorldBool, zones, At<const char*>(kTransition), zone, 0, 0)) return false;
    if (At<bool(__cdecl*)()>(kInFrontEnd)() || IsScreenOpen(kEditorName, 2) ||
        (clockInstalled && IsCharacterScreenOpen(2))) return false;

    unsigned first = Method<unsigned>(kPrimaryPlayer, players);
    if (first > 1) return false;
    unsigned second = 1 - first;
    void* firstAvatar = Field<void*>(roster, first * 0x48 + 0x40);
    void* secondAvatar = Field<void*>(roster, second * 0x48 + 0x40);
    if (!firstAvatar || !secondAvatar || PendingInvite(firstAvatar, secondAvatar, first, second)) return false;

    Camera selected;
    Vector a{}, b{};
    if (!SelectCamera(zones, zone, first, second, firstAvatar, secondAvatar, selected) ||
        !Position(firstAvatar, a) || !Position(secondAvatar, b)) return false;
    float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
    float distance = x * x + y * y + z * z;
    if (shared.owner ? !(distance < kSplitDistance * kSplitDistance) : !(distance <= kMergeDistance * kMergeDistance))
        return false;

    shared.midpoint = {(a.x + b.x) * .5f, (a.y + b.y) * .5f, (a.z + b.z) * .5f};
    if (!shared.owner) {
        if (Global<int>(game::kViewCount) != 2 || Field<int>(players, 0xc4) != 0) return false;
        SetSharedRequest(players, true);
    }
    BindSharedView(selected);
    return true;
}

static void TickCamera() {
    if (!cameraInstalled) return;
    void* players = GamePlayers();
    if (shared.owner && shared.owner != players) shared = {};
    if (shared.owner && Field<int>(players, 0xc4) == 0) {
        BindSharedView({});
        shared.owner = nullptr;
    }
    if (!TrySharedCamera(players) && shared.owner) SetSharedRequest(players, false);
}

extern "C" {
// Indirect tail calls keep the game's original register and stack arguments.
__attribute__((used)) void* ssmod_camera_push;
__attribute__((used)) void* ssmod_camera_pop;
__attribute__((used)) void* ssmod_camera_invert;
}

extern "C" __attribute__((used)) void __stdcall SSModRecordCamera(unsigned slot, void* component,
                                                                   uint32_t rig, unsigned kind) {
    if (slot >= 4) return;
    switch (kind) {
    case 0: simple[slot] = {rig, rig ? Field<unsigned>(component, 0x94) : 0}; break;
    case 1: if (simple[slot].rig == rig) simple[slot] = {}; break;
    case 2: dungeon[slot] = {rig, component}; break;
    case 3: if (dungeon[slot].rig == rig && dungeon[slot].component == component) dungeon[slot] = {}; break;
    }
}

// The four engine call sites pass the slot in EDI and the rig as the first stack argument.
#define CAMERA_HOOK(name, component, kind, tail) \
    extern "C" __attribute__((naked)) void name() { \
        asm volatile( \
            "push %ecx\n\tpush %edx\n\tpush $" #kind "\n\tpush 16(%esp)\n\t" \
            "push %" #component "\n\tpush %edi\n\tcall _SSModRecordCamera@16\n\t" \
            "pop %edx\n\tpop %ecx\n\tjmp *_" #tail); \
    }
CAMERA_HOOK(SSModPushSimpleCamera, esi, 0, ssmod_camera_push)
CAMERA_HOOK(SSModPopSimpleCamera, esi, 1, ssmod_camera_pop)
CAMERA_HOOK(SSModPushDungeonCamera, ecx, 2, ssmod_camera_push)
CAMERA_HOOK(SSModPopDungeonCamera, ecx, 3, ssmod_camera_pop)
#undef CAMERA_HOOK

static void SetFocus(void* transform) {
    Field<Vector>(transform, 0x10) = {shared.midpoint.x, shared.midpoint.y + 1.5f, shared.midpoint.z};
}

static void* __cdecl SideFocus(void* actor, void* view, void* buffer) {
    void* transform = At<void*(__cdecl*)(void*, void*, void*)>(kFocalPoint)(actor, view, buffer);
    if (transform && shared.rig && view == shared.viewport) SetFocus(transform);
    return transform;
}

static void* __fastcall TargetTransform(void* target, void*, void* first, void* second) {
    void* transform = Method<void*>(kTargetTransform, target, first, second);
    if (transform && target == shared.target) SetFocus(transform);
    if (transform && target == shared.topDownEye) {
        Field<float>(transform, 0x10) = shared.midpoint.x;
        Field<float>(transform, 0x18) = shared.midpoint.z;
    }
    return transform;
}

extern "C" __attribute__((used)) void __stdcall SSModFollowCamera(void* camera, void* transform) {
    if (!shared.rig || Field<void*>(camera, 0x14) != shared.viewport) return;
    auto& eye = Field<Vector>(transform, 0x30);
    const auto& axis = Field<Vector>(transform, 0x20);
    const auto& aim = Field<Vector>(camera, 0x48);
    float distance = (eye.x - aim.x) * axis.x + (eye.y - aim.y) * axis.y + (eye.z - aim.z) * axis.z;
    if (!std::isfinite(distance) || std::fabs(distance) < 1.0f) return;
    eye = {shared.midpoint.x + distance * axis.x, shared.midpoint.y + 1.5f + distance * axis.y,
           shared.midpoint.z + distance * axis.z};
}

extern "C" __attribute__((naked)) void SSModInvertCamera() {
    asm volatile(
        "push %ecx\n\tpush %edx\n\tpush %ecx\n\tpush %esi\n\t"
        "call _SSModFollowCamera@8\n\tpop %edx\n\tpop %ecx\n\tjmp *_ssmod_camera_invert");
}

static int __fastcall InviteViewport(void* players, void*, int player, int saved) {
    if (shared.owner == players && shared.rig && Global<int>(game::kViewCount) == 1) {
        void* roster = Field<void*>(players, 0xe8);
        if (roster && unsigned(player) < 4 && Field<int>(roster, player * 0x48 + 0xc) == 1) return 0;
    }
    return Method<int>(kPlayerViewport, players, player, saved);
}

static int __fastcall HudViewport(void* players, void*, int player, int saved) {
    if (shared.owner == players && Global<int>(game::kViewCount) == 1) saved = 1;
    return Method<int>(kPlayerViewport, players, player, saved);
}

static int __fastcall PollCameras(void* driver, void*) {
    int result = Method<int>(0xaa02e0, driver);
    editor::Tick();
    TickCamera();
    return result;
}

struct CameraCall { uint32_t site, target; void* hook; };
static bool MatchesCall(const CameraCall& call) {
    auto code = At<const uint8_t*>(call.site);
    int32_t offset;
    if (!Readable(code, 5) || code[0] != 0xe8) return false;
    memcpy(&offset, code + 1, sizeof offset);
    return call.site + 5 + uint32_t(offset) == call.target;
}

static void InstallCamera() {
    static const CameraCall calls[] = {
        {0xdfac9f, kPushCamera, (void*)&SSModPushSimpleCamera},
        {0xdcf1cf, kPopCamera, (void*)&SSModPopSimpleCamera},
        {0xde899b, kPushCamera, (void*)&SSModPushDungeonCamera},
        {0xde8a91, kPopCamera, (void*)&SSModPopDungeonCamera},
        {0x130b81d, kFocalPoint, (void*)&SideFocus},
        {0x1469d3c, kTargetTransform, (void*)&TargetTransform},
        {0x1471c16, kInvertTransform, (void*)&SSModInvertCamera},
        {0xb32318, kPlayerViewport, (void*)&InviteViewport},
        {0xb4af0e, kPlayerViewport, (void*)&InviteViewport},
        {0xb64195, kPlayerViewport, (void*)&InviteViewport},
        {0xdfea55, kPlayerViewport, (void*)&InviteViewport},
        {0xc51159, kPlayerViewport, (void*)&HudViewport},
        {0xc56e84, kPlayerViewport, (void*)&HudViewport},
    };
    auto poll = At<void**>(0x1695910);
    if (!Readable(poll, sizeof *poll) || *poll != At<void*>(0xaa02e0)) {
        Log("SKIP shared camera: incompatible update callback");
        return;
    }
    for (const auto& call : calls) {
        if (!MatchesCall(call)) {
            Log("SKIP shared camera: incompatible call %08x", call.site);
            return;
        }
    }
    ssmod_camera_push = At<void*>(kPushCamera);
    ssmod_camera_pop = At<void*>(kPopCamera);
    ssmod_camera_invert = At<void*>(kInvertTransform);
    for (const auto& call : calls) {
        if (!HookInputCall(call.site, call.target, call.hook)) return;
    }
    PatchPtr(poll, (void*)&PollCameras);
    cameraInstalled = true;
    Log("Shared camera hooks installed");
}

static void InstallClock() {
    static const uint8_t expected[] = {0x8b, 0x46, 0x18, 0x8b, 0x4e, 0x10};
    auto slot = At<uint8_t*>(kClockStep);
    DWORD protect;
    if (!Readable(slot, sizeof expected) || memcmp(slot, expected, sizeof expected) ||
        !VirtualProtect(slot, sizeof expected, PAGE_EXECUTE_READWRITE, &protect)) {
        Log("SKIP character-screen pause: incompatible clock");
        return;
    }
    uint32_t offset = uint32_t(reinterpret_cast<uintptr_t>(&SSModWorldClockStep) -
                               reinterpret_cast<uintptr_t>(slot + 5));
    slot[0] = 0xe8;
    memcpy(slot + 1, &offset, sizeof offset);
    slot[5] = 0x90;
    VirtualProtect(slot, sizeof expected, protect, &protect);
    FlushInstructionCache(GetCurrentProcess(), slot, sizeof expected);
    clockInstalled = true;
    Log("Character-screen pause hook installed");
}
} // namespace coop
