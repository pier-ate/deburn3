// p570_promote: data and callee stand-ins that FxRacerEffects (0x185360, src/fx/effectsmanager.cpp) needs now that it is
// harness-visible: the pad-rumble / skid tuning globals, 0x14D0F0 CCarEntity::PlayWorldContact and 0x179F30 CBoostBar::GetFlame.
#include "core/inobject.h"
#include "fx/effectsmanager.h"
#include "audio/trackaudio.h"
#include "score/boostbar.h"
#include "core/vec4.h"
#include "common/conv.h"
#include "common/align.h"

static void (*volatile g_fp570)();
static volatile int g_s570;

extern float g_fxSkidStep;                  // 0x0041A528
extern float g_fxRumbleRoll;               // 0x0041A524
#define g_fxPadIndex IN_OBJECT(g_game, 0x7ba5, signed char (*)[8])  // 0x004AED45
#define g_fxPadEnabled IN_OBJECT(g_game, 0x7ba9, bool (*)[8])  // 0x004AED49
#define g_fxPadSmall IN_OBJECT(g_game, 0x7bc8, float (*)[8])  // 0x004AED68
#define g_fxPadLargeTime IN_OBJECT(g_game, 0x7bd0, float (*)[8])  // 0x004AED70
#define g_fxPadLargeLevel IN_OBJECT(g_game, 0x7bd8, float (*)[8])  // 0x004AED78
#define g_fxPadLargeFade IN_OBJECT(g_game, 0x7be0, float (*)[8])  // 0x004AED80
#define g_fxPadBlocked IN_OBJECT(g_game, 0x7be8, bool *)  // 0x004AED88
CVec4 g_vecOrigin;                        // 0x004A1F70
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));         // 0x003F8110 (esc459: 0x1871E0's identity rows)
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));         // 0x003F8120
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));         // 0x003F8130
float g_rumbleCarVWorldCarVWorldJoltAmount00To10;               // 0x003C8484
float g_rumbleCarVWorldCarVWorldJoltTimeS;                      // 0x003C8488
int   g_rumbleCarVWorldCrashingCarVWorldJoltType0Samll1Large;   // 0x003C848C
float g_rumbleCarVWorldCrashingCarVWorldJoltAmount00To10;       // 0x003C8490
float g_rumbleCarVWorldCrashingCarVWorldJoltTimeS;              // 0x003C8494
int   g_rumbleCarVWorldCarVWorldJoltType0Samll1Large;           // 0x004A1CC8
float g_rumbleCarVWorldCarVWorldFadeTimeS;                      // 0x004A1CCC
float g_rumbleCarVWorldCrashingCarVWorldFadeTimeS;              // 0x004A1CD0
void *volatile g_esc570[] = { g_fxPadIndex, g_fxPadEnabled, g_fxPadSmall, g_fxPadLargeTime, g_fxPadLargeLevel,
                              g_fxPadLargeFade, &g_fxPadBlocked, &g_vecOrigin };   // esc284: g_fxSkidStep/g_fxRumbleRoll unescaped (game W0 A0)

// 0x14D0F0: this=ESI, ta and t on the stack, ret 8; realigns the stack.
void CCarEntity::PlayWorldContact(CTrackAudio *ta, float t)
{
    CONV_STACK(ta); CONV_STACK(t);
    ALIGN_NEED();
    g_s570 = (int)this;
    g_fp570();
    g_s570 += (int)this + (int)ta + (int)t;    // the real body keeps this (ESI) across its calls (ddc)
}

// 0x179F30: this=ECX, out=EAX, strong on the stack, ret 4.
void CBoostBar::GetFlame(CBoostFlame *out, bool strong) const
{
    // Shaped like the real body (score/boostfx, from decompdecomp): reads this->m_flame first, writes out after.
    if (m_flame > 0.0f) {
        if (strong) {
            out->type = 2;
            out->intensity = m_flame * 0.72f;
        } else {
            out->type = 1;
            out->intensity = m_flame * 0.6f;
        }
        out->colour.v = _mm_set1_ps(m_flame);
    } else {
        out->intensity = 0.0f;
    }
}
