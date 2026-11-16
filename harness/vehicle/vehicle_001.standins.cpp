// Stand-ins for vehicle_001 callees: CRT strstr (cdecl, pinned) and CVehicleTuning::Unregister.
#include <string.h>
#include "common/pin.h"
#include "physics/vehicletuning.h"

static int g_s;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;

extern "C" char *__cdecl strstr(const char *a, const char *b)
{
    return (char *)g_clob((int)a + (int)b[0]);
}
PIN_FUNC(strstr);

#include "unregister_standin.inc"

// 0x11A8F0: this=ECX, one stack argument, ret 4.
#include "core/conv.h"
#include "vehicle/playercar.h"
bool CPlayerCar::Func_11A8F0(CPlayerInput *in)
{
    CONV_STACK(in);
    g_clob((int)in);
    return true;
}
typedef bool (CPlayerCar::*PFN_11A8F0)(CPlayerInput *);
PIN_METHOD(CPlayerCar, Func_11A8F0, PFN_11A8F0);

// ---- p140_veh: callees of 0x104D30 / 0x106290 ----
#include "common/align.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "ai/aidriver.h"
#include "vehicle/vtcar.h"
CB3Game g_game;                        // 0x004A71A0
CRaceState g_raceState;                 // 0x0073A184
void *volatile harness_escape_p140[] = { &g_game, &g_raceState };

// 0x17310 CB3Game::IsShowingReplay (this=EAX, ret AL).
bool CB3Game::IsShowingReplay()
{
    g_s += (int)this;
    g_clob(0);
    return g_s != 0;
}
// 0x105340 is defined by src/vehicle/vehicle_001.cpp (p349_vehi).
// 0x11ECF0: this=ECX (the car base's own virtual slot 9, esc680).
void CCarSlot9Base::Slot9()
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    g_s <<= (int)this;
    g_clob(1);
}
// 0x1709F0: both on the stack, ret 8.
void __stdcall CB3AICar::Func_1709F0(CB3AICar *d, bool toPoint)
{
    CONV_STACK(d);
    CONV_STACK(toPoint);
    g_s = (int)d + toPoint;
    g_clob(0);
}
// 0x10A440 (m=EAX, car=EDX).
static CMatrix g_matCopy;
static void __fastcall FSinkMat(int a, int b) { g_s += a ^ b; }
static void (__fastcall *volatile g_fsinkMat)(int, int) = FSinkMat;
void SetCarMatrix(CVtCar *car, const CMatrix *m)
{
    // m=EAX read first, car=EDX via the fastcall sink; car not live after the call
    // (sv27_09: a stand-in using car after g_clob took it in ESI and cost 0x106290 its EDI `this`)
    g_s = (int)m;
    g_fsinkMat(0, (int)car);
    g_clob(0);
}
// 0x11F890: a, b on the stack, this=EDI, ret 8, aligned frame.
bool CVehicle::Func_11F890(int a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    int t = g_s;
    g_clob(0);
    ((int *)this)[0] = t;
    ((int *)this)[1] = t + 1;
    g_s = a + b + t;
    g_s = t;
    return t != 0;
}
// 0x1204C0: this=EAX, t=XMM0, aligned frame.
static float g_t1204;
void CVehicle::Func_1204C0(float t)
{
    ALIGN_NEED();
    g_s = (int)this;
    g_t1204 = t;
    g_clob(0);                          // the game's 0x1204C0 calls out (0xFFC80): not a leaf (esc189)
}

// ---- p196_veh: callees of 0x104A90 ----
float g_5A39D8;                         // 0x005A39D8 (.data, 0.0)
float g_5A3A20;                         // 0x005A3A20 (.data, 0.0)
#include "ai/aituning.h"
CAITuning g_aiTuning;                   // 0x0047A140

static CVec4 *volatile g_clobv4;
// 0x11BE50: this=ECX, one stack argument, ret 4.
void CCarSlot9Base::Func_11BE50(int arg)
{
    CONV_STACK(arg);
    g_s <<= (int)this;
    g_clob(arg);
}
