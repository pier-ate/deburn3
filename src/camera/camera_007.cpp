// Positional-sound emitter placement (config/tu_split.csv tu 436, 0x159060-0x159240). Audio code
// under a "camera" split label. Not decompiled: 0x159240 (small helper after the jump table).
#include <float.h>
#include "core/conv.h"
#include "camera/emitterspec.h"
#include "vehicle/carentity.h"

extern int IsVoiceActive(const SVoice *voice);                         // 0x20BD20
extern void PlaceVoice(SVoice *voice, const SEmitterPlace *place);      // 0x1CA9A0

// FUNCTION: 0x00159060 ?PlaceEmitter@CEngineEmitterPlayer@@ (NONMATCHING the dead pos/vel defaults and the store order now match (esc21: escaping PlaceVoice stand-in, CSoundParams constructor order); left: bal arrives in EAX and is copied to ESI (game: ESI direct), voice held in EBX instead of reloaded from [ebp+8], and the zero is not a shared EBX constant; tried: CONV_STACK, active-bool switch shapes, CVec4 copy, no CONV_STACK, aBigger != false, if-flag case 2)
void CEngineEmitterPlayer::PlaceEmitter(SVoice *voice, float scaleL, float scaleR, const SBalance *bal)
{
    CONV_STACK(voice);
    bool active = false;
    switch (voice->m_type) {
    case 0:
    case 1:
    case 3:
        active = IsVoiceActive(voice);
        break;
    case 2:
        active = (voice->m_flags & 8) != 0;
        break;
    }
    if (active == false)
        return;

    SEmitterPlace p;
    p.pos[2] = p.pos[1] = p.pos[0] = FLT_MIN;
    p.vel[0] = 0.0f;
    p.vel[1] = 0.0f;
    p.vel[2] = 0.0f;
    p.zero18 = 0;
    p.volL = -1.0f;
    p.f20 = -1.0f;
    p.volR = -1.0f;
    p.minDist = FLT_MIN;
    p.f34 = 0.0f;
    p.refDist = 50.0f;
    p.maxDist = 15.0f;
    p.handle = -1;
    p.b44 = 0;
    p.b45 = 0;
    p.b46 = 0;

    const CVec4 &carVel = *(const CVec4 *)((char *)g_playerSlots[m_slot].car + 0xB0);
    CVec4 v(carVel.v);
    p.vel[0] = v.x;
    p.vel[1] = v.y;
    p.vel[2] = v.z;
    p.pos[0] = m_pos[0];
    p.pos[1] = m_pos[1];
    p.pos[2] = m_pos[2];

    float hi, lo;
    bool aBigger;
    if (bal->a > bal->b) {
        hi = bal->a;
        lo = bal->b;
        aBigger = true;
    } else {
        hi = bal->b;
        lo = bal->a;
        aBigger = false;
    }
    float ratio = 1.0f;
    if (hi != 0.0f)
        ratio = (1.0f / hi) * lo;
    if (aBigger)
        ratio = ratio - 1.0f;
    else
        ratio = 1.0f - ratio;
    p.balance = ratio;
    p.volL = bal->scaleL * scaleL;
    p.volR = bal->scaleR * scaleR;
    p.volScale = p.volL;
    PlaceVoice(voice, &p);
}
