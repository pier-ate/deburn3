// Stand-ins for crashdirector callees in other TUs (0x10EC10): DoCrashBreakerBlast, CSlotCar::FireAirRamWithDirection, CCarView::ReleaseTowed,
// CB3Game::IsCrashMode. Recipes: docs/RULES.md.
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "traffic/carview.h"
#include "audio/sound3d.h"
#include "game/b3game.h"

static int g_s, g_s2;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;

// 0x115130: stdcall, four stack arguments.
void __stdcall DoCrashBreakerBlast(CCarMgr *mgr, CCarView *car, bool a, bool b)
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    CONV_STACK(mgr); CONV_STACK(car); CONV_STACK(a); CONV_STACK(b);
    ALIGN_NEED();
    g_clob(1);
}

// 0x125100: this=ESI, three stack arguments, ret 0xC.
void CSlotCar::FireAirRamWithDirection(int a, float b, void *c)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    ALIGN_NEED();
    g_clob(1);
    g_s = (int)this;
    g_clob(2);
    g_s2 = (int)this;
}

// 0x121400: this=EAX, caller-pop; holds an aligned frame.
void CCarView::ReleaseTowed()
{
    ALIGN_NEED();
    g_s = (int)this;
    g_clob(1);
}

// 0x17310: this=EAX, returns AL.
bool CB3Game::IsCrashMode()
{
    g_s += (int)this;
    g_clob(0);
    return g_s != 0;
}
