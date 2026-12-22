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
#if defined(_M_IX86)
    float r;
    __asm fld a
    __asm fcos
    __asm fstp r
    return r;
#else
    return Cos(a);
#endif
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

// A loaded blur file: a main set plus three tables of sets (6, 3 and 8 entries), all file offsets until
// RelocateBlurFile (0x31010, file in EBX) turns them into pointers. Placeholder names.
struct SBlurFile
{
    union { int mainOff; SBlurSet *mainSet; };      // +0x00
    union { int offA[6]; SBlurSet *setsA[6]; };     // +0x04
    union { int offB[3]; SBlurSet *setsB[3]; };     // +0x1C
    union { int offC[8]; SBlurSet *setsC[8]; };     // +0x28
};
void RelocateBlurFile(SBlurFile *file);                     // 0x31010 (file in EBX)

void SetPartMode(SBlurSet *s, int mode);                    // 0x300A0 (s in EAX, mode in EDX)
void ResetBlurDeviceState();                                // 0x31800 (placeholder name)
void BlurSlotSet(int slot, int id, int value);              // 0x313A0 (slot ECX, id ESI, value EDI)
// (h11b) The order of the parameters, manager and cull mode first, follows from 0x303D0's argument set-up.
void __stdcall DrawBlurParts(CGraphicsManager *gm, int unused1, const CMatrix *view, SBlurSet *set,
                             float unused2, unsigned short mask, unsigned short arg);   // 0x31E10 (view EAX, set ESI)

// 0x31E70 (view EAX, count ECX, the rest on the stack, ret 0x1C): DrawBlurParts with a matrix palette.
void __stdcall DrawBlurPartsSkinned(CGraphicsManager *gm, int unused1, const CMatrix *view, int count, SBlurSet *set,
                                    float unused2, unsigned short mask, unsigned short arg, const CMatrix *matrices);

// 0x315C0 (geo EAX, src ECX, constant XMM0, scale on the stack, ret 4): blur geometry set-up. The
// two structs are opaque here (vertex buffers at geo+0x48 and +0x54, matrix source at src+0x5C).
struct SBlurGeometry;
struct SBlurGeometrySrc;
void __stdcall SetBlurGeometry(const SBlurGeometrySrc *src, SBlurGeometry *geo, float constant, float scale);

#include "track/texdict.h"

bool ResetBlurSlotTable(void *table);                       // 0x30150 (table in EAX)
CMatrix *BuildBlurMatrix(CMatrix *out, const void *src);    // 0x313E0 (out in EAX, src in ECX; returns out)
CMatrix BuildDirectionMatrix(const CVec4 *n, float a, float b);   // 0x302A0 (result slot in EAX, three stack args)

// A blur view as InitBlurView fills it (0xA0 bytes at graphics manager +0x1D0 and +0x270). Names are placeholders.
struct SBlurView
{
    float          f00, f04, f08, f0c;                  // +0x00 0.5
    float          f10, f14;                            // +0x10 0.99
    float          f18;                                 // +0x18 1.0
    float          f1c, f20, f24, f28;                  // +0x1C 0
    char           pad2c[4];
    unsigned char  b30;                                 // +0x30
    char           pad31[0x40 - 0x31];
    CTexture      *mask;                                // +0x40 "radialblurmask"
    char           pad44[0x60 - 0x44];
    CVec4          zero60;                              // +0x60
    float          f70, f74;                            // +0x70 0.5
    float          f78, f7c;                            // +0x78 0.9999
    float          f80;                                 // +0x80 0
    float          f84;                                 // +0x84 audio time
    char           pad88[0x90 - 0x88];
    float          f90, f94;                            // +0x90 0
    float          f98;                                 // +0x98 1.0
};
bool InitBlurView(SBlurView *view);                                             // 0x2EBE0 (view in EDI)

void __stdcall CreateEffectTargets(CGraphicsManager *gm);   // 0x2ECC0 (gm on the stack, ret 4)

void __stdcall InitBlurEffects(CGraphicsManager *gm);    // 0x2EF90 (placeholder name; ret 4)

bool __stdcall InitGlassOverlay(CGraphicsManager *gm);       // 0x2F260 (placeholder name; ret 4)

extern int g_blurSlotValue[], g_blurSlotQueued[], g_blurSlotCount[], g_blurSlotList[];

struct SModelBlurLights;
void SetupModelBlur(SModelBlurLights *s);                   // 0x31690 (s in EDI; p205)
void SetBlurConstants(const CMatrix *view);                 // 0x31920 (view in EAX; p205)
void __stdcall PrepareTrafficView(char *view, char *flags); // 0x314F0 (view in EDI, flags pushed; p425_net)

#endif
