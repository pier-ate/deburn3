// Skeleton debug drawing (assets_004, 0x156D50). Placeholder names for everything here: the bone
// pose builder, the camera and the 3D line/text helpers belong to other TUs.
#ifndef ASSETS_SKELDEBUG_H
#define ASSETS_SKELDEBUG_H

#include "core/inobject.h"
#include "core/matrix.h"

struct CSkeleton
{
    char           pad00[8];
    void          *bones;               // +0x08
    unsigned char *links;               // +0x0C pairs of bone indices
    char           pad10[0x18 - 0x10];
    unsigned char  numBones;            // +0x18
    char           pad19;
    unsigned char  numLinks;            // +0x1A

    void DrawDebug(const CMatrix *model, bool labels);  // 0x00156D50 (this=ESI, model=EAX, ret 4)
};

struct CColourF { float r, g, b, a; };

// A 3D line between two points; Draw is 0x00014090 (this=EDI, colour pushed, ret 4).
struct CLine3D
{
    CVec4 a, b;
    void Draw(const CColourF *colour);
};

struct CFont;
extern struct CAppState g_app;  // 0x004A4B90
#define g_debugFont IN_OBJECT(g_app, 0, CFont *)  // 0x004A4B90
// 0x000141D0: text at a point (this=EAX), ret 0x14.
struct CText3D
{
    CVec4 pos;
    void Draw(CFont *font, const char *text, const CMatrix *view, float scale, const CColourF *colour);
};

struct CCamera { char pad[0x20]; CQuatPos view; };
struct CCameraHolder { char pad[0x68]; CCamera *camera; };
extern class CViewCamera *g_currentView;  // 0x004D6520
#define g_cameraHolder IN_OBJECT(g_currentView, 0, CCameraHolder **)  // 0x004D6520

// 0x00038C00 (cdecl; render_008): transforms `count` points by a matrix (SSE asm); the skeleton
// code uses it to pose the bones in world space.
void TransformPointsSSE(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count);

// 0x00156F20 (assets_005; five stack arguments, callee-pop ret 0x14): draws each triangle's normal.
struct CDebugMesh;
void __stdcall DrawMeshNormals(CDebugMesh *mesh, const CMatrix *model, const CVec4 *normals,
                               const CVec4 *verts, bool labels);

#endif
