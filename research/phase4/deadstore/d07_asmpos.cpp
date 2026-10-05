// D07: does an __asm block that names a variable keep dead stores function-wide, or only across it?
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
__declspec(noinline) void A_mid(const CVec4 *s) { P p; CVec4 v; v = s[1]; __asm { mov eax, s } OVER(p, v) }
__declspec(noinline) void A_first(const CVec4 *s) { __asm { mov eax, s } P p; CVec4 v; v = s[1]; OVER(p, v) }
__declspec(noinline) void A_last(const CVec4 *s) { P p; CVec4 v; v = s[1]; OVER(p, v) __asm { mov eax, s } }
__declspec(noinline) void A_dead(const CVec4 *s) { if (0) { __asm mov eax, s } P p; CVec4 v; v = s[1]; OVER(p, v) }
__declspec(noinline) void A_reg(const CVec4 *s) { P p; CVec4 v; v = s[1]; __asm { xor eax, eax } OVER(p, v) }
__declspec(noinline) void A_none(const CVec4 *s) { P p; CVec4 v; v = s[1]; OVER(p, v) }
extern "C" __declspec(dllexport) void HarnessEntry() { A_mid(g_src); A_first(g_src); A_last(g_src); A_dead(g_src); A_reg(g_src); A_none(g_src); }
