// render_019 (config/tu_split.csv tu 81, 0x43FC0-0x44170, .CRT$XCU segment 75).
// TODO(merge): include the H1 H2 header-constant headers.
#include "render/sparkpool.h"
#include "core/maths.h"

// FUNCTION: 0x00043fc0 ?Add@CSparkPool@@  (NONMATCHING: LTCG puts the pool in EAX; the game passes it on the stack, pos in EAX)
// The arithmetic and stores follow the game; only the convention (and so the register allocation)
// differs. Tried: member, and free functions with the pool first, third and second.
// Same first-bounce precomputation as CShapeParticlePool::AddParticle (0x3C0D0), with gravity and
// restitution from the pool's config.
void CSparkPool::Add(const RwV3d &pos, const RwV3d &vel, float height, float time)
{
    int index = next;
    CSparkBlock *block = &blocks[index / 4];
    int slot = index & 3;
    CSpark *s = &block->spark[slot];
    if (++next == kMaxSparks)
        next = 0;

    float vy = vel.y;
    if (vy < 0.0f && height <= 0.0f)
        vy = 0.0f - vy;
    float disc = vy * vy - config->gravity * height * 2.0f;
    if (disc <= 0.0f) {
        s->pos = pos;
        s->landY = pos.y;
        s->vel = vel;
        s->landVelY = vel.y;
    } else {
        float t = (Sqrt(disc) + vy) * (-1.0f / config->gravity);
        float gt = config->gravity * t;
        float bounceVy = 0.0f - (gt + vy) * config->restitution - gt;
        s->pos = pos;
        s->landY = pos.y - height - bounceVy * t - config->gravity * 0.5f * t * t;
        s->vel = vel;
        s->landVelY = bounceVy;
    }
    block->startTime[slot] = time;
}
