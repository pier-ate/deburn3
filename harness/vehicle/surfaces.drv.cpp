// Harness driver for src/vehicle/surfaces.cpp. Call sites shaped like the originals.
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/entitytable.h"
#include "vehicle/surfaces.h"

bool g_collideTable[7][7];                  // 0x0039AE50 (.rdata in the game)
CEntityTable g_carMgr;                      // 0x0064B310
CDebugShape *volatile g_shapeOut;
volatile int g_sink;
static int g_s;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;

// 0x10FBC0: this=ECX (kept), leaf.
int CEntitySlot::Category() const { return type * 3 + (int)(size_t)obj; }
// 0x114270: slot=EAX (kept).
void InitCrashSlot(CEntitySlot *slot) { slot->dirty = 1; g_clob(1); }
// 0x111AC0: table=EAX, index=ECX.
void LinkSlot(CEntityTable *table, int index) { g_s = (int)table; g_clob(index); }

int __cdecl CompareFloatsDescending(const float *a, const float *b);
PIN_FUNC(CompareFloatsDescending);

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CEntitySlot *s, CEntitySlot *t, CCrashCar *car)
{
    if (s->IsPlainCar())
        g_sink = 1;
    if (s->IsCar())
        g_sink = 2;
    if (t->IsCar())
        g_sink = 3;
    g_shapeOut = s->GetShape();
    if (s->CanCollide(t->obj ? t : s))
        g_sink = 4;
    g_carMgr.AddCrashedCar(car);
}
