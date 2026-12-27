// Harness driver for src/game/savegame.cpp.
#include "core/inobject.h"
#include "profile/calculateddata.h"
#include <xtl.h>
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "gamemodes/racestats.h"
#include "frontend/menuflow.h"
#include "common/conv.h"
#include "input/options.h"
#include "profile/records.h"
#include "common/pin.h"
#include "render/graphicsmgr.h"

void StartPreSaveCheck();
void StartLoad();
void StopSaveFlow();
void __stdcall LoadGame(int slot, int *loaded);
void ResetSaveFlows();
void CheckSaveFlow();

static void (*volatile g_fp)();
volatile int g_sink;
const void *volatile g_escape;
#define ESC(p) (g_escape = (const void *)(p))

// xapilib: standard conventions, escape the pointers.
HANDLE WINAPI XCalculateSignatureBegin(DWORD f) { g_fp(); return (HANDLE)(g_sink + f); }
DWORD WINAPI XCalculateSignatureUpdate(HANDLE h, const BYTE *p, ULONG n) { ESC(p); g_fp(); return (DWORD)h + n; }
DWORD WINAPI XCalculateSignatureEnd(HANDLE h, PVOID s) { ESC(s); g_fp(); *(BYTE *)s = (BYTE)h; return 0; }
HANDLE (WINAPI *volatile g_pinB)(DWORD) = XCalculateSignatureBegin;
DWORD (WINAPI *volatile g_pinU)(HANDLE, const BYTE *, ULONG) = XCalculateSignatureUpdate;
DWORD (WINAPI *volatile g_pinE)(HANDLE, PVOID) = XCalculateSignatureEnd;

extern CSaveGame g_saveGame;
extern SGameProgress g_progress;
SProfileRecord *g_profile;             // 0x44CFBC
CMemCardSlaveView g_memCardSlave;
CStateMachine  g_memCardMaster;
extern const CStateEntry g_memCardMasterStates[6] = {         // q15x: src/gamemodes/saveflow.cpp defines it (0x3850A8)
    { 0x93CB4D00AA95607Fui64, 24 }, { 0x93CB4D00D778FCEFui64, 48 }, { 0x93CB4D00E7330B63ui64, 80 },
    { 0x93CB4D00BE87CA23ui64, 104 }, { 0x93CB4D008244256Fui64, 136 }, { 0x0000000000000000ui64, 0 },
};
extern const CStateEntry g_memCardSlaveStates[7] = {       // q13x: src/profile/profiles.cpp defines it (0x384F68)
    { 0x93D12267889D607Fui64, 24 }, { 0x93D12267661960F7ui64, 48 }, { 0x93D1226773392A6Fui64, 80 },
    { 0x93D12267C53B0B63ui64, 112 }, { 0x93D122679C8FCA23ui64, 144 }, { 0x93D1226778721623ui64, 176 },
    { 0x0000000000000000ui64, 0 },
};
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
extern int g_loadRetry;  // g_saveLoadPending: defined in src/game/savegame.cpp (tools/datadefs.py)  // g_saveLoadResult: defined in src/game/savegame.cpp (tools/datadefs.py)
#include "common/soundmgrstorage.h"     // g_soundMgr 0x0040B310
// Its virtuals (the object needs the vtable); not called here.
void CSoundMgr::PauseAll() {}
void CSoundMgr::UnpauseAll() {}
bool CSoundMgr::IsPaused() { return false; }
void CSoundMgr::LoadEffects() {}
void CSoundMgr::DisableEffects() {}
int g_loadedSlot;

struct SRecordHead { char data[0x162]; };
#define g_recordsShown IN_OBJECT(g_profileCopyB, 0, SRecordHead *)  // 0x0044D4B8
// profile/profile: ResetProfile 0x1B5C0 (record=EBX), ApplyProfile 0x1BE60 (record=EAX, EBX saved),
// Stamp 0x1BD50 (this=ESI).
static SProfileRecord *volatile g_rec;
struct SBig1 { int d[0x9E]; };
SBig1 g_big1a, g_big1b;
bool ResetProfile(SProfileRecord *record)
{
    g_rec = record;
    g_fp();
    g_big1b = g_big1a;
    ApplyProfile(record);
    *(SRecordHead *)&g_calculatedData = g_recordsShown;
    g_rec = record;
    return true;
}
void ApplyProfile(SProfileRecord *record)
{
    g_rec = record;
    g_fp();
}
void SProfileRecord::Stamp()
{
    g_fp();
    empty = false;
    timestamp = g_sink;
}
// 0x20860 (options=EDI; ESI is its own)
volatile int g_s2, g_s3;
void CGameOptions::ApplySound()
{
    const SGameOptions *options = (const SGameOptions *)this;
    int a = g_s2;
    g_fp();
    g_sink = a + options->screenX;
    g_sink = a + options->screenY;
}
// 0x135350 (audio=EAX, options=EBX; ESI/EDI are its own)
void CSoundMgr::ApplyOptions(const CGameOptions *gameOptions)
{
    const char *audio = (const char *)this;
    const SGameOptions *options = (const SGameOptions *)gameOptions;
    int a = g_s2;
    int b = g_s3 + audio[0];
    g_fp();
    g_sink = a + options->screenX + b;
    g_sink = a + options->screenY + b;
}
// 0x1F6F0: both on the stack, ret 8.
void __stdcall MergeRecords(SRecords *saved, const SRecords *live)
{
    CONV_STACK(saved);
    CONV_STACK(live);
    g_fp();
    g_sink = ((const unsigned *)saved)[0] + ((const unsigned *)live)[1];
}
// 0x22EF0/0x22660: thiscall, ret 0xC.
void CB3MemCardMasterFSM::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    g_fp();
    m_context = context; m_table = table; m_clock = clock;
}
void CB3MemCardSlaveFSM::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    g_fp();
    m_context = context + 1; m_table = table; m_clock = clock;
}
typedef void (CMemCardMasterView::*PFN_SF)(int, const CStateEntry *, CStateClock *);
PIN_METHOD(CMemCardMasterView, InitFlow, PFN_SF);
typedef void (CMemCardSlaveView::*PFN_SFM)(int, const CStateEntry *, CStateClock *);
PIN_METHOD(CMemCardSlaveView, InitFlow, PFN_SFM);

// 0x1B4CF0 (this=ECX, mode=EAX; ret 4): `this` goes straight to a pinned thiscall.
volatile int g_pollMode;
int CSaveDevice::Poll(int mode, DWORD *outSize)
{
    CONV_STACK(outSize);
    g_pollMode = mode;
    Close();
    return g_sink;
}
BOOL CSaveDevice::Close() { g_fp(); return m_state; }
typedef BOOL (CSaveDevice::*PFN_Close)();
PIN_METHOD(CSaveDevice, Close, PFN_Close);

CSaveJob g_job;

extern "C" __declspec(dllexport) void HarnessEntry(int slot, const unsigned short *name, int x)
{
    // 0x7504a: mov eax,0x567170; call; cmp eax / cmp edx
#pragma inline_depth(0)
    if (CurrentStateId(&g_menuFlow) == 0x94413FC15F5A6380ui64)
        g_sink = 1;
#pragma inline_depth()
    g_saveGame.Load(g_sink);                    // 0x221d7
    if (g_saveGame.Validate(slot) == 2)         // 0x22480
        g_sink = 2;
    StartPreSaveCheck();
    StartLoad();
    StopSaveFlow();
    g_job.Init();
    g_job.Start(name, x, slot);
    LoadGame(2, &g_loadedSlot);                 // 0x7e34d: mov esi,2; push 0x44caa8
    ResetSaveFlows();
    CheckSaveFlow();
}
