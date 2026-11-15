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

// 0x14090 CLine3D::Draw and 0x141D0 CText3D::Draw: the real bodies, linked by assets_005.line3d.cpp (esc674; the
// stand-ins that were here wrote into the line / text object).

extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...) { g_fp(); *buf = *fmt; return 0; }
PIN_FUNC(sprintf);


struct CMeshOwner { CDebugMesh *mesh; CVec4 *verts; CVec4 *normals; };
extern "C" __declspec(dllexport) void HarnessEntry(CMeshOwner *o, CMatrix **m, char *flags)
{
    DrawMeshNormals(o->mesh, m[1], o->normals, o->verts, flags[4] != 0);
}
