// Driver and stand-ins for RenderTraffic (0x1A4710, src/world/trafficmodels.cpp; mvp_loop87): the traffic and flow-car
// draw of one view. Every callee gets the game's convention.
#include "world/trafficnet.h"
#include "world/trafficnode.h"
#include "world/worldstream.h"
#include "cg1/math_001.h"
#include "physics/corona.h"
#include "race/flowrecord.h"
#include "core/matrix.h"
#include "core/conv.h"
#include "common/align.h"
#include "render/water.h"

class CViewCamera;
struct CModelBlurState { char pad00[0x18]; bool m_blur; };
struct SModelBlurLights;

static void (*volatile g_fpR)();
static volatile int g_sR;
static volatile float g_fR;
static void *volatile g_pR;

CViewCamera *g_currentView;                       // 0x004D6520
CWorldStream g_worldStreams[2];                   // 0x007397C8
char g_racePlayerRacer73BB8C[0x27E0 * 2];         // 0x0073BB8C
CModelBlurState g_modelBlurState;                 // 0x004D6C90
unsigned char g_trafficDrawOn;                    // 0x004D61CD
float g_trafficLodFar;                            // 0x004D61E4
float g_trafficLodNear;                           // 0x004D61E8
float g_trafficDrawDist2;                         // 0x0060E944
char g_viewFrustum[0x100];                        // 0x004D67F0
unsigned char g_flowFlagsC20[0xC50 * 2];          // 0x004D0740
CVec4 g_axisX;                                    // 0x004175F0
CVec4 g_axisY;                                    // 0x00417600
CB3EffectsManager g_effectsManager;                                   // 0x005A9A00
CVec4 g_glowVecs[6];                              // 0x00417620
int g_numFlowCars;                                // 0x00731F9C (g_flowCars is in trafficmodels.drive.cpp)
void *volatile harness_escape_render[] = { g_worldStreams, &g_modelBlurState, &g_effectsManager, g_viewFrustum, &g_numFlowCars };

// 0x19D710: this=EDI, callback and context on the stack (ret 8).
// esc355: the real body (worldstream.cpp, MATCH); the opaque form came out this=ESI (standinaudit DIFF:regs).
void CWorldStream::ForEachB(BlockFn fn, void *context)
{
    int i = m_4C - 4;
    if (i < 0)
        i += m_numB;
    int end = i + 9;
    for (; i < end; i++) {
        int slot = i % m_numB;
        fn(m_blocksB[slot], slot, context);
    }
}

// 0x19D400: this=ECX, slot=EAX, pos/out/depth on the stack (ret 0xC).
void CWorldStream::SampleLight(int slot, const CVec4 *pos, SLight *out, float depth)
{
    CONV_STACK(pos);
    CONV_STACK(out);
    CONV_STACK(depth);
    g_sR = slot << (int)this;
    g_fpR();
    out->c[0] = pos->x + depth;
}

// 0x1B06E0: sphere=EAX, frustum=ESI.
int SphereInFrustum(const CVec4 *sphere, const CFrustumPlanes *frustum)
{
    g_sR = (int)sphere->x;
    g_fpR();
    g_sR = ((const int *)frustum)[0] + ((const int *)frustum)[1];
    return g_sR + ((const int *)frustum)[2];
}

// 0x31690: this=EDI.
void SetupModelBlur(SModelBlurLights *s)
{
    char *loc = (char *)g_pR;
    g_fpR();
    loc[0] = 1;
    loc[1] = 2;
    loc[2] = 3;
    ((int *)s)[0] = g_sR;
    ((int *)s)[1] = g_sR;
}

// 0x31800.
void ResetBlurDeviceState() { g_fpR(); }

// 0x303D0: lod=EAX, three stack args, ret 0xC.
void __stdcall DrawModelAtLod(int lod, CModelBlurState *state, CMatrix *placement, void *block)
{
    ALIGN_NEED();
    g_sR = lod;
    g_fpR();
    CONV_STACK(state); CONV_STACK(placement); CONV_STACK(block);
    g_pR = state; g_pR = placement; g_pR = block;
}

// 0x187C70: fx=EDI, p=ESI, b=EBX.
void FxSub187C70(CB3EffectsManager *fx, void *p, unsigned char b)
{
    g_fpR();
    ((int *)p)[0] = (int)fx;
    ((int *)p)[1] = b;
    ((int *)p)[2] = (int)fx;
    ((int *)p)[3] = b;
    ((int *)fx)[1] = ((int *)p)[4];
}

// 0x40AE0 (ret 4).
static void *volatile g_normEscape;
void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); ALIGN_NEED(); g_normEscape = m; g_fpR(); }

// 0x1A5110 etc.: stdcall(traffic, view) from the entity manager's per-view render.
extern "C" __declspec(dllexport) void HarnessEntryRender(CB3TrafficSystem *traffic, int view)
{
    RenderTraffic(traffic, view);
}
