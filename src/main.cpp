// Disney Infinity 2.0 Gold Edition - split-screen mod
// SPDX-License-Identifier: MIT
//
// XInput proxy DLL: it forwards every controller call to the real Windows DLL and, once loaded, hooks the game in memory to
// bring local split screen back. No game file is changed.
//
// Install: copy xinput9_1_0.dll next to DisneyInfinity2.exe. Log: splitscreen_mod.log in the same folder (in Portuguese).
//
// Debug keys (the square in the top left corner flashes in the given color):
//   F11 = mark the log and dump the state of the players              (green)
//   F9  = place P2's last figure again (or P1's if P2 never had one)  (yellow)
//   F10 = remove P2's figure                                          (orange)
//   F4, F5, F6, F7, F8 = internal experiments

#include <windows.h>
#include <d3d9.h>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <cmath>
#include <array>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
#include <xinput.h>

// Set by build.sh. Releases use the version computed by the release workflow.
#ifndef MOD_VERSION
#define MOD_VERSION "dev"
#endif

// ================================================================ log
static FILE* g_log = nullptr;
static CRITICAL_SECTION g_logLock;

static void Log(const char* fmt, ...) {
    if (!g_log) return;
    EnterCriticalSection(&g_logLock);
    fprintf(g_log, "[%8lu ms][t%5lu] ", GetTickCount(), GetCurrentThreadId());
    va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap);
    fputc('\n', g_log); fflush(g_log);
    LeaveCriticalSection(&g_logLock);
}

static bool Readable(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!p || !VirtualQuery(p, &mbi, sizeof mbi)) return false;
    if (mbi.State != MEM_COMMIT) return false;
    if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
    return (const char*)p + n <= (const char*)mbi.BaseAddress + mbi.RegionSize;
}

static void LogHex(const char* tag, const void* p, size_t n) {
    if (!Readable(p, n)) { Log("  %s @%p (ilegivel)", tag, p); return; }
    const uint8_t* b = (const uint8_t*)p;
    for (size_t off = 0; off < n; off += 16) {
        char line[128]; int k = 0;
        for (size_t i = 0; i < 16 && off + i < n; ++i) k += sprintf(line + k, "%02x ", b[off + i]);
        Log("  %s +%02x: %s", tag, (unsigned)off, line);
    }
}

static void PatchPtr(void* where, void* value, void** old = nullptr) {
    DWORD prot;
    VirtualProtect(where, sizeof(void*), PAGE_READWRITE, &prot);
    if (old) *old = *(void**)where;
    *(void**)where = value;
    VirtualProtect(where, sizeof(void*), prot, &prot);
}

// ================================================================ game addresses
// Addresses for image base 0x400000. The exe uses ASLR, so every one of them goes through At<T>().
// They are only valid for the supported build: each hook checks the original bytes and is skipped if they differ.
static uint32_t g_delta = 0;
template <class T> static T At(uint32_t va) { return (T)(uintptr_t)(va + g_delta); }

namespace game {
constexpr uint32_t kGamePlayersPtr    = 0x1a877c4;
constexpr uint32_t kStartingCtrl      = 0x192efa8;
constexpr uint32_t kPlayerCount       = 0x108ff30;
constexpr uint32_t kSetSpectator      = 0x10b1790;
constexpr uint32_t kSetForceSingle    = 0x10b1cd0;
constexpr uint32_t kSetLateJoinSpec   = 0x10b1cb0;
constexpr uint32_t kValidStartingCtrl = 0x123da00;
constexpr uint32_t kLuaGetTop         = 0x469420;
constexpr uint32_t kLuaToNumber       = 0x469830;
constexpr uint32_t kLuaPushString     = 0x469b80;
constexpr uint32_t kLuaPushCClosure   = 0x469c20;
constexpr uint32_t kLuaSetTable       = 0x469fe0;
constexpr int      kLuaGlobalsIndex   = -10002;
constexpr uint32_t kLuaSetTop         = 0x469430;
constexpr uint32_t kLuaLoadBuffer     = 0x46b120;
constexpr uint32_t kLuaPCall          = 0x46a2a0;
constexpr int      kFlowLuaOffset     = 0x8C0;
constexpr uint32_t kLuaToLString      = 0x4698e0;
constexpr uint32_t kLuaNativeDispatch = 0xb2f4d0;
constexpr uint32_t kInputDriverPtr    = 0x19a4094;
constexpr uint32_t kInputDriverVtbl   = 0x15bebb4;
constexpr uint32_t kKeyboardDeviceVtbl = 0x15bee6c;
constexpr uint32_t kGamepadDeviceVtbl = 0x15bf1bc;
constexpr uint32_t kAvatarInputUpdate = 0xe5d410;
constexpr uint32_t kAvatarInputCall    = 0xe5fb00;
constexpr uint32_t kKeyboardMovement  = 0xe15750;
constexpr uint32_t kKeyboardMoveCall  = 0xe5d42e;
constexpr uint32_t kSendMovieInput     = 0x822020;
constexpr int      kVfAssignDevice    = 0x7C;
constexpr int      kVfUnassignPlayer  = 0x80;
constexpr int      kVfPlayerForDevice = 0xAC;
constexpr uint32_t kProfileMgrPtr     = 0x1a89b24;
constexpr uint32_t kProfileSetCtrl    = 0x10caf40;
constexpr uint32_t kCreatePlayer      = 0x10a7fb0;
constexpr uint32_t kRefreshPlayers    = 0x10b0e70;
constexpr uint32_t kStringAssign      = 0x41ad90;
constexpr uint32_t kLockGetState      = 0x12fb560;
constexpr uint32_t kToyMgrPtr         = 0x19a2938;
constexpr uint32_t kFigureProgressPtr = 0x19a293c;
constexpr uint32_t kSavedFigureLevel  = 0x492b30;
constexpr uint32_t kToyAdd            = 0x48fc00;
constexpr uint32_t kToyRemove         = 0x487e70;
constexpr uint32_t kToyFind           = 0x4845e0;
constexpr uint32_t kVRChangeAvatar    = 0xb5f7d0;
constexpr uint32_t kCreateLocalView   = 0x10ace70;
constexpr uint32_t kViewCount         = 0x1ab75b0;
constexpr uint32_t kSpawnPlayer       = 0x10c10d0;
constexpr uint32_t kSetRoundCoins     = 0xb5fde0;
constexpr uint32_t kGetRoundCoin      = 0xb2f100;
constexpr uint32_t kSetHexCoins       = 0xb5fb90;
constexpr uint32_t kGetHexCoin        = 0xb2f0c0;
constexpr uint32_t kGetCurAvatarSku   = 0xb2f080;
constexpr uint32_t kToyboxButtonUp    = 0xab54b0;
constexpr uint32_t kLuaPushNumber     = 0x469b00;
constexpr uint32_t kLuaPushInteger    = 0x469b20;
constexpr uint32_t kCallFlash         = 0x124cd10;
constexpr uint32_t kGfxGetMember      = 0x9c8820;
constexpr uint32_t kGfxSetMember      = 0x9c31d0;
constexpr uint32_t kGfxRelease        = 0x988300;
constexpr int      kScreenMovie       = 0x128;
constexpr int      kScreenClip        = 0x12C;
}

namespace editor {
static bool OwnsView();
static bool BlocksJoin();
static int LabelDevice(const char* key);
static void Tick();
}

// ================================================================ P2's figure and power discs
// Placed through the game's own figure manager, in slot 1 with key 1 (P1 uses slot 0 and key 0).
static uint32_t g_p2Tag = 0;
// Last figure P2 used in this session. Survives "Drop Out", so P2 comes back with it.
static uint32_t g_p2LastTag = 0;
// Automatic re-placements since the last join or level load.
static int      g_autoTries = 0;
constexpr int   kMaxAutoTries = 2;
static uint32_t g_p1Tag = 0;
// True while the mod itself is changing P2's slot.
static bool     g_p2Changing = false;
static void* ToyMgr() { void** pp = At<void**>(game::kToyMgrPtr); return (Readable(pp, 4) && *pp) ? *pp : nullptr; }

static int SavedFigureLevel(uint32_t sku) {
    auto* entry = At<const uint8_t*>(game::kSavedFigureLevel);
    auto** storage = At<void**>(game::kFigureProgressPtr);
    if (!sku || !Readable(entry, 3) || memcmp(entry, "\x6a\xff\x68", 3) ||
        !Readable(storage, sizeof *storage) || !Readable(*storage, 0x1c)) return 0;
    const int level = At<int(__thiscall*)(void*, uint32_t, int)>(game::kSavedFigureLevel)(*storage, sku, 0);
    return level > 0 && level <= 20 ? level : 0;
}

static void P2RemoveFigure() {
    void* tm = ToyMgr();
    if (!tm || !g_p2Tag) return;
    Log("P2: removendo figura %08x do slot 1", g_p2Tag);
    g_p2Changing = true;
    At<void(__fastcall*)(void*, void*, uint32_t, int)>(game::kToyRemove)(tm, nullptr, g_p2Tag, 1);
    g_p2Changing = false;
    g_p2Tag = 0;
}

static void P2SetFigure(uint32_t tag, bool force = false) {
    void* tm = ToyMgr();
    if (!tm || !tag) { Log("P2SetFigure: gerenciador nulo ou figura 0"); return; }
    if (tag == g_p1Tag) return;
    if (tag == g_p2Tag && !force) return;
    P2RemoveFigure();
    const int level = SavedFigureLevel(tag);
    Log("P2: colocando figura %08x no slot 1, nivel salvo %d", tag, level);
    // The gateway can select the figure's progression record during ToyAdd.
    g_p2Tag = tag;
    g_p2Changing = true;
    At<void(__fastcall*)(void*, void*, uint32_t, int, uint32_t, int, int, int, int, int, int)>(game::kToyAdd)
        (tm, nullptr, tag, 1, tag, 1, 0, level, 0, 0, 0);
    g_p2Changing = false;
    g_p2LastTag = tag;
}

// Characters, play sets, round discs and hex discs use separate id ranges.
static bool IsFigureTag(uint32_t id) { return id >= 1000000 && id < 2000000; }

// ================================================================ controllers
static void* InputDriver() {
    static thread_local uint32_t* checkedDriver;
    auto** slot = At<uint32_t**>(game::kInputDriverPtr);
    if (!checkedDriver && !Readable(slot, sizeof *slot)) return nullptr;
    auto* driver = *slot;
    if (!driver || (driver != checkedDriver && !Readable(driver, 0x480)) ||
        *driver != game::kInputDriverVtbl + g_delta) {
        checkedDriver = nullptr;
        return nullptr;
    }
    checkedDriver = driver;
    return driver;
}
static void* InputVf(void* drv, int off) { return (*(void***)drv)[off / 4]; }

static void DumpInput() {
    void* drv = InputDriver();
    if (!drv) { Log("  input driver: ?"); return; }
    int* t = (int*)((uint8_t*)drv + 0x448);
    Log("  input jogador->dispositivo: [%d %d %d %d ...] total=%d", t[0], t[1], t[2], t[3], *(int*)((uint8_t*)drv + 0x474));
    void** pm = At<void**>(game::kProfileMgrPtr);
    if (Readable(pm, 4) && *pm && Readable((uint8_t*)*pm + 0x24, 16)) {
        int* c = (int*)((uint8_t*)*pm + 0x24);
        Log("  perfil jogador->controle: [%d %d %d %d]", c[0], c[1], c[2], c[3]);
    }
}

static void AssignP2Device(int device) {
    void* drv = InputDriver();
    if (!drv) { Log("AssignP2: input driver invalido"); return; }
    typedef int(__fastcall* PlayerForDev)(void*, void*, int);
    typedef void(__fastcall* Assign)(void*, void*, int, int);
    int owner = ((PlayerForDev)InputVf(drv, game::kVfPlayerForDevice))(drv, nullptr, device);
    Log("AssignP2: dispositivo %d pertence ao jogador %d", device, owner);
    DumpInput();
    if (owner == -1) ((Assign)InputVf(drv, game::kVfAssignDevice))(drv, nullptr, 1, device);
    else if (owner != 1) Log("AssignP2: dispositivo %d ja e do jogador %d — nao alterado", device, owner);
    DumpInput();
}

static void SetProfileCtrlP2(int ctrl) {
    void** pm = At<void**>(game::kProfileMgrPtr);
    if (!Readable(pm, 4) || !*pm) { Log("perfil: gerenciador nulo"); return; }
    At<void(__fastcall*)(void*, void*, int, int)>(game::kProfileSetCtrl)(*pm, nullptr, ctrl, 1);
    Log("perfil: jogador 1 -> controle %d", ctrl);
    DumpInput();
}

// Controller (1..3) that pressed START, and the one P2 used last. -1 = none.
static DWORD g_padConnectedMask = 0;
static volatile int g_p2StartPad = -1;
static int g_p2Device = -1;
// P2 is playing: joined with START and has not dropped out.
static bool g_p2Wanted = false;
static bool g_shareSingleGamepad = false;
constexpr DWORD kP1Gamepad = 0;
constexpr DWORD kP2Gamepad = 1;
static bool PadConnected(int d);
// First connected controller that does not belong to P1.
static int PickP2Device() {
    void* drv = InputDriver();
    if (!drv) return -1;
    for (int d = 1; d < 4; ++d) {
        if (PadConnected(d)) g_padConnectedMask |= 1u << d;
        else g_padConnectedMask &= ~(1u << d);
    }
    typedef int(__fastcall* PlayerForDev)(void*, void*, int);
    for (int d = 1; d < 4; ++d)
        if ((g_padConnectedMask & (1u << d)) &&
            (((PlayerForDev)InputVf(drv, game::kVfPlayerForDevice))(drv, nullptr, d) == -1 ||
             ((PlayerForDev)InputVf(drv, game::kVfPlayerForDevice))(drv, nullptr, d) == 1)) return d;
    return -1;
}

typedef int (__fastcall* ThisNoArg)(void* self, void* edx);
typedef void(__fastcall* ThisIntBool)(void* self, void* edx, int, int);
typedef void(__fastcall* ThisBool)(void* self, void* edx, int);

static void* GamePlayers() {
    void** pp = At<void**>(game::kGamePlayersPtr);
    return Readable(pp, 4) ? *pp : nullptr;
}

struct PlayerRoster {
    uint8_t* players;
    uint8_t* entries;
};

static PlayerRoster ReadPlayerRoster() {
    static thread_local PlayerRoster cached{};
    // A new world can replace either the owner or the roster it points to.
    if (cached.entries && *At<uint8_t**>(game::kGamePlayersPtr) == cached.players &&
        *reinterpret_cast<uint8_t**>(cached.players + 0xe8) == cached.entries) return cached;

    cached = {};
    auto* players = static_cast<uint8_t*>(GamePlayers());
    if (!Readable(players, 0xec)) return cached;
    auto* entries = *reinterpret_cast<uint8_t**>(players + 0xe8);
    if (Readable(entries, 0x90)) cached = {players, entries};
    return cached;
}

static void DumpPlayers(const char* why) {
    void* gp = GamePlayers();
    int* startCtrl = At<int*>(game::kStartingCtrl);
    Log("---- estado (%s) ---- GamePlayers=%p controleInicial=%d", why, gp, Readable(startCtrl, 4) ? *startCtrl : -99);
    if (!gp || !Readable(gp, 0x100)) return;
    uint8_t* g = (uint8_t*)gp;
    int count = At<ThisNoArg>(game::kPlayerCount)(gp, nullptr);
    DumpInput();
    int* vc = At<int*>(game::kViewCount);
    Log("  telas (viewports) = %d", Readable(vc, 4) ? *vc : -1);
    Log("  count()=%d (capacidade)  +9c=%d  lateJoinSpectator(+dc)=%d  forceSingle(+dd)=%d",
        count, *(int*)(g + 0x9c), g[0xdc], g[0xdd]);
    uint8_t* entries = *(uint8_t**)(g + 0xe8);
    for (int i = 0; i < count && i < 8; ++i) {
        uint8_t* e = entries + i * 0x48;
        if (!Readable(e, 0x48)) break;
        Log("  jogador %d: controle(+00)=%d estado(+0c)=%d espectador(+18)=%d avatar(+40)=%08x",
            i, *(int*)e, *(int*)(e + 0xc), e[0x18], *(uint32_t*)(e + 0x40));
        LogHex("ent", e, 0x48);
    }
}

// ================================================================ overlay (D3D9)
static volatile DWORD g_flashUntil = 0;
static volatile D3DCOLOR g_flashColor = 0;
static bool g_overlayOk = false;

static void Flash(D3DCOLOR c) {
    g_flashColor = c; g_flashUntil = GetTickCount() + 600;
    if (!g_overlayOk) MessageBeep(MB_OK);
}

typedef HRESULT(WINAPI* EndSceneFn)(IDirect3DDevice9*);
static EndSceneFn g_origEndScene = nullptr;

static HRESULT WINAPI HookEndScene(IDirect3DDevice9* dev) {
    if (GetTickCount() < g_flashUntil) {
        D3DVIEWPORT9 vp;
        if (SUCCEEDED(dev->GetViewport(&vp))) {
            D3DVIEWPORT9 full = { 0, 0, 4096, 4096, 0.f, 1.f };
            IDirect3DSurface9* rt = nullptr;
            if (SUCCEEDED(dev->GetRenderTarget(0, &rt)) && rt) {
                D3DSURFACE_DESC d; rt->GetDesc(&d); rt->Release();
                full.Width = d.Width; full.Height = d.Height;
                dev->SetViewport(&full);
                D3DRECT r = { 20, 20, 80, 80 };
                dev->Clear(1, &r, D3DCLEAR_TARGET, g_flashColor, 1.f, 0);
                dev->SetViewport(&vp);
            }
        }
    }
    return g_origEndScene(dev);
}

static void HookDevice(IDirect3DDevice9* dev) {
    void** vt = *(void***)dev;
    if (vt[42] == (void*)&HookEndScene) return;
    PatchPtr(&vt[42], (void*)&HookEndScene, (void**)&g_origEndScene);
    g_overlayOk = true;
    Log("overlay: EndScene interceptado (device %p)", dev);
}

typedef HRESULT(WINAPI* CreateDeviceFn)(IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, IDirect3DDevice9**);
typedef HRESULT(WINAPI* CreateDeviceExFn)(IDirect3D9Ex*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, D3DDISPLAYMODEEX*, IDirect3DDevice9Ex**);
static CreateDeviceFn g_origCreateDevice = nullptr;
static CreateDeviceExFn g_origCreateDeviceEx = nullptr;

static HRESULT WINAPI HookCreateDevice(IDirect3D9* d3d, UINT a, D3DDEVTYPE t, HWND w, DWORD f, D3DPRESENT_PARAMETERS* pp, IDirect3DDevice9** out) {
    HRESULT hr = g_origCreateDevice(d3d, a, t, w, f, pp, out);
    if (SUCCEEDED(hr) && out && *out) HookDevice(*out);
    return hr;
}
static HRESULT WINAPI HookCreateDeviceEx(IDirect3D9Ex* d3d, UINT a, D3DDEVTYPE t, HWND w, DWORD f, D3DPRESENT_PARAMETERS* pp, D3DDISPLAYMODEEX* m, IDirect3DDevice9Ex** out) {
    HRESULT hr = g_origCreateDeviceEx(d3d, a, t, w, f, pp, m, out);
    if (SUCCEEDED(hr) && out && *out) HookDevice((IDirect3DDevice9*)*out);
    return hr;
}

static void HookD3DObject(void* d3d, bool ex) {
    void** vt = *(void***)d3d;
    if (vt[16] != (void*)&HookCreateDevice) PatchPtr(&vt[16], (void*)&HookCreateDevice, (void**)&g_origCreateDevice);
    if (ex && vt[20] != (void*)&HookCreateDeviceEx) PatchPtr(&vt[20], (void*)&HookCreateDeviceEx, (void**)&g_origCreateDeviceEx);
}

typedef IDirect3D9* (WINAPI* Create9Fn)(UINT);
typedef HRESULT(WINAPI* Create9ExFn)(UINT, IDirect3D9Ex**);
static Create9Fn g_realCreate9 = nullptr;
static Create9ExFn g_realCreate9Ex = nullptr;

static IDirect3D9* WINAPI HookCreate9(UINT v) {
    IDirect3D9* d = g_realCreate9(v);
    Log("Direct3DCreate9 -> %p", d);
    if (d) HookD3DObject(d, false);
    return d;
}
static HRESULT WINAPI HookCreate9Ex(UINT v, IDirect3D9Ex** out) {
    HRESULT hr = g_realCreate9Ex(v, out);
    Log("Direct3DCreate9Ex -> hr=%08lx %p", hr, out ? *out : nullptr);
    if (SUCCEEDED(hr) && out && *out) HookD3DObject(*out, true);
    return hr;
}

typedef FARPROC(WINAPI* GetProcAddressFn)(HMODULE, LPCSTR);
static GetProcAddressFn g_realGetProcAddress = nullptr;

static FARPROC WINAPI HookGetProcAddress(HMODULE m, LPCSTR name) {
    FARPROC p = g_realGetProcAddress(m, name);
    if (p && (uintptr_t)name > 0xFFFF) {
        if (!strcmp(name, "Direct3DCreate9"))   { g_realCreate9 = (Create9Fn)p;     return (FARPROC)&HookCreate9; }
        if (!strcmp(name, "Direct3DCreate9Ex")) { g_realCreate9Ex = (Create9ExFn)p; return (FARPROC)&HookCreate9Ex; }
    }
    return p;
}

static void HookIAT(HMODULE mod, const char* dll, const char* func, void* hook, void** orig) {
    auto base = (uint8_t*)mod;
    auto dos = (IMAGE_DOS_HEADER*)base;
    auto nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
    auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    for (auto imp = (IMAGE_IMPORT_DESCRIPTOR*)(base + dir.VirtualAddress); imp->Name; ++imp) {
        if (_stricmp((char*)(base + imp->Name), dll)) continue;
        auto names = (IMAGE_THUNK_DATA*)(base + imp->OriginalFirstThunk);
        auto addrs = (IMAGE_THUNK_DATA*)(base + imp->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++addrs) {
            if (names->u1.Ordinal & IMAGE_ORDINAL_FLAG) continue;
            auto ibn = (IMAGE_IMPORT_BY_NAME*)(base + names->u1.AddressOfData);
            if (!strcmp((char*)ibn->Name, func)) {
                PatchPtr(&addrs->u1.Function, hook, orig);
                Log("IAT: %s!%s interceptado", dll, func);
                return;
            }
        }
    }
    Log("IAT: %s!%s NAO encontrado", dll, func);
}

// ================================================================ game flow messages
// Game methods are __thiscall. MinGW emulates it with __fastcall plus an unused edx argument.
typedef void(__fastcall* HandlerFn)(void* self, void* edx, void* a1, void* a2, void* a3);
struct HookDef { const char* name; uint32_t vtable; uint32_t expected; };

static HookDef g_defs[] = {
#define H(n, vt, fn) { #n, vt, fn },
    H(AVG_IntroCompleted, 0x169d864, 0xda0400) H(AreYouSure, 0x169d698, 0xdc29c0)
    H(AssignToProfile, 0x169d6ac, 0xdc2610) H(AvatarRespawnedAll, 0x169d8c8, 0xda7390)
    H(AvatarSpawnChoFinished, 0x169d710, 0xd8bbc0) H(AvatarUnavailable, 0x169d684, 0x987d30)
    H(AwardSwordInStone, 0x169d79c, 0xd90950) H(ChangeTexture, 0x169d6d4, 0xdc69e0)
    H(CreationComplete, 0x169d6fc, 0xda3080) H(DefaultPopup, 0x169d6c0, 0xda2f60)
    H(DisableDropIn, 0x169d8b4, 0xd94d70) H(DisableReader, 0x169d5e4, 0xdaee80)
    H(DisableReaderPlayer, 0x169d60c, 0xd8bb60) H(DropInBlocked, 0x169d7c4, 0xdbac90)
    H(EarnedNewStar, 0x169d83c, 0xd8bc00) H(EnableDropIn, 0x169d8a0, 0xd94d50)
    H(EnableReader, 0x169d5f8, 0xdba740) H(EnableReaderPlayer, 0x169d620, 0xd8bb30)
    H(ErrorReading, 0x169d6e8, 0xda0580) H(EventWon, 0x169d850, 0xd8bc30)
    H(GameSaveLoadUGCScreenExit, 0x169d8dc, 0xd8bb20) H(GatewayConnected, 0x169d5a8, 0xda2e70)
    H(GatewayDisconnected, 0x169d5bc, 0xd94d90) H(GatewayHardwareFailure, 0x169d5d0, 0xd8bb90)
    H(GatewayTagChange, 0x169d594, 0xdb9ee0) H(GatewayWriteFailure, 0x169d74c, 0x987d30)
    H(GatewayWriteSuccess, 0x169d760, 0xdc2e10) H(GotoPlayset, 0x169d648, 0xdc1f50)
    H(IntroComplete, 0x169d88c, 0xd8bbb0) H(LevelLoadComplete, 0x169d530, 0xdb9c60)
    H(LevelPublishStarted, 0x169d544, 0xdae940) H(LevelUnpublishStarted, 0x169d558, 0xdb9dc0)
    H(MissingAvatar, 0x169d670, 0xdc2810) H(PlayLED, 0x169d7d8, 0xda77e0)
    H(PlayerDropout, 0x169d774, 0xdaef50) H(PowerDiscUsed, 0x169d788, 0xdba870)
    H(ProgressionUpgradeChanged, 0x169d878, 0xd9b140) H(RemoveTeamups, 0x169d634, 0xdaef40)
    H(RequireValidAvatar, 0x169d800, 0xd909a0) H(ReturnToLastToybox, 0x169d7b0, 0xda7750)
    H(ReturnToToybox, 0x169d65c, 0xdc2430) H(StartButtonPushed, 0x169d814, 0x987d30)
    H(SwitchProfile, 0x169d828, 0xdbae10) H(ToyCreation_PlaceVehicle, 0x169d724, 0xda75d0)
    H(UpdateRemoteAllIGP, 0x169d904, 0xd8be20) H(UpdateRemoteIGP, 0x169d8f0, 0xd8bde0)
    H(WelcomeCamDone, 0x169d7ec, 0xd8bbf0) H(ZoneIsFullyLoaded, 0x169d580, 0xdaea80)
    H(ZoneLoadComplete, 0x169d56c, 0xdae9f0) H(endGraceCho, 0x169d738, 0xd908c0)
#undef H
};
constexpr int kNumHooks = sizeof(g_defs) / sizeof(g_defs[0]);
static HandlerFn g_orig[kNumHooks];
static int g_idxGatewayTag = -1;

static uint8_t g_p1Placed[0x80];
static bool    g_haveP1Placed = false;
static void*   g_tagSelf = nullptr;
static bool    g_injecting = false;
static int     g_idxMissingAvatar = -1;
static int     g_idxPlayerDropout = -1;
static int     g_idxZoneFully = -1, g_idxZoneLoad = -1, g_idxLevelUnpublish = -1;
// True once the level is fully loaded, false as soon as the game starts leaving it.
static volatile bool g_levelReady = false;
static volatile bool g_autoFigureP2Pending = false;

static bool RunLua(void* L, const char* code, const char* what);
static void PatchFlowLua(void* handlerSelf);
extern void* g_uiL;
extern const char* const kLuaLayoutFix;

template <int I>
static void __fastcall HookFn(void* self, void* edx, void* a1, void* a2, void* a3) {
    const HookDef& d = g_defs[I];
    Log("%s self=%p msg=%p a2=%p a3=%p", d.name, self, a1, a2, a3);
    if (Readable(a1, 4)) LogHex("msg", a1, 0x30);
    if (I == g_idxGatewayTag && Readable(a1, 0x80) && !g_injecting) {
        const uint8_t* m = (const uint8_t*)a1;
        uint32_t slot = *(const uint32_t*)m;
        bool removed = m[0x22] != 0;
        if (slot == 0 && !removed && IsFigureTag(*(const uint32_t*)(m + 8))) {
            memcpy(g_p1Placed, m, sizeof g_p1Placed); g_haveP1Placed = true; g_tagSelf = self;
            g_p1Tag = *(const uint32_t*)(m + 8);
            Log("  (capturada: figura colocada do P1)");
        }
        if (slot == 1 && removed && !g_p2Changing && g_p2Tag && *(const uint32_t*)(m + 8) == g_p2Tag) {
            Log("  BLOQUEADO: remocao externa da figura do P2 (%08x)", g_p2Tag);
            return;
        }
    }
    if (I == g_idxMissingAvatar && Readable(a1, 4) && *(const uint32_t*)a1 == 1) {
        g_autoFigureP2Pending = false;
        g_autoTries = kMaxAutoTries;
        Log("  MissingAvatar do P2: ele esta escolhendo no aviso");
    }
    if (I == g_idxZoneFully) {
        if (!g_levelReady) g_autoTries = 0;
        g_levelReady = true; Log("  fase pronta");
        PatchFlowLua(self);
    }
    if (I == g_idxZoneLoad || I == g_idxLevelUnpublish) g_levelReady = false;
    if (I == g_idxPlayerDropout && (uintptr_t)a1 == 1) {
        Log("  P2 saiu do jogo (PlayerDropout) -> limpando figura do slot 1");
        g_autoFigureP2Pending = false;
        // The last figure and disc selections are kept for when P2 comes back.
        g_p2Wanted = false;
        P2RemoveFigure();
    }
    g_orig[I](self, edx, a1, a2, a3);
}

template <int... Is> static constexpr HandlerFn kHooks[] = { &HookFn<Is>... };
template <int... Is> static const HandlerFn* MakeHooks(std::integer_sequence<int, Is...>) { return kHooks<Is...>; }

static void InstallFlowHooks() {
    const HandlerFn* hooks = MakeHooks(std::make_integer_sequence<int, kNumHooks>{});
    int ok = 0;
    for (int i = 0; i < kNumHooks; ++i) {
        if (!strcmp(g_defs[i].name, "GatewayTagChange")) g_idxGatewayTag = i;
        if (!strcmp(g_defs[i].name, "MissingAvatar")) g_idxMissingAvatar = i;
        if (!strcmp(g_defs[i].name, "PlayerDropout")) g_idxPlayerDropout = i;
        if (!strcmp(g_defs[i].name, "ZoneIsFullyLoaded")) g_idxZoneFully = i;
        if (!strcmp(g_defs[i].name, "ZoneLoadComplete")) g_idxZoneLoad = i;
        if (!strcmp(g_defs[i].name, "LevelUnpublishStarted")) g_idxLevelUnpublish = i;
        uint32_t* slot = At<uint32_t*>(g_defs[i].vtable + 0xC);
        const uint32_t expected = g_defs[i].expected + g_delta;
        if (!Readable(slot, 4) || *slot != expected) {
            Log("SKIP %s: %08x (esperado %08x) — versao diferente do exe?", g_defs[i].name, Readable(slot, 4) ? *slot : 0, expected);
            continue;
        }
        PatchPtr(slot, (void*)hooks[i], (void**)&g_orig[i]);
        ++ok;
    }
    Log("hooks IGPGameFlow: %d/%d", ok, kNumHooks);
}

// ================================================================ Lua
// Runs a snippet in a live Lua state and restores its stack.
static bool RunLua(void* L, const char* code, const char* what) {
    if (!L) return false;
    auto gettop  = At<int(__cdecl*)(void*)>(game::kLuaGetTop);
    auto settop  = At<void(__cdecl*)(void*, int)>(game::kLuaSetTop);
    auto load    = At<int(__cdecl*)(void*, const char*, size_t, const char*)>(game::kLuaLoadBuffer);
    auto pcall   = At<int(__cdecl*)(void*, int, int, int)>(game::kLuaPCall);
    int top = gettop(L);
    int r = load(L, code, strlen(code), "=splitscreen_mod");
    if (r == 0) r = pcall(L, 0, 0, 0);
    settop(L, top);
    Log("Lua[%s] em L=%p: %s (codigo %d)", what, L, r == 0 ? "ok" : "ERRO", r);
    return r == 0;
}

// P2's messages only offered "Drop out". This adds "My Collection", which the game already knows how to open.
static const char* kLuaP2Dialogs =
    "if Errors then\n"
    "  local function add(k)\n"
    "    local d = Errors[k]\n"
    "    if d and d.Properties == 'DROPOUT' then\n"
    "      d.Properties = 'VirtualReader,DROPOUT'\n"
    "      d.PropertyIDs = 'VirtualReader,DROPOUT'\n"
    "    end\n"
    "  end\n"
    "  add('DialogType_MissingAvatarDropout')\n"
    "  add('DialogType_MismatchedToysP2')\n"
    "  add('DialogType_CarsNotAllowedDropout')\n"
    "end\n";

// Screens made only for PC have no split-screen position. Fall back to the full screen one instead of drawing at (0,0).
extern const char* const kLuaLayoutFix;
const char* const kLuaLayoutFix =
    "if not __ssmod_layout and CointainerBase then\n"
    "  __ssmod_layout = true\n"
    "  local CB = CointainerBase\n"
    "  local orig = CB.getPositionData\n"
    "  CB.getPositionData = function(self, sd, split, vp)\n"
    "    local r = orig(self, sd, split, vp)\n"
    "    if r == nil and split ~= 'single' then r = orig(self, sd, 'single', vp) end\n"
    "    return r\n"
    "  end\n"
    "  local function watch(name)\n"
    "    local f = CB[name]\n"
    "    if type(f) ~= 'function' then return end\n"
    "    CB[name] = function(self, a, b)\n"
    "      local x, y = f(self, a, b)\n"
    "      local n = (type(a) == 'table' and a.luaName) or b or a\n"
    "      local sn = tostring(n)\n"
    "      if SSMod_Log and (x == nil or string.find(sn, 'Virtual') or string.find(sn, 'Ribbon') or string.find(sn, 'Character')) then\n"
    "        SSMod_Log(name .. ' ' .. sn .. ' -> ' .. tostring(x) .. ',' .. tostring(y))\n"
    "      end\n"
    "      return x, y\n"
    "    end\n"
    "  end\n"
    "  watch('GetChildPositionFromHandle'); watch('GetChildPositionFromName'); watch('GetLayoutXY')\n"
    "  if SSMod_Log then SSMod_Log('layout: CointainerBase corrigido (players=' .. tostring(CB.numberOfPlayers) .. ')') end\n"
    "end\n";

// Only valid DURING the title screen call: running Lua in a saved state crashes the game.
void* g_uiL = nullptr;
static void PatchFlowLua(void* handlerSelf) {
    void** owner = (void**)((uint8_t*)handlerSelf + 0x20);
    if (!Readable(owner, 4) || !*owner) return;
    void** pL = (void**)((uint8_t*)*owner + game::kFlowLuaOffset);
    if (!Readable(pL, 4) || !*pL) return;
    RunLua(*pL, kLuaP2Dialogs, "avisos P2");
}

// SSMod_Log(text): lets the mod's Lua snippets write to the log.
static int g_luaLogCount = 0;
static int __cdecl LuaSSModLog(void* L) {
    const char* str = At<const char*(__cdecl*)(void*, int, size_t*)>(game::kLuaToLString)(L, 1, nullptr);
    if (g_luaLogCount < 400) { ++g_luaLogCount; Log("lua: %s", str ? str : "(nil)"); }
    return 0;
}
static void RegisterSSModLog(void* L) {
    At<void(__cdecl*)(void*, const char*)>(game::kLuaPushString)(L, "SSMod_Log");
    At<void(__cdecl*)(void*, int(__cdecl*)(void*), int)>(game::kLuaPushCClosure)(L, &LuaSSModLog, 0);
    At<void(__cdecl*)(void*, int)>(game::kLuaSetTable)(L, game::kLuaGlobalsIndex);
}

// Every script -> native call goes through this dispatcher, so it is a safe place to patch each Lua VM.
typedef int(__cdecl* DispatchFn)(void* L);
static DispatchFn g_dispatchTramp = nullptr;
static bool g_inDispatchPatch = false;
static int __cdecl HookDispatch(void* L) {
    static DWORD last = 0;
    if (!g_inDispatchPatch && GetTickCount() - last > 2000) {
        last = GetTickCount();
        g_inDispatchPatch = true;
        auto gettop = At<int(__cdecl*)(void*)>(game::kLuaGetTop);
        auto settop = At<void(__cdecl*)(void*, int)>(game::kLuaSetTop);
        int top = gettop(L);
        RegisterSSModLog(L);
        settop(L, top);
        auto load  = At<int(__cdecl*)(void*, const char*, size_t, const char*)>(game::kLuaLoadBuffer);
        auto pcall = At<int(__cdecl*)(void*, int, int, int)>(game::kLuaPCall);
        int r = load(L, kLuaLayoutFix, strlen(kLuaLayoutFix), "=splitscreen_mod_layout");
        if (r == 0) r = pcall(L, 0, 0, 0);
        if (r != 0) Log("Lua[layout/dispatch] ERRO %d", r);
        settop(L, top);
        g_inDispatchPatch = false;
    }
    return g_dispatchTramp(L);
}

static void InstallDispatchHook() {
    uint8_t* p = At<uint8_t*>(game::kLuaNativeDispatch);
    static const uint8_t expect[] = { 0x56, 0x8b, 0x74, 0x24, 0x08 };
    if (!Readable(p, 5) || memcmp(p, expect, 5)) { Log("SKIP despachante Lua: bytes diferentes"); return; }
    uint8_t* tr = (uint8_t*)VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(tr, p, 5);
    tr[5] = 0xE9; *(int32_t*)(tr + 6) = (int32_t)((p + 5) - (tr + 10));
    g_dispatchTramp = (DispatchFn)tr;
    DWORD prot; VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &prot);
    p[0] = 0xE9; *(int32_t*)(p + 1) = (int32_t)((uint8_t*)&HookDispatch - (p + 5));
    VirtualProtect(p, 5, prot, &prot);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
    Log("hook despachante Lua ok");
}

// Existed on consoles, missing from the PC exe.
static int __cdecl LuaInGameStartButtonPushed(void* L) {
    auto gettop = At<int(__cdecl*)(void*)>(game::kLuaGetTop);
    auto tonum  = At<double(__cdecl*)(void*, int)>(game::kLuaToNumber);
    int n = gettop(L);
    Log(">>> System_InGameStartButtonPushed(n=%d, %g) chamada pela tela do P2!", n, n >= 1 ? tonum(L, 1) : -1);
    int dev = PickP2Device();
    Log("    dispositivo escolhido para o P2: %d", dev);
    if (dev >= 0) { AssignP2Device(dev); SetProfileCtrlP2(dev); }
    DumpPlayers("apos InGameStartButtonPushed");
    return 0;
}

static void* g_registeredIn = nullptr;
static void RegisterMissingLua(void* L) {
    if (g_registeredIn == L) return;
    At<void(__cdecl*)(void*, const char*)>(game::kLuaPushString)(L, "System_InGameStartButtonPushed");
    At<void(__cdecl*)(void*, int(__cdecl*)(void*), int)>(game::kLuaPushCClosure)(L, &LuaInGameStartButtonPushed, 0);
    At<void(__cdecl*)(void*, int)>(game::kLuaSetTable)(L, game::kLuaGlobalsIndex);
    g_registeredIn = L;
    Log("Lua: System_InGameStartButtonPushed registrada em L=%p", L);
}

// Native Lua functions of this game clean their own stack (ret 4), hence __stdcall.
static int __stdcall HookValidStartingController(void* L) {
    auto gettop = At<int(__cdecl*)(void*)>(game::kLuaGetTop);
    auto tonum  = At<double(__cdecl*)(void*, int)>(game::kLuaToNumber);
    int n = gettop(L);
    double a1 = n >= 1 ? tonum(L, 1) : -1, a2 = n >= 2 ? tonum(L, 2) : -1;
    Log("System_ValidStartingController(n=%d, %g, %g) L=%p", n, a1, a2, L);
    RegisterMissingLua(L);
    return 1;
}

static void InstallLuaHooks() {
    uint8_t* p = At<uint8_t*>(game::kValidStartingCtrl);
    static const uint8_t expect[] = { 0x56, 0x8b, 0x74, 0x24, 0x08 };
    if (!Readable(p, 5) || memcmp(p, expect, 5)) { Log("SKIP ValidStartingController: bytes diferentes"); return; }
    DWORD prot; VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &prot);
    p[0] = 0xE9; *(int32_t*)(p + 1) = (int32_t)((uint8_t*)&HookValidStartingController - (p + 5));
    VirtualProtect(p, 5, prot, &prot);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
    Log("hook System_ValidStartingController ok");
}

// ================================================================ players
typedef void(__fastcall* CreatePlayerFn)(void* gp, void* edx, int a1, int slot, void* name);
static CreatePlayerFn g_createPlayerTramp = nullptr;

static const char* StrOf(void* strObj) {
    if (!Readable(strObj, 4)) return "?";
    const char* c = *(const char**)strObj;
    return Readable(c, 1) ? c : "?";
}

static void CreateP2(int preferDev = -1);
static bool PadConnected(int d);

static void __fastcall HookCreatePlayer(void* gp, void* edx, int a1, int slot, void* name) {
    Log(">>> CreatePlayer(gp=%p, a1=%d, slot=%d, nome='%s')", gp, a1, slot, StrOf(name));
    DumpPlayers("antes CreatePlayer");
    g_createPlayerTramp(gp, edx, a1, slot, name);
    DumpPlayers("depois CreatePlayer");
    if (slot == 0 && a1 == 0 && g_p2Wanted) {
        int dev = (g_p2Device >= 1 && PadConnected(g_p2Device)) ? g_p2Device : PickP2Device();
        if (dev >= 0) {
            Log("P2 estava jogando -> continua no proximo mapa (controle %d)", dev);
            CreateP2(dev);
        } else {
            Log("P2 estava jogando, mas nenhum controle dele esta conectado -> fica de fora (START para entrar)");
            g_p2Wanted = false;
        }
    }
}

// Inline hook for functions that start with "mov eax, fs:[0]; push -1" (8 position-independent bytes).
static void* HookSEHPrologue(uint32_t va, void* hook, const char* name) {
    uint8_t* p = At<uint8_t*>(va);
    static const uint8_t expect[] = { 0x64, 0xa1, 0, 0, 0, 0, 0x6a, 0xff };
    if (!Readable(p, 8) || memcmp(p, expect, 8)) { Log("SKIP %s: bytes diferentes", name); return nullptr; }
    uint8_t* tr = (uint8_t*)VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(tr, p, 8);
    tr[8] = 0xE9; *(int32_t*)(tr + 9) = (int32_t)((p + 8) - (tr + 13));
    DWORD prot; VirtualProtect(p, 8, PAGE_EXECUTE_READWRITE, &prot);
    p[0] = 0xE9; *(int32_t*)(p + 1) = (int32_t)((uint8_t*)hook - (p + 5));
    p[5] = 0x90; p[6] = 0x90; p[7] = 0x90;
    VirtualProtect(p, 8, prot, &prot);
    FlushInstructionCache(GetCurrentProcess(), p, 8);
    Log("hook %s ok", name);
    return tr;
}

static void InstallCreatePlayerHook() {
    g_createPlayerTramp = (CreatePlayerFn)HookSEHPrologue(game::kCreatePlayer, (void*)&HookCreatePlayer, "CreatePlayer");
}

// Unlocks belong to P1's account only, so P2's queries are answered as P1.
typedef char(__fastcall* LockGetStateFn)(void* rec, void* edx, int player, int a2, int a3);
static LockGetStateFn g_lockTramp = nullptr;
static bool g_shareUnlocks = true;
static int  g_lockRemapLogged = 0;

static char __fastcall HookLockGetState(void* rec, void* edx, int player, int a2, int a3) {
    if (g_shareUnlocks && player >= 1 && player <= 3) {
        if (g_lockRemapLogged < 5) { ++g_lockRemapLogged; Log("lock: consulta do jogador %d respondida com os desbloqueios do jogador 0", player); }
        player = 0;
    }
    return g_lockTramp(rec, edx, player, a2, a3);
}

// The PC version always changes P1's figure here. P2's choice goes to P2's own slot.
typedef void(__fastcall* VRChangeAvatarFn)(void* vrs, void* edx, int player, uint32_t tag, int force);
static VRChangeAvatarFn g_vrChangeTramp = nullptr;
static void __fastcall HookVRChangeAvatar(void* vrs, void* edx, int player, uint32_t tag, int force) {
    Log(">>> base virtual: ChangeAvatar(jogador=%d, figura=%08x, forcar=%d)", player, tag, force & 0xff);
    if (g_p2Wanted && tag && ((player == 0 && tag == g_p2Tag) || (player == 1 && tag == g_p1Tag))) return;
    if (player == 1) { P2SetFigure(tag); return; }
    g_vrChangeTramp(vrs, edx, player, tag, force);
    if (player == 0) g_p1Tag = tag;
}

// ================================================================ native functions that do not know the player
// Several PC-only functions ignore who called them. The caller is always a method of a screen, so register 0 of the previous
// Lua frame is that screen, and it knows its player. The costume table is shared by the class, so P2 gets a separate one.
static const char* const kLuaCallerInfo =
    "local s, wantCostume, followParent = ...\n"
    "local i = s.InstanceData\n"
    "local p = i and i.playerNum\n"
    "while followParent and (type(p) ~= 'number' or p < 0) and type(s.parent) == 'table' and s.parent ~= s do\n"
    "  s = s.parent\n"
    "  i = s.InstanceData\n"
    "  p = i and i.playerNum\n"
    "end\n"
    "if p == 1 and wantCostume and s.characterHasCostume and s.selectedRound then\n"
    "  __ssmod_p2costume = __ssmod_p2costume or {}\n"
    "  s.characterHasCostume = __ssmod_p2costume\n"
    "end\n"
    "return type(p) == 'number' and p or -1\n";

// Returns the player number, or -1 if it cannot be determined.
static int CallerPlayer(void* L, bool splitCostumes = false, bool followParent = false) {
    uint8_t* l = (uint8_t*)L;
    uint32_t* ci = *(uint32_t**)(l + 0x14);
    uint32_t* baseCi = *(uint32_t**)(l + 0x28);
    if (!ci || ci <= baseCi) return -1;
    uint32_t* prev = ci - 6;
    uint32_t* func = (uint32_t*)prev[1];
    uint32_t* self = (uint32_t*)prev[0];
    if (!Readable(func, 8) || func[1] != 0xffff0006u) return -1;
    if (!Readable((void*)func[0], 8) || ((uint8_t*)func[0])[6] != 0) return -1;
    if (!Readable(self, 8) || self[1] != 0xffff0005u) return -1;
    const uint32_t v0 = self[0], v1 = self[1];
    auto gettop = At<int(__cdecl*)(void*)>(game::kLuaGetTop);
    auto settop = At<void(__cdecl*)(void*, int)>(game::kLuaSetTop);
    int top = gettop(L), player = -1;
    int r = At<int(__cdecl*)(void*, const char*, size_t, const char*)>(game::kLuaLoadBuffer)
        (L, kLuaCallerInfo, strlen(kLuaCallerInfo), "=splitscreen_mod_caller");
    if (r == 0) {
        uint32_t*& ltop = *(uint32_t**)(l + 8);
        ltop[0] = v0; ltop[1] = v1; ltop += 2;
        ltop[0] = splitCostumes ? 1u : 0u; ltop[1] = 0xffff0001u; ltop += 2;
        ltop[0] = followParent ? 1u : 0u; ltop[1] = 0xffff0001u; ltop += 2;
        r = At<int(__cdecl*)(void*, int, int, int)>(game::kLuaPCall)(L, 3, 1, 0);
        if (r == 0) player = (int)At<double(__cdecl*)(void*, int)>(game::kLuaToNumber)(L, -1);
    }
    if (r != 0) Log("Lua[quem chamou] ERRO %d", r);
    settop(L, top);
    return player;
}

typedef int(__fastcall* LuaMethodFn)(void* ctx, void* edx, void* L);
static LuaMethodFn g_getSkuTramp, g_buttonUpTramp;
static int LuaArgInt(void* L, int i) { return (int)At<double(__cdecl*)(void*, int)>(game::kLuaToNumber)(L, i); }
static void LuaPushNum(void* L, double v) { At<void(__cdecl*)(void*, double)>(game::kLuaPushNumber)(L, v); }

#include "power_discs.inl"

// ================================================================ "My Collection" with a controller
// The screen only accepted the mouse to remove discs and to toggle costumes. Applied to the Lua class, so it works for both
// players; the cursor lives on each instance.
static int __cdecl LuaCollectionButtons(void* L);
static void RegisterControllerUI(void* L);

static const char kLuaCollectionPad[] = R"lua(
local VR = VirtualReader
if VR and not rawget(VR, "__ssmod_pad") then
  VR.__ssmod_pad = true
  local K = KeyMap or require("KeyMap")
  local K_X, K_UP, K_DOWN, K_A = K.DEFAULT_X, K.DPAD_UP_NOREP, K.DPAD_DOWN_NOREP, K.GN_LST_SELECT
  local data = require("VirtualReaderData")
  local partnerDiscQuery = -19
  local function partnerSlot(self)
    if tonumber(Players_NumLocalPlayers()) ~= 2 then return end
    local player = self.InstanceData.playerNum
    if player == 0 or player == 1 then return 1 - player end
  end
  local function partnerCharacter(self, name)
    if not name or partnerSlot(self) == nil then return false end
    local sku = SSMod_PartnerSku(self.InstanceData.playerNum)
    local avatar = sku ~= 0 and data:GetAvatarBySku(sku)
    return avatar and avatar.Gateway == name or false
  end
  local function partnerDisc(self, coin, getter, total)
    local player = partnerSlot(self)
    local id = coin and tonumber(coin.id)
    if player == nil or not id or id == 0 or coin.type == "Bundle" then return false end
    for slot = 0, total - 1 do
      if getter(slot, partnerDiscQuery, player) == id then return true end
    end
    return false
  end
  local function partnerHex(self, name)
    return name and name ~= "" and partnerDisc(self, data:GetHexCoinByName(name), Players_GetHexCoin, 3)
  end
  local function partnerRound(self, name)
    return name and name ~= "" and partnerDisc(self, data:GetRoundCoinByName(name), Players_GetRoundCoin, 4)
  end
  local function sharedHex(self)
    return partnerSlot(self) ~= nil and Players_GetHexCoin(-1, partnerDiscQuery, 1) == 0
  end
  local function partnerHexAt(self, slot)
    return Players_GetHexCoin(slot - 1, partnerDiscQuery, partnerSlot(self)) or 0
  end
  local function applyHex(self)
    local ids = {0, 0, 0}
    for slot = 1, 3 do
      local name = self.selectedHex[slot]
      local coin = name and name ~= "" and data:GetHexCoinByName(name)
      if coin then ids[slot] = coin.id end
    end
    Players_SetHexCoins(self.InstanceData.playerNum, 3, ids[1], ids[2], ids[3])
  end

  local addCoin, removeFromTable = VR.AddCoin, VR.RemoveCoinFromTable
  function VR:AddCoin(name, selection, count)
    if selection ~= self.selectedHex or not sharedHex(self) then return addCoin(self, name, selection, count) end
    local coin = data:GetHexCoinByName(name)
    if not coin or coin.type == "Bundle" then return -1 end
    if self.__ss_loading_hex then
      for slot = 1, 3 do
        if Players_GetHexCoin(slot - 1, self.InstanceData.playerNum) == coin.id then
          selection[slot] = name
          return slot
        end
      end
      return -1
    end
    for slot = 1, 3 do if selection[slot] == name then return -1 end end
    for slot = 1, 3 do
      if selection[slot] == "" and partnerHexAt(self, slot) == 0 then
        selection[slot] = name
        return slot
      end
    end
    Sfx_Play2D("GenericList_Cancel")
    return -1
  end
  function VR:RemoveCoinFromTable(name, selection)
    local removed = removeFromTable(self, name, selection)
    if removed and selection == self.selectedHex and sharedHex(self) then applyHex(self) end
    return removed
  end

  local characterLocked, hexLocked, costumeLocked = VR.CharacterLocked, VR.HexLocked, VR.IsCostumeLocked
  local characterSample, coinCount = VR.IsCharacterSample, VR.GetCoinCount
  local buildHex, buildCharacters = VR.BuildHexList, VR.BuildCharacterList
  function VR:CharacterLocked(name)
    return partnerCharacter(self, name) or characterLocked(self, name)
  end
  function VR:IsCharacterSample(name)
    return (self.__ss_listing_chars or not partnerCharacter(self, name)) and characterSample(self, name)
  end
  function VR:BuildCharacterList()
    self.__ss_listing_chars = true
    local result = buildCharacters(self)
    self.__ss_listing_chars = nil
    return result
  end
  function VR:HexLocked(name)
    return (not self.__ss_listing_hex and partnerHex(self, name)) or hexLocked(self, name)
  end
  function VR:BuildHexList()
    self.__ss_listing_hex = true
    local result = buildHex(self)
    self.__ss_listing_hex = nil
    return result
  end
  function VR:IsCostumeLocked(name)
    return partnerRound(self, name) or costumeLocked(self, name)
  end
  function VR:GetCoinCount(name)
    return partnerRound(self, name) and -1 or coinCount(self, name)
  end
  local lockedCostume = VR.CostumeLockedSelected
  function VR:CostumeLockedSelected(name)
    if partnerRound(self, name) then Sfx_Play2D("GenericList_Cancel"); return end
    return lockedCostume(self, name)
  end
  local depth = 0
  local function setPlala(self, on)
    self:CallFlashFunction("_root.ClearProperties")
    self:CallFlashFunction("_root.AddProperty", "isPlala", on)
    self:CallFlashFunction("_root.PushProperties")
    self:CallFlashFunction("_root.ClearProperties")
  end
  local function plala(self, fn)
    depth = depth + 1
    if depth == 1 then setPlala(self, true) end
    local ok, err = pcall(fn)
    depth = depth - 1
    if depth == 0 then setPlala(self, false) end
    if not ok and SSMod_Log then SSMod_Log("colecao: " .. tostring(err)) end
  end

  local function coins(self)
    if self:IsHexMode() then return self.selectedHex end
    if self:IsRoundMode() then return self.selectedRound end
  end
  local function cur(self) return self.__ss_cur or 0 end
  local stockNext, stockPrev = VR.GetNextCoinIndex, VR.GetPreviousCoinIndex
  local function getNext(self, i)
    if not self:IsHexMode() or partnerSlot(self) == nil then return stockNext(self, i) end
    for slot = i + 1, #self.selectedHex do
      local name = self.selectedHex[slot]
      if name and name ~= "" and not partnerHex(self, name) and
          (not sharedHex(self) or partnerHexAt(self, slot) == 0) then return slot end
    end
    return i
  end
  local function getPrev(self, i)
    if not self:IsHexMode() or partnerSlot(self) == nil then return stockPrev(self, i) end
    local start = i == 0 and #self.selectedHex + 1 or i
    for slot = start - 1, 1, -1 do
      local name = self.selectedHex[slot]
      if name and name ~= "" and not partnerHex(self, name) and
          (not sharedHex(self) or partnerHexAt(self, slot) == 0) then return slot end
    end
    return 0
  end
  function VR:GetNextCoinIndex(i) local r = getNext(self, i); self.__ss_cur = r; return r end
  function VR:GetPreviousCoinIndex(i) local r = getPrev(self, i); self.__ss_cur = r; return r end

  local selectedItem = VR.SelectedItem
  local costumeHint
  function VR:SelectedItem(option)
    if self.__ss_moving then return end
    if cur(self) > 0 then self.__ss_item = option; return end
    selectedItem(self, option)
    if self:IsCharacterMode() and self.__ss_hint ~= self.currentPickedChar then costumeHint(self) end
  end

  local function moveCursor(self, fn)
    local before = cur(self)
    if before == 0 then self.__ss_item = self.curRibbonItem end
    self.__ss_moving = true
    plala(self, function() self:CallFlashFunction(fn) end)
    self.__ss_moving = false
    if cur(self) > 0 then
      self.curRibbonItem = ""
    elseif before > 0 then
      self.curRibbonItem = self.__ss_item
    end
  end
  local function up(self)
    local t = coins(self)
    if t and getNext(self, cur(self)) ~= cur(self) then moveCursor(self, "_root.MoveCursorUp") end
  end
  local function down(self)
    if cur(self) > 0 then moveCursor(self, "_root.MoveCursorDown") end
  end
  local function leaveCursor(self)
    for _ = 1, 4 do if cur(self) > 0 then down(self) end end
  end
  local function removableSlot(self)
    local t = coins(self)
    if not t then return 0 end
    local function canRemove(slot)
      local name = t[slot]
      return name and name ~= "" and (not self:IsHexMode() or
        (not partnerHex(self, name) and (not sharedHex(self) or partnerHexAt(self, slot) == 0)))
    end
    local at = cur(self)
    if at > 0 then return canRemove(at) and at or 0 end
    local last = 0
    for slot = 1, #t do
      if canRemove(slot) then
        if t[slot] == self.curRibbonItem then return slot end
        last = slot
      end
    end
    return last
  end
  local function removeCoin(self, slot)
    slot = slot or removableSlot(self)
    if slot == 0 then return end
    self:RemoveCoin(coins(self)[slot])
    Sfx_Play2D("Toggle_Off")
    if cur(self) > 0 then
      down(self)
      if cur(self) == 0 then up(self) end
    end
  end
  function costumeHint(self)
    self.__ss_hint = self.currentPickedChar
    self:CallFlashFunction("_root.UpdateCostumeState")
    self.__ss_hint_flags = nil
  end
  local function costumeFor(self)
    local char = self.currentPickedChar
    if char == nil or self:CharacterLocked(char) then return end
    local costume = self:GetCostume(char)
    if costume == nil or costume == "" or self:IsCostumeLocked(costume) then return end
    return char
  end
  local function toggleCostume(self)
    local char = costumeFor(self)
    if not char then return end
    local on = not (self.characterHasCostume[char] == true)
    self.currentSelection = char
    self.characterHasCostume[char] = on
    self:CallFlashFunction("_root.GotoAvatar", char, false)
    self.characterHasCostume[char] = on
    self.curRibbonItem = char
    Sfx_Play2D(on and "Toggle_On" or "Toggle_Off")
    costumeHint(self)
  end

  local updateHex, updateRound = VR.UpdateHexCoins, VR.UpdateRoundCoins
  function VR:UpdateRoundCoins(added)
    plala(self, function() updateRound(self, added) end)
  end
  function VR:UpdateHexCoins(added)
    if not sharedHex(self) then return plala(self, function() updateHex(self, added) end) end
    if added then applyHex(self) end
    local slots, first, selected = {}, "", false
    for slot = 1, 3 do
      local name = partnerHexAt(self, slot) == 0 and self.selectedHex[slot] or ""
      slots[slot] = name
      if name ~= "" then
        if first == "" then first = name end
        selected = selected or name == self.curSelectedHexCoin
      end
    end
    if not selected then self.curSelectedHexCoin = first end
    plala(self, function() self:CallFlashFunction("_root.SetHexCoins", table.concat(slots, ",") .. ",", added or false) end)
  end

  local tabChanged = VR.TabChanged
  function VR:TabChanged(option)
    if option ~= self.listMode then leaveCursor(self) end
    tabChanged(self, option)
    self.__ss_hint = nil
  end
  local changeTab = VR.TabChangedHelper
  function VR:TabChangedHelper(difference)
    local buttons = SSMod_CollectionButtons(self.InstanceData.playerNum)
    -- Absorb the Flash movie's original bumper events. The triggers select tabs.
    if buttons < 0 or (buttons % 2 == 0 and buttons < 32) then return changeTab(self, difference) end
  end

  local pick = VR.PickCharacter
  function VR:PickCharacter(option)
    if (self:IsCharacterMode() and partnerCharacter(self, option)) or
        (self:IsHexMode() and partnerHex(self, option)) or
        (self:IsRoundMode() and partnerRound(self, option)) then
      Sfx_Play2D("GenericList_Cancel")
      return
    end
    pick(self, option)
    if self:IsCharacterMode() then costumeHint(self) end
  end

  local stockRemove, selectCoin = VR.RemoveCoin, VR.SetCurrentCoinSelected
  function VR:RemoveCoin(name)
    if self:IsHexMode() and partnerHex(self, name) then return end
    return stockRemove(self, name)
  end
  function VR:SetCurrentCoinSelected(name)
    if self:IsHexMode() and partnerHex(self, name) then return end
    if self:IsHexMode() and sharedHex(self) then
      if not self.switching then
        for slot = 1, 3 do
          if self.selectedHex[slot] == name and name ~= "" and partnerHexAt(self, slot) == 0 then
            self.curSelectedHexCoin = name
            return
          end
        end
      end
      return
    end
    return selectCoin(self, name)
  end


  local movieLoaded = VR.MovieLoaded
  local controllerBeingUsed, onExit, onEnter = VR.GetControllerBeingUsed, VR.onExit, VR.onEnter
  local focusGained, focusLost = VR.FocusGained, VR.FocusLost
  function VR:onEnter(...)
    self.__ss_focused = true
    return onEnter(self, ...)
  end
  function VR:FocusGained(...)
    self.__ss_focused = true
    if focusGained then return focusGained(self, ...) end
  end
  function VR:FocusLost(...)
    self.__ss_focused = false
    if focusLost then return focusLost(self, ...) end
  end
  function VR:GetControllerBeingUsed()
    local player = self.InstanceData.playerNum
    return SSMod_CollectionButtons(player) >= 0 and
      (player == 1 or controllerBeingUsed(self))
  end

  local function filterAvailable(self)
    return not UI_IsPlalaGame() and self:GetCurrentFilter() ~= ""
  end
  local function levelAvailable(self)
    local char = self.currentPickedChar
    return self:IsCharacterMode() and char and self:GetAvailableAvatarData(char) and
      not self:CharacterLocked(char) and (tonumber(data:GetLevelUpSparkCost(char)) or 0) > 0
  end
  local function openChild(self, spec)
    if UI.GetHandleFromName(spec, self.InstanceData.playerNum) ~= UI.INVALID_UI_HANDLE then return end
    local handle = self:AddScreen({screenName = spec, playerNum = self.InstanceData.playerNum})
    if handle and handle ~= UI.INVALID_UI_HANDLE then return handle end
  end
  local moreInfo = VR.MoreInfo
  function VR:MoreInfo(id)
    if self:IsRoundMode() and id and id ~= "" and data:GetRoundCoinByName(id) then
      local handle = openChild(self, "UpSell")
      if handle then self:CallScreenFunction(handle, "SetUpSellItem", id) end
      return
    end
    local installed = coins(self)
    if installed then
      for i = 1, #installed do
        if installed[i] ~= "" and installed[i] == id then return end
      end
    end
    return moreInfo(self, id)
  end

  local function showFilter(self)
    local handle = openChild(self, "VirtualReaderFilterChooser")
    if not handle then return end
    local filters, value = self.CharacterFilters, self.curCharFilter
    if self:IsHexMode() then
      filters, value = self.HexFilters, self.curHexFilter
    elseif UI_IsTOGOOfflineGame() then
      filters = self.CharacterFiltersNoSample
    end
    self:CallScreenFunction(handle, "SetFilterSelectedCallback", "FilterSelected")
    self:CallScreenFunction(handle, "SetParentHandle", self.InstanceData.handle)
    self:CallScreenFunction(handle, "SetList", filters, true)
    self:CallScreenFunction(handle, "SetFilter", value, true)
  end
  local function showLevelUp(self)
    local handle = openChild(self, "UpSell")
    if not handle then return end
    self:CallScreenFunction(handle, "SetCharacterByName", self.currentPickedChar)
    self:CallScreenFunction(handle, "SetIsLevelUp")
    self:CallScreenFunction(handle, "SetUpSellItem", "LevelUp")
  end
  local function newPress(buttons, previous, bit)
    return buttons % (bit * 2) >= bit and previous % (bit * 2) < bit
  end

  local function updateHints(self, flags, slot, filter)
    self.__ss_hint_tick = (self.__ss_hint_tick or 0) + 1
    if self.__ss_hint_tick < 6 and self.__ss_hint_flags == flags and self.__ss_hint_slot == slot then return end
    self.__ss_hint_tick, self.__ss_hint_flags, self.__ss_hint_slot = 0, flags, slot
    local title = ""
    if filter then
      local key = self:IsHexMode() and "Hex_Filter" or "Character_Filter"
      title = Translator_TranslateString(key, true, self.InstanceData.playerNum) or key
    end
    if flags ~= 0 then self:CallFlashFunction("_root.SSModSetCollectionHints", flags, slot, title) end
    local partner = partnerSlot(self)
    if partner ~= nil and self:IsRoundMode() then
      for slot = 0, 3 do
        local id = Players_GetRoundCoin(slot, partnerDiscQuery, partner)
        if id and id ~= 0 then
          for _, coin in ipairs(data.SourceRoundData) do
            if tonumber(coin.id) == id then
              self:CallFlashFunction("_root.SSModSetCollectionDiscLock", coin.displayName)
              break
            end
          end
        end
      end
    end
  end

  function VR:SSModPollCollectionPad()
    local player = self.InstanceData.playerNum
    local buttons = SSMod_CollectionButtons(player)
    local previous = self.__ss_buttons or buttons
    self.__ss_buttons = buttons
    if self.__ss_focused == false or self.switching or self.isPurchaseSparkRibbonOpen or
        UI.GetHandleFromName("VirtualReaderFilterChooser", player) ~= UI.INVALID_UI_HANDLE or
        UI.GetHandleFromName("UpSell", player) ~= UI.INVALID_UI_HANDLE then
      return
    end
    if previous < 0 then previous = buttons end
    local pad = buttons >= 0 and (self:GetControllerBeingUsed() or buttons > 0 and buttons ~= previous)
    if pad ~= self.__ss_gamepad_labels then
      if not pad and self.__ss_gamepad_labels then
        self:CallFlashFunction("_root.SSModSetCollectionHints", 0, 0, "")
        self:CallFlashFunction("_root.UpdateFilter")
        self:CallFlashFunction("_root.UpdateCostumeState")
      end
      self.__ss_gamepad_labels = pad
      self:CallFlashFunction("_root.SetGamepadLabels", pad)
      if pad and self:IsCharacterMode() then costumeHint(self) end
    end
    if not pad then updateHints(self, 0, 0); return end
    local filter, level = filterAvailable(self), levelAvailable(self)
    local costume = self:IsCharacterMode() and costumeFor(self)
    local slot = removableSlot(self)
    local info = slot > 0 and self:IsRoundMode() and self.selectedRound[slot]
    local flags = 16 + (filter and 1 or 0) + (level and 2 or 0) + (costume and 4 or 0) + (info and 32 or 0)
    updateHints(self, flags, slot, filter)
    if filter and newPress(buttons, previous, 1) then
      showFilter(self)
    elseif (level or info) and newPress(buttons, previous, 8) then
      if level then showLevelUp(self) else self:MoreInfo(info) end
    elseif newPress(buttons, previous, 16) then
      if costume then toggleCostume(self) elseif slot > 0 then removeCoin(self, slot) end
    else
      local left = newPress(buttons, previous, 2)
      local right = newPress(buttons, previous, 4)
      if left ~= right then changeTab(self, left and -1 or 1) end
    end
  end

  function VR:MovieLoaded(s)
    if sharedHex(self) then
      self.selectedHex = {"", "", ""}
      self.curSelectedHexCoin = ""
      self.__ss_loading_hex = true
    end
    movieLoaded(self, s)
    self.__ss_loading_hex = nil
    self:AppendActionMap("DEFAULT_X,DPAD_UP_NOREP,DPAD_DOWN_NOREP")
    self:SSModPollCollectionPad()
    if not self.__ss_labels_timer then
      self.__ss_labels_timer = self:ScheduleTimer("OS_REPEAT", 1 / 60, "SSModPollCollectionPad")
    end
    if SSMod_Log then SSMod_Log("colecao: controle ativo (jogador " .. tostring(self.InstanceData.playerNum) .. ")") end
  end

  function VR:onExit()
    if self.__ss_labels_timer then
      self:RemoveTimer(self.__ss_labels_timer)
      self.__ss_labels_timer = nil
    end
    self.__ss_gamepad_labels = nil
    self.__ss_buttons = nil
    return onExit(self)
  end

  local keyDown = VR.onKeyDown
  function VR:onKeyDown(key)
    if key == K_UP or key == K_DOWN then
      if self.isPurchaseSparkRibbonOpen then return end
      if self:IsCharacterMode() then return
      elseif key == K_UP then
        up(self)
      else
        down(self)
      end
      return
    end
    keyDown(self, key)
  end

  local normalKey = VR.NormalOnKeyDown
  function VR:NormalOnKeyDown(key)
    if key == K_X then
      if SSMod_CollectionButtons(self.InstanceData.playerNum) < 0 or not self:GetControllerBeingUsed() then
        if self:IsCharacterMode() then toggleCostume(self) else removeCoin(self) end
      end
    elseif key ~= K_UP and key ~= K_DOWN and (key ~= K_A or cur(self) == 0) then
      normalKey(self, key)
    end
  end
end
)lua";

static void InstallCollectionPad(void* L) {
    auto settop = At<void(__cdecl*)(void*, int)>(game::kLuaSetTop);
    int top = At<int(__cdecl*)(void*)>(game::kLuaGetTop)(L);
    RegisterControllerUI(L);
    int r = At<int(__cdecl*)(void*, const char*, size_t, const char*)>(game::kLuaLoadBuffer)
        (L, kLuaCollectionPad, sizeof kLuaCollectionPad - 1, "=splitscreen_mod_colecao");
    if (r == 0) r = At<int(__cdecl*)(void*, int, int, int)>(game::kLuaPCall)(L, 0, 0, 0);
    if (r != 0) {
        const char* e = At<const char*(__cdecl*)(void*, int, size_t*)>(game::kLuaToLString)(L, -1, nullptr);
        Log("Lua[colecao] ERRO %d: %s", r, e ? e : "?");
    }
    settop(L, top);
}

// First call the screen makes when it opens. Without this, P2's collection opened with P1's character selected.
static int __fastcall HookGetCurAvatarSku(void* ctx, void* edx, void* L) {
    InstallCollectionPad(L);
    if (CallerPlayer(L, true) != 1) return g_getSkuTramp(ctx, edx, L);
    LuaPushNum(L, (double)(g_p2Tag ? g_p2Tag : g_p2LastTag));
    return 1;
}

// Last time each controller pressed A, for when the screen cannot tell the player.
static DWORD g_lastA[4];
static bool P2PressedALast() {
    void* drv = InputDriver();
    if (!drv) return false;
    int* t = (int*)((uint8_t*)drv + 0x448);
    int d1 = t[0], d2 = t[1];
    if (d2 < 0 || d2 > 3 || !g_lastA[d2] || GetTickCount() - g_lastA[d2] > 600) return false;
    return d1 < 0 || d1 > 3 || (int)(g_lastA[d2] - g_lastA[d1]) > 0;
}

// Confirming a popup queues an extra A on the first local player's controller, even if P2 confirmed it. Drop it.
static int __fastcall HookToyboxButtonUp(void* ctx, void* edx, void* L) {
    const char* name = At<const char*(__cdecl*)(void*, int, size_t*)>(game::kLuaToLString)(L, 1, nullptr);
    if (name && !strcmp(name, "QUEUE_CB_X") && !editor::OwnsView()) {
        int p = CallerPlayer(L);
        if (p == 1 || (p != 0 && P2PressedALast())) {
            Log("popup confirmado pelo P2 (jogador=%d): 'A' extra no controle do P1 descartado", p);
            return 0;
        }
        Log("popup confirmado pelo P1 (jogador=%d): 'A' extra mantido", p);
    }
    return g_buttonUpTramp(ctx, edx, L);
}

// Generic inline hook: checks n bytes (where mask is set) and moves `steal` position-independent bytes to a trampoline.
static void* HookInline(uint32_t va, void* hook, const char* name, const uint8_t* expect, const uint8_t* mask, int n, int steal) {
    uint8_t* p = At<uint8_t*>(va);
    bool same = Readable(p, n);
    for (int i = 0; same && i < n; ++i) if (mask[i] && p[i] != expect[i]) same = false;
    if (!same) { Log("SKIP %s: bytes diferentes", name); return nullptr; }
    uint8_t* tr = (uint8_t*)VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!tr) return nullptr;
    memcpy(tr, p, steal);
    tr[steal] = 0xE9; *(int32_t*)(tr + steal + 1) = (int32_t)((p + steal) - (tr + steal + 5));
    DWORD prot;
    if (!VirtualProtect(p, steal, PAGE_EXECUTE_READWRITE, &prot)) {
        VirtualFree(tr, 0, MEM_RELEASE);
        return nullptr;
    }
    p[0] = 0xE9; *(int32_t*)(p + 1) = (int32_t)((uint8_t*)hook - (p + 5));
    for (int i = 5; i < steal; ++i) p[i] = 0x90;
    VirtualProtect(p, steal, prot, &prot);
    FlushInstructionCache(GetCurrentProcess(), p, steal);
    Log("hook %s ok", name);
    return tr;
}

// ================================================================ P2's power disc meter
// The game gives the text and the count P1's position, so P2's text went off the screen. Mirror both around the disc.
struct GfxValue {
    void*    list[2];
    void*    iface;
    uint32_t type;
    union { double num; int32_t i; void* data; };
    uint32_t aux[2];
};
static_assert(sizeof(GfxValue) == 0x20, "layout do GFx::Value");
static bool GfxIsDisplay(const GfxValue& v) { return (v.type & 0x8f) == 10; }
static bool GfxGet(const GfxValue& o, const char* name, GfxValue* out) {
    memset(out, 0, sizeof *out);
    if (!o.iface || (o.type & 0x8f) < 8) return false;
    return At<bool(__fastcall*)(void*, void*, void*, const char*, GfxValue*, int)>(game::kGfxGetMember)
        (o.iface, nullptr, o.data, name, out, GfxIsDisplay(o));
}
static void GfxFree(GfxValue* v) {
    if (v->type & 0x40) At<void(__fastcall*)(void*, void*, GfxValue*, void*)>(game::kGfxRelease)(v->iface, nullptr, v, v->data);
    v->iface = nullptr; v->type = 0;
}
static bool GfxSetX(const GfxValue& o, double x) {
    if (!o.iface || !GfxIsDisplay(o)) return false;
    GfxValue v; memset(&v, 0, sizeof v); v.type = 5; v.num = x;
    return At<bool(__fastcall*)(void*, void*, void*, const char*, const GfxValue*, int)>(game::kGfxSetMember)
        (o.iface, nullptr, o.data, "x", &v, 1);
}
// 0 if it cannot be read.
static double GfxTextWidth(const GfxValue& clip) {
    GfxValue tf, w; double r = 0;
    if (GfxGet(clip, "textField", &tf)) {
        if (GfxGet(tf, "textWidth", &w)) {
            uint32_t t = w.type & 0x8f;
            r = t == 5 ? w.num : (t == 3 || t == 4) ? (double)w.i : 0;
        }
        GfxFree(&w);
    }
    GfxFree(&tf);
    return r;
}
static void MirrorP2DiscMeter(void* screen) {
    if (!Readable((uint8_t*)screen + game::kScreenMovie, 8)) return;
    GfxValue* root = *(GfxValue**)((uint8_t*)screen + game::kScreenClip);
    if (*(void**)((uint8_t*)screen + game::kScreenMovie) || !Readable(root, sizeof *root)) return;
    static const char* const discs[] = { "d0", "d1", "d2" };
    static int logged = 0;
    for (const char* name : discs) {
        GfxValue d, prompt, count;
        if (GfxGet(*root, name, &d)) {
            if (GfxGet(d, "buttonPrompt", &prompt)) {
                double w = GfxTextWidth(prompt);
                bool ok = GfxSetX(prompt, -29.0 - w);
                if (w > 0 && logged < 4) { ++logged; Log("medidor do P2: %s texto de %.1f px a esquerda (%s)", name, w, ok ? "ok" : "FALHOU"); }
            }
            GfxFree(&prompt);
            if (GfxGet(d, "consumableCount", &count)) GfxSetX(count, GfxTextWidth(count) - 49.0);
            GfxFree(&count);
        }
        GfxFree(&d);
    }
}
static LuaMethodFn g_callFlashTramp;
static thread_local int g_flashLabelPlayer = -1;
static bool g_playerLabelHooks = false;

static const char* LookupPcLabel(const char* key, int device) {
    auto* debug = At<uint8_t*>(0x1a444f6);
    const auto saved = *debug;
    *debug = 0;
    const auto lookup = At<const char*(__thiscall*)(void*, const char*, int, int)>(0x6d6e30);
    const auto* label = lookup(At<void*>(0x1a44a14), key, 0, device);
    *debug = saved;
    return label;
}

static const char* __cdecl TranslatePlayerLabel(void* scratch, const char* const* key, const char* const* alternative,
                                                 int useAlternative, int player) {
    const int owner = player < 0 ? g_flashLabelPlayer : player;
    int device = editor::LabelDevice(key ? *key : nullptr);
    if (device < 0 && g_p2Wanted && owner == 1) device = 1;
    if (device < 0 && g_p2Wanted && owner == 0 && g_shareSingleGamepad) device = 0;
    if (device < 0 || !key || !*key) {
        return At<const char*(__cdecl*)(void*, const char* const*, const char* const*, int, int)>(0x8225a0)
            (scratch, key, alternative, useAlternative, player);
    }
    if (static_cast<uint8_t>(useAlternative)) LookupPcLabel(*alternative, device);
    return LookupPcLabel(*key, device);
}

#include "controller_movie.inl"

static int __fastcall HookCallFlash(void* screen, void* edx, void* L) {
    auto string = At<const char*(__cdecl*)(void*, int, size_t*)>(game::kLuaToLString);
    const char* requested = string(L, 2, nullptr);
    if (requested && !strcmp(requested, "_root.SSModSetCollectionHints")) {
        SetCollectionMovieHints(screen, LuaArgInt(L, 3), LuaArgInt(L, 4), string(L, 5, nullptr));
        return 0;
    }
    if (requested && !strcmp(requested, "_root.SSModSetCollectionDiscLock")) {
        SetRoundDiscMovieLock(screen, string(L, 3, nullptr));
        return 0;
    }
    if (requested && !strcmp(requested, "_root.SSModSetRespecHint")) {
        SetRespecMovieHint(screen, LuaArgInt(L, 3) != 0);
        return 0;
    }
    if (requested && !strcmp(requested, "_root.SSModSetHudHint")) {
        SetHudMovieHint(screen, string(L, 3, nullptr), string(L, 4, nullptr), string(L, 5, nullptr));
        return 0;
    }
    if (!g_p2Wanted || !requested || strncmp(requested, "_root.", 6)) return g_callFlashTramp(screen, edx, L);
    const char* fn = requested + 6;
    const bool discMeter = !strcmp(fn, "UpdateMeters") || !strcmp(fn, "HideText") || !strcmp(fn, "UpdateCoinText");
    if (!discMeter && strcmp(fn, "ShowText") && strcmp(fn, "InitUpSell")) return g_callFlashTramp(screen, edx, L);

    const int player = CallerPlayer(L);
    const int previous = g_flashLabelPlayer;
    g_flashLabelPlayer = player;
    int results = g_callFlashTramp(screen, edx, L);
    g_flashLabelPlayer = previous;
    if (discMeter && player == 1) {
        void* gp = GamePlayers();
        if (gp && ((uint8_t*)gp)[0xec]) {
            if (g_playerLabelHooks) SetP2DiscMeterGlyphs(screen);
            MirrorP2DiscMeter(screen);
        }
    }
    return results;
}

static void InstallPerPlayerHooks() {
    static const uint8_t all[13] = { 1,1,1,1,1,1,1,1,1,1,1,1,1 };
    static const uint8_t setB[13] = { 0x6a,0xff, 0x68,0,0,0,0, 0x64,0xa1,0,0,0,0 };
    static const uint8_t setM[13] = { 1,1, 1,0,0,0,0, 1,1,1,1,1,1 };
    static const uint8_t skuB[8] = { 0x51, 0x8b,0x41,0x2c, 0xdb,0x41,0x2c, 0x56 };
    g_callFlashTramp = (LuaMethodFn)HookInline(game::kCallFlash, (void*)&HookCallFlash, "CallFlashFunction", setB, setM, 13, 7);
    g_getSkuTramp   = (LuaMethodFn)HookInline(game::kGetCurAvatarSku, (void*)&HookGetCurAvatarSku, "GetCurrentAvatarSku", skuB, all, 8, 7);
    g_buttonUpTramp = (LuaMethodFn)HookSEHPrologue(game::kToyboxButtonUp, (void*)&HookToyboxButtonUp, "ToyboxButtonUp");
}

static void InstallLockHook() {
    g_lockTramp = (LockGetStateFn)HookSEHPrologue(game::kLockGetState, (void*)&HookLockGetState, "LockGetState");
    g_vrChangeTramp = (VRChangeAvatarFn)HookSEHPrologue(game::kVRChangeAvatar, (void*)&HookVRChangeAvatar, "VRChangeAvatar");
}

static void SetProfileCtrlP2(int ctrl);

// ================================================================ P2 joins
// Fills the player entry the way the game does for a local player.
static void CreateP2(int preferDev) {
    void* gp = GamePlayers();
    if (!gp) { Log("F5: GamePlayers nulo"); return; }
    uint8_t* g = (uint8_t*)gp;
    uint8_t* e0 = *(uint8_t**)(g + 0xe8);
    uint8_t* e1 = e0 + 0x48;
    if (!Readable(e0, 0x90)) { Log("F5: entradas ilegiveis"); return; }
    if (*(int*)(e1 + 0xc) != 0) { Log("F5: slot 1 ja ocupado (estado %d)", *(int*)(e1 + 0xc)); return; }
    int dev = preferDev >= 1 ? preferDev : PickP2Device();
    if (dev >= 0) { AssignP2Device(dev); SetProfileCtrlP2(dev); }
    else Log("F5/auto: nenhum controle livre conectado (2..4) — P2 sera criado sem controle");
    DumpPlayers("antes F5");
    *(int*)(e1 + 0x10) = *(int*)(e0 + 0x10);
    *(int*)(e1 + 0x0c) = 1;
    At<void*(__fastcall*)(void*, void*, void*)>(game::kStringAssign)(e1 + 0x14, nullptr, e0 + 0x14);
    *(int*)(g + 0x9c) += 1;
    *(int*)(g + 0x98) += 1;
    Log("F5: chamando CreatePlayer(0, 1, '%s')", StrOf(e1 + 0x14));
    At<CreatePlayerFn>(game::kCreatePlayer)(gp, nullptr, 0, 1, e1 + 0x14);
    At<void(__fastcall*)(void*, void*)>(game::kRefreshPlayers)(gp, nullptr);
    DumpPlayers("depois F5");
}

// Mid-level join, in the same order the game uses when loading: player, view, avatar, figure.
static void JoinP2Midgame(int pad) {
    void* gp = GamePlayers();
    if (!gp) return;
    uint8_t* e1 = *(uint8_t**)((uint8_t*)gp + 0xe8) + 0x48;
    if (!Readable(e1, 0x48)) return;
    if (*(int*)(e1 + 0xc) != 0) { Log("START P2: P2 ja esta no jogo"); return; }
    Log("===== START P2 (controle %d): entrando no meio da fase =====", pad);
    CreateP2(pad);
    if (*(int*)(e1 + 0xc) != 1) { Log("START P2: CreateP2 falhou"); return; }
    At<void(__fastcall*)(void*, void*, int, int)>(game::kCreateLocalView)(gp, nullptr, 1, 1);
    DumpPlayers("depois CreateLocalView(1,1)");
    g_p2Wanted = true; g_p2Device = pad;
    At<void(__fastcall*)(void*, void*, int)>(game::kSpawnPlayer)(gp, nullptr, 1);
    DumpPlayers("depois SpawnPlayer(1)");
    g_autoTries = 0;
    if (g_p2LastTag) { Log("START P2: volta com o ultimo boneco dele (%08x)", g_p2LastTag); P2SetFigure(g_p2LastTag, true); }
    else Log("START P2: ainda sem boneco -> o aviso do jogo deixa ele escolher");
    Flash(D3DCOLOR_XRGB(255, 255, 255));
}

// ================================================================ experiments
static void UnlockP2() {
    void* gp = GamePlayers();
    if (!gp) { Log("F6: GamePlayers nulo"); return; }
    DumpPlayers("antes F6");
    At<ThisBool>(game::kSetForceSingle)(gp, nullptr, 0);
    At<ThisBool>(game::kSetLateJoinSpec)(gp, nullptr, 0);
    int count = At<ThisNoArg>(game::kPlayerCount)(gp, nullptr);
    for (int i = 1; i < count; ++i) At<ThisIntBool>(game::kSetSpectator)(gp, nullptr, i, 0);
    DumpPlayers("depois F6");
}

// ================================================================ XInput proxy
using GetStateFn = decltype(&XInputGetState);
using SetStateFn = decltype(&XInputSetState);
using GetCapsFn = decltype(&XInputGetCapabilities);
static GetStateFn pGetState; static SetStateFn pSetState; static GetCapsFn pGetCaps;
static volatile LONG g_physicalPad = XUSER_MAX_COUNT;
static INIT_ONCE g_xinputInit = INIT_ONCE_STATIC_INIT;

static DWORD ReadPhysicalGamepad(XINPUT_STATE* state, bool findStart = false) {
    if (!pGetState) return XUSER_MAX_COUNT;
    const DWORD previous = InterlockedCompareExchange(&g_physicalPad, 0, 0);
    findStart = findStart && !g_p2Wanted;
    DWORD selected = XUSER_MAX_COUNT;
    if (previous < XUSER_MAX_COUNT && pGetState(previous, state) == ERROR_SUCCESS) {
        if (!findStart || (state->Gamepad.wButtons & XINPUT_GAMEPAD_START)) return previous;
        selected = previous;
    }
    for (DWORD candidate = 0; candidate < XUSER_MAX_COUNT; ++candidate) {
        XINPUT_STATE sample;
        if (candidate == previous || pGetState(candidate, &sample) != ERROR_SUCCESS) continue;
        const bool start = (sample.Gamepad.wButtons & XINPUT_GAMEPAD_START) != 0;
        if (start || selected == XUSER_MAX_COUNT) {
            *state = sample;
            selected = candidate;
        }
        if (start || !findStart) break;
    }
    InterlockedExchange(&g_physicalPad, selected);
    if (selected != previous && selected < XUSER_MAX_COUNT) Log("P2: indice XInput %lu reservado", selected);
    return selected;
}

static DWORD ReadGamepad(DWORD idx, XINPUT_STATE* state, bool findStart = false) {
    if (!g_shareSingleGamepad) return pGetState ? pGetState(idx, state) : ERROR_DEVICE_NOT_CONNECTED;
    if (idx >= XUSER_MAX_COUNT || !state) return ERROR_BAD_ARGUMENTS;
    if (idx > kP2Gamepad || ReadPhysicalGamepad(state, findStart) == XUSER_MAX_COUNT) return ERROR_DEVICE_NOT_CONNECTED;
    return ERROR_SUCCESS;
}

struct P2GamepadDevice {
    uint8_t* driver;
    uint8_t** location;
    uint8_t* pad;
};

static bool IsP2Gamepad(const uint8_t* pad) {
    return *reinterpret_cast<const uint32_t*>(pad) == game::kGamepadDeviceVtbl + g_delta &&
           *reinterpret_cast<const DWORD*>(pad + 0x280) == kP2Gamepad;
}

static P2GamepadDevice FindP2Gamepad() {
    static thread_local P2GamepadDevice cached{};
    auto* driver = static_cast<uint8_t*>(InputDriver());
    // The live game driver owns the pad while it is in its device table.
    if (cached.location && driver == cached.driver &&
        *cached.location == cached.pad && IsP2Gamepad(cached.pad)) return cached;

    cached = {};
    if (!driver) return cached;
    auto** devices = reinterpret_cast<uint8_t**>(driver + 0x41c);
    for (int i = 0; i < 11; ++i) {
        auto* pad = devices[i];
        if (Readable(pad, 0x284) && IsP2Gamepad(pad)) {
            cached = {driver, &devices[i], pad};
            break;
        }
    }
    return cached;
}

static void SeparateP2Gamepad() {
    const auto device = FindP2Gamepad();
    if (!device.pad) return;
    static thread_local uint8_t* checkedKeyboard;
    auto* keyboard = *reinterpret_cast<uint8_t**>(device.driver + 0x410);
    if (!keyboard || (keyboard != checkedKeyboard && !Readable(keyboard, 0x244)) ||
        *reinterpret_cast<uint32_t*>(keyboard) != game::kKeyboardDeviceVtbl + g_delta) {
        checkedKeyboard = nullptr;
        return;
    }
    checkedKeyboard = keyboard;
    // The PC input driver links its keyboard/mouse device to each XInput device.
    auto& padFallback = *reinterpret_cast<uint8_t**>(device.pad + 0x240);
    auto& keyboardFallback = *reinterpret_cast<uint8_t**>(keyboard + 0x240);
    if (padFallback == keyboard) padFallback = nullptr;
    if (keyboardFallback == device.pad) keyboardFallback = nullptr;
}

// The PC build can read global keyboard/mouse state during each avatar's update,
// even when the avatar's controller mapper points to the reserved gamepad.
static thread_local bool g_filterAvatarKeyboard = false;
static thread_local bool g_keyboardMovement = false;

static bool IsP2AvatarInput(const void* input) {
    if (!g_p2Wanted || !input) return false;
    const uint32_t avatar = *static_cast<const uint32_t*>(input);
    if (!avatar) return false;

    const auto roster = ReadPlayerRoster();
    return roster.entries && avatar == *reinterpret_cast<uint32_t*>(roster.entries + 0x48 + 0x40);
}

static void __fastcall UpdateAvatarInput(void* input, void*, float elapsed) {
    const bool previous = g_filterAvatarKeyboard;
    g_filterAvatarKeyboard = IsP2AvatarInput(input);
    At<void(__fastcall*)(void*, void*, float)>(game::kAvatarInputUpdate)(input, nullptr, elapsed);
    g_filterAvatarKeyboard = previous;
}

static void __fastcall UpdateKeyboardMovement(void* input, void*) {
    if (!g_shareSingleGamepad || (!g_filterAvatarKeyboard && !IsP2AvatarInput(input))) {
        const bool previous = g_keyboardMovement;
        g_keyboardMovement = true;
        At<void(__fastcall*)(void*, void*)>(game::kKeyboardMovement)(input, nullptr);
        g_keyboardMovement = previous;
    }
}

template<uint32_t Original>
static bool __fastcall ReadAvatarKey(void* driver, void*, int key) {
    return !g_filterAvatarKeyboard && At<bool(__fastcall*)(void*, void*, int)>(Original)(driver, nullptr, key);
}

struct InputWatchResult { uint8_t active; uint8_t padding[3]; float value; };
struct InputWatchMapper { int player; void* device; };

static bool P2InputWatch(const InputWatchMapper* mapper) {
    return g_filterAvatarKeyboard || (g_p2Wanted && mapper && mapper->player == 1);
}

template<uint32_t Original, bool NeutralActive>
static InputWatchResult* __fastcall WatchDesktopInput(void* watch, void*, InputWatchResult* out, float elapsed,
                                                       const InputWatchMapper* mapper) {
    if (P2InputWatch(mapper)) {
        out->active = NeutralActive;
        out->value = 0;
        return out;
    }
    return At<InputWatchResult*(__fastcall*)(void*, void*, InputWatchResult*, float, const InputWatchMapper*)>(Original)
        (watch, nullptr, out, elapsed, mapper);
}

template<uint32_t Original, bool NeutralActive>
static InputWatchResult* __fastcall WatchGamepadInput(void* watch, void*, InputWatchResult* out, float elapsed,
                                                       const InputWatchMapper* mapper) {
    auto original = At<InputWatchResult*(__fastcall*)(void*, void*, InputWatchResult*, float, const InputWatchMapper*)>(Original);
    if (!P2InputWatch(mapper)) return original(watch, nullptr, out, elapsed, mapper);
    // Some action watchers cache their mapper's device before the second player joins.
    const InputWatchMapper p2{1, FindP2Gamepad().pad};
    if (p2.device) return original(watch, nullptr, out, elapsed, &p2);
    out->active = NeutralActive;
    out->value = 0;
    return out;
}

static bool __fastcall SendPlayerMovieInput(void* movie, void*, DWORD event, DWORD value, DWORD targeted, int player, DWORD desktop) {
    if (g_p2Wanted && targeted && player == 1) desktop = 0;
    return At<bool(__fastcall*)(void*, void*, DWORD, DWORD, DWORD, int, DWORD)>(game::kSendMovieInput)
        (movie, nullptr, event, value, targeted, player, desktop);
}

static bool HookInputCall(uint32_t address, uint32_t original, void* hook) {
    auto* call = At<uint8_t*>(address);
    const int32_t expected = static_cast<int32_t>(original - (address + 5));
    if (!Readable(call, 5) || call[0] != 0xe8 || memcmp(call + 1, &expected, sizeof(expected))) return false;
    DWORD protection;
    if (!VirtualProtect(call, 5, PAGE_EXECUTE_READWRITE, &protection)) return false;
    const auto offset = static_cast<int32_t>(reinterpret_cast<uintptr_t>(hook) - reinterpret_cast<uintptr_t>(call + 5));
    memcpy(call + 1, &offset, sizeof(offset));
    VirtualProtect(call, 5, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), call, 5);
    return true;
}

#include "coop_gameplay.inl"
#include "coop_rendering.inl"
#include "coop_screens.inl"

static void InstallP2InputHooks() {
    if (!HookInputCall(game::kKeyboardMoveCall, game::kKeyboardMovement, (void*)&UpdateKeyboardMovement))
        Log("SKIP keyboard movement binding: incompatible call");
    if (!g_shareSingleGamepad) return;
    struct Hook { uint32_t address; uint32_t original; void* replacement; };
    const Hook functions[] = {
        {game::kAvatarInputCall, game::kAvatarInputUpdate, (void*)&UpdateAvatarInput},
        {0x1241aec, game::kSendMovieInput, (void*)&SendPlayerMovieInput},
        {0x1241b19, game::kSendMovieInput, (void*)&SendPlayerMovieInput},
    };
    for (const auto& hook : functions) {
        if (!HookInputCall(hook.address, hook.original, hook.replacement)) Log("SKIP entrada P2: chamada %08x", hook.address);
    }
    const Hook callbacks[] = {
        {game::kInputDriverVtbl + 0x38, 0x4a0580, (void*)&ReadAvatarKey<0x4a0580>},
        {game::kInputDriverVtbl + 0x40, 0x4a05b0, (void*)&ReadAvatarKey<0x4a05b0>},
        {game::kInputDriverVtbl + 0x44, 0x4a1950, (void*)&ReadAvatarKey<0x4a1950>},
        {0x1727000, 0x12dd600, (void*)&WatchDesktopInput<0x12dd600, false>},
        {0x1727010, 0x12dd650, (void*)&WatchDesktopInput<0x12dd650, true>},
        {0x1726fa8, 0x12dd3b0, (void*)&WatchGamepadInput<0x12dd3b0, true>},
        {0x1726fb8, 0x12dd3d0, (void*)&WatchGamepadInput<0x12dd3d0, false>},
        {0x1727060, 0x12dd7a0, (void*)&WatchGamepadInput<0x12dd7a0, true>},
    };
    for (const auto& hook : callbacks) {
        auto location = At<void**>(hook.address);
        if (Readable(location, sizeof(*location)) && *location == At<void*>(hook.original)) {
            PatchPtr(location, hook.replacement);
        } else {
            Log("SKIP entrada P2: callback %08x", hook.address);
        }
    }
}

static bool PadConnected(int d) {
    XINPUT_STATE st;
    return ReadGamepad(static_cast<DWORD>(d), &st) == ERROR_SUCCESS;
}

static bool BindXInput(HMODULE library, const wchar_t* path) {
    if (!library) return false;
    const auto getState = (GetStateFn)GetProcAddress(library, "XInputGetState");
    const auto setState = (SetStateFn)GetProcAddress(library, "XInputSetState");
    const auto getCaps = (GetCapsFn)GetProcAddress(library, "XInputGetCapabilities");
    if (!getState || !setState || !getCaps) {
        FreeLibrary(library);
        return false;
    }
    pGetState = getState;
    pSetState = setState;
    pGetCaps = getCaps;
    Log("XInput real: %ls", path);
    return true;
}

static BOOL CALLBACK LoadRealXInput(PINIT_ONCE, PVOID, PVOID*) {
    constexpr wchar_t xinputDll[] = L"\\xinput9_1_0.dll";
    wchar_t path[MAX_PATH];
#ifdef MOD_DIRECTINPUT_LOADER
    // The game's imports already load the app-local XInput DLL when one is installed.
    const DWORD exeLength = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (exeLength && exeLength < MAX_PATH) {
        wchar_t* name = wcsrchr(path, L'\\');
        if (name && name - path <= MAX_PATH - _countof(xinputDll)) {
            memcpy(name, xinputDll, sizeof(xinputDll));
            HMODULE library = nullptr;
            if (GetModuleHandleExW(0, path, &library) && BindXInput(library, path)) return TRUE;
        }
    }
#endif
    const UINT length = GetSystemDirectoryW(path, MAX_PATH);
    if (length && length <= MAX_PATH - _countof(xinputDll)) {
        memcpy(path + length, xinputDll, sizeof(xinputDll));
        if (BindXInput(LoadLibraryW(path), path)) return TRUE;
    }
    Log("ERRO: nao achei a XInput do sistema");
    return TRUE;
}

static void EnsureXInput() {
    InitOnceExecuteOnce(&g_xinputInit, LoadRealXInput, nullptr, nullptr);
}

static bool ConfigureMod(HINSTANCE mod, wchar_t (&path)[MAX_PATH]) {
    constexpr wchar_t config[] = L"splitscreen_input.ini";
    const DWORD length = GetModuleFileNameW(mod, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return false;
    wchar_t* name = wcsrchr(path, L'\\');
    if (!name || name + 1 - path + _countof(config) > MAX_PATH) return false;
    memcpy(name + 1, config, sizeof(config));
    if (GetPrivateProfileIntW(L"Performance", L"SplitScreenPerformance", 1, path))
        InstallSplitScreenPerformance();
    const UINT oldSetting = GetPrivateProfileIntW(L"Input", L"ReserveGamepadForP2", 0, path);
    g_shareSingleGamepad = GetPrivateProfileIntW(L"Input", L"ShareSingleGamepad", oldSetting, path) != 0;
    if (g_shareSingleGamepad) Log("Entrada: controle XInput no P1 ate a entrada do P2");
    return true;
}

static DWORD GamepadOwnerSlot() {
    return g_p2Wanted ? kP2Gamepad : kP1Gamepad;
}

#include "controller_hints.inl"
#include "settings.inl"
#include "coop_editor.inl"

static bool P1ReadyForGuest() {
    if (!g_levelReady || editor::BlocksJoin()) return false;
    auto* players = static_cast<uint8_t*>(GamePlayers());
    if (!Readable(players, 0xec)) return false;
    auto* slots = *reinterpret_cast<uint8_t**>(players + 0xe8);
    return Readable(slots, 0x90) && *reinterpret_cast<int*>(slots + 0xc) == 1 &&
        *reinterpret_cast<int*>(slots + 0x48 + 0xc) == 0;
}

struct GamepadStartHold {
    static constexpr ULONGLONG holdMs = 1000;
    ULONGLONG since = 0;
    DWORD source = XUSER_MAX_COUNT;
    bool previousDown = false;
    bool waitingForRelease = false;

    bool DeliverStart(DWORD index, bool down, bool mayJoin) {
        if (source != index) {
            source = index;
            since = 0;
            previousDown = false;
            waitingForRelease = false;
        }
        const bool pressed = down && !previousDown;
        previousDown = down;
        if (waitingForRelease) {
            if (!down) waitingForRelease = false;
            return false;
        }
        if (pressed && mayJoin) since = GetTickCount64();
        if (!since) return down;
        if (!mayJoin) {
            since = 0;
            waitingForRelease = down;
            return false;
        }
        if (!down) {
            since = 0;
            return true; // Replay a brief tap to P1 once it is known not to be a join hold.
        }
        const ULONGLONG held = GetTickCount64() - since;
        if (held >= holdMs) {
            since = 0;
            waitingForRelease = true;
            InterlockedExchange((volatile LONG*)&g_p2StartPad, kP2Gamepad);
            Log("P2: START segurado durante %llu ms", held);
        }
        return false;
    }
};

static void RouteSharedGamepad(DWORD idx, XINPUT_STATE* state, DWORD result) {
    static DWORD previousOwner = kP1Gamepad;
    static GamepadStartHold start;
    static XINPUT_STATE published[2]{};
    const DWORD owner = GamepadOwnerSlot();
    const bool connected = result == ERROR_SUCCESS;
    const DWORD source = InterlockedCompareExchange(&g_physicalPad, 0, 0);
    if (owner != previousOwner) {
        previousOwner = owner;
        if (owner == kP2Gamepad) {
            auto* driver = static_cast<uint8_t*>(InputDriver());
            // Return the desktop input mode to P1 while its controller slot is idle.
            if (driver && Readable(driver + 0x488, 1)) driver[0x488] = 0;
        }
        if (!start.waitingForRelease) start.waitingForRelease = start.previousDown;
        if (pSetState && source < XUSER_MAX_COUNT) {
            XINPUT_VIBRATION off{};
            pSetState(source, &off);
        }
        Log("Controle compartilhado: jogador %lu", owner + 1);
    }
    if (!connected) {
        if (idx == owner) start = {};
        return;
    }
    if (idx != owner) {
        state->Gamepad = {};
    } else {
        const bool down = (state->Gamepad.wButtons & XINPUT_GAMEPAD_START) != 0;
        const bool mayJoin = owner == kP1Gamepad && (down || start.since) && P1ReadyForGuest();
        state->Gamepad.wButtons &= ~XINPUT_GAMEPAD_START;
        if (start.DeliverStart(source, down, mayJoin)) state->Gamepad.wButtons |= XINPUT_GAMEPAD_START;
    }
    auto& previous = published[idx];
    if (memcmp(&previous.Gamepad, &state->Gamepad, sizeof(state->Gamepad))) {
        previous.Gamepad = state->Gamepad;
        ++previous.dwPacketNumber;
    }
    state->dwPacketNumber = previous.dwPacketNumber;
}

// Once per frame, on the main thread. Not called on loading screens, when the game does not read controllers.
static void PollHotkeys() {
    static bool prev[256];
    auto edge = [](int vk) {
        bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
        bool pressed = down && !prev[vk];
        prev[vk] = down;
        return pressed && settings::CaptureGroup() < 0;
    };
    if (edge(VK_F11)) { Log("===== MARCA (F11) ====="); DumpPlayers("F11"); Flash(D3DCOLOR_XRGB(0, 220, 0)); }
    if (edge(VK_F9))  { Flash(D3DCOLOR_XRGB(255, 220, 0)); uint32_t t = g_p2LastTag ? g_p2LastTag : g_p1Tag; P2SetFigure(t, true); }
    if (edge(VK_F10)) { Flash(D3DCOLOR_XRGB(255, 120, 0)); P2RemoveFigure(); }
    if (edge(VK_F6))  { Flash(D3DCOLOR_XRGB(0, 120, 255)); UnlockP2(); }
    if (g_p2StartPad >= 1 && !editor::BlocksJoin()) {
        int pad = InterlockedExchange((volatile LONG*)&g_p2StartPad, -1);
        void* gp = GamePlayers(); void* drv = InputDriver();
        typedef int(__fastcall* PlayerForDev)(void*, void*, int);
        int owner = drv ? ((PlayerForDev)InputVf(drv, game::kVfPlayerForDevice))(drv, nullptr, pad) : -1;
        if (gp && g_levelReady && (owner == -1 || owner == 1)) {
            uint8_t* e0 = *(uint8_t**)((uint8_t*)gp + 0xe8);
            if (Readable(e0, 0x90) && *(int*)(e0 + 0xc) == 1 && *(int*)(e0 + 0x48 + 0xc) == 0) {
                editor::SetJoiningGuest(true);
                JoinP2Midgame(pad);
                editor::SetJoiningGuest(false);
            }
        }
    }
    {
        static DWORD lastCheck = 0;
        const DWORD now = GetTickCount();
        if (now - lastCheck > 1000) {
            void* gp = GamePlayers(); void* drv = InputDriver();
            if (gp && drv) {
                lastCheck = now;
                uint8_t* e1 = *(uint8_t**)((uint8_t*)gp + 0xe8) + 0x48;
                int* table = (int*)((uint8_t*)drv + 0x448);
                if (Readable(e1, 0x48) && *(int*)(e1 + 0xc) == 1 && table[1] == -1 && table[0] != -1) {
                    int d = PickP2Device();
                    if (d >= 0) {
                        Log("P2 sem controle -> ligando controle %d ao P2", d);
                        AssignP2Device(d); SetProfileCtrlP2(d);
                        if (*(int*)e1 == -1) *(int*)e1 = d;
                        Flash(D3DCOLOR_XRGB(200, 0, 255));
                    }
                }
            }
        }
    }
    {
        static DWORD lastTry = 0;
        if (g_p2Wanted && g_p2LastTag && g_levelReady && g_autoTries < kMaxAutoTries && GetTickCount() - lastTry > 4000) {
            if (auto* e0 = ReadPlayerRoster().entries) {
                auto* e1 = e0 + 0x48;
                if (*(int*)(e0 + 0xc) == 1 && e0[0x18] == 0 && *(uint32_t*)(e0 + 0x40) &&
                    *(int*)(e1 + 0xc) == 1 && (e1[0x18] == 1 || *(uint32_t*)(e1 + 0x40) == 0 || g_p2Tag == 0)) {
                    lastTry = GetTickCount(); ++g_autoTries;
                    Log("auto-figura %d/%d: P2 sem boneco (espectador=%d avatar=%08x figuraDLL=%08x)", g_autoTries, kMaxAutoTries,
                        e1[0x18], *(uint32_t*)(e1 + 0x40), g_p2Tag);
                    g_autoFigureP2Pending = true;
                }
            }
        }
    }
    if (g_autoFigureP2Pending) {
        g_autoFigureP2Pending = false;
        if (g_p2Wanted && g_p2LastTag) {
            Log("auto-figura: P2 recebe de volta o boneco dele (%08x)", g_p2LastTag);
            P2SetFigure(g_p2LastTag, true);
            Flash(D3DCOLOR_XRGB(255, 220, 0));
        }
    }
    if (!g_shareSingleGamepad && edge(VK_F5) && !editor::BlocksJoin()) {
        Flash(D3DCOLOR_XRGB(255, 255, 255));
        CreateP2();
        g_p2Wanted = true;
    }
    if (edge(VK_F4))  {
        Flash(D3DCOLOR_XRGB(0, 255, 255));
        void* gp = GamePlayers();
        if (gp) {
            uint8_t* e1 = *(uint8_t**)((uint8_t*)gp + 0xe8) + 0x48;
            Log("F4: jogador 1 controle(+00) %d -> 1", *(int*)e1);
            *(int*)e1 = 1;
            DumpPlayers("depois F4");
        }
    }
    if (edge(VK_F7))  { Flash(D3DCOLOR_XRGB(200, 0, 255)); int d = PickP2Device(); Log("F7: atribuir controle %d ao P2", d); if (d >= 0) AssignP2Device(d); }
    if (edge(VK_F8))  { Flash(D3DCOLOR_XRGB(255, 0, 120)); int d = PickP2Device(); if (d < 0) d = 1; SetProfileCtrlP2(d); }
}

extern "C" DWORD WINAPI XInputGetState(DWORD idx, XINPUT_STATE* st) {
    EnsureXInput();
    if (idx == kP1Gamepad) PollHotkeys();
    const DWORD r = ReadGamepad(idx, st, idx == GamepadOwnerSlot());
    if (r == ERROR_SUCCESS && settings::CaptureGroup() >= 0) st->Gamepad = {};
    if (g_shareSingleGamepad && idx <= kP2Gamepad) {
        if (idx == kP2Gamepad && r == ERROR_SUCCESS) SeparateP2Gamepad();
        RouteSharedGamepad(idx, st, r);
    }
    if (settings::action_bindings::padReady)
        settings::action_bindings::RecordPad(idx, r == ERROR_SUCCESS ? &st->Gamepad : nullptr);
    else if (r == ERROR_SUCCESS)
        settings::MapGamepad(idx, st->Gamepad);
    static WORD prevButtons[4]; static bool seen[4];
    if (idx < 4) {
        if (r == ERROR_SUCCESS && !seen[idx]) { seen[idx] = true; Log("controle %lu conectado", idx); }
        if (r == ERROR_SUCCESS) g_padConnectedMask |= 1u << idx; else g_padConnectedMask &= ~(1u << idx);
        WORD b = (r == ERROR_SUCCESS) ? st->Gamepad.wButtons : 0;
        UpdateControllerButtons(idx, r == ERROR_SUCCESS ? &st->Gamepad : nullptr);
        WORD pressed = b & ~prevButtons[idx];
        if (idx > 0 && (pressed & 0x0030)) Log("controle %lu apertou %s", idx, (pressed & 0x10) ? "START" : "BACK");
        if (!g_shareSingleGamepad && idx >= 1 && (pressed & XINPUT_GAMEPAD_START)) {
            g_p2StartPad = static_cast<int>(idx);
        }
        if (pressed & 0x1000) g_lastA[idx] = GetTickCount();
        prevButtons[idx] = b;
    }
    return r;
}
extern "C" DWORD WINAPI XInputSetState(DWORD idx, XINPUT_VIBRATION* vib) {
    EnsureXInput();
    if (g_shareSingleGamepad) {
        if (idx >= XUSER_MAX_COUNT || !vib) return ERROR_BAD_ARGUMENTS;
        if (idx > kP2Gamepad) return ERROR_DEVICE_NOT_CONNECTED;
        XINPUT_STATE state;
        const DWORD physical = ReadPhysicalGamepad(&state);
        if (physical == XUSER_MAX_COUNT) return ERROR_DEVICE_NOT_CONNECTED;
        if (idx != GamepadOwnerSlot()) return ERROR_SUCCESS;
        idx = physical;
    }
    return pSetState ? pSetState(idx, vib) : ERROR_DEVICE_NOT_CONNECTED;
}
extern "C" DWORD WINAPI XInputGetCapabilities(DWORD idx, DWORD flags, XINPUT_CAPABILITIES* caps) {
    EnsureXInput();
    if (g_shareSingleGamepad) {
        if (idx >= XUSER_MAX_COUNT || !caps) return ERROR_BAD_ARGUMENTS;
        if (idx > kP2Gamepad) return ERROR_DEVICE_NOT_CONNECTED;
        XINPUT_STATE state;
        idx = ReadPhysicalGamepad(&state);
        if (idx == XUSER_MAX_COUNT) return ERROR_DEVICE_NOT_CONNECTED;
    }
    return pGetCaps ? pGetCaps(idx, flags, caps) : ERROR_DEVICE_NOT_CONNECTED;
}

#ifdef MOD_DIRECTINPUT_LOADER
using DirectInputCreateFn = HRESULT (WINAPI*)(HINSTANCE, DWORD, REFIID, LPVOID*, IUnknown*);

extern "C" HRESULT WINAPI ModDirectInput8Create(HINSTANCE instance, DWORD version, REFIID iid,
                                                  LPVOID* result, IUnknown* outer) {
    static const auto create = []() -> DirectInputCreateFn {
        constexpr wchar_t systemDll[] = L"\\dinput8.dll";
        wchar_t path[MAX_PATH];
        const UINT length = GetSystemDirectoryW(path, MAX_PATH);
        if (!length || length > MAX_PATH - _countof(systemDll)) return nullptr;
        memcpy(path + length, systemDll, sizeof(systemDll));

        HMODULE library = LoadLibraryW(path);
        if (!library) return nullptr;
        const auto entry = (DirectInputCreateFn)GetProcAddress(library, "DirectInput8Create");
        if (!entry) FreeLibrary(library);
        return entry;
    }();
    return create ? create(instance, version, iid, result, outer) : E_FAIL;
}
#endif

// ================================================================ entry point
BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        InitializeCriticalSection(&g_logLock);
        char path[MAX_PATH];
        GetModuleFileNameA(inst, path, MAX_PATH);
        char* slash = strrchr(path, '\\');
        strcpy(slash ? slash + 1 : path, "splitscreen_mod.log");
        g_log = fopen(path, "a");
        if (g_log) {
            SYSTEMTIME t; GetLocalTime(&t);
            fprintf(g_log, "\n==================== nova sessao %04d-%02d-%02d %02d:%02d:%02d ====================\n",
                    t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
        }
        HMODULE exe = GetModuleHandleA(nullptr);
        g_delta = (uint32_t)(uintptr_t)exe - 0x400000u;
        Log("Split-screen mod v" MOD_VERSION " — exe em %p (delta %08x)", exe, g_delta);
        wchar_t configPath[MAX_PATH];
        const bool haveConfigPath = ConfigureMod(inst, configPath);
        InstallP2InputHooks();
        if (haveConfigPath) settings::Install(configPath);
        HookIAT(exe, "KERNEL32.dll", "GetProcAddress", (void*)&HookGetProcAddress, (void**)&g_realGetProcAddress);
#ifdef MOD_DIRECTINPUT_LOADER
        HookIAT(exe, "XINPUT9_1_0.dll", "XInputGetState", (void*)&XInputGetState, nullptr);
        HookIAT(exe, "XINPUT9_1_0.dll", "XInputSetState", (void*)&XInputSetState, nullptr);
        HookIAT(exe, "XINPUT9_1_0.dll", "XInputGetCapabilities", (void*)&XInputGetCapabilities, nullptr);
#endif
        InstallFlowHooks();
        InstallLuaHooks();
        InstallCreatePlayerHook();
        InstallLockHook();
        InstallPerPlayerHooks();
        power_discs::Install();
        InstallDispatchHook();
        coop::InstallClock();
        coop::InstallCamera();
        InstallCoopScreens();
        editor::Install();
        InstallProgressionHooks();
        InstallGuestFigureProgress();
    }
    return TRUE;
}
