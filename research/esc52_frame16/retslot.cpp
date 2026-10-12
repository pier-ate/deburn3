// esc52_frame16: which source shapes let the hidden return slot of `x = f()` share a stack slot with a
// named CVec4 (game 0x184AD0 / 0x1270D0: both returns go through vel2's own slot, then a self-copy).
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc52_frame16/retslot.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump S
// and read each S<n>'s `sub esp`.
#include "core/vec4.h"

struct Car {
    CVec4 vel, ang;
    __declspec(noinline) CVec4 VelocityAt(const CVec4 *p) const
    {
        CVec4 r;
        r.v = _mm_add_ps(vel.v, _mm_mul_ps(ang.v, p->v));
        return r;
    }
};
__declspec(noinline) void Use(const CVec4 *a, const CVec4 *b, const CVec4 *c, int id)
{
    static volatile float s;
    s = a->x + b->y + c->z + (float)id;
}
struct POD4 { __m128 v; };

#define HEAD(n) __declspec(noinline) void S##n(const Car *c1, const Car *c2, const CVec4 *pos)
// 1: game form today: CVec4 p; p = *pos; v1 = ..; v2 = ..
HEAD(1) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; v2 = c2->VelocityAt(&p); Use(&p, &v1, &v2, 1); }
// 2: both direct init
HEAD(2) { CVec4 p; p = *pos; CVec4 v1 = c1->VelocityAt(&p); CVec4 v2 = c2->VelocityAt(&p); Use(&p, &v1, &v2, 2); }
// 3: declared together up front, assigned
HEAD(3) { CVec4 p, v1, v2; p = *pos; v1 = c1->VelocityAt(&p); v2 = c2->VelocityAt(&p); Use(&p, &v1, &v2, 3); }
// 4: p copy-init, v1/v2 assigned
HEAD(4) { CVec4 p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; v2 = c2->VelocityAt(&p); Use(&p, &v1, &v2, 4); }
// 5: v1 assigned, v2 direct init
HEAD(5) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2 = c2->VelocityAt(&p); Use(&p, &v1, &v2, 5); }
// 6: POD struct locals (no ctor, implicit copy)
HEAD(6) { CVec4 p; p = *pos; POD4 v1, v2; v1.v = c1->VelocityAt(&p).v; v2.v = c2->VelocityAt(&p).v; Use(&p, (CVec4 *)&v1, (CVec4 *)&v2, 6); }
// 7: __m128 locals
HEAD(7) { CVec4 p; p = *pos; __m128 v1 = c1->VelocityAt(&p).v; __m128 v2 = c2->VelocityAt(&p).v; Use(&p, (CVec4 *)&v1, (CVec4 *)&v2, 7); }
// 8: v2 = temp copied via a by-value CVec4 assignment from a named copy
HEAD(8) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; v2 = CVec4(c2->VelocityAt(&p).v); Use(&p, &v1, &v2, 8); }
// 9: v1 direct, v2 assigned
HEAD(9) { CVec4 p; p = *pos; CVec4 v1 = c1->VelocityAt(&p); CVec4 v2; v2 = c2->VelocityAt(&p); Use(&p, &v1, &v2, 9); }
// 10: the second call in its own block assigning a pre-declared v2
HEAD(10) { CVec4 p; p = *pos; CVec4 v1, v2; v1 = c1->VelocityAt(&p); { v2 = c2->VelocityAt(&p); } Use(&p, &v1, &v2, 10); }
// 11: memberwise CVec4 copy (x,y,z,w)
HEAD(11) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; CVec4 t = c2->VelocityAt(&p); v2.v = t.v; Use(&p, &v1, &v2, 11); }
// 12: p not a copy, pass pos directly
HEAD(12) { CVec4 v1; v1 = c1->VelocityAt(pos); CVec4 v2; v2 = c2->VelocityAt(pos); Use(pos, &v1, &v2, 12); }

// 13-16: the same as S1 but the consumer lets a pointer escape (stand-in style)
const CVec4 *volatile g_keep;
void (*volatile g_fp)(const void *);
__declspec(noinline) void UseKeep(const CVec4 *a, const CVec4 *b, const CVec4 *c, int id) { g_keep = b; Use(a, b, c, id); }
__declspec(noinline) void UseFp(const CVec4 *a, const CVec4 *b, const CVec4 *c, int id) { g_fp(b); Use(a, b, c, id); }
__declspec(noinline) void UseFpPlain(const CVec4 *a, const CVec4 *b, const CVec4 *c, int id) { ((void (*)())g_fp)(); Use(a, b, c, id); }
HEAD(13) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; v2 = c2->VelocityAt(&p); UseKeep(&p, &v1, &v2, 13); }
HEAD(14) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; v2 = c2->VelocityAt(&p); UseFp(&p, &v1, &v2, 14); }
HEAD(15) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; v2 = c2->VelocityAt(&p); UseFpPlain(&p, &v1, &v2, 15); }
// 16: the callee keeps the pointer of v2 (third) instead of v1
__declspec(noinline) void UseKeepC(const CVec4 *a, const CVec4 *b, const CVec4 *c, int id) { g_keep = c; Use(a, b, c, id); }
HEAD(16) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; v2 = c2->VelocityAt(&p); UseKeepC(&p, &v1, &v2, 16); }
// 17: both pointers stored to globals; 18: v2 kept, v1 to an opaque call; 19: both to opaque calls;
// 20: only p kept
const CVec4 *volatile g_keep2;
__declspec(noinline) void UseKeepBC(const CVec4 *a, const CVec4 *b, const CVec4 *c, int id) { g_keep = c; g_keep2 = b; Use(a, b, c, id); }
__declspec(noinline) void UseKeepCFpB(const CVec4 *a, const CVec4 *b, const CVec4 *c, int id) { g_keep = c; g_fp(b); Use(a, b, c, id); }
__declspec(noinline) void UseFpBC(const CVec4 *a, const CVec4 *b, const CVec4 *c, int id) { g_fp(c); g_fp(b); Use(a, b, c, id); }
__declspec(noinline) void UseKeepA(const CVec4 *a, const CVec4 *b, const CVec4 *c, int id) { g_keep = a; Use(a, b, c, id); }
HEAD(17) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; v2 = c2->VelocityAt(&p); UseKeepBC(&p, &v1, &v2, 17); }
HEAD(18) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; v2 = c2->VelocityAt(&p); UseKeepCFpB(&p, &v1, &v2, 18); }
HEAD(19) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; v2 = c2->VelocityAt(&p); UseFpBC(&p, &v1, &v2, 19); }
HEAD(20) { CVec4 p; p = *pos; CVec4 v1; v1 = c1->VelocityAt(&p); CVec4 v2; v2 = c2->VelocityAt(&p); UseKeepA(&p, &v1, &v2, 20); }

Car g_c1, g_c2;
CVec4 g_pos;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    S1(&g_c1, &g_c2, &g_pos); S2(&g_c1, &g_c2, &g_pos); S3(&g_c1, &g_c2, &g_pos); S4(&g_c1, &g_c2, &g_pos);
    S5(&g_c1, &g_c2, &g_pos); S6(&g_c1, &g_c2, &g_pos); S7(&g_c1, &g_c2, &g_pos); S8(&g_c1, &g_c2, &g_pos);
    S9(&g_c1, &g_c2, &g_pos); S10(&g_c1, &g_c2, &g_pos); S11(&g_c1, &g_c2, &g_pos); S12(&g_c1, &g_c2, &g_pos);
    S13(&g_c1, &g_c2, &g_pos); S14(&g_c1, &g_c2, &g_pos); S15(&g_c1, &g_c2, &g_pos); S16(&g_c1, &g_c2, &g_pos);
    S17(&g_c1, &g_c2, &g_pos); S18(&g_c1, &g_c2, &g_pos); S19(&g_c1, &g_c2, &g_pos); S20(&g_c1, &g_c2, &g_pos);
}
