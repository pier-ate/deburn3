// Harness driver for src/render/render_019.cpp: the emitter loop at 0x182F63 (call at 0x1830E9).
#include "render/sparkpool.h"
#include <xmmintrin.h>

struct COwner { char pad[0x1890]; CSparkPool pool; };
COwner g_owner;
float  g_time;
__m128 g_acc[4];

// esc499: the esc44/esc497 wrapper. The game's callers (0x182CB0, 0x183140) pass aligned locals by
// address; a direct call from this aligned body cost Add its register params (R11).
static __forceinline void AddSpark(CSparkPool *pool, const RwV3d &pos, const RwV3d &vel, float height, float time)
{
    pool->Add(pos, vel, height, time);
}

extern "C" __declspec(dllexport) void HarnessEntry(const RwV3d *base, float height, int n)
{
    __m128 p = g_acc[0];
    for (int i = n; i != 0; i--) {
        RwV3d pos, vel;
        __declspec(align(16)) float tmp[4];
        _mm_store_ps(tmp, p);
        pos.x = tmp[0]; pos.y = tmp[1]; pos.z = tmp[2];
        vel = *base;
        AddSpark(&g_owner.pool, pos, vel, height, g_time);
        height += g_time;
        p = _mm_add_ps(p, g_acc[1]);
    }
}
