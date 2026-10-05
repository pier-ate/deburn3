// D10: reading the copied vector back through different access paths between ctor and overwrites.
#include <float.h>
#include "core/vec4.h"
volatile int g_sink;
CVec4 g_v[4];
CVec4 *volatile g_src = g_v;
struct V3 { float x, y, z; };
struct P { float pos[3]; float vel[3]; int flags; float volume, pitch, range; int prio;
    P() { pos[0] = pos[1] = pos[2] = FLT_MIN; flags = 0; vel[0] = vel[1] = vel[2] = 0.0f;
          volume = range = pitch = -1.0f; prio = -1; } };
__declspec(noinline) void Use(const void *p) { const int *q = (const int *)p; for (int i = 0; i < 11; i++) g_sink += q[i]; }
#define REST p.pos[0] = s->x; p.pos[1] = s->y; p.pos[2] = s->z; p.volume = s->w; Use(&p);
__declspec(noinline) void R_member(const CVec4 *s) { P p; CVec4 v; v = s[1]; p.vel[0] = v.x; p.vel[1] = v.y; p.vel[2] = v.z; REST }
__declspec(noinline) void R_fptr(const CVec4 *s) { P p; CVec4 v; v = s[1]; const float *f = &v.x; p.vel[0] = f[0]; p.vel[1] = f[1]; p.vel[2] = f[2]; REST }
__declspec(noinline) void R_v3cast(const CVec4 *s) { P p; CVec4 v; v = s[1]; *(V3 *)p.vel = *(const V3 *)&v; REST }
__declspec(noinline) void R_get(const CVec4 *s) { P p; CVec4 v; v = s[1]; p.vel[0] = v.GetX(); p.vel[1] = v.GetY(); p.vel[2] = v.GetZ(); REST }
__declspec(noinline) void R_ss(const CVec4 *s) { P p; CVec4 v; v = s[1]; _mm_store_ss(&p.vel[0], v.v); p.vel[1] = v.y; p.vel[2] = v.z; REST }
__declspec(noinline) void R_ref(const CVec4 *s) { P p; const CVec4 &v = s[1]; p.vel[0] = v.x; p.vel[1] = v.y; p.vel[2] = v.z; REST }
extern "C" __declspec(dllexport) void HarnessEntry() { R_member(g_src); R_fptr(g_src); R_v3cast(g_src); R_get(g_src); R_ss(g_src); R_ref(g_src); }
