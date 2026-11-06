// Stand-ins for CBootTask::Render (0x134D0, src/app/boottask.cpp): the view/camera globals and the opaque
// callees (non-LTCG library calls and the render module's helpers).
#include <xtl.h>
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "render/water.h"
#include "physics/physicsdebug.h"
#include "cg1/viewcamera.h"
#include "debug/entitymgr.h"
#include "../render/rw.standins.cpp"

static void (*volatile g_brOp)();
static volatile int g_brSink;

CViewCamera g_viewCamera;               // 0x004D6200
float g_invViewWidth;                   // 0x004D6290
bool g_feClearedFlag;                   // 0x004D6B30
CViewCamera *g_currentView;             // 0x004D6520
void *g_currentView2;                   // 0x004D6524
extern "C" char g_boostEffectViewStore[0x100];
char g_boostEffectViewStore[0x100];     // 0x004D6340 (CBoostEffectView is incomplete)
#pragma comment(linker, "/alternatename:?g_boostEffectView@@3UCBoostEffectView@@A=_g_boostEffectViewStore")
CGraphicsManager g_graphicsManager;     // 0x004D6170
CB3World g_world;                 // 0x0060EA00
CRaceState g_raceState;                 // 0x0073A184
float g_shadowConst[4];                 // 0x004D6730
unsigned char g_debugTextured;          // 0x004A1D2A
// esc329: re-escaped g_feClearedFlag, g_currentView2 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_currentView, g_invViewWidth (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_render[] = { &g_viewCamera, g_boostEffectViewStore, &g_graphicsManager, &g_raceState, &g_currentView, &g_invViewWidth, &g_feClearedFlag, &g_currentView2 };

// 0x34C2E0 D3DDevice_Clear: plain __stdcall (non-LTCG library), ret 0x18.
void WINAPI D3DDevice_Clear(DWORD count, CONST D3DRECT *rects, DWORD flags, D3DCOLOR color, float z, DWORD stencil)
{
    g_brSink = (int)rects + count + flags + color + stencil + (int)z;
    g_brOp();
}
PIN_FUNC(D3DDevice_Clear);
void D3DFASTCALL D3DDevice_SetVertexShaderConstant4(INT reg, CONST void *data) { g_brSink = reg + (int)data; g_brOp(); }
PIN_FUNC(D3DDevice_SetVertexShaderConstant4);   // esc362 (esc355 rule): unpinned it came out EAX/ECX, the XDK's is ECX/EDX
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size) { g_brSink = mode + b + a + size; g_brOp(); }
PIN_FUNC(RwXbDrawWithState);
extern "C" RwCamera *RwCameraBeginUpdate(RwCamera *camera) { g_brSink = (int)camera; g_brOp(); return camera; }
// esc525: a distinct body (identical ones were folded by ICF: Begin and End were one address in the harness).
extern "C" RwCamera *RwCameraEndUpdate(RwCamera *camera) { g_brSink = (int)camera + 1; g_brOp(); return camera; }
PIN_FUNC(RwCameraBeginUpdate);
PIN_FUNC(RwCameraEndUpdate);

// 0x1C8A60 CViewCamera::Update: this=EDI (shape of worldtime.standins.cpp).
static volatile int g_btCamN;
static volatile int g_btCamTab[4];
void CViewCamera::Update()
{
    ALIGN_NEED();
    for (int i = 0; i < g_btCamN; i++) {
        g_brOp();
        g_btCamTab[i] = (int)m_camera;
    }
    m_invWindow.x = m_viewWindow.x;
}
// 0x1AE2A0 CB3World::BeginFrame: this=ESI.
static volatile int g_btEntSink;
void CB3World::BeginFrame()
{
    ALIGN_NEED();
    g_brOp();
    g_btEntSink = (int)this;
    g_brOp();
    g_btEntSink = *(int *)this;
}
// 0x40660: block=EDX, gm pushed (ret 4). The pinned __fastcall sink's 2nd parameter pins block to EDX.
static void __fastcall ViewBlockSink(int unused, void *block) { g_brSink = (int)block + unused; }
PIN_FUNC(ViewBlockSink);
void __stdcall UpdateViewBlock(CGraphicsManager *gm, void *block)
{
    CONV_STACK(gm);
    ViewBlockSink(0, block);
    g_brSink = (int)gm;
    g_brOp();
}
// 0x131F60: this=ECX, dbg and matrix on the stack, ret 8.
void CPhysicsBody::DrawOverlay(CPhysicsDebug *dbg, const CMatrix *matrix)
{
    CONV_STACK(dbg);
    CONV_STACK(matrix);
    g_brSink = (int)this + (int)dbg + (int)matrix;
    g_brOp();
}
typedef void (CPhysicsBody::*PFN_DrawOverlay)(CPhysicsDebug *, const CMatrix *);
PIN_METHOD(CPhysicsBody, DrawOverlay, PFN_DrawOverlay);
// esc333: distinct sinks so ICF does not fold these two (0x43920 / 0x43B80) into one address.
static volatile int g_brFold[2];
void BeginDebugDraw() { g_brFold[0] = 0; g_brOp(); }
void ResetAlphaBlend() { g_brFold[1] = 0; g_brOp(); }
// 0x1319C0: this=EDI, colour=ECX (forwarded to 0x11F10), four stack refs, ret 0x10. esc362: the real body
// (src/physics/physics_003.cpp) with CRGBA::Set kept out of line as in the game (0x11F10, rgba=ESI,
// colour=ECX); the old sum-of-addresses form came out this=EAX colour=ECX, ret 0xC.
static __declspec(noinline) void RgbaSet11F10(CRGBA *rgba, const CVec4 &colour) { rgba->Set(colour); }
void CDebugArrow::Set(const CVec4 &colour, const CVec4 &tail, const CVec4 &tip, const CVec4 &head1, const CVec4 &head2)
{
    CRGBA rgba;
    RgbaSet11F10(&rgba, colour);
    v[0].SetPos(tail);
    v[0].colour = rgba;
    v[1].SetPos(tip);
    v[1].colour = rgba;
    v[2].SetPos(head1);
    v[2].colour = rgba;
    v[3].SetPos(tip);
    v[3].colour = rgba;
    v[4].SetPos(tip);
    v[4].colour = rgba;
    v[5].SetPos(head2);
    v[5].colour = rgba;
}
