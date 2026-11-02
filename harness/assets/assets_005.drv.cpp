// Harness driver for src/assets/assets_005.cpp: the only caller is 0x1162E9
// (five pushes, caller-pop).
#include "assets/skeldebug.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
static volatile int g_s;
CFont *volatile g_fontp;
CCameraHolder *g_cameraHolder;
struct CFont { int x; };
CFont g_debugFont;

void TransformPointsSSE(const CMatrix *model, CVec4 *out, const CVec4 *bones, int numBones)
{
    g_fp();
    out[numBones].x = model->row[0].x + (float)(int)bones;
}
PIN_FUNC(TransformPointsSSE);

// 0x14090: this=EDI, colour on the stack, ret 4. esc353: the loop counter takes ESI so `this` lands in
// EDI as in the game (the old body gave this=ESI); same form as harness/assets/assets_004.drv.cpp.
static volatile int g_lineCount;
void CLine3D::Draw(const CColourF *colour)
{
    CONV_STACK(colour);
    g_s = (int)colour;
    for (int k = g_lineCount; k < 3; k++)
        g_fp();
    a.x = b.y;
    g_fp();
    b.x = a.y;
}

void CText3D::Draw(CFont *font, const char *text, const CMatrix *view, float scale, const CColourF *colour)
{
    CONV_STACK(font); CONV_STACK(text); CONV_STACK(view); CONV_STACK(scale); CONV_STACK(colour);
    pos.x = scale;
    g_fp();
}

extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...) { g_fp(); *buf = *fmt; return 0; }
PIN_FUNC(sprintf);


struct CMeshOwner { CDebugMesh *mesh; CVec4 *verts; CVec4 *normals; };
extern "C" __declspec(dllexport) void HarnessEntry(CMeshOwner *o, CMatrix **m, char *flags)
{
    DrawMeshNormals(o->mesh, m[1], o->normals, o->verts, flags[4] != 0);
}
