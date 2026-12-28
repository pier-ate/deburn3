// The sparks that fly out of a crashing vehicle and trail smoke or fire (thrown by SFxCarRows::StartExplosionFire).
#include "core/vec4.h"
#include "core/conv.h"
#include "core/vec2.h"
#include "core/rdataconst.h"
#include "render/shapeparticles.h"

struct CB3EffectsManager;
extern CB3EffectsManager g_effectsManager;                          // 0x005A9A00

// A flying spark (SSparkParticle) leaves trails with SpawnSparksAlongLine while it is alive.
#include "physics/corona.h"

// 0x00181A80 (physics/corona.cpp). kind = the kind of trail.
void __stdcall SpawnSparksAlongLine(int kind, CB3EffectsManager *fx, const CVec4 *newPos, const CVec4 *oldPos,
                                    const CVec4 *vel, float length, float fade, const CVec2 *uv,
                                    float width, char *flag, bool a, bool b);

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
// Moves the sparks (gravity applied after the step), leaving a fading trail for each live one.
// `vel *= dt` must stay a step of its own.
void __stdcall UpdateSparks(SSparkParticle *sparks, float dt)
{
    CONV_STACK(dt);
    static SGravity gravity;
    static int  g_sparkKinds[3] = { 0x17, 0x18, 0x19 };     // 0x0041A560 (.data)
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
                SpawnSparksAlongLine(g_sparkKinds[i], &g_effectsManager, &newPos, &oldPos, &p->vel, length, fade,
                                     &uv, fade, &g_sparkFlags[i], 1, 1);
            p->pos = newPos;
            p->vel += gravity.v * dt;
            p->life -= dt;
        }
        p++;
    } while (--n);
}
