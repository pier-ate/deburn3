// Driver and stand-ins for RenderTraffic (0x1A4710, src/world/trafficmodels.cpp; mvp_loop87): the traffic and flow-car
// draw of one view. Every callee gets the game's convention.
#include "core/inobject.h"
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
#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[2])  // 0x007397C8
extern char g_blurSlotTable[];  // 0x004D6C90
#define g_modelBlurState IN_OBJECT(g_blurSlotTable, 0, CModelBlurState *)  // 0x004D6C90
unsigned char g_trafficDrawOn;                    // 0x004D61CD
float g_trafficLodFar;                            // 0x004D61E4
float g_trafficLodNear;                           // 0x004D61E8
extern float g_trafficDrawDist2;                         // 0x0060E944
char g_viewFrustum[0x100];                        // 0x004D67F0
CVec4 g_axisX;                                    // 0x004175F0
CVec4 g_axisY;                                    // 0x00417600
CB3EffectsManager g_effectsManager;                                   // 0x005A9A00
CVec4 g_glowVecs[6];                              // 0x00417620
void *volatile harness_escape_render[] = { g_worldStreams, &g_modelBlurState, &g_effectsManager, g_viewFrustum, &g_hudCarCount };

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
// esc416: the real call-free body (MATCH in src/cg1/math/math_001.cpp; keep in step): game set xmm0-5,
// eax,ecx,edx, and 0x1A4710 keeps XMM6/EDX live across it (xmmclobber --gp MORE!).
int SphereInFrustum(const CVec4 *sphere, const CFrustumPlanes *frustum)
{
    CVec4 c;
    c = *sphere;
    float r = sphere->w;
    float negR = 0.0f - r;
    int result = 2;
    int i = 0;
    const SPlane *plane = &frustum->m_far;
    for (; i < 2; i++, plane++) {
        float dist = c.Dot(*(const CVec4 *)plane) - plane->d;
        if (dist > r)
            return 0;
        if (dist > negR)
            result = 1;
    }
    CVec4 d = Vec4Sub(Vec4Add(Vec4Add(*(const CVec4 *)frustum->m_nx * c.x, *(const CVec4 *)frustum->m_ny * c.y),
                              *(const CVec4 *)frustum->m_nz * c.z),
                      *(const CVec4 *)frustum->m_d);
    if (d.x > r || d.y > r || d.z > r || d.w > r)
        return 0;
    if (d.x > negR || d.y > negR || d.z > negR || d.w > negR)
        return 1;
    return result;
}

// 0x314F0: view=EDI, flags pushed (ret 4); a copy of the matched body in src/render/radialblur.cpp (the game calls it
// from the flow-car loop, 0x1A4D16: the draft had it inlined, w8c).
void __stdcall PrepareTrafficView(char *view, char *flags)
{
    char *model = *(char **)(view + 0x40);
    CVec4 sphere;
    sphere.x = *(float *)(view + 0x30);
    sphere.y = *(float *)(view + 0x34);
    sphere.z = *(float *)(view + 0x38);
    sphere.w = *(float *)(model + 0x14);
    unsigned char vis = (unsigned char)SphereInFrustum(&sphere, (const CFrustumPlanes *)g_viewFrustum);
    unsigned char any = 0;
    for (int j = 0; j < *(signed char *)(model + 0xC); j++) {
        if (flags[0x4B2 + j] == 3) {
            any = 1;
            break;
        }
    }
    for (int j = 0; j < *(signed char *)(model + 0xD); j++) {
        if (flags[0x4AC + j] == 3) {
            any = 1;
            break;
        }
    }
    view[0x5B] = vis;
    flags[0x1022] = any;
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
void __stdcall DrawModelAtLod(CModelBlurState *state, CMatrix *placement, void *block, int lod)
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
    ((char *)p)[4] = b;
    ((int *)p)[2] = (int)fx;
    ((char *)p)[12] = b;
    ((int *)fx)[1] = ((int *)p)[4];
}

// 0x40AE0 (ret 4).
#include "render/normaliselook_real.h"     // esc416: the real leaf body (was CONV_STACK + ALIGN_NEED + g_fpR())

// 0x1A5110 etc.: stdcall(traffic, view) from the entity manager's per-view render.
extern "C" __declspec(dllexport) void HarnessEntryRender(CB3TrafficSystem *traffic, int view)
{
    RenderTraffic(traffic, view);
}
