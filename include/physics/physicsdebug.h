// Physics debug drawing (physics_003, 0x1319C0-0x132950; placeholder names). Immediate-mode
// triangles and lines through the render module's helpers at 0x43920-0x43EF0 (render/shadow.cpp
// range). The owner object lives at +0x300 in the object passed in ECX to 0x131F60.
#ifndef PHYSICS_PHYSICSDEBUG_H
#define PHYSICS_PHYSICSDEBUG_H

#include <xtl.h>
#include "core/colour.h"
#include "core/matrix.h"
#include "rw/rwcore.h"

// One immediate-mode vertex (0x20 bytes): position, unused normal, packed colour.
struct __declspec(align(16)) CDebugVertex
{
    float x, y, z;                      // +0x00
    float nx, ny, nz;                   // +0x0C (not written)
    CRGBA colour;                       // +0x18
    float pad1C;                        // +0x1C

    void SetPos(const CVec4 &p) { x = p.x; y = p.y; z = p.z; }
};

// An arrow as a line list: tail-tip, head1-tip, tip-head2, in one colour: 0x001319C0 (verts in
// EDI, colour in ECX, the points on the stack, ret 0x10). Also called from app/boottask
// (0x137AB, 0x139B1).
struct CDebugArrow
{
    CDebugVertex v[6];

    void Set(const CVec4 &colour, const CVec4 &tail, const CVec4 &tip, const CVec4 &head1, const CVec4 &head2);
};

// An axis-aligned box (min, max), as returned by 0x128D40.
struct CDebugBox
{
    CVec4 min;
    CVec4 max;
};

// Render-module helpers (placeholder names; render/shadow.cpp range, not decompiled yet).
void BeginDebugDraw();                                              // 0x00043920
void BindShadowTexture(void *texture);                              // 0x00043BF0 (texture in EAX; src/render/shadow.cpp)
void DrawDebugTriStrip(const CMatrix *m, CDebugVertex *v, int n);   // 0x00043DF0 (m in EAX, cdecl)
void DrawDebugLines(const CMatrix *m, CDebugVertex *v, int n);      // 0x00043EF0 (m in EAX, cdecl)
void ResetAlphaBlend();                                             // 0x00043B80 (render/shadow.cpp)
void DrawShadowConst5(int a, int b);                                // 0x00043EC0 (render/shadow.cpp; cdecl: vertices, count; mode 5, stride 0x20)

extern unsigned char g_debugTextured;   // 0x004A1D2A (placeholder name; shadow.cpp's flag is 0x4A1D29)

// The untextured branch of SetDebugTexture, inlined at its call sites: stage 0 unbound and both
// stage-0 ops SELECTARG1 (diffuse). MERGE ITEM: belongs with SetDebugTexture in the render headers.
// esc525: __forceinline: CBootTask::Render (0x134D0) inlines it at 0x1352A even past the game's -inlT56 budget.
__forceinline void SetDebugUntextured()
{
    g_rwXbStageTexture[0] = NULL;
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_debugTextured = 0;
}

struct CPhysicsDebug
{
    char          pad00[0x10];
    const CMatrix *m_matrix;            // +0x10 the drawn object's matrix (its +0x40 is the model)
    void          *m_owner;             // +0x14 (set from ECX by 0x131F60)
    void          *m_model;             // +0x18 (m_matrix's +0x40)

    char          pad1C[0x38 - 0x1C];
    int           m_type;               // +0x38 (switched on by GetBox)

    // 0x00128D40 (physics_002; this=ECX, part=EAX, out on the stack, ret 4).
    void GetBox(int part, CDebugBox *out);
    // 0x00131A80 (this on the stack, ret 4): the seven part boxes as 0.6/1/0.6 wireframes.
    void DrawBoxes();
    // 0x00131E30 (this on the stack, ret 0x20): a vertical quad (triangle strip)
    // (x0, y1, z0), (x0, y0, z0), (x1, y1, z1), (x1, y0, z1).
    void DrawRect(float x0, float y0, float z0, float x1, float y1, float z1, const CVec4 *colour);
};


// ---- added by p332_phys: 0x131F60 ----
// The vehicle physics block that owns the overlay (this = ECX, dbg and the drawn object's matrix on the
// stack, ret 8): draws wheel arrows, suspension rects and the part boxes. DrawBoxes included.
struct CPhysicsBody
{
    void DrawOverlay(CPhysicsDebug *dbg, const CMatrix *matrix);    // 0x00131F60
};

#endif
