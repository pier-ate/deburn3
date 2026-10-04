// Harness driver for src/vehicle/surfaces.cpp. Call sites shaped like the originals.
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/entitytable.h"
#include "vehicle/surfaces.h"
#include "game/racers.h"
#include "traffic/carview.h"
#include "fx/fxtypes.h"

bool g_collideTable[7][7];                  // 0x0039AE50 (.rdata in the game)
int g_collideKind[7][7];                    // 0x0039AE88 (.rdata in the game)
CEntityTable g_entityTable;                      // 0x0064B310
CRaceState g_raceState;                     // 0x0073A184
CDebugShape *volatile g_shapeOut;
volatile int g_sink;
static int g_s;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;

// 0x114270: slot=EAX (kept).
void InitCrashSlot(CEntitySlot *slot) { slot->dirty = 1; g_clob(1); }
// 0x111AC0: table=EAX, index=ECX.
void LinkSlot(CEntityTable *table, int index) { g_s = (int)table; g_clob(index); }

int __cdecl CompareFloatsDescending(const float *a, const float *b);
PIN_FUNC(CompareFloatsDescending);

CBreakerState g_breakerState;               // 0x00739C60
// 0x17DAB0: player=EBX, car=EDI, state=ESI (callee-saved, used after an opaque call).
void BreakerHit(char *player, char *car, CBreakerState *state)
{
    g_clob(0);
    g_s += *player + *car + *(char *)state;
    g_s += player[1] + car[1] + ((char *)state)[1];
}
// 0x125AC0: this=EDI.
void CCarView::Func_125AC0()
{
    if (m_212) {
        m_212 = 1;
        for (int i = 0; i < m_190; i++) {
            g_clob(i);
            g_s += m_1353;
        }
    }
}

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry(CEntitySlot *s, CEntitySlot *t, CCrashCar *car, CCarView *cv, CCarDamageView *dmg, char *player, bool hit)
{
    cv->Func_112170(hit, dmg, player);
    if (s->IsPlainCar())
        g_sink = 1;
    if (s->IsCar())
        g_sink = 2;
    if (t->IsCar())
        g_sink = 3;
    g_shapeOut = s->GetShape();
    if (s->CanCollide(t->obj ? t : s))
        g_sink = 4;
    g_sink = CollideKind(t, s);
    g_entityTable.AddCrashedCar(car);
}
