// render_013 (config/tu_split.csv tu 72, 0x3C0D0-0x3C2A0, .CRT$XCU segment 66).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/shapeparticles.h"

extern const CVec4 kParticleColourScale;        // 0x003FBEE0 {0.5, 0.5, 0.5, 0}

// FUNCTION: 0x0003c0d0 ?AddParticle@CShapeParticlePool@@ (NONMATCHING: LTCG passes pos on the stack, the game in EAX; esc228 declaration orders (stack colour/size/time first, then the register params in 6 orders): every stack-first order 114, the old order 116, pos stays on the stack in all: the body decides (the game copies pos.x via EBX and y/z via XMM4/XMM3, interleaved with the disc maths); height XMM4 vs the game's XMM5; esc387: p computed after disc (124) and the pos/vel copies before the vy maths (128) both leave pos on the stack; best score 114)
// The body logic matches (bounce test, ring-buffer wrap); the differences follow from where pos
// lives: the game keeps it in ESI and copies pos/vel with EBX plus XMM3/XMM4 because it runs out
// of integer registers. Tried: struct vs memberwise copies, 5 parameter orders, a driver shaped
// like the real emitter (0x1839A5).
// Spawns one particle in the pool's ring buffer. `height` is the spawn height above the ground; if
// the particle will hit the ground in time, the y position and velocity just after its first
// bounce (restitution 0.6) are precomputed.
void CShapeParticlePool::AddParticle(const CVec4 &colour, float size, float time, float height,
                                     const RwV3d &spin, const RwV3d &vel, const RwV3d &pos)
{
    CShapeParticle *p = &particles[next];
    float vy = vel.y;
    if (vy < 0.0f && height <= 0.0f)
        vy = 0.0f - vy;
    float disc = vy * vy - height * -19.6f;

    p->pos.x = pos.x;
    p->pos.y = pos.y;
    p->pos.z = pos.z;
    p->landY = 0.0f;
    p->vel.x = vel.x;
    p->vel.y = vel.y;
    p->vel.z = vel.z;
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

    p->spin = spin;
    p->size = size;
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
