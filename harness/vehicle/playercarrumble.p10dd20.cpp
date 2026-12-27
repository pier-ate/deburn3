// esc448: stand-in for 0x10DD20 (crashprops.cpp, called from 0x11BE50), undefined here before, so it was an
// opaque cdecl call under /FORCE:UNRESOLVED. Game: this=EBX, zeroA=EAX, slot=ECX, table and zeroB on the stack,
// ret 8 (the esc15 recipe of networkcarphysics.slot0.cpp).
#define OWN_g_envSlotValue            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_modeA
#define OWN_g_modeB
#include "core/conv.h"
#include "audio/sound3d.h"

static volatile int g_p10Sink;
static void P10Sink() { g_p10Sink++; }
static void (*volatile g_p10fp)() = P10Sink;
static int g_p10Arr[8];
static volatile int g_p10N;
static int g_p10k1, g_p10k2;
void CSlotCar::StartRaceCarCrashing(void *table, int zeroB, int slot, int zeroA)
{
    CONV_STACK(table); CONV_STACK(zeroB);
    // esc609: comes out this-on-stack (EBX home, re-homed: esc456/esc498). An aligned (CVec4-local) stand-in
    // gets `this` direct (ESI/EDI) but then pushes zeroA/slot to the stack (263-267 vs 247): not kept.
    int t0 = *(int *)this;
    g_p10k1 = zeroA;
    g_p10k2 = slot;
    g_p10fp();
    g_p10k1 = t0;
    int *p = g_p10Arr;
    for (int n = g_p10N; n; n--, p++) { g_p10fp(); *p = n; }
    g_p10k1 = ((int *)this)[1] + zeroB;
    g_p10k2 = ((int *)this)[2] + (int)table;
}
