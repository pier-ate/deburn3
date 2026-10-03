// Harness driver for src/camera/players.cpp.
#include "camera/players.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "core/conv.h"
#include "common/align.h"

static void (*volatile g_fp)();
volatile int g_sink;

CRaceObj g_race;
CRaceState g_raceState;
CRacerSlotRec g_slotCars[2];
signed char g_onlineActivePlayer;

void C_vt_003A9514::V00() {}
void C_vt_003A9514::V01() {}
void C_vt_003A9514::V03() {}
void C_vt_003A9514::V04(CCamOut *) {}
// 0x15BD10: this=EDI, out on the stack, ret 4.
void C_vt_003A9514::Setup(CCamOut *out)
{
    CONV_STACK(out);
    ALIGN_NEED();
    int t = g_sink;                 // a local with more uses takes ESI, so this goes to EDI
    g_fp();
    g_sink = m_70 + t + (int)out;
    g_fp();
    g_sink = m_74 + t * 2;
    m_60 = t * 3;
}

CMatrix g_m[4];
CVec4   g_v[4];
#pragma inline_depth(0)

C_vt_003A9514 g_cam;    // keeps the vtable (and Begin) alive

// An aligned-frame caller (a CVec4 local): puts the virtual Begin in alignment mode like the game's callers.
static void *volatile g_vsink;
static __declspec(noinline) void CallBegin(C_vt_003A9514 *p, CCamOut *out)
{
    CVec4 v = g_v[0];
    g_vsink = &v;
    g_cam.Begin(out);   // direct: alignment mode propagates from this aligned caller (p unused)
}

extern "C" __declspec(dllexport) void HarnessEntry(int a, int b, CCamOut *out)
{
    g_cam.Init(a, b);                    // 0x1676DF: this=EAX, a=ECX, arg pushed
    C_vt_003A9514::Retarget(a, out, &g_cam);              // 0x15C17F
    CallBegin(&g_cam, out);
    // Other callers of the out-of-line header copies (core/vec4 driver): GetQuat matrix=EAX, quat=ECX.
    g_m[0] = g_m[a] * g_m[1];
    g_m[a].GetQuat(g_v[b]);
}
