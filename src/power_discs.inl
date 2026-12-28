// Power Disc ownership and virtual-reader updates from Split-Screen Lab.
namespace power_discs {
constexpr uint32_t kGuestUid = 0x44493202;
constexpr int kPartnerQuery = -19;
constexpr int kHexSlots = 3;
constexpr int kGuestRoundSlots = 3;
constexpr uint32_t kReaderUpdate = 0xb37050;
constexpr uint32_t kApplyDisc = 0xda8a90;
constexpr uint32_t kRemoveDisc = 0xdbb640;
constexpr uint32_t kSharedApplyReturn = 0xdc6915;
constexpr uint32_t kEventBus = 0x1a45000;
constexpr uint32_t kPrimaryPlayer = 0x109a5f0;
constexpr uint32_t kGatewayTagAt = 0x4845c0;

// Sky and terrain discs change the Toy Box seen by both players.
constexpr uint32_t kWorldHexDiscs[] = {
    4000044, 4000045, 4000046, 4000048, 4000049, 4000051, 4000052,
    4000053, 4000054, 4000055, 4000057, 4000058, 4000060, 4000061,
    4000065, 4000066, 4000067, 4000068, 4000069, 4000070,
    4000101, 4000102, 4000103, 4000104, 4000105, 4000106,
    4000108, 4000109, 4000110, 4000111, 4000112, 4000113,
    4000116, 4000117, 4000118, 4000119, 4000120, 4000121, 4000122,
    4000124, 4000125, 4000126, 4000127, 4000128, 4000132, 4000167,
};

static uint32_t g_guestHex[kHexSlots];
static uint32_t g_guestRound[kGuestRoundSlots];
static uint32_t g_placedRound[kGuestRoundSlots];
static void* g_roundGateway;

static uint32_t (&DesiredHex(void* reader))[kHexSlots] {
    return *reinterpret_cast<uint32_t (*)[kHexSlots]>(static_cast<uint8_t*>(reader) + 0x3c);
}
static uint32_t (&PlacedHex(void* reader))[kHexSlots] {
    return *reinterpret_cast<uint32_t (*)[kHexSlots]>(static_cast<uint8_t*>(reader) + 0x30);
}
static const uint32_t (&HostRound(void* reader))[4] {
    return *reinterpret_cast<const uint32_t (*)[4]>(static_cast<uint8_t*>(reader) + 0x58);
}
static int& ReaderDelay(void* reader) {
    return *reinterpret_cast<int*>(static_cast<uint8_t*>(reader) + 0x68);
}

template <size_t N> static bool Contains(const uint32_t (&ids)[N], uint32_t id) {
    for (auto selected : ids) if (selected == id) return true;
    return false;
}

using FindTag = void*(__thiscall*)(void*, uint32_t, uint32_t);
using RemoveTag = void(__thiscall*)(void*, uint32_t, uint32_t);
using AddTag = void(__thiscall*)(void*, uint32_t, uint32_t, uint32_t, int, int, int, int, int, int);

static bool GuestActive() {
    const auto roster = ReadPlayerRoster();
    return roster.entries && *reinterpret_cast<const int*>(roster.players + 0x9c) >= 2 &&
           *reinterpret_cast<const int*>(roster.entries + 0x54) == 1;
}

static bool GuestHasFigure(void* gateway) {
    return gateway && g_p2Wanted && g_p2Tag && GuestActive() &&
           At<FindTag>(game::kToyFind)(gateway, g_p2Tag, 1);
}

static uint32_t GuestHexAt(void* reader, unsigned slot) {
    const auto& host = DesiredHex(reader);
    const uint32_t id = g_guestHex[slot];
    return host[slot] || Contains(host, id) ? 0 : id;
}

static int PushCoin(void* L, uint32_t id) {
    At<void(__cdecl*)(void*, uint32_t)>(game::kLuaPushInteger)(L, id);
    return 1;
}

template <size_t N> static void ReadSelection(void* L, uint32_t (&ids)[N], uint32_t first, uint32_t last) {
    const int count = LuaArgInt(L, 2);
    const int top = At<int(__cdecl*)(void*)>(game::kLuaGetTop)(L);
    memset(ids, 0, sizeof ids);
    for (int i = 0; i < int(N) && i < count && i + 3 <= top; ++i) {
        const auto id = uint32_t(LuaArgInt(L, 3 + i));
        if (id >= first && id <= last && !Contains(ids, id)) ids[i] = id;
    }
}

static int __fastcall SetRound(void* reader, void* edx, void* L) {
    const int player = LuaArgInt(L, 1);
    if (player == 1) {
        ReadSelection(L, g_guestRound, 3000165, 3000193);
        return 0;
    }
    return At<LuaMethodFn>(game::kSetRoundCoins)(reader, edx, L);
}

static int __fastcall GetRound(void* reader, void* edx, void* L) {
    const unsigned slot = LuaArgInt(L, 1);
    if (LuaArgInt(L, 2) == kPartnerQuery) {
        if (!g_p2Wanted || !GuestActive()) return PushCoin(L, 0);
        if (LuaArgInt(L, 3) == 0) return PushCoin(L, slot < 4 ? HostRound(reader)[slot] : 0);
        const uint32_t id = slot < kGuestRoundSlots ? g_guestRound[slot] : 0;
        return PushCoin(L, id && GuestHasFigure(ToyMgr()) && !Contains(HostRound(reader), id) ? id : 0);
    }
    if (g_p2Wanted && CallerPlayer(L) == 1)
        return slot < kGuestRoundSlots ? PushCoin(L, g_guestRound[slot]) : 0;
    return At<LuaMethodFn>(game::kGetRoundCoin)(reader, edx, L);
}

static int __fastcall SetHex(void* reader, void* edx, void* L) {
    if (LuaArgInt(L, 1) == 1) {
        ReadSelection(L, g_guestHex, 4000000, 4999999);
        return 0;
    }
    return At<LuaMethodFn>(game::kSetHexCoins)(reader, edx, L);
}

static int __fastcall GetHex(void* reader, void* edx, void* L) {
    const unsigned slot = LuaArgInt(L, 1);
    const int top = At<int(__cdecl*)(void*)>(game::kLuaGetTop)(L);
    if (top >= 3 && LuaArgInt(L, 2) == kPartnerQuery) {
        if (slot >= kHexSlots || !g_p2Wanted || !GuestActive()) return PushCoin(L, 0);
        if (LuaArgInt(L, 3) == 0) return PushCoin(L, DesiredHex(reader)[slot]);
        return PushCoin(L, GuestHasFigure(ToyMgr()) ? GuestHexAt(reader, slot) : 0);
    }
    if (g_p2Wanted && (top >= 2 ? LuaArgInt(L, 2) : CallerPlayer(L)) == 1)
        return slot < kHexSlots ? PushCoin(L, g_guestHex[slot]) : 0;
    return At<LuaMethodFn>(game::kGetHexCoin)(reader, edx, L);
}

static bool SyncRound(void* reader, void* gateway, bool guestHasFigure) {
    const auto find = At<FindTag>(game::kToyFind);
    for (auto& id : g_placedRound) {
        if (!id) continue;
        if (!find(gateway, id, kGuestUid)) {
            id = 0;
        } else if (!guestHasFigure || !Contains(g_guestRound, id) || Contains(HostRound(reader), id)) {
            At<RemoveTag>(game::kToyRemove)(gateway, id, kGuestUid);
            id = 0;
            return true;
        }
    }
    if (!guestHasFigure) return false;

    for (uint32_t id : g_guestRound) {
        if (!id || Contains(HostRound(reader), id) || Contains(g_placedRound, id)) continue;
        for (auto& placed : g_placedRound) {
            if (placed) continue;
            for (int slot = 0; slot < 12; ++slot) {
                const auto* tag = At<const uint8_t*(__thiscall*)(void*, int)>(kGatewayTagAt)(gateway, slot);
                if (*reinterpret_cast<const uint32_t*>(tag + 0x10) != 0xff) continue;
                At<AddTag>(game::kToyAdd)(gateway, id, kGuestUid, id, 1, 0, 0, 0, 0, 0);
                if (!find(gateway, id, kGuestUid)) return false;
                placed = id;
                return true;
            }
            return false;
        }
    }
    return false;
}

struct HexUpdate {
    uint32_t guest[kHexSlots]{};
    uint32_t failedGuestAdd = 0;
};
static HexUpdate* g_hexUpdate;

static void SyncHexOwner(void* reader, void* gateway, const HexUpdate& update) {
    if (ReaderDelay(reader) > 0) return;
    for (auto& id : PlacedHex(reader)) {
        if (!id || !Contains(DesiredHex(reader), id)) continue;
        const uint32_t oldUid = Contains(update.guest, id) ? 0 : kGuestUid;
        if (!At<FindTag>(game::kToyFind)(gateway, id, oldUid)) continue;
        At<RemoveTag>(game::kToyRemove)(gateway, id, oldUid);
        id = 0;
        ReaderDelay(reader) = 5;
        return;
    }
}

static void __fastcall UpdateReader(void* reader, void*) {
    void* gateway = ToyMgr();
    const bool ready = gateway && *At<void**>(kEventBus);
    const bool guestHasFigure = ready && GuestHasFigure(gateway);
    if (gateway != g_roundGateway) {
        g_roundGateway = gateway;
        memset(g_placedRound, 0, sizeof g_placedRound);
    }

    auto& desired = DesiredHex(reader);
    uint32_t host[kHexSlots];
    memcpy(host, desired, sizeof host);
    HexUpdate update;
    if (guestHasFigure) {
        for (unsigned i = 0; i < kHexSlots; ++i) update.guest[i] = GuestHexAt(reader, i);
        for (unsigned i = 0; i < kHexSlots; ++i) {
            if (update.guest[i]) desired[i] = update.guest[i];
        }
    }
    if (ready) SyncHexOwner(reader, gateway, update);

    auto* previous = g_hexUpdate;
    g_hexUpdate = &update;
    At<void(__thiscall*)(void*)>(kReaderUpdate)(reader);
    g_hexUpdate = previous;

    memcpy(desired, host, sizeof host);
    if (update.failedGuestAdd) {
        for (auto& id : PlacedHex(reader)) if (id == update.failedGuestAdd) id = 0;
    }
    if (ready && ReaderDelay(reader) <= 0 && SyncRound(reader, gateway, guestHasFigure)) ReaderDelay(reader) = 5;
}

static void __fastcall AddHexTag(void* gateway, void*, uint32_t low, uint32_t high, uint32_t id,
                                int position, int a5, int a6, int a7, int a8, int a9) {
    auto* update = g_hexUpdate;
    const bool guest = update && id && Contains(update->guest, id);
    if (guest) high = kGuestUid;
    At<AddTag>(game::kToyAdd)(gateway, low, high, id, position, a5, a6, a7, a8, a9);
    if (guest && !At<FindTag>(game::kToyFind)(gateway, low, high)) update->failedGuestAdd = id;
}

static void __fastcall RemoveHexTag(void* gateway, void*, uint32_t low, uint32_t high) {
    const auto find = At<FindTag>(game::kToyFind);
    if (high == 0 && !find(gateway, low, high) && find(gateway, low, kGuestUid)) high = kGuestUid;
    At<RemoveTag>(game::kToyRemove)(gateway, low, high);
}

static bool PersonalHex(int position, uint32_t id, uint32_t low) {
    return position == 2 && id == low && id >= 4000000 && id <= 4999999 && !Contains(kWorldHexDiscs, id);
}

static bool RouteEffect(int position, uint32_t id, uint32_t low, uint32_t high, int& player, bool sharedApply) {
    if (!PersonalHex(position, id, low) || (high != 0 && high != kGuestUid)) return true;
    const bool hasGuest = GuestActive();
    if (high == 0) return !hasGuest || player != 1;
    if (!hasGuest) return false;
    if (!sharedApply) return player == 1;

    auto* players = GamePlayers();
    if (!players || At<int(__thiscall*)(void*)>(kPrimaryPlayer)(players) != player) return false;
    player = 1;
    return true;
}

static void __fastcall ApplyEffect(void* flow, void*, int position, void* tag, uint32_t id,
                                   uint32_t low, uint32_t high, int player, uint32_t commit, int a8) {
    const bool sharedApply = __builtin_return_address(0) == At<void*>(kSharedApplyReturn);
    if (!RouteEffect(position, id, low, high, player, sharedApply)) return;
    if (sharedApply && (high == kGuestUid || (high == 0 && GuestActive())) && PersonalHex(position, id, low))
        commit = (commit & ~0xffu) | 1;
    At<void(__thiscall*)(void*, int, void*, uint32_t, uint32_t, uint32_t, int, uint32_t, int)>(kApplyDisc)
        (flow, position, tag, id, low, high, player, commit, a8);
}

static void __fastcall RemoveEffect(void* flow, void*, int position, void* tag, uint32_t id,
                                    uint32_t low, uint32_t high, int player, int a7) {
    if (!RouteEffect(position, id, low, high, player, false)) return;
    At<void(__thiscall*)(void*, int, void*, uint32_t, uint32_t, uint32_t, int, int)>(kRemoveDisc)
        (flow, position, tag, id, low, high, player, a7);
}

static void Install() {
    const struct Patch { uint32_t address, original; uintptr_t hook; bool call; } patches[] = {
        {0xb6d314, game::kSetRoundCoins, reinterpret_cast<uintptr_t>(&SetRound), false},
        {0xb6d35a, game::kGetRoundCoin,  reinterpret_cast<uintptr_t>(&GetRound), false},
        {0xb6d28b, game::kSetHexCoins,   reinterpret_cast<uintptr_t>(&SetHex), false},
        {0xb6d2d1, game::kGetHexCoin,    reinterpret_cast<uintptr_t>(&GetHex), false},
        {0xb6388e, kReaderUpdate,        reinterpret_cast<uintptr_t>(&UpdateReader), true},
        {0xb370fc, game::kToyAdd,       reinterpret_cast<uintptr_t>(&AddHexTag), true},
        {0xb370cd, game::kToyRemove,    reinterpret_cast<uintptr_t>(&RemoveHexTag), true},
        {0x169e10c, kApplyDisc,         reinterpret_cast<uintptr_t>(&ApplyEffect), false},
        {0x169e104, kRemoveDisc,        reinterpret_cast<uintptr_t>(&RemoveEffect), false},
    };
    for (const auto& patch : patches) {
        const auto* address = At<const uint8_t*>(patch.address);
        uint32_t target = 0;
        if (Readable(address, patch.call ? 5 : 4) && (!patch.call || *address == 0xe8)) {
            memcpy(&target, address + patch.call, 4);
            target += patch.call ? patch.address + 5 : -g_delta;
        }
        if (target != patch.original) {
            Log("SKIP Power Discs: bytes diferentes em %08x", patch.address);
            return;
        }
    }

    // Prepare all pages before changing any entry point. The patches form one feature.
    DWORD protections[sizeof patches / sizeof patches[0]];
    size_t writable = 0;
    for (const auto& patch : patches) {
        auto* operand = At<uint8_t*>(patch.address) + patch.call;
        if (!VirtualProtect(operand, 4, PAGE_EXECUTE_READWRITE, &protections[writable])) break;
        ++writable;
    }
    const bool installed = writable == sizeof protections / sizeof protections[0];
    if (installed) {
        for (const auto& patch : patches) {
            auto* address = At<uint8_t*>(patch.address);
            const uint32_t target = patch.hook - (patch.call ? reinterpret_cast<uintptr_t>(address + 5) : 0);
            memcpy(address + patch.call, &target, 4);
            FlushInstructionCache(GetCurrentProcess(), address, patch.call ? 5 : 4);
        }
    }
    while (writable) {
        const auto& patch = patches[--writable];
        DWORD previous;
        VirtualProtect(At<uint8_t*>(patch.address) + patch.call, 4, protections[writable], &previous);
    }
    Log(installed ? "hooks Power Discs: ok" : "SKIP Power Discs: VirtualProtect falhou");
}
} // namespace power_discs
