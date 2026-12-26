// Stand-ins for the callees of src/debug/entitymgr.cpp.
#include <xtl.h>
#include "debug/entitymgr.h"
#include "app/racetask.h"
#include "cg1/raceclock.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "world/staticworld.h"
#include "world/worldstream.h"
#include "common/conv.h"
#include "common/pin.h"
#include "render/lightvolume.h"
#include "cg1/math_001.h"

static void (*volatile g_fp)();
extern volatile int g_sink;
int g_frameCount;

// 0x1AE340: mgr on the stack (ret 4), flag in EBX. The real body (src/debug/entitymgr.cpp) is compiled; entitymgr.prep.cpp
// supplies its callees (p592, p594: the stand-in is gone, the real body gets flag=EBX from an aligned frame).
// 0x38D10 / 0x39140
static void *volatile g_e1, *volatile g_e2;
void Render_Begin() { g_e1 = 0; g_fp(); }
void ResetBlurPassStates() { g_e2 = 0; g_fp(); }

void CRaceClock::Update() { g_sink = m_lastFrame; g_fp(); }
typedef void (CRaceClock::*PFN_Update)();
PIN_METHOD(CRaceClock, Update, PFN_Update);
bool CWorldStream::Follow() { g_sink = m_curA; g_fp(); return g_sink != 0; }
// CMeshRenderer::RenderList (0x19B1B0, list=EDI): the real body.
#include "../../src/world/world_005.cpp"
// 0x19D7F0: copy of the matched body in src/world/worldstream.cpp
bool BlockContains(const SBlockBounds *bounds, const CVec4 *pos)
{
    float x = pos->x;
    float z = pos->z;
    CVec4 v;
    v.v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(bounds->x.v, _mm_load1_ps(&x)),
                                _mm_mul_ps(bounds->z.v, _mm_load1_ps(&z))), bounds->offset.v);
    if (v.x < 0.0f || v.y < 0.0f || v.z < 0.0f || v.w < 0.0f)
        return false;
    return true;
}
void CRacer::Retire(int reason) { CONV_STACK(reason); g_sink = (int)this; g_sink = reason; g_fp(); }
bool CB3Game::IsShowingReplay() { g_sink = (int)this; g_fp(); return g_sink != 0; }
// CgsIDToString, CIdList::IsEnabled/Find: the real bodies
#include "../../src/cg1/valuedb/valuedb_001.cpp"
#include "../../src/assets/vehiclelist.cpp"

// ---- light-volume / debug-draw callees ----
CLightVolume g_lightVolume;             // 0x00549E50
// 0x1B23F0 (cdecl, outside LTCG): frustum vs 8 corners.
static const void *volatile g_fCorners;
int FrustumTest(void *frustum, const void *corners)
{
    g_fCorners = frustum;
    g_fCorners = corners;
    g_fp();
    return g_sink;
}
PIN_FUNC(FrustumTest);
// 0x1D7D10 (cdecl).
extern "C" void LightDraw(int a, int b, int c) { g_sink = a + b + c; g_fp(); }
PIN_FUNC(LightDraw);
// 0x393C0 / 0x3A3C0: this in EAX (used first), type in ESI (used twice after a call, never written).
static void (*volatile g_typeHook)(int);
void CLightVolume::SetType(int *t)
{
    this->type = t;
    g_typeHook(0);
    g_typeHook(*t);
    g_typeHook(t[1]);
}
void CLightVolume::SetTypeB(int *t)
{
    this->vertexBuffer = t;
    g_typeHook(1);
    g_typeHook(t[2]);
    g_typeHook(t[3]);
}
// 0x1B0EA0: this=ECX, box on the stack (ret 4).
void CBoxCorners::Build(const CBoxBasis *box)
{
    CONV_STACK(box);
    g_sink = (int)this;
    g_fp();
    g_sink = (int)box;
}
typedef void (CBoxCorners::*PFN_Build)(const CBoxBasis *);
PIN_METHOD(CBoxCorners, Build, PFN_Build);
// h13v: the D3D and XGMatrix functions come from d3d8ltcg.lib / xgraphicsltcg.lib (HARNESS-LINK in the driver).
// Address-taken so that they keep their declared conventions, as in the full program.
#include <xgmath.h>
void *volatile g_keepD3D[] = {
    (void *)D3DDevice_CreateSurface2, (void *)D3DDevice_SetRenderTarget, (void *)D3DDevice_SetStreamSource,
    (void *)D3DDevice_SetVertexShader, (void *)D3DDevice_SetPixelShader, (void *)D3DDevice_SetVertexShaderConstant4,
    (void *)D3DDevice_SetTexture, (void *)D3DDevice_SetTransform,
};
extern "C" DWORD D3D__DirtyFlags;
void *volatile g_pinDirtyFlags = (void *)&D3D__DirtyFlags;
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_sink = mode + b + a + size;
    g_fp();
}
PIN_FUNC(RwXbDrawWithState);
PIN_FUNC(D3DResource_Release);
extern "C" void __stdcall RwMatrixMul(void *out, const void *a, const void *b) { g_sink = (int)out + (int)a + (int)b; g_fp(); }
PIN_FUNC(RwMatrixMul);
extern D3DSurface *g_effectTarget;
D3DSurface *g_effectSavedTarget;
unsigned char g_fe_4A1D2B;
#include "physics/vehicletuning.h"
CTuningBank g_tuningBank;                  // 0x478A50 (p8x: its address is taken in the game, 0x11A91C)
void *volatile harness_escape_tuning[] = { &g_tuningBank };
extern unsigned char g_texturedFlag;
extern int g_blendMode;
void *g_rwBoundTexture;
// Stand-ins for physics_003: the RW Xbox state caches, the real ResetAlphaBlend (render/shadow.cpp)
// and the render module's immediate-mode helpers (0x43920, 0x43BF0, 0x43DF0, 0x43EF0).
#include "../render/rw.standins.cpp"
#include "../../src/render/shadow.cpp"
#include "physics/physicsdebug.h"
#include "common/conv.h"
extern unsigned char g_shadowFlag;
static void (*volatile g_p3Fp)();
static void *volatile g_p3Sink;

// 0x43920 BeginDebugDraw and 0x43350 SetupBlobShadow: the real ones, from shadow.cpp above (p267).
SShadowPosVert g_shadowVerts[8];        // 0x0054F058 (the same strip as {x,y,z,u,v}; ShadowDrawSegments 0x43570)
DWORD         g_debugVertexShader;      // 0x00460764 (DWORD as shadow.cpp/radialblur.cpp declare it: esc350; esc355)
CTexture *CTexDict::Find(const char *name) { g_p3Sink = (void *)name; g_p3Fp(); return 0; }

// 0x43BF0 BindShadowTexture (texture in EAX): the real one, from shadow.cpp above.

// 0x43DF0 DrawDebugTriStrip / 0x43EF0 DrawDebugLines (matrix in EAX, vertices and count on the
// stack, caller-pop): the real ones, from shadow.cpp above (g1: they had other names there).

// 0x128D40 (physics_002): this=ECX, part=EAX, out on the stack, ret 4.
static volatile int g_p3Int;
struct CP3Touch { void Touch(); };
void CP3Touch::Touch() { g_p3Sink = this; g_p3Fp(); }
typedef void (CP3Touch::*PFN_CP3Touch)();
PFN_CP3Touch volatile g_pinP3Touch = &CP3Touch::Touch;

void CPhysicsDebug::GetBox(int part, CDebugBox *out)
{
    CONV_STACK(out);
    g_p3Int = part;
    ((CP3Touch *)this)->Touch();
    out->min.x = (float)g_p3Int;
    g_p3Fp();
    out->max.x = (float)g_p3Int;
}

