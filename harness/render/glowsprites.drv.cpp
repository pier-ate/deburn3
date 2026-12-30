// Harness driver for src/render/glowsprites.cpp. 0x187896 etc.: pool in ECX, pos in EDX, 4 pushes.
#include "render/glowpool.h"

extern const float g_k384208 = 1.5258789e-05f;   // 0x00384208 (core/rdataconst.h), read by DrawGlowPool
CGlowPool *g_pools;
RwV3d *g_glowPos;
CVec4 *g_glowDir;
float g_glowSize;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    g_pools[i].Add(*g_glowPos, *g_glowDir, 800.0f, g_glowSize, 1.0f);
    g_pools[i + 1].Add(*g_glowPos, *g_glowDir, 400.0f, g_glowSize, 0.5f);
}

// ---- DrawGlowPool (0x42BC0): called as DrawGlowPool(pool, texture) from 0x17F9AB ----
#include "core/matrix.h"
#include "cg1/viewcamera.h"
#include "render/graphicsmgr.h"
#include "app/racetask.h"
#include "render/viewrender.h"
#include "common/pin.h"
#include "core/conv.h"

static void (*volatile g_fp)();
static volatile int g_sink;
struct SRwCameraNear { char pad[0x80]; float nearPlane; };
SRwCameraNear *g_rwCurrentCamera;
CGraphicsManager g_graphicsManager;
C2DTexture *g_2dBoundTexture;
CGlowPool g_glowPoolObj;
C2DTexture *g_glowTex;

// 0x40AE0 (ret 4, CVec4-class aligned frame)
static void *volatile g_normEscape;
void __stdcall InvertRigid(CMatrix *m) { CONV_STACK(m); CVec4 v; g_normEscape = &v; g_normEscape = m; g_fp(); }
// 0x1D7D50 RW draw (cdecl, outside LTCG)
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size)
{
    g_sink = mode + b + a + size;
    g_fp();
}
PIN_FUNC(RwXbDrawWithState);

extern "C" __declspec(dllexport) void HarnessEntry2()
{
    DrawGlowPool(&g_glowPoolObj, g_glowTex);
}
// esc312: re-escaped g_graphicsManager.m_currentView (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_glow[] = { &g_graphicsManager, &g_rwCurrentCamera, &g_graphicsManager.m_currentView,
                                          &g_2dBoundTexture };   // esc421: the game re-reads pool->max after the store
