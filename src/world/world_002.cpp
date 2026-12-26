// World environment + pickups (config/tu_split.csv tu 485, 0x18AF90-0x18B150): the spark
// particles. Names are placeholders.
#include "core/vec4.h"
#include "core/conv.h"
#include "core/vec2.h"
#include "core/rdataconst.h"            // g_k3A5600
#include "render/shapeparticles.h"

struct CB3EffectsManager;
extern CB3EffectsManager g_effectsManager;                          // 0x005A9A00

// A flying spark: leaves trails with SpawnSparksAlongLine while it is alive (stride 0x30).
struct SSparkParticle
{
    CVec4 pos;                                  // +0x00
    CVec4 vel;                                  // +0x10
    float life;                                 // +0x20
    char  pad24[0x30 - 0x24];
};

// 0x00181A80 (corona.cpp, not yet decompiled): this=EAX is the trail kind, the rest on the stack.
void __stdcall SpawnSparksAlongLine(int kind, CB3EffectsManager *fx, const CVec4 *newPos, const CVec4 *oldPos,
                                    const CVec4 *vel, float length, float fade, const CVec2 *uv,
                                    float width, char *flag, bool a, bool b);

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
// match_m27: the step scales the vel copy in place (`vel *= dt`) and adds it; `Vec4Add(oldPos, vel * dt)`
// swaps the XMM numbers of pos and vel.
// Moves the sparks (gravity applied after the step), leaving a fading trail for each live one.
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
            if (p->life > g_k3A5600)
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
