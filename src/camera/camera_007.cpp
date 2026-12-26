// Positional-sound emitter placement (config/tu_split.csv tu 436, 0x159060-0x159240). Audio code
// under a "camera" split label. Not decompiled: 0x159240 (small helper after the jump table).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include <float.h>
#include "core/conv.h"
#include "camera/emitterspec.h"
#include "vehicle/carentity.h"

extern "C" int RwSoundHandleBusy(void *handle);                       // 0x0020BD20 (cg1/audioengine.h)
// PlaceVoice 0x1CA9A0 (__stdcall, camera/emitterspec.h)

// FUNCTION: 0x00159060 ?PlaceEmitter@SBalance@@
// (esc508 132 -> MATCH: the busy query is RwSoundHandleBusy(voice->m_handle) (0x159083 pushes [voice+0x14]: behaviour
// fix, it was called with the voice), case 2 sets `active` or returns from inside the arm (the game's own `pop ebx;
// ret` after the flag test), volScale copied right after volL, and `ratio` as if/else (`float ratio = 1.0f;` before
// the test hoisted the 1.0 load above it and swapped the 0.0/1.0 XMM registers for the whole function).)
void SBalance::PlaceEmitter(SVoice *voice, const CEngineEmitterPlayer *player, float gainL, float gainR) const
{
    CONV_STACK(voice);
    bool active = false;
    switch (voice->m_type) {
    case 0:
    case 1:
    case 3:
        active = RwSoundHandleBusy(voice->m_handle) != 0;
        break;
    case 2:
        if (voice->m_flags & 8)
            active = true;
        else
            return;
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

    const CVec4 &carVel = *(const CVec4 *)((char *)g_playerSlots[player->m_slot].car + 0xB0);
    CVec4 v(carVel.v);
    p.vel[0] = v.x;
    p.vel[1] = v.y;
    p.vel[2] = v.z;
    p.pos[0] = player->m_pos[0];
    p.pos[1] = player->m_pos[1];
    p.pos[2] = player->m_pos[2];

    float hi, lo;
    bool aBigger;
    if (a > b) {
        hi = a;
        lo = b;
        aBigger = true;
    } else {
        hi = b;
        lo = a;
        aBigger = false;
    }
    float ratio;
    if (hi != 0.0f)
        ratio = (1.0f / hi) * lo;
    else
        ratio = 1.0f;
    if (aBigger)
        ratio = ratio - 1.0f;
    else
        ratio = 1.0f - ratio;
    p.balance = ratio;
    p.volL = scaleL * gainL;
    p.volScale = p.volL;
    p.volR = scaleR * gainR;
    PlaceVoice(voice, &p);
}
