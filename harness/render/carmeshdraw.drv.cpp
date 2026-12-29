// Harness driver for src/render/carmeshdraw.cpp (run with carmeshdraw.rw.cpp).
// Call sites: 0x3101B (Relocate on a loaded set), 0x30585/0x30ADC (SetPartMode: set in EAX, mode in
// EDX), 0x31CE2/0x335F2 (SetCarStageState: slot ECX, id ESI, value EDI), 0x3D9E7 (BeginView: this EAX,
// view ECX), 0x307D2 (DrawMeshParts: view matrix in EAX, set in ESI, five pushes, callee pops).
// Real d3d8ltcg.lib (RULES 17/19): SetVertexShaderConstant4 / SetStreamSource.
// HARNESS-LINK: xgraphicsltcg.lib d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "core/inobject.h"
#include <xtl.h>
#include "core/conv.h"
#include "common/pin.h"
#include "render/carmeshdraw.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A7964 = 30.0f;
extern const float g_k3A7950 = 20.0f;   // esc370: SetBlurTimes t68[3]
extern const float g_k3A340C = 10000.0f;
extern const float g_k39B2B0 = 0.35f;
#include "rw/rwcore.h"
#include "track/texdict.h"
#include "cg1/twod.h"
#include "world/environment.h"

typedef void (SCarMesh::*PFN_Reloc)();
PIN_METHOD(SCarMesh, Relocate, PFN_Reloc);
extern CGraphicsManager g_graphicsManager;
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
int g_stageStateValue[16], g_stageStateQueued[16], g_stageStateCount[4], g_stageStateList[64];
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0
void *volatile g_pinBlur[] = { &g_graphicsManager, g_stageStateValue, g_stageStateQueued, g_stageStateCount,
                               g_stageStateList, &g_hudTextures, &g_audioTime };

static void (*volatile g_fp)();
const void *volatile g_sinkP;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_2dBoundTexture
void *volatile g_d3dEscape[] = { (void *)&D3DDevice_SetVertexShaderConstant4, (void *)&D3DDevice_SetStreamSource, (void *)&D3DDevice_SetVertexShaderConstant1, (void *)&D3DDevice_SetVertexShaderConstantNotInlineFast, &g_environment };
extern char g_modelDrawState[0x80];
extern int g_paintReflection1;  extern int g_paintReflection;
extern float g_paintLevelMid[];  extern float g_paintLevelLo[];  extern float g_paintLevelHi[];
extern float g_glassLevelHi;  extern float g_glassLevelLo;
void *volatile g_pinTab[] = { &g_paintReflection, &g_paintReflection1, g_paintLevelLo, g_paintLevelMid, g_paintLevelHi, &g_glassLevelLo, &g_glassLevelHi };
extern "C" {
float D_003B18E8; float D_003B18E4; float D_003B18E0; float D_003B18DC; float D_003B18D8;
float D_00386EF4; float D_0039CC08;
}
static float g_blurArg0, g_blurArg1;
static SCarModelLod *g_geo;
static SCarDefinition *g_geoSrc;

extern "C" RwCamera *RwCameraBeginUpdate(RwCamera *camera) { g_sinkP = camera; g_fp(); return (RwCamera *)g_sinkP; }
// esc350: 0x1D9280 was unresolved (tools/unresaudit.py MISSING, called by 0x2F650): cdecl, camera on the stack.
static void *volatile g_sinkEndP;
extern "C" RwCamera *RwCameraEndUpdate(RwCamera *camera) { g_sinkEndP = camera; g_fp(); return (RwCamera *)g_sinkEndP; }

// 0x31920: view matrix in EAX, leaf-ish constant set-up.
// SetPlacementConstants (0x31920) is the real function now (p205).
extern void *g_carMeshTex;

// 0x31AB0 DrawPart is the real function now (src/render/carmeshdraw.cpp); its callees:
C2DTexture *g_2dBoundTexture;
CEnvironment g_environment;
extern "C" void LightDraw(int a, int b, int c) { g_sinkP = (void *)(a + b + c); g_fp(); }   // 0x1D7D10 (cdecl)
PIN_FUNC(LightDraw);
void RwXbSetRenderStateOOL(unsigned state, unsigned value) { RwXbSetRenderState(state, value); }   // 0x15750
SCarMeshPart g_drawParts[4];
CVec4 g_drawBlurTune[8];

CMatrix g_blurMat;
CVec4 g_dirOut[2];
CVec4 g_dirIn[2];
CMatrix g_view[2];
SCarMesh *g_sets[4];
SCarModelMeshes *g_file;
unsigned short g_passArg;   // the 16-bit pass byte the draw functions take (g15)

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
static __declspec(noinline) void DirMatrix() { g_blurMat = BuildAxisRotation(&g_dirIn[0], g_blurArg0, g_blurArg1); }   // 0x3059E (aligned frame, own helper)
bool FixupLoadedModel(void *buffer);
static void *volatile g_modelBuf;
static __declspec(noinline) void FixupModel() { FixupLoadedModel(g_modelBuf); }   // 0x18D2B6: buffer in ESI
static __declspec(noinline) void RelocateFile() { RelocateModelLod(g_file); }
char g_modelBlurBlob[0x400];
void *volatile g_pinBlob = g_modelBlurBlob;
static __declspec(noinline) void ModelBlur() { BeginVehicleRendering((SModelDrawState *)g_modelBlurBlob); }   // 0x1A4F40 etc.: this in EDI
// 0x314F0: view in EDI, flags pushed (called from CB3TrafficSystem::Render, 0x1A4D16).
char g_trafficView[0x80], g_trafficFlags[0x1040];
static __declspec(noinline) void TrafficPrepCall() { PrepareTrafficView((SCarDefinition *)g_trafficView, (SCarDamage *)g_trafficFlags); }

extern "C" __declspec(dllexport) void HarnessEntry(int which, int a, int b)
{
    TrafficPrepCall();
    SCarMesh *s = g_sets[which];
    s->Relocate();
    RelocateFile();
    FixupModel();
    SetPartMode(s, a);
    SetPartMode(g_sets[1], b);
    SetCarStageState(0, 0xb, 4);
    SetCarStageState(a, 1, 3);
    SetCarStageState(b, 2, 3);
    SetMeshLightAndStreams(g_geoSrc, g_geo, g_blurArg0, g_blurArg1);
    EndVehicleRendering();                 // 0x1A52AA etc.
    QuadAligned(b);
    g_sinkP = (const void *)(int)InitCarTexturesAndSwitches(&g_graphicsManager);
    g_sinkP = (const void *)(int)InitBlurView((SBlurView *)s);
    WaterAligned(a);
    WaterAligned2(b);
    DrawMeshParts((SModelDrawState *)&g_graphicsManager, a, &g_view[0], s, 1.0f, 0x3ff, g_passArg);
    DirsAligned(a, b);
    g_graphicsManager.SetView(a);           // 0x14C13 etc.: this=EDI, view pushed
    g_graphicsManager.FreeViewTargets();         // 0x16D12: this=ESI
    g_graphicsManager.SetSplitViews();      // 0x20A69 etc.: this=ESI
    DirMatrix();
    ModelBlur();
    CreateViewTargets(&g_graphicsManager);   // 0x2EFBC
    InitViewsAndFonts(&g_graphicsManager);       // 0x3CB60: gm pushed
    DrawMeshPartsSkinned((SModelDrawState *)&g_graphicsManager, b, &g_view[0], 8, s, 1.0f, 0x3ff, g_passArg, g_view);   // 0x3079E etc.
}
// 0x18DF6F (DrawModel, p523): lod in EAX, push &car+0x90, push &car+0x10, push &g_modelDrawVars (0x4D6C90); ret 0xC.
#include "app/racetask.h"
#define g_worldTime IN_OBJECT(g_world, 0x20, float *)  // 0x0060EA20
struct SModelDrawState;
struct SCarDefinition;
struct SCarDamage;
void __stdcall DrawModelAtLod(SModelDrawState *state, SCarDefinition *car, SCarDamage *damage, int lod);
char g_modelBlurStateStorage[0x400];    // 0x004D6C90
char g_carBlock[0x1100];
// esc312: re-escaped g_graphicsManager.m_currentView (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_pinModelBlur[] = { g_modelBlurStateStorage, g_carBlock, &g_worldTime, &g_graphicsManager.m_currentView };
void __stdcall RenderLoadingFrame(float progress);   // 0x2F650 (stdcall, ret 4; callers 0x77B96 / 0x156465)
extern "C" __declspec(dllexport) void HarnessEntry2(int lod)
{
    RenderLoadingFrame((float)lod);
    DrawModelAtLod((SModelDrawState *)g_modelBlurStateStorage, (SCarDefinition *)(g_carBlock + 0x10), (SCarDamage *)(g_carBlock + 0x90), lod);
}
PIN_FUNC(RwCameraBeginUpdate);
PIN_FUNC(RwCameraEndUpdate);
