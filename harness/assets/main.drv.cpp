// Harness driver for src/assets/main.cpp (main).
// HARNESS-LINK: xgraphicsltcg.lib d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "core/inobject.h"
#include <float.h>
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "game/b3game.h"
#include "audio/soundmgr.h"
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"

static void (*volatile g_entryFp)();
volatile int g_entrySink;

CB3Game g_game;
#include "common/soundmgrstorage.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
#define g_rwCamera IN_OBJECT(g_graphicsManager.m_fullView.camera, 0, void **)  // 0x004D64D8

#include "net/netsession.h"
char g_netSessionStorage[sizeof(CNetSession)];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=?g_netSessionStorage@@3PADA")
void *volatile harness_escape_entry[] = {&g_game, &g_soundMgr, g_netSessionStorage, &g_memoryManager.m_globalText.busy, &g_graphicsManager.m_feClearedFlag, &g_rwCamera};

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
void CB3Game::Init() { CONV_STACK_THIS(); ALIGN_NEED(); g_entryFp(); g_entrySink = *(int *)this; }
bool CB3Game::LoadStep() { CONV_STACK_THIS(); ALIGN_NEED(); g_entryFp(); return *(char *)this != 0; }
void CB3Game::Update() { CONV_STACK_THIS(); ALIGN_NEED(); g_entryFp(); g_entrySink = ((int *)this)[1]; }
// this=EDI (used twice after a call, never written).
volatile int g_entryLoop;
void CB3Game::ShutDownGame() { int n = g_entryLoop; g_entryFp(); g_entrySink = ((int *)this)[2] + n; g_entryFp(); g_entrySink = ((int *)this)[3] + n; }
void CNetSession::Release() { int n = g_entryLoop; g_entryFp(); g_entrySink = ((int *)this)[0] + n; g_entryFp(); g_entrySink = ((int *)this)[1] + n; }

// 0x135500: this=EAX, returns AL.
volatile bool g_entryRet;
bool CSoundMgr::Shutdown() { g_entrySink = m_openState + m_surround; g_entryFp(); return g_entryRet; }

// The CSoundMgr virtual slots (other TUs).
void CSoundMgr::PauseAll() { g_entrySink = 1; }
void CSoundMgr::UnpauseAll() { g_entrySink = 2; }
bool CSoundMgr::IsPaused() { g_entrySink = 3; return false; }
void CSoundMgr::LoadEffects() { g_entrySink = 4; }
void CSoundMgr::DisableEffects() { m_effectsOn = false; }

int main();
extern "C" __declspec(dllexport) int HarnessEntry()
{
    return main();
}
