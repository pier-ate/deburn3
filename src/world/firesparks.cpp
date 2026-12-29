// The sparks that fly out of an exploding vehicle and trail smoke or fire (thrown by SFxCarRows::StartExplosionFire).
#include "core/vec4.h"
#include "core/conv.h"
#include "core/vec2.h"
#include "core/rdataconst.h"
#include "render/shapeparticles.h"

struct CB3EffectsManager;
extern CB3EffectsManager g_effectsManager;                          // 0x005A9A00

// A flying spark (SSparkParticle) leaves trails with SpawnSmokeAlongLine while it is alive.
#include "fx/effectsmanager.h"

// 0x00181A80 (fx/effectsmanager.cpp; what the parameters mean: fx/effectsmanager.h). kind = the kind of trail.
void __stdcall SpawnSmokeAlongLine(int kind, CB3EffectsManager *fx, const CVec4 *from, const CVec4 *to,
                                    const CVec4 *vel, float length, float more, const CVec2 *uv,
                                    float opacity, char *carry, bool force, bool secondRing);

// The pull on a spark, straight down (-9.8 metres per second, each second).
struct SGravity
{
    CVec4 v;
    SGravity()
    {
        v.x = 0.0f;
        v.y = kParticleGravity;
        v.z = 0.0f;
    }
};

// FUNCTION: 0x0018af90
// Moves the five sparks (SFxFireSys::m_sparks) for one frame (gravity applied after the step). Each one that is alive leaves trails of
// the three kinds in g_sparkKinds (they index g_fxParticleKinds, fx/effectsmanager.h). `life` is in seconds left and starts at 1; the trails
// have fewer and fainter puffs in the last 0.8 s. The road does not stop them. `vel *= dt` must stay a step of its own.
void __stdcall UpdateSparks(SSparkParticle *sparks, float dt)
{
    CONV_STACK(dt);
    static SGravity gravity;
    static int  g_sparkKinds[3] = { PARTICLE_SPARK_1, PARTICLE_SPARK_2, PARTICLE_SPARK_3 };   // 0x0041A560 (.data)
    static char g_sparkFlags[3];                            // 0x007547E0: the fraction each kind carries to the next step
    CVec2 uv(0.0f, 1.0f);
    SSparkParticle *p = sparks;
    int n = 5;
    do {
        if (p->life > 0.0f) {
            CVec4 oldPos;
            oldPos = p->pos;
            CVec4 vel;
            vel = p->vel;
            vel *= dt;
            CVec4 newPos = Vec4Add(oldPos, vel);
            float length = Vec4Sub(newPos, oldPos).Length();
            float fade;
            if (p->life > kPoint8)
                fade = 1.0f;
            else
                fade = p->life * 1.25f;
            for (int i = 0; i < 3; i++)
                SpawnSmokeAlongLine(g_sparkKinds[i], &g_effectsManager, &newPos, &oldPos, &p->vel, length, fade,
                                     &uv, fade, &g_sparkFlags[i], 1, 1);
            p->pos = newPos;
            p->vel += gravity.v * dt;
            p->life -= dt;
        }
        p++;
    } while (--n);
}
