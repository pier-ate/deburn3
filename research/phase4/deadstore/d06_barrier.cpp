// D06: what between the constructor and the overwrites keeps the dead default stores?
#include <float.h>
#include "core/vec4.h"
volatile int g_sink;
CVec4 g_v[4];
CVec4 *volatile g_src = g_v;
struct P { float pos[3]; float vel[3]; int flags; float volume, pitch, range; int prio;
    P() { pos[0] = pos[1] = pos[2] = FLT_MIN; flags = 0; vel[0] = vel[1] = vel[2] = 0.0f;
          volume = range = pitch = -1.0f; prio = -1; } };
__declspec(noinline) void Use(const void *p) { const int *q = (const int *)p; for (int i = 0; i < 11; i++) g_sink += q[i]; }
#define OVER(p, v) p.vel[0] = v.x; p.vel[1] = v.y; p.vel[2] = v.z; p.pos[0] = s->x; p.pos[1] = s->y; p.pos[2] = s->z; p.volume = s->w; Use(&p);
__declspec(noinline) void B_plain(const CVec4 *s) { P p; CVec4 v; v = s[1]; OVER(p, v) }
__declspec(noinline) void B_asm(const CVec4 *s) { P p; CVec4 v; v = s[1]; __asm { nop } OVER(p, v) }
__declspec(noinline) void B_store(const CVec4 *s) { P p; CVec4 v; _mm_store_ps(&v.x, s[1].v); OVER(p, v) }
__declspec(noinline) void B_load(const CVec4 *s) { P p; CVec4 v; v.v = _mm_load_ps(&s[1].x); OVER(p, v) }
__declspec(noinline) void B_neg(const CVec4 *s) { P p; CVec4 v; v = -s[1]; OVER(p, v) }
__declspec(noinline) void B_ctor(const CVec4 *s) { P p; CVec4 v(s[1].v); OVER(p, v) }
extern "C" __declspec(dllexport) void HarnessEntry() { B_plain(g_src); B_asm(g_src); B_store(g_src); B_load(g_src); B_neg(g_src); B_ctor(g_src); }
