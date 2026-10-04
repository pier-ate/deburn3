// Math library 2 (SSE geometry), config/tu_split.csv tu 521 (0x1AF980-0x1B2B90). Names are placeholders.
#ifndef CG1_MATH_001_H
#define CG1_MATH_001_H

#include "core/vec4.h"

// A box given by three edge vectors and an origin (a parallelepiped).
struct CBoxBasis
{
    CVec4 edge[3];                      // +0x00, +0x10, +0x20
    CVec4 origin;                       // +0x30
};

// The eight corners of such a box.
struct CBoxCorners
{
    CVec4 corner[8];
    void Build(const CBoxBasis *box);   // 0x001B0EA0 (this=ECX, box on the stack, ret 4)
};

// 0x001B0FE0 (a=EAX, b=ECX, c on the stack, return slot ESI): unit normal of the triangle abc.
CVec4 TriangleNormal(const CVec4 *a, const CVec4 *b, const CVec4 *c);

// A relocatable block header (SStreamBlock's fixup): +0x20 and +0x24 are offsets from the block
// start turned into pointers; +0x24 points at `count` 16-byte records of two offsets each.
struct CFixupRecord
{
    int a;                              // +0x00 offset relative to the record
    int b;                              // +0x04
    int c;
    int d;
};
struct CFixupHeader
{
    char           m_pad00[0x20];
    int            m_20;                // +0x20
    CFixupRecord  *m_24;                // +0x24
    unsigned short m_count;             // +0x28
    short          m_2A;
    int            m_2C;                // +0x2C
    void Fixup();                       // 0x001B02B0 (this=ECX)
};

// An axis-aligned box. The clipper takes the slab bounds (lo, hi) = (b, a) per axis, so +0x10 is
// the lower bound and +0x00 the upper one (placeholder names).
struct CAabb
{
    CVec4 a;                            // +0x00
    CVec4 b;                            // +0x10
};

// 0x001B09C0 (not decompiled here; lo=XMM6, hi=XMM7, the rest on the stack): clips the polygon src
// of n corners against the slab lo <= p[axis] <= hi into dst; returns the new corner count.
int ClipPolyAxis(CVec4 *dst, const CVec4 *src, int n, int axis, float lo, float hi);

// 0x001B0C00 (tri=EAX, out=EDI, box=ESI): clips a triangle against the box on the x, z and y
// axes in turn; returns the corner count of the result in `out`, 0 when less than a triangle is
// left.
int ClipTriangleToBox(const CVec4 *tri, CVec4 *out, const CAabb *box);

// 0x001B23F0 (cdecl, hand-written asm): frustum (g_graphicsManager+0x680) vs eight corners.
int FrustumTest(void *frustum, const void *corners);

#endif
