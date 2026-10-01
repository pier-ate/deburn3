// Harness driver for src/assets/assets_003.cpp: call sites shaped like the originals.
#include "assets/skin.h"

const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));
CVec4 g_vecOrigin;
CMatrix g_bones[32];                    // 0x005A8120

struct CModel { char pad[0x40]; char *parts; };
struct COwner { char pad[0x10]; CModel *model; char pad2[0x45 - 0x14]; bool skinned; };

// 0x12eb25: mov byte [edi+0x45],1; mov ebx,[eax+0x40]; push out; push bones; add ebx,0x1060; call
extern "C" __declspec(dllexport) void HarnessEntry(COwner *o, CVec4 *out)
{
    o->skinned = true;
    CSkinData *s = (CSkinData *)(o->model->parts + 0x1060);
    s->Skin(out, g_bones);
    o->model->parts = 0;
}
