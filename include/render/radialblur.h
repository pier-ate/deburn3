// Two things: the radial blur of the screen at speed and in a crash (SBlurView; blursetup.cpp, zoomblur.cpp), and the meshes
// of a car model (radialblur.cpp, carmodel.cpp). For the second the names with "Blur" are ours and mislead: a "blur set" is a
// mesh of the model, a "blur part" one of its pieces with one material, a "blur file" one level of detail of the model.
#ifndef RENDER_RADIALBLUR_H
#define RENDER_RADIALBLUR_H

#include "core/vec4.h"

// The cosine of each component.
CVec4 CosV(const CVec4 &a);                 // 0x45910 (a in ECX, result slot EAX)

// The cosine by the processor's own instruction. Must stay inline assembly with a result variable of its own.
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

// ---- the meshes of a car model (radialblur.cpp) ----
#include "core/matrix.h"
#include "core/vec2.h"
#include "render/graphicsmgr.h"

// One piece of a mesh, with one material (0x1C bytes).
struct SBlurPart
{
    int            f0;
    float          f4;                  // +0x04 opacity, set by SetPartMode
    float          f8;                  // +0x08 opacity of the whole glass
    int            off_c;               // +0x0C file offset until Relocate, then a pointer
    int            f10, f14;            // +0x10 number of indices (low 16 bits), +0x14 blended
    unsigned short mask;                // +0x18 pass mask
    unsigned char  mode;                // +0x1A index into SModelDrawState::textures
    unsigned char  pad1b;
};

// A mesh as loaded: both pointers are file offsets until Relocate().
struct SBlurSet
{
    signed char count;                  // +0x00
    signed char cur;                    // +0x01 the part that is glass (-1: none), for SetPartMode
    short       pad2;
    union { int partsOff; SBlurPart *parts; };   // +0x04
    void Relocate();                                // 0x30120 (this in ECX)
};

// The meshes of one level of detail: the body without its panels, the 6 panels, the wheel at 3 speeds and 8 pieces of load.
// All are file offsets until RelocateBlurFile (0x31010, file in EBX) turns them into pointers.
struct SBlurFile
{
    union { int mainOff; SBlurSet *mainSet; };      // +0x00
    union { int offA[6]; SBlurSet *setsA[6]; };     // +0x04
    union { int offB[3]; SBlurSet *setsB[3]; };     // +0x1C
    union { int offC[8]; SBlurSet *setsC[8]; };     // +0x28
};
void RelocateBlurFile(SBlurFile *file);                     // 0x31010 (file in EBX)

// One level of detail of a car model as loaded: SBlurFile, its two vertex buffers and the whole undamaged body as
// one mesh.
struct SModelBlurFile : SBlurFile
{
    struct SData                        // a D3DVertexBuffer
    {
        unsigned int flags;             // +0x48 / +0x54 (bits 16-18: memory type)
        unsigned int data;              // +0x4C / +0x58 offset from the file, then an address
        char         pad[4];
    } blob[2];                          // stream 0 (0x18 bytes per vertex), stream 1 (8 bytes)
    SBlurSet     set60;                 // +0x60 body and panels together
};

struct CPackedTexture;
struct CEngineSoundCfg;

// One of a model's attached parts.
struct SAttachedPart
{
    char pad00[8];
    int  data;                          // +0x08 offset from the model, then an address
};

// A loaded car model (0x1C8E20 / 0x31010 / 0x159470 turn the offsets of its parts into pointers). The same object as
// SCarPartModel (physics/cardamage.h), which has the rest poses of the parts.
struct SLoadedModel
{
    char            pad00[0x0C];
    signed char     numPanels;          // +0x0C parts besides the wheels (at most 6)
    signed char     numWheels;          // +0x0D
    char            pad0E[2];
    int             m_pad10;               // +0x10
    float           radius;             // +0x14 of the bounding sphere (PrepareTrafficView 0x314F0)
    char            pad18[0x4C - 0x18];
    SModelBlurFile *blur[5];            // +0x4C by level of detail; 0 = the model has none
    CPackedTexture *tex;                // +0x60
    SBlurSet       *setA;               // +0x64
    SBlurSet       *setB;               // +0x68
    char            pad6c[0x1060 - 0x6C];
    int             tab1060[5];         // +0x1060 offsets from +0x1060
    char            pad1074[0x1664 - 0x1074];
    int             tab1664[3][6];      // +0x1664
    char            pad16ac[0x16c0 - 0x16AC];
    char           *attachedParts;      // +0x16C0 SAttachedPart each (0: none)
    char           *p16c4;              // +0x16C4
    signed char     numAttachedParts;   // +0x16C8
    char            pad16c9[0x16dc - 0x16C9];
    CEngineSoundCfg *cfg[2];            // +0x16DC
};

// The levels of the reflection on a car's paint (0x45BB20, written by ResetBlurSlotTable).
struct SBlurTuneTab
{
    int   m_pad00, m_pad04;
    float c[8];                         // +0x08 per palette
    float a[8];                         // +0x28
    float b[8];                         // +0x48
    float f68, f6c;                     // +0x68, +0x6C the same two for glass
};

// The state shared by the draws of all cars (0x4D6C90 g_blurSlotTable). DrawBlurParts and DrawPart are declared with a
// CGraphicsManager * for it, which is wrong.
struct SModelDrawState
{
    int           m_slots[6];           // +0x000
    bool          m_blur;               // +0x018 set while a car with keepBlur is drawn (DrawModel 0x18DE00); no reader is known
    char          pad019[0x334 - 0x19];
    CTexture     *textures[5];          // +0x334 by SBlurPart::mode: the car's own, the underside, whole, cracked and smashed glass
    char          pad348[0x350 - 0x348];
    float         glassConst[4];        // +0x350 vertex shader constant 0x6F for glass (g_blurTune)
    float         paintConst[4];        // +0x360 ... and for everything else
    SBlurTuneTab *tune;                 // +0x370
    signed char   palette;              // +0x374 SCarDefinition::colour
    bool          cullCCW;              // +0x375 cull the counter-clockwise faces instead of the clockwise ones
};

void SetPartMode(SBlurSet *s, int mode);                    // 0x300A0 (s in EAX, mode in EDX)
void EndVehicleRendering();                                // 0x31800
void BlurSlotSet(int slot, int id, int value);              // 0x313A0 (slot ECX, id ESI, value EDI)
// Draws a mesh. Must keep the order of the parameters, for the calls in 0x303D0.
void __stdcall DrawBlurParts(CGraphicsManager *gm, int unused1, const CMatrix *view, SBlurSet *set,
                             float unused2, unsigned short mask, unsigned short arg);   // 0x31E10 (view EAX, set ESI)

// 0x31E70 (view EAX, count ECX, the rest on the stack, ret 0x1C): DrawBlurParts with a matrix palette.
void __stdcall DrawBlurPartsSkinned(CGraphicsManager *gm, int unused1, const CMatrix *view, int count, SBlurSet *set,
                                    float unused2, unsigned short mask, unsigned short arg, const CMatrix *matrices);

// 0x315C0 (geo EAX, src ECX, constant XMM0, scale on the stack, ret 4): sets up a mesh's vertices for
// drawing. geo is the SModelBlurFile, src the car's SCarDefinition (physics/cardamage.h).
struct SBlurGeometry;
struct SBlurGeometrySrc;
void __stdcall SetBlurGeometry(const SBlurGeometrySrc *src, SBlurGeometry *geo, float constant, float scale);

#include "track/texdict.h"

// The fields of the D3D device (D3D__pDevice 0x0035FB48; no XDK header has them) that the inlined code of
// D3DDevice_SetIndices(NULL, 0) uses.
struct SD3DDeviceIndices
{
    char          pad000[0x2C];
    unsigned int  time;                 // +0x02C the fence that an unbound resource is marked with (D3DResource::Lock)
    char          pad030[0xF98 - 0x30];
    unsigned int *indexBuffer;          // +0xF98 the bound D3DIndexBuffer
};

bool ResetBlurSlotTable(void *table);                      // 0x30150 (table in EAX)
CMatrix *BuildBlurMatrix(CMatrix *out, const void *src);    // 0x313E0 (out in EAX, src in ECX; returns out)
CMatrix BuildDirectionMatrix(const CVec4 *n, float a, float b);   // 0x302A0 (result slot in EAX, three stack args)

// The constants for the reflection on a car's paint at 0x4D6FE0: the end of the SModelDrawState at 0x4D6C90, from its +0x350.
struct SBlurTune
{
    float f00, f04, f08, f0c;           // +0x00 SModelDrawState::glassConst
    float f10, f14, f18, f1c;           // +0x10 SModelDrawState::paintConst
    char pad20[5];
    unsigned char cullCCW;              // +0x25 SModelDrawState::cullCCW
    SBlurTune() {}                      // must stay: it decides where the object lies in memory
};

// The zoom blur that BlurSetup works out for a frame and DrawScreenBlur draws.
struct SBlurParams
{
    CVec4 pos;                          // +0x00 view position + 10 * forward
    CVec2 centre;                       // +0x10 blur centre (0.5 +- offset)
    float scaleX, scaleY;               // +0x18
    float strength;                     // +0x20
    float time;                         // +0x24 g_audioTime when it was worked out
};

// The screen effects of one player's view, with the defaults InitBlurView gives them (0xA0 bytes at graphics manager +0x1D0 and
// +0x270). SetupBoostFx writes the same object as a CBoostFx (score/boostfx.h), FeViewDrawPasses draws from it.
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
    char           pad44[0x50 - 0x44];
    float          bloom[4];                            // +0x50 the `view` of RenderBloom and CompositeView (render/water.cpp)
    SBlurParams    blur;                                // +0x60
    float          fogEnd;                              // +0x90 the environment's, each frame
    float          f94;                                 // +0x94 0
    float          f98;                                 // +0x98 1.0
};
typedef char CheckSize_SBlurView[sizeof(SBlurView) == 0xA0 ? 1 : -1];
bool InitBlurView(SBlurView *view);                                             // 0x2EBE0 (view in EDI)

void __stdcall CreateEffectTargets(CGraphicsManager *gm);   // 0x2ECC0 (gm on the stack, ret 4)

void __stdcall InitBlurEffects(CGraphicsManager *gm);    // 0x2EF90 (ret 4)

bool __stdcall InitGlassOverlay(CGraphicsManager *gm);       // 0x2F260 (ret 4)

extern int g_blurSlotValue[], g_blurSlotQueued[], g_blurSlotCount[], g_blurSlotList[];

struct SModelBlurLights;
void BeginVehicleRendering(SModelBlurLights *s);                   // 0x31690 (s in EDI)
void SetBlurConstants(const CMatrix *view);                 // 0x31920 (view in EAX)
void __stdcall PrepareTrafficView(char *view, char *flags); // 0x314F0 (view in EDI, flags pushed)

#endif
