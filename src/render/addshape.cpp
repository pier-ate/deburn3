// Adds a particle to a pool of small shapes (debris; include/render/shapeparticles.h). In the game this is one file with
// shapeparticles.cpp, which defines kParticleGravity (0x387464) and kParticleColourScale (0x3FBEE0).
#include "render/shapeparticles.h"

#include "core/vec4init.h"
extern CVec4F kParticleColourScale;  // 0x003FBEE0 {0.5, 0.5, 0.5, 0}

// Must stay an inline setter: all three components are then loaded before one is stored.
static __forceinline void SetV3(RwV3d &d, float x, float y, float z)
{
    d.x = x;
    d.y = y;
    d.z = z;
}

// FUNCTION: 0x0003c0d0 ?AddParticle@CShapeParticlePool@@
// Spawns one particle in the pool's ring buffer. `height` is the spawn height above the ground; if
// the particle will hit the ground in time, the path after its first bounce (restitution 0.6) is worked out now: landY and
// landVelY are the height and the vertical speed that this path would have had at the start.
void CShapeParticlePool::AddParticle(const CVec4 &colour, float turnsPerSecond, float time, float height,
                                     const RwV3d &vel, const RwV3d &spin, const RwV3d &pos)
{
    CShapeParticle *p = &particles[next];
    float vy = vel.y;
    if (vy < 0.0f && height <= 0.0f)
        vy = 0.0f - vy;
    float disc = vy * vy - height * -19.6f;

    SetV3(p->pos, pos.x, pos.y, pos.z);
    p->landY = 0.0f;
    SetV3(p->vel, vel.x, vel.y, vel.z);
    p->landVelY = 0.0f;

    if (disc <= 0.0f || (vy - 39.2f) * (vy - 39.2f) <= disc) {
        p->landY = pos.y;
        p->landVelY = vel.y;
    } else {
        float t = (Sqrt(disc) + vy) * (1.0f / 9.8f);
        float gt = t * kParticleGravity;
        float bounceVy = (gt + vy) * -0.6f - gt;
        p->landY = pos.y - height - bounceVy * t - t * t * -4.9f;
        p->landVelY = bounceVy;
    }

    RwV3d *sp = &p->spin;   // must be written through a pointer
    sp->x = spin.x;
    sp->y = spin.y;
    sp->z = spin.z;
    p->turnsPerSecond = turnsPerSecond;
    p->startTime = time;
    p->endTime = time + 4.0f;
    CVec4 c = colour * kParticleColourScale;
    CVec4 rgba;
    rgba.x = c.x;
    rgba.y = c.y;
    rgba.z = c.z;
    rgba.w = 1.0f;
    p->colour = rgba;
    p->alpha = 1.0f;

    if (++next == maxParticles)
        next = 0;
}
