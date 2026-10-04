// Harness driver for src/render/radialblur.cpp (run with radialblur.rw.cpp).
// Call sites: 0x3101B (Relocate on a loaded set), 0x30585/0x30ADC (SetPartMode: set in EAX, mode in
// EDX), 0x31CE2/0x335F2 (BlurSlotSet: slot ECX, id ESI, value EDI), 0x3D9E7 (BeginView: this EAX,
// view ECX), 0x307D2 (DrawBlurParts: view matrix in EAX, set in ESI, five pushes, callee pops).
// Real d3d8ltcg.lib (RULES 17/19): SetVertexShaderConstant4 / SetStreamSource.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include <xtl.h>
#include "core/conv.h"
#include "common/pin.h"
#include "render/radialblur.h"
#include "rw/rwcore.h"
#include "track/texdict.h"

typedef void (SBlurSet::*PFN_Reloc)();
PIN_METHOD(SBlurSet, Relocate, PFN_Reloc);
CGraphicsManager g_graphicsManager;
float g_audioTime;
int g_blurSlotValue[16], g_blurSlotQueued[16], g_blurSlotCount[4], g_blurSlotList[64];
extern CTexDict *g_hudTextures;
void *volatile g_pinBlur[] = { &g_graphicsManager, g_blurSlotValue, g_blurSlotQueued, g_blurSlotCount,
                               g_blurSlotList, &g_hudTextures, &g_audioTime };

static void (*volatile g_fp)();
const void *volatile g_sinkP;
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant4, (void *)&D3DDevice_SetStreamSource };
// 0x313E0: matrix builder (src in ECX, result slot returned in EAX), keeps EAX/EDX.
static int g_shiftSink;
CMatrix *BuildBlurMatrix(CMatrix *out, const void *src)
{
    g_shiftSink <<= (int)src;
    g_sinkP = out;
    g_fp();
    return out;
}
// 0x2F260 callees: CTexDict::Find is the real one (radialblur.texdict.cpp).

char g_blurSlotTable[0x80];
void ResetBlurSlotTable(void *table)                        // 0x30150 (table in EAX; leaf)
{
    int *t = (int *)table;
    g_sinkP = t;
    if (t[0] == -1) t[0] = 0;
    if (t[1] == -1) t[1] = 0;
}
static float g_blurArg0, g_blurArg1;
static SBlurGeometry *g_geo;
static SBlurGeometrySrc *g_geoSrc;

extern "C" RwCamera *RwCameraBeginUpdate(RwCamera *camera) { g_sinkP = camera; g_fp(); return (RwCamera *)g_sinkP; }

// 0x31920: view matrix in EAX, leaf-ish constant set-up.
void SetBlurConstants(const CMatrix *view) { g_sinkP = view; g_fp(); }
// 0x31AB0: gm, part, arg pushed, ret 0xC.
void __stdcall DrawPart(CGraphicsManager *gm, SBlurPart *part, void *arg)
{
    CONV_STACK(gm); CONV_STACK(part); CONV_STACK(arg);
    g_sinkP = gm; g_sinkP = part; g_sinkP = arg; g_fp();
}

CVec4 g_dirOut[2];
CVec4 g_dirIn[2];
CMatrix g_view[2];
SBlurSet *g_sets[4];
SBlurFile *g_file;

void (*g_alignHook)(CVec4 *);
// 0x3D9E0 (RenderWater) keeps an aligned local, which puts its callees in alignment mode.
void WaterAligned(int a)
{
    CVec4 aligned;
    aligned.v = _mm_setzero_ps();
    g_alignHook(&aligned);
    g_graphicsManager.BeginView(a);
}
void WaterAligned2(int a)
{
    CVec4 aligned;
    aligned.v = _mm_setzero_ps();
    g_alignHook(&aligned);
    g_graphicsManager.BeginView(a + 1);
}

#pragma inline_depth(0)
static __declspec(noinline) void QuadAligned(int b)
{
    CVec4 tintColour = g_dirIn[0];
    g_graphicsManager.DrawScreenQuad(&tintColour, b);   // 0x17FAA8: colour on the stack, mode 1
}
static __declspec(noinline) void DirsAligned(int a, int b)
{
    g_dirOut[0] = TransformDirection(g_view[a], g_dirIn[b]);
    g_dirOut[1] = TransformDirection(g_view[1], g_dirIn[0]);
}
static __declspec(noinline) void RelocateFile() { RelocateBlurFile(g_file); }
extern "C" __declspec(dllexport) void HarnessEntry(int which, int a, int b)
{
    SBlurSet *s = g_sets[which];
    s->Relocate();
    RelocateFile();
    SetPartMode(s, a);
    SetPartMode(g_sets[1], b);
    BlurSlotSet(0, 0xb, 4);
    BlurSlotSet(a, 1, 3);
    BlurSlotSet(b, 2, 3);
    SetBlurGeometry(g_geo, g_geoSrc, g_blurArg0, g_blurArg1);
    ResetBlurDeviceState();                 // 0x1A52AA etc.
    QuadAligned(b);
    g_sinkP = (const void *)(int)InitGlassOverlay(&g_graphicsManager);
    g_sinkP = (const void *)(int)InitBlurView((SBlurView *)s);
    WaterAligned(a);
    WaterAligned2(b);
    DrawBlurParts(&g_view[0], s, &g_graphicsManager, a, 1.0f, 0x3ff, g_sets[2]);
    DirsAligned(a, b);
}
PIN_FUNC(RwCameraBeginUpdate);
