// Stand-ins and globals for EntityMgr_RenderRaceCars 0x1AAF00 (p435_mix): every callee gets the game's convention.
#include <stdlib.h>
#include "core/conv.h"
#include "common/align.h"
#include "common/pin.h"
#include "app/racetask.h"
#include "race/playerflow.h"
#include "world/worldstream.h"
#include "vehicle/vehiclesim.h"
#include "render/radialblur.h"
#include "render/graphicsmgr.h"
#include "cg1/math_001.h"
#include "core/vec4.h"

static void (*volatile g_fpC)();
static volatile int g_sC;
static void *volatile g_pC;

// g_playerFlows holds polymorphic objects: raw storage so LTCG can't devirtualise the calls.
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")

CViewCamera *g_currentView;                       // 0x004D6520
CWorldStream g_worldStreams[2];                   // 0x007397C8
char g_blurSlotTable[0x20];                       // 0x004D6C90
// esc312: re-escaped g_currentView (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// h18v: storage for the globals the driver left undefined: /FORCE:UNRESOLVED put them all at one address, which hid
// 0x1AE6F0's MATCH behind a folded pair (g_currentView2 / g_feClearedFlag) and folded five of 0x1AE340's.
void *g_currentView2;                             // 0x004D6524
extern bool g_feClearedFlag, g_feViewPasses;
bool g_feClearedFlag;                             // 0x004D6B30
bool g_feViewPasses;                              // 0x004D61D2
extern "C" char g_blurTuneStorage[0x40], g_appStorage[0x100], g_trackerStorage[0x1000];
char g_blurTuneStorage[0x40];                     // 0x004D6FE0
char g_appStorage[0x100];                         // 0x004A4B90
char g_trackerStorage[0x1000];                    // 0x004D4290
#pragma comment(linker, "/alternatename:?g_blurTune@@3USBlurTune@@A=_g_blurTuneStorage")
#pragma comment(linker, "/alternatename:?g_app@@3UCAppState@@A=_g_appStorage")
#pragma comment(linker, "/alternatename:?g_tracker@@3VCRaceSetup@@A=_g_trackerStorage")
void *volatile harness_escape_cars[] = { g_worldStreams, g_blurSlotTable, g_playerFlowsStorage, &g_currentView,
    &g_currentView2, &g_feClearedFlag, &g_feViewPasses, g_blurTuneStorage, g_appStorage, g_trackerStorage };

// 0x167BF0 (this=ESI): reads the flow, returns a bool.
bool CPlayerFlow::CanContinue()
{
    // Tried a store-free, call-free leaf instead (the game keeps the manager's car count in a register across
    // this call): then `this` arrives in EAX and the frame shrinks; the opaque-call form keeps this=ESI.
    // Also tried the real body with a store-free leaf Elapsed (sv73_05): score 31 -> 223.
    g_fpC();
    g_sC = ((volatile int *)this)[0];
    g_sC = ((volatile int *)this)[1];
    return g_sC != 0;
}

// 0x314F0: view=EDI, flags pushed (ret 4); has an aligned frame.
// A copy of the matched body in src/render/radialblur.cpp (with the SphereInFrustum stand-in below).
int SphereInFrustum(const CVec4 *sphere, const CFrustumPlanes *frustum)
{
    ALIGN_NEED();
    g_sC = (int)sphere->x;
    g_fpC();
    g_sC = ((const int *)frustum)[0] + ((const int *)frustum)[1];
    return g_sC + ((const int *)frustum)[2];
}
void __stdcall PrepareTrafficView(char *view, char *flags)
{
    char *model = *(char **)(view + 0x40);
    CVec4 sphere;
    sphere.x = *(float *)(view + 0x30);
    sphere.y = *(float *)(view + 0x34);
    sphere.z = *(float *)(view + 0x38);
    sphere.w = *(float *)(model + 0x14);
    unsigned char vis = (unsigned char)SphereInFrustum(&sphere, (const CFrustumPlanes *)((char *)&g_graphicsManager + 0x680));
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

// 0x19D400: this=ECX, slot=EAX, pos/out/depth on the stack (ret 0xC).
void CWorldStream::SampleLight(int slot, const CVec4 *pos, SLight *out, float depth)
{
    ALIGN_NEED();
    CONV_STACK(pos);
    CONV_STACK(out);
    CONV_STACK(depth);
    g_sC = slot << (int)this;
    g_fpC();
    out->c[0] = pos->x + depth;
}

// 0x31690: s=EDI.
void SetupModelBlur(SModelBlurLights *s)
{
    ALIGN_NEED();
    char *loc = (char *)g_pC;
    g_fpC();
    loc[0] = 1;
    loc[1] = 2;
    ((int *)s)[0] = g_sC;
    ((int *)s)[1] = g_sC;
}

// 0x31800.
void ResetBlurDeviceState() { g_fpC(); }

// 0x18DE00: m=ESI.
struct CModelDrawView;
void DrawModel(CModelDrawView *m)
{
    ALIGN_NEED();
    g_fpC();
    ((volatile char *)m)[0] = 1;
    g_fpC();
    ((volatile char *)m)[1] = 2;
}

// CRT qsort (0x2434C0, outside LTCG): cdecl, pointer arguments escape.
static void *volatile g_crtEscC[4];
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_crtEscC[0] = base;
    g_sC = n + size;
    g_sC += cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);
