// Vehicle/collision debug display (placeholder names). One instance lives inside the application
// object at 0x004A4B90 + 0x710 (app/appstate.h's `debug` bytes, 0x1EE0 bytes). The per-frame
// debug pass 0x13FB0 tests the flag bytes and calls the draw functions of vehicle_006/007/008.
#ifndef VEHICLE_DEBUGDISPLAY_H
#define VEHICLE_DEBUGDISPLAY_H

#include "core/matrix.h"

struct CCarEntity;

// dst[i] = src[i].xyz * m, in SSE asm. The same function as render_008's TransformPointsSSE
// (out-of-line copy 0x00038C00), which the game inlines here: MERGE ITEM, it belongs in
// core/matrix.h as one `inline` definition.
inline void DebugTransformPoints(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count)
{
#if defined(_M_IX86)
    __asm {
        mov     esi, m
        movaps  xmm4, [esi]
        movaps  xmm5, [esi + 0x10]
        movaps  xmm6, [esi + 0x20]
        movaps  xmm7, [esi + 0x30]
        mov     esi, src
        mov     edi, dst
        mov     ecx, count
    next:
        movss   xmm0, [esi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, xmm4
        addps   xmm0, xmm7
        movss   xmm1, [esi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm5
        addps   xmm0, xmm1
        movss   xmm1, [esi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm6
        addps   xmm0, xmm1
        movaps  [edi], xmm0
        add     edi, 0x10
        add     esi, 0x10
        dec     ecx
        jnz     next
    }
#else
    for (int i = 0; i < count; i++)
        dst[i] = TransformPoint(*m, src[i]);
#endif
}

// A plain three-float point, as stored by the collision debug buffers.
struct CDebugPoint
{
    float x, y, z;
};

// Collision triangles recorded for one car during a frame (0xD84 bytes).
struct CDebugTriList
{
    CDebugPoint   v[288];               // +0x000 three per triangle; v[3*count..] is the pending one
    unsigned int  count;                // +0xD80
};

// A model whose bounding triangles are drawn (only the fields read here).
struct CDebugHull
{
    char          pad00[8];
    CVec4        *verts;                // +0x08
    char          pad0C[0x18 - 0x0C];
    unsigned char numVerts;             // +0x18
};

// One transformed hull to draw (0x70 bytes).
struct CDebugHullEntry
{
    CMatrix        matrix;              // +0x00
    CDebugHull    *hull;                // +0x40
    unsigned char  numTris;             // +0x44
    char           pad45[0x70 - 0x45];
};

struct CDebugDisplay
{
    bool            enabled;            // +0x00
    bool            b01;                // +0x01
    bool            b02;                // +0x02
    bool            b03;                // +0x03
    bool            showSkeletons;      // +0x04 (passed to CSkeleton::DrawDebug)
    bool            b05;                // +0x05
    bool            show06;             // +0x06 -> 0x116CB0
    bool            show07;             // +0x07 -> 0x116270
    bool            show08;             // +0x08 -> 0x116310
    bool            b09;                // +0x09
    bool            b0A;                // +0x0A
    bool            b0B;                // +0x0B
    bool            showCollisionTris;  // +0x0C -> 0x116E30
    bool            b0D;                // +0x0D
    bool            b0E;                // +0x0E
    bool            b0F;                // +0x0F
    bool            showHulls;          // +0x10 -> 0x1170B0
    bool            b11;                // +0x11
    bool            b12;                // +0x12 (reset to true)
    bool            b13;                // +0x13 (reset to true)
    int             i14;                // +0x14
    float           f18;                // +0x18 (reset to 1.5)
    float           f1C;                // +0x1C (reset to 0.3)
    int             i20;                // +0x20
    int             i24;                // +0x24
    int             i28;                // +0x28
    int             i2C;                // +0x2C (reset to 150)
    CDebugTriList   tris[2];            // +0x0030
    CCarEntity     *triCars[2];         // +0x1B38
    unsigned int    numTriCars;         // +0x1B40
    char            pad1B44[0x1B50 - 0x1B44];
    CDebugHullEntry hulls[8];           // +0x1B50
    unsigned int    numHulls;           // +0x1ED0

    void DrawSkeletons();               // 0x00116270 (this on the stack, ret 4)
    void DrawCollisionTris();           // 0x00116E30 (this on the stack, ret 4)
    void DrawHulls();                   // 0x001170B0 (this on the stack, ret 4)
};

// 0x00116080 (vehicle_006): this in EAX. Declared as a free function in app/appstate.h.
void ResetDebugDisplay(CDebugDisplay *d);
extern float g_debugDisplay5A7F9C;      // 0x005A7F9C (reset to 5/6; placeholder name)

#endif
