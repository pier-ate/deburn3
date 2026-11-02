// p318: callee and global stand-ins for C_vt_003A9170::V02 (0x26050).
#include "core/conv.h"
#include "common/align.h"
#include "game/raceobj.h"
#include "hud/hudplayer_min.h"
#include "fx/fxtypes.h"
#include "app/racetask.h"

static void (*volatile g_fp318)();
static volatile int g_sink318;

struct CB3EffectsManager { char pad[0x20]; };
CB3EffectsManager g_effectsManager;                         // 0x005A9A00
char g_55A120[16];
bool g_hudHidden;
CBreakerState g_breakerState;
void *volatile g_p318Esc[] = { &g_effectsManager, g_55A120, &g_hudHidden, &g_breakerState };

// 0x17390 (real body shape): this=EAX, returns AL.
CLink *volatile g_special318;
bool CB3Game::Is390()
{
    if (current && current == g_special318)
        return true;
    return false;
}
// 0x167DF0, 0x73C60, 0x167EC0, 0x23BD0: no arguments.
int NoFlowActive() { g_fp318(); return g_sink318; }
void FeExitScreen() { g_fp318(); }
void NotifyLeader() { g_fp318(); }
void ReturnToFrontEnd() { g_fp318(); }
// 0x17E0C0: state=EDI.
// esc359: the real body over a BreakerId(EAX, ECX) stand-in gives EDI (audit SAME) but 0x26050 399 -> 403: not kept.
void BreakerRefresh(CBreakerState *state)
{
    g_fp318();
    g_sink318 = (int)state;
    g_fp318();
    g_sink318 += (int)state;
}
// 0x72A30: one stack argument, ret 4, realigns.
bool __stdcall Func_72A30(void *screen)
{
    CONV_STACK(screen);
    ALIGN_NEED();
    g_fp318();
    g_sink318 = (int)screen;
    return true;
}
// 0x52AB0: this=EBX (aligned frame).
bool CB3HUDManager::Setup()
{
    // esc359: the game's opening shape (loops through this) still gives ESI: our 0x26050 keeps its own `this`
    // in EBX (game EBP), so EBX is taken at the call; a caller cause, stand-in left as it was.
    ALIGN_NEED();
    g_fp318();
    g_sink318 = (int)this;
    g_fp318();
    g_sink318 += (int)this;
    return g_sink318 != 0;
}
