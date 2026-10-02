// Engine voice 3D update (provisional; config/tu_split.csv tu 438, 0x159330-0x159470, .CRT$XCU
// segment 419; header blocks H1 H2 H3 H4 H5). Vehicle audio, despite the "camera" label.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "audio/sound3d.h"

// FUNCTION: 0x00159330  (NONMATCHING: the game keeps the parameter block constructor's dead default stores to pos/vel and keeps the racer in ESI; here they are eliminated and the roles of EDI/ESI differ)
// `this` is the racer (its position at +0x40, its slot's car velocity).
void CEngineVoice::Update3D(const float *gain, CSound3D *voice, float scale)
{
    if (voice->IsPlaying()) {
        CRacer *racer = (CRacer *)this;
        CSound3DParams params;
        CVec4 vel;
        vel = g_slotCars[racer->progress.slot].car->velocity;
        CVec3f v = { vel.x, vel.y, vel.z };
        params.vel = v;
        params.pos = *(const CVec3f *)((const char *)racer + 0x40);
        params.range = gain[1];
        params.volume = gain[0] * scale;
        voice->SetParams(&params);
    }
}
