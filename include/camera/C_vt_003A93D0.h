// Camera rig object (config/tu_split.csv tu 0x159C00-0x15B670, vtable 0x3A93D0). Placeholder
// names; only the fields the decompiled functions touch are named.
#ifndef CAMERA_C_VT_003A93D0_H
#define CAMERA_C_VT_003A93D0_H

#include "core/matrix.h"

struct CCamTarget
{
    char  pad00[0x74];
    float m_74;                 // +0x74
};

// Output record filled by CCamRig::Export (0x15B100).
struct __declspec(align(16)) CCamOut
{
    char        pad00[0x10];
    float       m_10;           // +0x10
    char        pad14[0x20 - 0x14];
    CVec4       quat;           // +0x20
    CVec4       pos;            // +0x30
    CCamTarget *m_40;           // +0x40
};

struct __declspec(align(16)) CCamRig
{
    CMatrix m_look;             // +0x00
    CMatrix m_mat;              // +0x40
    CVec4   m_80;               // +0x80
    CVec4   m_90;               // +0x90
    CVec4   m_a0;               // +0xa0
    float   m_b0;               // +0xb0
    float   m_b4;               // +0xb4
    float   m_b8;               // +0xb8
    char    padBC[0xcc - 0xbc];
    int     m_mode;             // +0xcc

    void Refresh();                                                 // 0x15A790 (not decompiled)
    void Prepare(float f);                                          // 0x15A970 (not decompiled)

    void UpdateLookPoint();                                         // 0x15A710
    void Export(CCamOut *out);                                      // 0x15B100
};

extern float g_camSlopeMin;                                           // 0x3F7128 (25.0)
extern float g_camSlopeMax;                                           // 0x3F712C (90.0)
// 0x159C90 (not decompiled): basis=EAX, dir=ECX, f=XMM1, out/g on the stack, caller-pop. Transforms
// (sin(f), g, cos(f)) * dir->w by the basis rows 0-2 with dir as the origin row, into *out.
// Parameter order from the caller's set-up order (0x15A747: g pushed, dir computed, out pushed).
void Solve(const CMatrix *basis, CVec4 *out, const CVec4 *dir, float f, float g);
float __stdcall SlopeAngle(float rise, float run);                            // 0x159C10

#endif
