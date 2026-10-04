// E44 (esc19): a register parameter first used late, in a function with an EBP frame (aligned local).
#include "core/vec2.h"
#include "core/vec4.h"
#include "core/conv.h"
void (*volatile g_fp)();
volatile int g0;
struct Spr {
    CVec2 pos, size;      // +0x00 +0x08
    CVec4 colour;         // +0x10
    int inv[2];           // +0x20
    float m28;            // +0x28
    char mode, kind;      // +0x2c
    char pad[0x3c - 0x2e];
    void (*draw)(Spr *); // +0x3c
    void Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int invX, int invY);
};
void Draw(Spr *s) { g0 = (int)s; }
void Spr::Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int invX, int invY)
{
#ifndef NOPIN
    CONV_STACK(invX); CONV_STACK(invY);
#endif
#if V == 0          // as src (B6ED0)
    CVec4 white; white.x = 1.0f; white.y = 1.0f; white.z = 1.0f; white.w = 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = white;
#elif V == 1        // no CVec2 temp
    CVec4 white; white.x = 1.0f; white.y = 1.0f; white.z = 1.0f; white.w = 1.0f;
    pos.x = anchor->x - pivot->x * size->x; pos.y = anchor->y - pivot->y * size->y;
    this->size = *size;
    colour = white;
#elif V == 2        // no aligned anything
    pos.x = anchor->x - pivot->x * size->x; pos.y = anchor->y - pivot->y * size->y;
    this->size = *size;
    colour.x = 1.0f; colour.y = 1.0f; colour.z = 1.0f; colour.w = 1.0f;
#elif V == 3        // this used first
    m28 = 0;
    CVec4 white; white.x = 1.0f; white.y = 1.0f; white.z = 1.0f; white.w = 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = white;
#endif
    draw = Draw;
    inv[0] = invX; inv[1] = invY;
    m28 = 0; mode = 0; kind = 0;
}
Spr g_spr[4];
CVec2 g_v[3];
double *volatile g_dk;
CVec2 *volatile g_k;
__declspec(noinline) Spr *Alloc(int i) { g_fp(); return &g_spr[i]; }
__declspec(noinline) void Caller(int i, int a)
{
#if defined(DBL)
    double d = a; g_dk = &d;
    Alloc(i)->Setup(&g_v[0], &g_v[1], &g_v[2], a, i);
#elif defined(LOCALS2)
    CVec2 k((float)a, 0.0f); g_k = &k;
    Alloc(i)->Setup(&g_v[0], &g_v[1], &g_v[2], a, i);
#elif defined(LOCALS)
    CVec2 size(38.0f, 38.0f), pivot(0.0f, 0.0f), anchor((float)a, 0.0f);
    Alloc(i)->Setup(&anchor, &pivot, &size, a, i);
#else
    Alloc(i)->Setup(&g_v[0], &g_v[1], &g_v[2], a, i);
#endif
}
extern "C" __declspec(dllexport) void HarnessEntry() { Caller(g0, g0 + 1); }
