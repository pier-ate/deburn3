// Physics debug drawing (src/physics/partdebugdraw.cpp, 0x1319C0-0x132950): the damage model of a car, its bones,
// hinges and boxes, drawn as triangles and lines with the helpers at 0x43920-0x43EF0 (render/shadow.cpp).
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

// Drawing helpers (render/shadow.cpp).
void BeginDebugDraw();                                              // 0x00043920
void BindDrawTexture(void *texture);                              // 0x00043BF0 (texture in EAX; src/render/shadow.cpp)
void DrawDebugTriStrip(const CMatrix *m, CDebugVertex *v, int n);   // 0x00043DF0 (m in EAX, cdecl)
void DrawDebugLines(const CMatrix *m, CDebugVertex *v, int n);      // 0x00043EF0 (m in EAX, cdecl)
void ResetAlphaBlend();                                             // 0x00043B80 (render/shadow.cpp)

extern unsigned char g_texturedFlag;   // 0x004A1D2A (shadow.cpp's flag is 0x4A1D29)

// The untextured branch of SetDebugTexture: stage 0 unbound and both stage-0 ops SELECTARG1 (diffuse).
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
