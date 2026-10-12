// esc52_frame16 lab 2: FxImpact 0x184AD0's shape, reduced step by step, to find what keeps the hidden
// return slot of `vel = car->VelocityAt(&p)` out of vel's own slot (ours: 4 slots, game/lab S1: 3).
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc52_frame16/retslot2.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump "?R"
#include "core/vec4.h"
#include "core/conv.h"

struct Car {
    CVec4 vel, ang;
    __declspec(noinline) CVec4 VelocityAt(const CVec4 *p) const
    {
        CVec4 r;
        r.v = _mm_add_ps(vel.v, _mm_mul_ps(ang.v, p->v));
        return r;
    }
};
struct Racer { char pad[0x1920]; int m_1920; };
struct Def { char pad[0x34]; float m_34; };
struct Dmg { char pad[0x49c]; float m_49c; };
struct ImpCar : Car { Racer *racer; Def *def; Dmg *dmg; char m_210; };
static volatile float s_f;
__declspec(noinline) void __stdcall Sub(void *arg, CVec4 *vel2, const char *tbl, const CVec4 *p, const CVec4 *vel1,
                                        float h, float f, bool flag)
{
    s_f = vel2->x + p->y + vel1->z + h * f + (flag ? 1.0f : 0.0f) + (float)(int)arg + tbl[0];
}
char g_tbl[16];

#define BODY_HEAD \
    bool noRacer = car->racer->m_1920 == 0; bool flag; \
    if (car->m_210 || kind == 8) flag = true; else flag = false; \
    CVec4 p; p = *pos; \
    CVec4 vel1; vel1 = car->VelocityAt(&p); \
    CVec4 vel2; vel2 = car2->VelocityAt(&p);
#define SIG(n) __declspec(noinline) void __stdcall R##n(int kind, ImpCar *car, void *arg, const Car *car2, const CVec4 *pos)
// R1: the FxImpact shape
SIG(1) { CONV_STACK(arg); CONV_STACK(car2); CONV_STACK(pos); BODY_HEAD
    float h = p.y - car->def->m_34 + car->dmg->m_49c;
    switch (kind) { case 3: case 5: case 6: case 8: { float f; if (noRacer) f = 1.5f; else f = 1.0f;
        Sub(arg, &vel2, g_tbl, &p, &vel1, h, f, flag); break; } } }
// R2: no switch
SIG(2) { CONV_STACK(arg); CONV_STACK(car2); CONV_STACK(pos); BODY_HEAD
    float h = p.y - car->def->m_34 + car->dmg->m_49c;
    float f; if (noRacer) f = 1.5f; else f = 1.0f;
    Sub(arg, &vel2, g_tbl, &p, &vel1, h, f, flag); }
// R3: h is a constant
SIG(3) { CONV_STACK(arg); CONV_STACK(car2); CONV_STACK(pos); BODY_HEAD
    float h = 3.0f;
    switch (kind) { case 3: case 5: case 6: case 8: { float f; if (noRacer) f = 1.5f; else f = 1.0f;
        Sub(arg, &vel2, g_tbl, &p, &vel1, h, f, flag); break; } } }
// R4: no CONV_STACK
SIG(4) { BODY_HEAD
    float h = p.y - car->def->m_34 + car->dmg->m_49c;
    switch (kind) { case 3: case 5: case 6: case 8: { float f; if (noRacer) f = 1.5f; else f = 1.0f;
        Sub(arg, &vel2, g_tbl, &p, &vel1, h, f, flag); break; } } }
// R5: the call unconditional, switch-free, constant f/flag
SIG(5) { CONV_STACK(arg); CONV_STACK(car2); CONV_STACK(pos); BODY_HEAD
    Sub(arg, &vel2, g_tbl, &p, &vel1, 2.0f, 5.0f, noRacer && flag); }

ImpCar g_car; Car g_car2; CVec4 g_pos;
extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
    R1(k, &g_car, 0, &g_car2, &g_pos); R2(k, &g_car, 0, &g_car2, &g_pos); R3(k, &g_car, 0, &g_car2, &g_pos);
    R4(k, &g_car, 0, &g_car2, &g_pos); R5(k, &g_car, 0, &g_car2, &g_pos);
}
