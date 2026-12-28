// Harness driver for the CVec2 header-inline copy: two `p - v * s` chains like the original
// caller 0x51970 (HUD). `#pragma inline_depth(0)` forces the out-of-line copies (ltcg-matching.md "Header inline functions").
#include "core/vec2.h"

struct CBody  { CVec2 pos; CVec2 vel; };
struct COwner { char pad[0x2c]; CBody *body; char pad2[0x3c - 0x30]; float rate; };
COwner g_owners[4];
float  g_f[8];

#pragma inline_depth(0)

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    COwner *w = &g_owners[i];
    float s = w->rate * 0.5f;
    CBody *b = w->body;
    b->pos = b->pos - b->vel * s;
    g_f[5] = s + 1.0f;
    CBody *c = g_owners[0].body;
    c->pos = c->pos - c->vel * g_f[5];
}

#pragma inline_depth()
