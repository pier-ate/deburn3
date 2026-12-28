// The boost screen-effect parameters (boostfx.cpp: 0x179C90 fills them from the racer's boost bar and
// the car's motion, 0x179FD0 wraps that and supplies the defaults).
// The block is consumed by the car renderer's boost blur (callers 0x1A6DA, 0x1AD38, 0x20B8D,
// 0x20BA1 pass 0x4D6340 / 0x4D63E0).
#ifndef SCORE_BOOSTFX_H
#define SCORE_BOOSTFX_H

#include "core/inobject.h"
#include "core/vec4.h"
#include "game/racers.h"
#include "race/playerflow.h"
#include "render/blurview.h"            // SBlurView, which these functions fill

class CViewCamera;                      // cg1/viewcamera.h: the view the blur is drawn for, of which only two scales are read

#define g_boostFxA IN_OBJECT(g_world, 0x12adc0, float *)  // 0x007397C0
#define g_boostFxB IN_OBJECT(g_world, 0x12adc4, float *)  // 0x007397C4

// 0x179C90: fills `fx` for racer `racer` (flow=ECX, racer=EDI, view=EBX, fx=ESI, bar on the stack). The order of the
// parameters must stay.
void __stdcall ComputeBoostFx(const CBoostBar *bar, const CViewCamera *view, CRacer *racer, SBlurView *fx,
                              CB3PlayerCameraManager *flow);
// 0x179FD0: racer=EAX (or 0), view=EBX, fx on the stack (caller-pop).
void SetupBoostFx(const CViewCamera *view, CRacer *racer, SBlurView *fx);

#endif
