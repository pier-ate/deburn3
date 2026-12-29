// Physics debug drawing (src/physics/partdebugdraw.cpp, 0x1319C0-0x132950): the damage model of a car, its bones,
// hinges and boxes, drawn as triangles and lines with the helpers at 0x43920-0x43EF0 (render/shadow.cpp).
#ifndef PHYSICS_PHYSICSDEBUG_H
#define PHYSICS_PHYSICSDEBUG_H

#include <xtl.h>
#include "core/colour.h"
#include "core/matrix.h"
#include "rw/rwcore.h"

// One vertex of the debug shader (0x20 bytes, the format in src/render/debugvertexformat.cpp). nx, ny and nz are no normal, in
// spite of their names: the shader skips the first and takes the other two as the texture coordinate. Nothing here has a texture, so
// they are not written; code that draws with one has a vertex type of its own (crashpickups.cpp).
struct __declspec(align(16)) CDebugVertex
{
    float x, y, z;                      // +0x00
    float pad0C, u, v;                   // +0x0C skipped; +0x10 u, v
    CRGBA colour;                       // +0x18
    float pad1C;                        // +0x1C skipped

    void SetPos(const CVec4 &p) { x = p.x; y = p.y; z = p.z; }
};

// An arrow as a line list: tail-tip, head1-tip, tip-head2, in one colour: 0x001319C0 (verts in
// EDI, colour in ECX, the points on the stack, ret 0x10). Also called from app/carviewer
// (0x137AB, 0x139B1).
struct CDebugArrow
{
    CDebugVertex v[6];

    void Set(const CVec4 &colour, const CVec4 &tail, const CVec4 &tip, const CVec4 &head1, const CVec4 &head2);
};

// An axis-aligned box, as filled in by GetBox (0x128D40), which leaves the greater coordinates in `max` and the smaller in `min`.
struct CDebugBox
{
    CVec4 max;
    CVec4 min;
};

// Drawing helpers (render/shadow.cpp). The game itself uses them too, for markers, pickups, ramps and the globe of the menus.
void BeginSimpleDraw();                                             // 0x00043920
void BindDrawTexture(void *texture);                              // 0x00043BF0 (texture in EAX; src/render/shadow.cpp)
void DrawTriStrip(const CMatrix *m, CDebugVertex *v, int n);   // 0x00043DF0 (m in EAX, cdecl)
void DrawLines(const CMatrix *m, CDebugVertex *v, int n);      // 0x00043EF0 (m in EAX, cdecl)
void ResetAlphaBlend();                                             // 0x00043B80 (render/shadow.cpp)

extern unsigned char g_texturedFlag;   // 0x004A1D2A (defined in shadow.cpp)

// BindDrawTexture(0) written out: stage 0 unbound and both stage-0 ops SELECTARG1 (diffuse).
// Must be __forceinline (0x1352A).
__forceinline void SetDebugUntextured()
{
    g_rwXbStageTexture[0] = NULL;
    RwXbSetStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    RwXbSetStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_texturedFlag = 0;
}

// What this file draws belongs to SCarDamage (DrawOverlay) and its SCarPartFx (GetBox, DrawBoxes, DrawRect).
#include "physics/cardamage.h"

#endif
