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

// 0x1AE340: mgr on the stack (ret 4), flag in EBX.
void __stdcall EntityMgr_Prepare(CEntityMgr *mgr, int flag)
{
    __asm xor esi, esi
    __asm xor edi, edi
    CONV_STACK(mgr);
    g_fp();
    g_sink = flag;
    g_fp();
    g_sink = flag;
}
// 0x1A99F0: p=EBX
void EntityMgr_InitBuffers(void *p)
{
    __asm xor esi, esi
    __asm xor edi, edi
    g_fp();
    *(volatile int *)p = 0;
    g_fp();
    *((volatile int *)p + 1) = 0;
}
// 0x38D10 / 0x39140
static void *volatile g_e1, *volatile g_e2;
void Render_Begin() { g_e1 = 0; g_fp(); }
void Render_End() { g_e2 = 0; g_fp(); }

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
bool CRaceObj::IsShowingReplay() { g_sink = (int)this; g_fp(); return g_sink != 0; }
// CgsIDToString, CIdList::IsEnabled/Find: the real bodies
#include "../../src/cg1/valuedb/valuedb_001.cpp"
#include "../../src/assets/assets_007.cpp"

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
// 0x34F8F0: reg in ECX, data in EDX (LTCG library code).
static void __fastcall ConstSink(int a, const void *b) { g_sink = a + (int)b; }
PIN_FUNC(ConstSink);
void SetVSConstant4(int reg, const void *data)
{
    ConstSink(reg, data);
    g_fp();
}
// shadow.cpp calls the real d3d8ltcg/xgraphicsltcg APIs (this TU does not link them): stand-ins.
#include <xgmath.h>
void D3DFASTCALL D3DDevice_SetVertexShaderConstant4(INT reg, CONST void *data) { SetVSConstant4(reg, data); }
XGMATRIX *WINAPI XGMatrixTranspose(XGMATRIX *out, CONST XGMATRIX *in) { g_sink = (int)out + (int)in; g_fp(); return out; }
void WINAPI D3DDevice_SetPixelShaderConstant(DWORD reg, CONST void *data, DWORD count) { g_sink = reg + (int)data + count; g_fp(); }
XGMATRIX *WINAPI XGMatrixMultiply(XGMATRIX *out, CONST XGMATRIX *a, CONST XGMATRIX *b) { g_sink = (int)out + (int)a + (int)b; g_fp(); return out; }
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_sink = mode + b + a + size;
    g_fp();
}
PIN_FUNC(RwXbDrawWithState);
// 0x34C8A0 D3DResource_Release (stdcall, opaque).
ULONG WINAPI D3DResource_Release(D3DResource *res) { g_sink = (int)res; g_fp(); return 0; }
PIN_FUNC(D3DResource_Release);
extern "C" void __stdcall RwMatrixMul(void *out, const void *a, const void *b) { g_sink = (int)out + (int)a + (int)b; g_fp(); }
PIN_FUNC(RwMatrixMul);
D3DSurface *g_effectTarget;
D3DSurface *g_effectSavedTarget;
unsigned char g_unk4A1D2B;
int g_unk3F9D24;
int g_cullTotals[2][6];
unsigned char g_texturedFlag;
int g_blendMode;
float g_shadowMatrix[16], g_shadowConst[4];
void *g_rwBoundTexture;
#include "../render/d3d.standins.cpp"
#include "../physics/physics_003.render.cpp"
