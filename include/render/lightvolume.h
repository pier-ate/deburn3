// A projected-light volume (src/render/render_009.cpp, render_010.cpp): a box turned into eight
// corners, a matrix, and the parameters 0x3A840/0x3AAD0 use to cull and draw the lit meshes.
// One instance at 0x00549E50 (filled by 0x1ACE70). Names are placeholders.
#ifndef RENDER_LIGHTVOLUME_H
#define RENDER_LIGHTVOLUME_H

#include "core/vec4.h"
#include "core/matrix.h"

struct CLightBox
{
    CVec4 max;                          // +0x00
    CVec4 min;                          // +0x10
};

struct __declspec(align(16)) CLightVolume
{
    CVec4  corners[8];                  // +0x00 min, +z, +x+z, +x, then the same +y
    CMatrix matrix;                     // +0x80 spin about z (when hasMatrix)
    bool   hasMatrix;                   // +0xC0
    char   _padC1[3];
    int   *type;                        // +0xC4 (*type == 9: 24-byte vertices)
    void  *vertexBuffer;                // +0xC8
    int    rangeMode;                   // +0xCC 1: beyond near only, 2: inside near only
    float  nearSq;                      // +0xD0
    float  farSq;                       // +0xD4

    void SetBox(const CLightBox &box);  // 0x38C60 (this in EAX, box in ECX)
    void SetType(int *type);            // 0x393C0 (this in EAX, type in ESI)
    void SetTypeB(int *type);           // 0x3A3C0 (this in EAX, type in ESI; sibling of SetType)
    void Setup(void *vb, int mode, const CLightBox &box, int *type, float nearSq, float farSq,
               float spin, bool rotate);  // 0x3A740 (this=EDI vb=EAX mode=ECX rotate=BL, ret 0x14)
};

// 0x00038C60 (src/render/render_009.cpp). Inline: the out-of-line copy is a COMDAT, and a COMDAT
// callee counts as clobbering every scratch register, so Setup holds `rotate` in BL (esc31).
// The box's eight corners: the bottom face min, +z, +x+z, +x, then the top face (+y).
inline void CLightVolume::SetBox(const CLightBox &box)
{
    CVec4 size = Vec4Sub(box.max, box.min);
    __m128 zero = _mm_setzero_ps();
    corners[0] = box.min;
    CVec4 dx(zero);
    CVec4 dz(zero);
    CVec4 dy(zero);
    dx.x = size.x;
    dy.y = size.y;
    dz.z = size.z;
    corners[1] = Vec4Add(box.min, dz);
    corners[3] = Vec4Add(box.min, dx);
    corners[2] = Vec4Add(corners[1], dx);
    corners[4] = Vec4Add(corners[0], dy);
    corners[5] = Vec4Add(corners[1], dy);
    corners[6] = Vec4Add(corners[2], dy);
    corners[7] = Vec4Add(corners[3], dy);
}

// Blur-pass render-state helpers (render_009; p257). Free functions, no arguments.
void ResetBlurPassStates();     // 0x39140
void SetBlurPassStates();       // 0x39D60
void SetTrailPassStates();      // 0x39F60
void Render_Begin();             // 0x38D10

#endif
