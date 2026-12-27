// Adds a spark to a pool (render/sparkpool.h). render_020.cpp draws them.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "render/sparkpool.h"
#include "core/maths.h"
#include "core/conv.h"

// Must stay an inline setter: all four values are then loaded before one is stored. The fourth is landY / landVelY, the
// float behind the vector.
static __forceinline void SetV3W(float *d, float x, float y, float z, float w)
{
    d[0] = x;
    d[1] = y;
    d[2] = z;
    d[3] = w;
}

// FUNCTION: 0x00043fc0 ?Add@CSparkPool@@
// Works the first bounce on the ground (`height` below the start) out in advance and stores it as the fall behind it: landY
// and landVelY. Same as CShapeParticlePool::AddParticle (0x3C0D0), with gravity and restitution from the pool's config.
void CSparkPool::Add(const RwV3d &pos, const RwV3d &vel, float height, float time)
{
    CONV_STACK_THIS();
    CSparkBlock *block = &blocks[next / 4];
    int slot = next & 3;
    CSpark *s = &block->spark[slot];
    if (++next == kMaxSparks)
        next = 0;

    float vy = vel.y;
    if (vy < 0.0f && height <= 0.0f)
        vy = 0.0f - vy;
    float disc = vy * vy - config->gravity * height * 2.0f;
    if (disc <= 0.0f) {
        SetV3W(&s->pos.x, pos.x, pos.y, pos.z, pos.y);
        SetV3W(&s->vel.x, vel.x, vel.y, vel.z, vel.y);
    } else {
        float t = (Sqrt(disc) + vy) * (-1.0f / config->gravity);
        float gt = config->gravity * t;
        float bounceVy = 0.0f - (gt + vy) * config->restitution - gt;
        float pz = pos.z;
        float py = pos.y;
        // must stay `pos.y - height`, not `py - height`
        SetV3W(&s->pos.x, pos.x, py, pz, (pos.y - height) - bounceVy * t - t * (t * (config->gravity * 0.5f)));
        SetV3W(&s->vel.x, vel.x, vel.y, vel.z, bounceVy);
    }
    block->startTime[slot] = time;
}
