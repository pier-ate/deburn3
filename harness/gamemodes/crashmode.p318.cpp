// p318: callee and global stand-ins for CB3OfflineSingleCrashLogic::Update (0x26050).
#define OWN_g_slotCars            // (b6x) config/inobject_keep.txt
#include "core/inobject.h"
#include "core/conv.h"
#include "common/align.h"
#include "game/b3game.h"
#include "hud/hudplayer_min.h"
#include "fx/fxtypes.h"
#include "app/racetask.h"

static void (*volatile g_fp318)();
static volatile int g_sink318;

struct CB3EffectsManager { char pad[0x20]; };
CB3EffectsManager g_effectsManager;                         // 0x005A9A00
#define g_crashAftermathPage IN_OBJECT(g_screenMgr, 0xd90, char (*)[16])  // 0x0055A120
void *volatile g_p318Esc[] = { &g_effectsManager, g_crashAftermathPage, &g_player1Crashing, &g_breakerState };

// 0x17390 (real body shape): this=EAX, returns AL.
CStageBase *volatile g_special318;
bool CB3Game::IsTeamCrashTwoPlayer()
{
    if (current && current == g_special318)
        return true;
    return false;
}
// 0x167DF0, 0x73C60, 0x167EC0, 0x23BD0: no arguments.
int NoIntroRunning() { g_fp318(); return g_sink318; }
// w49h: distinct bodies (identical ones fold into one address: 0x73C60 / 0x167EC0 / 0x23BD0 mapped inconsistently).
static volatile int g_sinkB318, g_sinkC318;
void FeExitScreen() { g_fp318(); }
void StartAftermathCamera() { g_sinkB318 = 1; g_fp318(); }
void ReturnToFrontEnd() { g_sinkC318 = 2; g_fp318(); }
// 0x17E0C0: state=EDI.
// esc359: the real body over a CrashedCarValue(EAX, ECX) stand-in gives EDI (audit SAME) but 0x26050 399 -> 403: not kept.
// w49h: the real body (src/fx/crashcount.cpp) over a CrashedCarValue stand-in (state=EAX, car=ECX).
int CrashedCarValue(CBreakerState *state, int car)
{
    g_sink318 = (int)state;
    g_fp318();
    g_sink318 += car;
    return g_sink318;
}
void BreakerRefresh(CBreakerState *state)
{
    for (int i = 0; i < 0x42; i++) {
        if (state->m_cars[i])
            state->m_carValues[i] = CrashedCarValue(state, state->m_cars[i]);
    }
    state->m_recentHead = 0;
}
// 0x72A30: one stack argument, ret 4, realigns.
class CB3CrashAftermathPage;
bool __stdcall PrepareCrashAftermathPage(CB3CrashAftermathPage *screen)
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
    // w49h: the 0x52AB0 shape of entitymgr.prepare.cpp (esc77: the loop's two locals live across the call take
    // ESI/EDI, so `this` is EBX; audit: game regs[ebx]).
    ALIGN_NEED();
    g_fp318();
    g_sink318 = (int)this;
    static int arr[8];
    int *p = arr;
    for (int n = g_sink318; n; n--, p++) { g_fp318(); *p = n; }
    g_sink318 += (int)this;
    return g_sink318 != 0;
}
