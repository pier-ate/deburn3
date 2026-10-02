// Harness driver for src/game/gameobj.cpp: call sites shaped like the originals.
#include "game/raceobj.h"
#include "game/gameobj.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "gamemodes/modec.h"
#include "input/options.h"
#include "net/netsession_min.h"
#include "cg1/statemachine.h"
#include "cg1/wstring.h"
#include "rw/rwcore.h"

// Objects with virtual functions are plain storage under the class's symbol (no vtable stand-ins).
#define STORAGE(type, name, size)     __declspec(align(16)) char name##Storage[size];     __pragma(comment(linker, "/ALTERNATENAME:?" #name "@@3V" #type "@@A=?" #name "Storage@@3PADA"))
STORAGE(CSoundMgr, g_soundMgr, 0x8000)
STORAGE(CStateMachine, g_menuFlowSM, 0x40)
__declspec(align(16)) char g_netSessionStorage[0x40000];
#pragma comment(linker, "/ALTERNATENAME:?g_netSession@@3UCNetSession@@A=?g_netSessionStorage@@3PADA")
extern CStateMachine g_menuFlowSM;      // 0x567170

// Stand-ins for globals owned by other (not yet decompiled) TUs.
bool   g_paused;
CLink  g_special;
CFeLoader g_feLoader;
// CLink's virtuals (g_special needs its vtable).
void CLink::V00() {}
void CLink::V01() { pad004[1] = 1; }
void CLink::V02() { pad004[2] = 2; }
void CLink::V03() { pad004[3] = 3; }
void CLink::V04() { pad004[4] = 4; }
void CLink::V05() { pad004[5] = 5; }
int  CLink::GetLapCount() { return pad004[6]; }

float g_sfxVolumeScale, g_audio3EBFD0, g_audioTime, g_audio4AE1FC;
int   g_audio4D53AC;
bool  g_pal50Hz;
int   g_language;
UTF16 g_thousandSep, g_decimalPoint;
CVec2 g_screenOffset, g_screenLast;
float g_screenAccumX, g_screenAccumY;
char  g_taskFlag649B9B;
bool  g_feFlag_55927D;
int   g_netClock, g_frameCount, g_netEventArg;
CNetEventSink *g_netEventSink;
CFeObject g_feObject;
CRaceClock g_raceClock;
CEntityMgr g_entityMgr;
extern "C" {
unsigned g_rwXbRenderState[168], g_rwXbRenderStateDirty[168], g_rwXbRenderStateList[168];
int g_rwXbRenderStateNumDirty;
}
CViewSlot g_viewSlots[2];               // 0x4CFAD0
void *volatile g_escape[] = { &g_screenOffset, &g_screenAccumX, &g_screenAccumY, &g_screenLast, &g_taskFlag649B9B, &g_netClock, &g_frameCount, &g_language,
    &g_thousandSep, &g_decimalPoint, &g_feFlag_55927D, &g_pal50Hz, &g_paused };

// RenderCurrent keeps an 8-aligned CVec2 (EBP frame, no `and esp`) only when LTCG sees callers that
// keep the stack aligned (docs/research/wave3-frontend-2.md rule 4): two callers with named CVec2s.
static CVec2 *volatile g_alignPtr;
static __declspec(noinline) void RenderCallerA(CRaceObj *s) { CVec2 v(1.0f, 2.0f); g_alignPtr = &v; s->RenderCurrent(); }
static __declspec(noinline) void RenderCallerB(CRaceObj *s) { CVec2 v(3.0f, 4.0f); g_alignPtr = &v; s->RenderCurrent(); }

static __declspec(noinline) void SessionCallerA() { CVec2 v(1.0f, 2.0f); g_alignPtr = &v; g_netSession.Func_FC710(); }

extern "C" __declspec(dllexport) int HarnessEntry(CRaceObj *self, CRandomGen *rng, const UTF16 *src,
                                                   unsigned v)
{
    int r = g_race.Check2d0();          // e.g. 0x16aaf: mov eax,0x4a71a0; call; result used as int
    g_race.Set2f0(&g_feLoader);            // push 0x4d4008; mov eax,0x4a71a0; call
    if (g_race.Is370())                 // result tested with test al,al
        r++;
    if (g_race.Is390())                 // 0x261f6: call; test al,al; je
        r++;
    if (g_race.IsShowingReplay())       // 0x20a4b etc.: mov eax,0x4a71a0; call; test al,al
        r++;

    r += rng->Next();                   // mov eax,esi; call 0x15510
    r += rng->Next();
    g_viewSlots[0].SetName(src + 4);    // lea ecx,[ebx+8]; mov eax,0x4cfad0; call 0x15530
    g_menuFlowSM.CStateMachine::Update();   // mov ecx,0x567170; call 0x15570
    RwXbSetRenderStateOOL(0x3b, v);     // mov edx,[ebx+0x14]; mov eax,0x3b; call 0x15750
    RwXbSetRenderStateOOL(0x7f, 0x80000001);

    // 0x165f0 (this in EBP): push ebp; call
    SessionCallerA();
    self->UpdateCurrent();
    RenderCallerA(self);
    RenderCallerB(self);
    if (self->BeginTask())              // mov eax,ebp; call 0x17250
        r++;

    // 0x16020: push ebp; lea ecx,[esp+0x18]; lea eax,[esp+0x20]; call 0x173b0
    const char *global, *head;
    self->SetUsLanguage(&global, &head);
    r += global[0] + head[0];
    g_language = r;
    UpdateNumberSeparators();
    return r;
}
