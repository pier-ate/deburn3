// D08: asm that names a LOCAL (memory operand in the frame) between the ctor and the overwrites.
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
__declspec(noinline) void L_rd(const CVec4 *s) { P p; CVec4 v; v = s[1]; float t = s->w; __asm { movss xmm0, t } OVER(p, v) }
__declspec(noinline) void L_wr(const CVec4 *s) { P p; CVec4 v; __asm { xorps xmm0, xmm0 } __asm { movaps v, xmm0 } OVER(p, v) }
__declspec(noinline) void L_wr_first(const CVec4 *s) { CVec4 v; __asm { xorps xmm0, xmm0 } __asm { movaps v, xmm0 } P p; OVER(p, v) }
__declspec(noinline) void L_neg(const CVec4 *s) { P p; CVec4 v; v = -s[1]; OVER(p, v) }
__declspec(noinline) void L_neg_first(const CVec4 *s) { CVec4 v; v = -s[1]; P p; OVER(p, v) }
extern "C" __declspec(dllexport) void HarnessEntry() { L_rd(g_src); L_wr(g_src); L_wr_first(g_src); L_neg(g_src); L_neg_first(g_src); }
