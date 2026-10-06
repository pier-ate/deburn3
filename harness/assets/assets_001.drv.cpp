// Harness driver for src/assets/assets_001.cpp (main).
#include <float.h>
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "game/raceobj.h"
#include "audio/soundmgr.h"

static void (*volatile g_entryFp)();
volatile int g_entrySink;

CRaceObj g_race;
CSoundMgr g_soundMgr;
int g_heapSize360A00, g_heapSize3609FC, g_3F9CD4;
bool g_loadingFrameDrawn;
void *g_rwCamera;

struct CGameObjStartup
{
    void Init();
    bool LoadStep();
    void Update();
    void Shutdown();
};
struct CNetSessionShutdown
{
    int m_pad[4];
    void Shutdown();
};
CNetSessionShutdown g_netSessionShutdown;
void *volatile harness_escape_entry[] = {&g_race, &g_soundMgr, &g_netSessionShutdown, &g_heapSize360A00,
    &g_heapSize3609FC, &g_3F9CD4, &g_loadingFrameDrawn, &g_rwCamera};

// CRT / RenderWare: cdecl, outside LTCG.
extern "C" unsigned int __cdecl _controlfp(unsigned int v, unsigned int mask) { g_entrySink = v + mask; g_entryFp(); return v; }
extern "C" int RwCameraShowRaster(void *camera, void *dev, unsigned int flags) { g_entrySink = (int)camera + (int)dev + flags; g_entryFp(); return 1; }
PIN_FUNC(_controlfp);
PIN_FUNC(RwCameraShowRaster);

// 0x2F650: float on the stack, ret 4.
void __stdcall RenderLoadingFrame(float t) { ALIGN_NEED(); g_entrySink = (int)t; g_entryFp(); }
PIN_FUNC(RenderLoadingFrame);

void UnregisterScoreTuning() { g_entryFp(); g_entrySink = 1; }
void UnregisterBoostBarTuning() { g_entryFp(); g_entrySink = 2; }
void UnregisterRumbleTuning() { g_entryFp(); g_entrySink = 3; }

// gameobj.cpp: this on the stack, ret 4. ALIGN_NEED: main (0x156400) realigns as a provider (esc34).
void CGameObjStartup::Init() { CONV_STACK_THIS(); ALIGN_NEED(); g_entryFp(); g_entrySink = *(int *)this; }
bool CGameObjStartup::LoadStep() { CONV_STACK_THIS(); ALIGN_NEED(); g_entryFp(); return *(char *)this != 0; }
void CGameObjStartup::Update() { CONV_STACK_THIS(); ALIGN_NEED(); g_entryFp(); g_entrySink = ((int *)this)[1]; }
// this=EDI (used twice after a call, never written).
volatile int g_entryLoop;
void CGameObjStartup::Shutdown() { int n = g_entryLoop; g_entryFp(); g_entrySink = ((int *)this)[2] + n; g_entryFp(); g_entrySink = ((int *)this)[3] + n; }
void CNetSessionShutdown::Shutdown() { int n = g_entryLoop; g_entryFp(); g_entrySink = m_pad[0] + n; g_entryFp(); g_entrySink = m_pad[1] + n; }

// 0x135500: this=EAX, returns AL.
volatile bool g_entryRet;
bool CSoundMgr::Shutdown() { g_entrySink = m_2e00 + m_surround; g_entryFp(); return g_entryRet; }

// The CSoundMgr virtual slots (other TUs).
void CSoundMgr::Slot0() { g_entrySink = 1; }
void CSoundMgr::Slot1() { g_entrySink = 2; }
bool CSoundMgr::Slot2() { g_entrySink = 3; return false; }
void CSoundMgr::LoadEffects() { g_entrySink = 4; }
void CSoundMgr::DisableEffects() { m_effectsOn = false; }

int main();
extern "C" __declspec(dllexport) int HarnessEntry()
{
    return main();
}
