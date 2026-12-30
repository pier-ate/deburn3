// Moves an engine's voice with its car (nothing to do with cameras).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/heightrange.h"
#include "audio/sound3d.h"

// FUNCTION: 0x00159330
// `this` is the racer: the voice gets its position and the velocity of its slot's car. gain[0] is the volume (times `scale`),
// gain[1] the frequency in Hz.
void CEngineVoice::Update3D(const float *gain, CSound3D *voice, float scale)
{
    if (voice->IsPlaying()) {
        CRacer *racer = (CRacer *)this;
        CSound3DParams params;
        CVec4 vel;
        vel = g_slotCars[racer->progress.slot].car->Velocity();
        params.vel.x = vel.x;
        params.vel.y = vel.y;
        params.vel.z = vel.z;
        const float *p = &racer->matrix[12];        // the position
        params.pos.x = p[0];
        params.pos.y = p[1];
        params.pos.z = p[2];
        params.frequency = gain[1];
        params.volume = gain[0] * scale;
        voice->SetParams(&params);
    }
}
