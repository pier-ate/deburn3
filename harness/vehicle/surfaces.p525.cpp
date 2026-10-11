// p525_mix: stand-ins and data for the callees of 0x115130 CarMgrCall that no other file in the surfaces harness provides.
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "core/defs.h"
#include "core/vec4.h"
#include "traffic/carview.h"
#include "audio/sound3d.h"
#include "vehicle/surfaces.h"
#include "vehicle/crashprops.h"
#include "camera/cartables.h"

static int g_p525s;
static int p525Sink(int x) { return g_p525s += x; }
static int (*volatile g_p525clob)(int) = p525Sink;
static volatile int g_p525rt;
static float RtF(float x) { return x + (float)g_p525rt; }
static int RtI(int x) { return x + g_p525rt; }

// Tuning values the game reads from .data (dynamic initialisers so LTCG cannot fold them).
float g_blastRangeB = RtF(20.0f);           // 0x003EBE84
float g_blastRangeA = RtF(30.0f);           // 0x003EBE88
float g_blastForceB = RtF(2.0f);            // 0x003EBE8C
float g_blastForceA = RtF(3.0f);            // 0x003EBE90
int   g_blastDirs = RtI(6);                 // 0x003EBE94
float g_blastDebrisScale = RtF(35.0f);      // 0x003EBE98
float g_blastSpinScale = RtF(0.35f);        // 0x003EBE9C
struct SBlastTune { float force; float range; };
SBlastTune g_blastTable[8];                 // 0x005A8D18
CVec4 g_40ADE0;                             // 0x0040ADE0
CVec4 g_40ADF0;                             // 0x0040ADF0
float g_breakerRandScale = RtF(2.3283064e-10f);   // 0x0054F46C
float g_worldTime;                          // 0x0060EA20
void *volatile harness_escape_p525[] = { &g_40ADE0, &g_40ADF0, &g_worldTime, &g_breakerRandScale, g_blastTable };

// 0x158A60 FindCarIndex: cdecl, the id as two stack dwords.
int FindCarIndex(CgsID id)
{
    g_p525s += (int)id + (int)(id >> 32);
    g_p525clob(1);
    return g_p525s;
}

// 0x127180: this=EAX, caller-pop, aligned frame.
void CCarView::Func_127180()
{
    ALIGN_NEED();
    g_p525s = (int)this;
    g_p525clob(2);
}

// 0x1253C0: this=ESI, one stack argument, ret 4.
void CCarView::Func_1253C0(bool arg)
{
    CONV_STACK(arg);
    g_p525clob(3);
    g_p525s = (int)this;
    g_p525clob(4);
    g_p525s += (int)this + arg;
}

// 0x125100: this=ESI, three stack arguments, ret 0xC, aligned frame.
void CSlotCar::Func_125100(int a, float b, void *c)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    ALIGN_NEED();
    g_p525clob(5);
    g_p525s = (int)this;
    g_p525clob(6);
    g_p525s += (int)this;
}

// 0x10E610: target=ECX, car=EDX, caller-pop.
void SetPartTarget(const CPartVec3 *target, CVehicle *car)
{
    g_p525s <<= (int)target;
    g_p525s += (int)car;
    g_p525clob(7);
}
