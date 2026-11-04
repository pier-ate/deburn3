// Harness driver for src/assets/assets_003.cpp: call sites shaped like the originals.
#include "assets/skin.h"

const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));
CVec4 g_vecOrigin;
CVec4 g_skinOut[128];                   // 0x005A8120 (the first stack param, out: esc439)

struct CModel { char pad[0x40]; char *parts; };
struct COwner { char pad[0x14]; char *anim; char pad2[0x45 - 0x18]; bool skinned; };

// 0x12eb25: mov edx,[edi+0x14]; add edx,0x500; mov byte [edi+0x45],1; mov ebx,[eax+0x40];
// push edx (bones); push 0x5a8120 (out); add ebx,0x1060; call
extern "C" __declspec(dllexport) void HarnessEntry(COwner *o, CModel *model)
{
    o->skinned = true;
    CSkinData *s = (CSkinData *)(model->parts + 0x1060);
    s->Skin(g_skinOut, (const CMatrix *)(o->anim + 0x500));
    model->parts = 0;
}
