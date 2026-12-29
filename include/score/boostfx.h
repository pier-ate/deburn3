// The speed blur of a player's view, worked out from the car's speed (boostfx.cpp). The stages of a race (one player, split screen,
// online) call SetupBoostFx once a frame and view, before they draw; FeViewDrawPasses (render/water.cpp) draws the blur.
#ifndef SCORE_BOOSTFX_H
#define SCORE_BOOSTFX_H

#include "core/inobject.h"
#include "core/vec4.h"
#include "game/racers.h"
#include "race/playerflow.h"
#include "render/blurview.h"            // SBlurView, which these functions fill

class CViewCamera;                      // cg1/viewcamera.h: the view the blur is drawn for, of which only two scales are read

// The track's own settings of the bloom, not of the boost: CB3StaticTrack::m_bloomThreshold and m_bloomIntensity (world/statictrack.h).
#define g_boostFxA IN_OBJECT(g_world, 0x12adc0, float *)  // 0x007397C0
#define g_boostFxB IN_OBJECT(g_world, 0x12adc4, float *)  // 0x007397C4

// 0x179C90: the live values, for SetupBoostFx (flow=ECX, racer=EDI, view=EBX, fx=ESI, bar on the stack). The order of the
// parameters must stay.
void __stdcall ComputeBoostFx(const CBoostBar *bar, const CViewCamera *view, CRacer *racer, SBlurView *fx,
                              CB3PlayerCameraManager *flow);
// 0x179FD0: fills `fx` for the view of player `racer` (EAX; 0 = no blur). view=EBX, fx on the stack (caller-pop).
void SetupBoostFx(const CViewCamera *view, CRacer *racer, SBlurView *fx);

#endif
