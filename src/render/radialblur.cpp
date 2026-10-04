// radialblur (config/tu_split.csv tu 58, 0x2EBE0-0x32020, .CRT$XCU segment 52): render-part sets
// and view set-up of the speed/crash blur passes. Only the small helpers are decompiled so far.
// Not decompiled: 0x318E0 is not a function start (the config/ctxpack extent is a false start: the
// bytes are the tail of the code before 0x31914 that begins mid-instruction at 0x318DF).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include "core/conv.h"
#include "core/matrix.h"
#include "render/radialblur.h"
#include "rw/rwcore.h"

extern void __stdcall DrawPart(CGraphicsManager *gm, SBlurPart *part, void *arg);        // 0x31AB0
extern CMatrix *BuildBlurMatrix(CMatrix *out, const void *src);                 // 0x313E0 (out in EAX, src in ECX; returns out)
float g_blurConst;                                                              // 0x004A1CF4
extern void SetBlurConstants(const CMatrix *view);                              // 0x31920 (view in EAX)

// FUNCTION: 0x0002f330
// Picks the view's camera/state pair for `view` (0 = full screen, 1 = top half, 2 = bottom half;
// any other value keeps the current pair), then starts updating its RenderWare camera.
void CGraphicsManager::BeginView(int view)
{
    char *self = (char *)this;
    char *camState, *aux;
    switch (view) {
    case 0:
        camState = self + 0x310;
        aux = self + 0x1D0;
        break;
    case 1:
        camState = self + 0x90;
        aux = self + 0x1D0;
        break;
    case 2:
        camState = self + 0x130;
        aux = self + 0x270;
        break;
    default:
        goto begin;
    }
    *(char **)(self + 0x3B0) = camState;
    *(char **)(self + 0x3B4) = aux;
begin:
    RwCameraBeginUpdate(*(RwCamera **)(*(char **)(self + 0x3B0) + 0x58));
}

// FUNCTION: 0x00030120
// Turns the file offsets of a freshly loaded set into pointers.
void SBlurSet::Relocate()
{
    partsOff += (int)this;
    for (int i = 0; i < count; i++) {
        SBlurPart *e = (SBlurPart *)((char *)parts + i * 0x1c);
        e->off_c += (int)e;
    }
}

// FUNCTION: 0x000300a0
// Puts the current part into one of three states (mode 1: half level, 2: 0.6, other: its default).
void SetPartMode(SBlurSet *s, int mode)
{
    signed char c = s->cur;
    if (c < 0)
        return;
    switch (mode) {
    case 1:
        s->parts[c].mode = 3;
        s->parts[s->cur].f4 = 0.5f;
        break;
    case 2:
        s->parts[c].mode = 4;
        s->parts[s->cur].f4 = 0.6f;
        break;
    default:
        s->parts[c].mode = 2;
        s->parts[s->cur].f4 = s->parts[s->cur].f8;
        break;
    }
}

// FUNCTION: 0x00031330
HEADER_INLINE(CVec4 TransformDirection(const CMatrix &m, const CVec4 &p))

// FUNCTION: 0x000313a0
// Queues `id` once on the list of slot `slot` and records its value.
void BlurSlotSet(int slot, int id, int value)
{
    if (!g_blurSlotQueued[slot + id * 4]) {
        int n = g_blurSlotCount[slot];
        g_blurSlotList[slot + n * 4] = id;
        g_blurSlotQueued[slot + id * 4] = 1;
        g_blurSlotCount[slot] = n + 1;
    }
    g_blurSlotValue[slot + id * 4] = value;
}

// FUNCTION: 0x00031800 (NONMATCHING the game inlines a release of the object at device+0xF98 (data=[dev+0x2c], refcount -0x80000, D3D::DestroyResource) before SetStreamSource; real D3DDevice_SetIndices inlines the +0x7A0 variant instead, so that prologue differs (the +0xF98 owner API is unidentified); stage/render-state tail via RwXbSet*State is untested; tried: D3DDevice_SetIndices(NULL,0))
// Unbinds the index buffer and both vertex streams and puts the RenderWare stage-0/1 texture
// states back to the plain (untextured) defaults (the d3d8ltcg.lib SetIndices release is inlined).
void ResetBlurDeviceState()
{
    D3DDevice_SetIndices(NULL, 0);
    D3DDevice_SetStreamSource(0, NULL, 0);
    D3DDevice_SetStreamSource(1, NULL, 0);
    g_rwXbStageTexture[0] = NULL;
    g_rwXbStageTexture[1] = NULL;
    RwXbSetStageState(0, 0xB, 0);
    RwXbSetStageState(1, 0, 1);
    RwXbSetStageState(1, 1, 1);
    RwXbSetRenderState(0x93, 0x900);
}

// FUNCTION: 0x00031e10
// Draws every part of the set whose pass mask intersects `mask`.
void __stdcall DrawBlurParts(const CMatrix *view, SBlurSet *set, CGraphicsManager *gm, int unused1,
                             float unused2, unsigned short mask, void *arg)
{
    CONV_STACK(unused1);
    CONV_STACK(unused2);
    SetBlurConstants(view);
    RwXbSetVertexShader(*(unsigned long *)((char *)&g_graphicsManager + 0x3D0));
    for (int i = 0; i < set->count; i++) {
        if ((set->parts[i].mask & mask) != 0)
            DrawPart(gm, &set->parts[i], arg);
    }
}

// FUNCTION: 0x000315c0 (NONMATCHING the 0x313E0 result matrix is read through EAX and rescaled into the same slot with &m rematerialised; here &m is kept in ESI and geo moves to EDI; tried: CMatrix-returning stand-in (slot pushed), pointer stand-in with m=*p / in-place p->row, row order)
// Sets up the blur geometry: the shader constant block at c0x60 is the source's matrix scaled by
// `scale`, and the object's two vertex buffers are bound to streams 0 and 1.
void __stdcall SetBlurGeometry(SBlurGeometry *geo, const SBlurGeometrySrc *src, float constant, float scale)
{
    g_blurConst = constant;
    CMatrix m;
    m = *BuildBlurMatrix(&m, (const char *)src + 0x5C);
    m.row[3] *= scale;
    m.row[2] *= scale;
    m.row[1] *= scale;
    m.row[0] *= scale;
    D3DDevice_SetVertexShaderConstant4(0x60, &m);
    D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)((char *)geo + 0x48), 0x18);
    D3DDevice_SetStreamSource(1, (D3DVertexBuffer *)((char *)geo + 0x54), 8);
}
