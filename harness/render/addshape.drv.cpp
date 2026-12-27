// Harness driver for src/render/addshape.cpp, shaped like the debris emitter that calls it
// (0x183795 loop, call at 0x1839A5): a big __stdcall-like function (ret 0x20) whose own pointer
// parameter is passed straight on as pos, with vel/spin as unaligned stack locals, the height
// loaded from its parameter, and a random-direction helper (0x17E600) called each iteration.
#include "render/shapeparticles.h"
#include "common/pin.h"

#include "core/vec4init.h"
extern const float kParticleGravity = -9.8f;                     // 0x00387464 (q8x: defined in src/render/shapeparticles.cpp)
CVec4F kParticleColourScale(0.5f, 0.5f, 0.5f, 0.0f);             // 0x003FBEE0 (the same)

struct CDebrisSet { char pad[0x64578]; float time; CShapeParticlePool *pool[4]; };
CDebrisSet g_set;
CVec4 g_random;
float g_sizes[4];

CVec4 *(*g_randomHook)();
CVec4 *RandomDirection() { return g_randomHook(); }     // 0x17E600

// esc499: the esc44/esc497 wrapper. EmitDebris holds CVec4 dir/col and passes &col; calling
// AddParticle directly cost its EAX param (R11). The wrapper forwards pointers only.
static __forceinline void SpawnShapeParticle(CShapeParticlePool *pool, const CVec4 &col, float size,
                                             float time, float height, const RwV3d &spin,
                                             const RwV3d &vel, const RwV3d &pos)
{
    pool->AddParticle(col, size, time, height, vel, spin, pos);
}

void __stdcall EmitDebris(CDebrisSet *set, const RwV3d *pos, int count, float speed,
                          const CVec4 *colour, float spread, float height, float size)
{
    int pool = 0;
    for (int i = count; i != 0; i--) {
        CVec4 dir = *RandomDirection();
        dir.Normalise();
        RwV3d vel, spin;
        vel.x = dir.x * speed;
        vel.y = dir.y * speed + spread;
        vel.z = dir.z * speed;
        spin.x = dir.y * spread;
        spin.y = dir.x * spread;
        spin.z = dir.z * size * size;
        CVec4 col = *colour;
        SpawnShapeParticle(set->pool[pool], col, g_sizes[pool], set->time, height, spin, vel, *pos);
        if (++pool == 4)
            pool = 0;
    }
}
PIN_FUNC(EmitDebris);

extern "C" __declspec(dllexport) void HarnessEntry(const RwV3d *pos, int n)
{
    EmitDebris(&g_set, pos, n, 2.0f, &g_random, 1.0f, 0.5f, 3.0f);
}
