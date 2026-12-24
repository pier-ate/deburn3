// Stand-ins for 0xE8260 (p211_fe): FeCopySprite 0xD3CB0 (dst=EAX, src=ECX, caller-pop; a leaf) and a
// caller with the original set-up (0xE99D4: this=ECX, index=EAX, up=DL).
#include "frontend/C_vt_003AB500.h"
#include "frontend/feicons.h"

// l3x: a COMDAT as in the owning TU (callers treat it as clobbering every register: 0xE5570 93 -> 30 alone).
extern inline __declspec(noinline) void FeCopySprite(const CFeSpriteDef *src, CFeSpriteDef *dst)
{
    const int *s = (const int *)src;
    int *d = (int *)dst;
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
    d[3] = s[3];
    dst->colour = src->colour;
    for (int i = 8; i < 16; i++)
        d[i] = s[i];
}

extern CB3PostEventComponent g_w500;
extern "C" __declspec(dllexport) void HarnessRowMove(int index, int up)
{
    g_w500.Func_E8260(index, up != 0);
}
