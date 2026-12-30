// esc333: callees of 0x1935F0 that were undefined under /FORCE:UNRESOLVED and so shared one address
// (tools/foldaudit.py FOLD/CALL/unres). All six call out in the game: opaque bodies (stdcall ones keep the
// src declaration's convention).
#include "game/racers.h"
#include "fx/fxtypes.h"
#include "score/boostbar.h"
#include "vehicle/vehiclesim.h"
#include "ai/aiplanner.h"
#include "core/conv.h"
#include "common/align.h"

struct CB3HUDManager;
void __stdcall HudSetAllStates(CB3HUDManager *hud);

static void (*volatile g_sfOp)();
static volatile int g_sfSink[8];

void __stdcall HudSetAllStates(CB3HUDManager *hud) { CONV_STACK(hud); g_sfSink[0] = (int)hud; g_sfOp(); }      // 0x53620 (stack, ret 4; esc356)
void CVehicle::ActivateCrashBreaker() { g_sfSink[1] = (int)this; g_sfOp(); }                          // 0x119C90 (EAX)
static float g_sfT;
void CVehicle::SetForwardSpeed(float t) { ALIGN_NEED(); g_sfSink[2] = (int)this; g_sfT = t; g_sfOp(); }    // 0x1204C0 (EAX, XMM0, aligned frame; w7c: ECX in the old `this + (int)(t*t)` form)
void CAIPlanner::Reset() { g_sfSink[3] = (int)this; g_sfOp(); }                              // 0x179760 (EAX)
// 0x17A480 (racer=EAX, this=ECX). esc663: `(int)this + (int)racer` is commutative and LTCG crossed the two
// registers (argorder.py ROLE-SWAP, conv line SAME); racer - this pins racer to EAX as the game's body does
// (it reads racer->progress.time first).
void CBoostBar::Update(CRacer *racer) { g_sfSink[4] = (int)racer - (int)this; g_sfOp(); }
int __stdcall CrashBreakerVehiclesRemaining(int slot, CB3CrashScore *state)                             // 0x17E030
{
    // esc356: game slot=ESI (used after a call), state on the stack (ret 4)
    CONV_STACK(state);
    g_sfSink[5] = (int)state;
    g_sfOp();
    g_sfSink[5] += slot;
    g_sfOp();
    return g_sfSink[6] + slot;
}
