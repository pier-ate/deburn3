// Callee stand-ins shared by EntityMgrSetLobbyCursor (0x1AE6F0) and EntityMgr_Prepare (0x1AE340), batch p592_stand. Each is
// shaped to the registers the original's call sites load (convprobe per callee; the ctxpack lists them). Callees defined in the
// real src/debug/entitymgr.cpp or stood in by the other entitymgr.*.cpp files (SetupModelBlur, DrawModel, ResetBlurDeviceState,
// ReflectView, SetViewTransforms, D3DDevice_SetRenderTarget, D3DResource_Release, IsShowingReplay) are not repeated here.
#include <xtl.h>
#include "debug/entitymgr.h"
#include "app/appstate.h"
#include "render/graphicsmgr.h"
#include "render/water.h"
#include "world/environment.h"
#include "physics/corona.h"
#include "score/scoreshadow.h"
#include "rw/rwcore.h"
#include "core/conv.h"
#include "common/align.h"
#include "common/pin.h"

static void (*volatile g_lFp)();
static volatile int g_lA, g_lB;

// 0x1891F0 / 0x189150 / 0x188EE0 / 0x188E10: this=EAX. 0x189040: this=ESI.
// esc330: the `+ k`s keep identical bodies apart (PrepareView/SpawnSunFlare/DrawEffect/ClearLists and
// RestoreBackBuffer/D3DDevice_SetViewport were each folded to one address: tools/foldaudit.py FOLD/CALL/icf).
void CEnvironment::PrepareView() { ALIGN_NEED(); g_lA = (int)this + 1; g_lFp(); }
void CEnvironment::SpawnSunFlare() { ALIGN_NEED(); g_lA = (int)this + 2; g_lFp(); }
void CEnvironment::SpawnFlareA() { ALIGN_NEED(); g_lB = (int)this; g_lFp(); }
void CEnvironment::DrawEffect() { g_lA = (int)this + 3; g_lFp(); }
void CEnvironment::DrawEffectsAndFlare() { ALIGN_NEED(); g_lFp(); g_lA = (int)this; g_lFp(); g_lB = (int)this; }
// 0x3C810: this=EDI, target pushed, ret 4. 0x3DA90: this=EAX, view pushed, ret 4.
void CGraphicsManager::PushRenderTarget(int target)
{
    CONV_STACK(target);
    int v = g_lB;               // esc77: the later local takes ESI, `this` keeps EDI
    g_lFp();
    g_lA = (int)this;
    g_lB = v;
    g_lFp();
    g_lB = (int)this + target;
    g_lA = v;
}
void CGraphicsManager::CompositeView(const float *view)
{
    ALIGN_NEED();
    CONV_STACK(view);
    g_lA = (int)this + (int)view;
    g_lFp();
}
// 0x34D530 D3DDevice_SetViewport (ret 4) and 0x34C2E0 D3DDevice_Clear (ret 0x18): plain stdcall library functions.
void WINAPI D3DDevice_SetViewport(CONST D3DVIEWPORT8 *vp) { g_lA = (int)vp; g_lFp(); }
PIN_FUNC(D3DDevice_SetViewport);
void WINAPI D3DDevice_Clear(DWORD count, CONST D3DRECT *rects, DWORD flags, D3DCOLOR color, float z, DWORD stencil)
{
    g_lA = count + (int)rects + flags + color + stencil;
    g_lB = (int)z;
    g_lFp();
}
PIN_FUNC(D3DDevice_Clear);
// 0x17F670: this=EDI. 0x17F6E0: this=EAX.
void CB3EffectsManager::ResetAnchor()
{
    ALIGN_NEED();
    int v = g_lA;               // esc77: the later local takes ESI, `this` keeps EDI
    g_lFp();
    g_lA = (int)this;
    g_lB = v;
    g_lFp();
    g_lB = (int)this;
    g_lA = v;
}
void CB3EffectsManager::ClearLists() { ALIGN_NEED(); g_lA = (int)this; g_lFp(); }
// 0x3E520: three pushed, ret 0xC.
void __stdcall RenderBloom(CGraphicsManager *gm, const float *view, unsigned char noTrail)
{
    ALIGN_NEED();
    CONV_STACK(gm); CONV_STACK(view); CONV_STACK(noTrail);
    g_lA = (int)gm + (int)view + noTrail;
    g_lFp();
}
PIN_FUNC(RenderBloom);
// 0x33740: no arguments.
void FlushFlareC() { ALIGN_NEED(); g_lFp(); }
// 0x1D9280 (camera pushed, outside LTCG) and 0x402C0 (gm pushed, ret 4).
RwCamera *RwCameraEndUpdate(RwCamera *camera) { g_lA = (int)camera; g_lFp(); return camera; }
PIN_FUNC(RwCameraEndUpdate);
void __stdcall RestoreBackBuffer(CGraphicsManager *gm) { g_lA = (int)gm + 4; g_lFp(); }
PIN_FUNC(RestoreBackBuffer);
// ---- only the lobby pass (0x1AE6F0) calls these ----
// 0x3FEE0: gm and the zeroed vector pushed, ret 8.
void __stdcall RenderLobbyCube(CGraphicsManager *gm, const CVec4 *pos)
{
    ALIGN_NEED();
    CONV_STACK(gm); CONV_STACK(pos);
    g_lA = (int)gm + (int)pos;
    g_lFp();
}
PIN_FUNC(RenderLobbyCube);
// 0x1D9290 RwCameraBeginUpdate (outside LTCG, camera pushed).
RwCamera *RwCameraBeginUpdate(RwCamera *camera) { g_lA = (int)camera; g_lFp(); return camera; }
PIN_FUNC(RwCameraBeginUpdate);
// 0x40660: block=EDX, gm pushed (ret 4); declared __stdcall(gm, block) (esc86: R9 order at its callers).
void __stdcall UpdateViewBlock(CGraphicsManager *gm, void *block)
{
    // esc358 (reverted, neutral 401): unpinned with the game's opening it was inlined into 0x1AE6F0 (a far-off draft).
    // esc366: no src function of this TU calls it (unpinned it is dropped from the map; 5019 unchanged): the
    // standinaudit DIFF row is a pinned stdcall stand-in kept only by PIN_FUNC, not a live convention difference
    ALIGN_NEED();
    g_lA = (int)gm + (int)block;
    g_lFp();
}
PIN_FUNC(UpdateViewBlock);
// 0x19A3E0: view=EAX, racerIndex=ECX.
void SetupScoreShadow(CScoreShadowView *view, int racerIndex)
{
    ALIGN_NEED();
    g_lA = (int)view;
    g_lB = racerIndex;
    g_lFp();
}
