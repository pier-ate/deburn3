// Speed/crash radial-blur parameters (TU render_022). Names are placeholders.
#ifndef RENDER_RADIALBLUR_H
#define RENDER_RADIALBLUR_H

#include "core/vec4.h"

// Small SSE helpers kept out of line in this TU.
CVec4 DivideInPlace(CVec4 &v, float s);     // 0x458C0 (v in ECX, s in XMM0, result slot EAX)
CVec4 CosV(const CVec4 &a);                 // 0x45910 (a in ECX, result slot EAX)

// The game's inline-asm cosine (one `fld/fcos/fstp` per call, separate output slot).
inline float CosF(float a)
{
    float r;
    __asm fld a
    __asm fcos
    __asm fstp r
    return r;
}

// ---- radialblur.cpp (0x2EBE0-0x32020): the render-part set shared by the speed/crash blur passes ----
#include "core/matrix.h"
#include "render/graphicsmgr.h"

// One part of a set (0x1C bytes). Placeholder names.
struct SBlurPart
{
    int            f0;
    float          f4;                  // +0x04 blend/level, set by SetPartMode
    float          f8;                  // +0x08 default level
    int            off_c;               // +0x0C file offset until Relocate, then a pointer
    int            f10, f14;
    unsigned short mask;                // +0x18 pass mask
    unsigned char  mode;                // +0x1A
    unsigned char  pad1b;
};

// A set of parts as loaded: both pointers are file offsets until Relocate().
struct SBlurSet
{
    signed char count;                  // +0x00
    signed char cur;                    // +0x01 part being edited (-1: none)
    short       pad2;
    union { int partsOff; SBlurPart *parts; };   // +0x04
    void Relocate();                                // 0x30120 (this in ECX)
};

void SetPartMode(SBlurSet *s, int mode);                    // 0x300A0 (s in EAX, mode in EDX)
void ResetBlurDeviceState();                                // 0x31800 (placeholder name)
void BlurSlotSet(int slot, int id, int value);              // 0x313A0 (slot ECX, id ESI, value EDI)
void __stdcall DrawBlurParts(const CMatrix *view, SBlurSet *set, CGraphicsManager *gm, int unused1,
                             float unused2, unsigned short mask, void *arg);   // 0x31E10 (view EAX, set ESI)

// 0x315C0 (geo EAX, src ECX, constant XMM0, scale on the stack, ret 4): blur geometry set-up. The
// two structs are opaque here (vertex buffers at geo+0x48 and +0x54, matrix source at src+0x5C).
struct SBlurGeometry;
struct SBlurGeometrySrc;
void __stdcall SetBlurGeometry(SBlurGeometry *geo, const SBlurGeometrySrc *src, float constant, float scale);

bool __stdcall InitGlassOverlay(CGraphicsManager *gm);       // 0x2F260 (placeholder name; ret 4)

extern int g_blurSlotValue[], g_blurSlotQueued[], g_blurSlotCount[], g_blurSlotList[];

#endif
