// Engine voice 3D update (provisional; config/tu_split.csv tu 438, 0x159330-0x159470, .CRT$XCU
// segment 419; header blocks H1 H2 H3 H4 H5). Vehicle audio, despite the "camera" label.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/heightrange.h"
#include "audio/sound3d.h"

// FUNCTION: 0x00159330
// `this` is the racer (its position at +0x40, its slot's car velocity).
void CEngineVoice::Update3D(const float *gain, CSound3D *voice, float scale)
{
    if (voice->IsPlaying()) {
        CRacer *racer = (CRacer *)this;
        CSound3DParams params;
        CVec4 vel;
        vel = g_slotCars[racer->progress.slot].car->velocity;
        params.vel.x = vel.x;
        params.vel.y = vel.y;
        params.vel.z = vel.z;
        const float *p = (const float *)((const char *)racer + 0x40);
        params.pos.x = p[0];
        params.pos.y = p[1];
        params.pos.z = p[2];
        params.range = gain[1];
        params.volume = gain[0] * scale;
        voice->SetParams(&params);
    }
}
