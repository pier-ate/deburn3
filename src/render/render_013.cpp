// render_013 (config/tu_split.csv tu 72, 0x3C0D0-0x3C2A0, .CRT$XCU segment 66).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/shapeparticles.h"

#include "core/vec4init.h"
extern SVec4Init kParticleColourScaleData;  // 0x003FBEE0 {0.5, 0.5, 0.5, 0}
#define kParticleColourScale ((const CVec4 &)kParticleColourScaleData)

// esc499: the game loads all three components before storing any (x through EBX, y/z through
// XMM4/XMM3): the arguments of an inline setter, not three member copies.
static __forceinline void SetV3(RwV3d &d, float x, float y, float z)
{
    d.x = x;
    d.y = y;
    d.z = z;
}

// FUNCTION: 0x0003c0d0 ?AddParticle@CShapeParticlePool@@
// esc613 MATCH (16 -> 0): spin written through `RwV3d *sp = &p->spin` (a `float *` slot on spin.z alone also
// matched). History: (NONMATCHING esc499 114 -> 16, conv SAME: pos on the stack was R11 from the driver's EmitDebris (CVec4 dir/col, &col passed): the call now goes through an esc44 wrapper (SpawnShapeParticle) -> 82; pos/vel written through the inline SetV3(d, x, y, z) (all three loaded before any store: x via EBX, y/z via XMM4/XMM3, height XMM5) -> 20; spin memberwise -> 16; left: the spin z store/colour pointer load scheduled after the size store (4 moved rows); tried for it: SetV3 spin, size first, c before/after spin, size or start (all worse); esc515: `p->spin = spin` (23), a size local, `time += 4.0f`, a colour pointer local (all 16); earlier: LTCG passed pos on the stack, the game in EAX; esc228 declaration orders (stack colour/size/time first, then the register params in 6 orders): every stack-first order 114, the old order 116, pos stays on the stack in all: the body decides (the game copies pos.x via EBX and y/z via XMM4/XMM3, interleaved with the disc maths); height XMM4 vs the game's XMM5; esc387: p computed after disc (124) and the pos/vel copies before the vy maths (128) both leave pos on the stack; best score 114)
// The body logic matches (bounce test, ring-buffer wrap).
// Spawns one particle in the pool's ring buffer. `height` is the spawn height above the ground; if
// the particle will hit the ground in time, the y position and velocity just after its first
// bounce (restitution 0.6) are precomputed.
void CShapeParticlePool::AddParticle(const CVec4 &colour, float size, float time, float height,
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

    RwV3d *sp = &p->spin;   // esc613: through a named sub-object pointer (esc610/esc612): spin.z no longer sinks
    sp->x = spin.x;
    sp->y = spin.y;
    sp->z = spin.z;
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec4init.h"
extern const float kParticleGravity = -9.8f;             // 0x00387464
SVec4Init kParticleColourScaleData = { 0.5f, 0.5f, 0.5f, 0.0f }; // 0x003FBEE0
// ==== end of data ====
