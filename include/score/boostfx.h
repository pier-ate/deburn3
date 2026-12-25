// The boost screen-effect parameters (ai_018: 0x179C90 fills them from the racer's boost bar and
// the car's motion, 0x179FD0 wraps that and supplies the defaults). Names are placeholders.
// The block is consumed by the car renderer's boost blur (callers 0x1A6DA, 0x1AD38, 0x20B8D,
// 0x20BA1 pass 0x4D6340 / 0x4D63E0).
#ifndef SCORE_BOOSTFX_H
#define SCORE_BOOSTFX_H

#include "core/inobject.h"
#include "core/vec4.h"
#include "game/racers.h"
#include "race/playerflow.h"

struct __declspec(align(16)) CBoostFx
{
    float  m_00, m_04;                  // +0x00 screen centre (0.5, 0.5), the first shifted by steering
    float  m_08, m_0c;                  // +0x08 blur width / height scales
    float  m_10, m_14;                  // +0x10 fade
    float  m_18, m_1c;                  // +0x18 (1.0, boost fill)
    CVec4  m_dir;                       // +0x20 the car direction the steering is measured against
    bool   m_30;                        // +0x30 the car is in a skid/crash state (0x2200)
    char   pad31[0x50 - 0x31];
    float  m_50, m_54;                  // +0x50 two globals (0x7397C0/C4)
    float  m_58;                        // +0x58 strength
    char   pad5C[0x94 - 0x5C];
    float  m_94;                        // +0x94
    char   pad98[0xA0 - 0x98];
};
typedef char CheckSize_CBoostFx[sizeof(CBoostFx) == 0xA0 ? 1 : -1];

// The view the blur is drawn for (0x4D6200 / the racer's camera block): only the two scales are read.
struct CBoostView
{
    char  pad00[0x70];
    float m_70;                         // +0x70
    float m_74;                         // +0x74
};

#define g_boostFxA IN_OBJECT(g_world, 0x12adc0, float *)  // 0x007397C0
#define g_boostFxB IN_OBJECT(g_world, 0x12adc4, float *)  // 0x007397C4

// 0x179C90: fills `fx` for racer `racer` (flow=ECX, racer=EDI, view=EBX, fx=ESI, bar on the stack,
// ret 4).
// esc228: the stack param first, the scratch one (flow) last (SetupBoostFx 79 -> 73).
void __stdcall ComputeBoostFx(const CBoostBar *bar, const CBoostView *view, CRacer *racer, CBoostFx *fx,
                              CPlayerFlow *flow);
// 0x179FD0: racer=EAX (or 0), view=EBX, fx on the stack (caller-pop).
void SetupBoostFx(const CBoostView *view, CRacer *racer, CBoostFx *fx);

#endif
