// Harness driver for src/cg1/render2d/render2d_004.cpp.
// HARNESS-ORDER: drv-first
// (f7c) LTCG's alignment decisions follow object order (esc674/esc696): with this driver's object linked before
// the TU, UpdateUiList 0x1C0790 gets the game's entry pad (`push ecx`) for the recursive DrawUiItem, as it does
// in the whole-program link in address order. TU-first it has no pad (12).
#include "cg1/uilist.h"
#include "cg1/twod.h"
#include "common/pin.h"
#include "common/conv.h"
#include "common/align.h"
#include "core/vec4.h"
#include "core/vec2.h"
#include "core/matrix.h"
#include "camera/cameratuning.h"

static void (*volatile g_fp)();
static void *volatile g_esc;
static volatile int g_sink;
static volatile int g_ret;
extern CRaceClock g_uiClock;
void *volatile harness_escape[] = { &g_uiClock };

// 0x1B5AC0: this=ECX.
int g_frameCount;
float g_frameStep;
// copy of 0x1b5ac0
void CRaceClock::Update()
{
    int frame = g_frameCount;
    if (m_lastFrame != frame) {
        if (m_rate != m_newRate)
            ApplyRate();
        int elapsed = frame - m_startFrame;
        m_lastFrame = frame;
        int delta = elapsed - m_lastElapsed;
        if (delta > 0) {
            if (m_running) {
                int rate = m_rate;
                if (rate != 1) {
                    int ticks = delta / rate;
                    m_subTicks += delta % rate;
                    if (m_subTicks > rate) {
                        m_ticks += m_subTicks / rate;
                        m_subTicks = m_subTicks % rate;
                    }
                    m_ticks += ticks;
                } else {
                    m_ticks += delta;
                }
            } else {
                m_stoppedFrames += delta;
            }
            m_lastElapsed = elapsed;
        }
    }
    float tickTime = g_frameStep / m_rate;
    m_time = tickTime * m_subTicks + m_ticks * g_frameStep;
}

// copy of 0x1b5b60
// Rescales the partial tick to the new rate (rounding up); back at full speed it rounds to the
// nearest whole tick.
void CRaceClock::ApplyRate()
{
    int rate = m_newRate;
    if (rate != 1) {
        m_subTicks = (m_subTicks * rate + m_rate - 1) / m_rate;
    } else {
        if (m_subTicks > m_rate / 2)
            m_ticks++;
        m_subTicks = 0;
    }
    m_rate = rate;
    m_tickTime = g_frameStep / rate;
}


// Stand-ins for the undecompiled callees of DrawUiItem.
// UiItemDrawLeaf 0x1C0BD0 is real source now; its 2D-library callees:
C2DTexture *g_2dTexture;                // 0x4A1B78
unsigned int g_2dBatchCount;            // 0x4A1B9C
C2DTexture *g_2dBoundTexture;           // 0x75DB70
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_2dBoundTexture, g_2dBatchCount, g_2dTexture
void *volatile g_leafEsc[] = { 0  };
// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_esc = palette;
    g_fp();
}
PIN_FUNC(D3DDevice_SetPalette);
// 0x1C8470 Set2DStateA (index=ESI)
// esc676: Set2DStateA = the real render2d_006.cpp body (r2d6 case file).
// 0x1C7710 Draw2DTexturedStrip: pts=EAX, colour=ECX, three on the stack; 8-aligned frame. Real declaration
// order (colour, origin, pts, count, uvs) (esc99); colour pinned to ECX by a shift-count use.
int g_stripColourShift;
// esc676: Draw2DTexturedStrip = the real render2d_006.cpp body (r2d6 case file).
// 0x1C7C90 Draw2DStrip: pts=EAX, colour=ECX, two on the stack; 8-aligned frame.
int g_plainStripColourShift;
// esc676: Draw2DStrip = the real render2d_006.cpp body (r2d6 case file).
// 0x1622C0 TransformVec4: v=ECX, m=EDX, hidden result slot on the stack (caller-pop).
// (q33x: the real matrices)
#define ROW4(a, b, c, d) CVec4F(a, b, c, d)
CVec4F g_uiSplitLeftRows[4] = { ROW4(1.0f, 0.5f, 0.25f, 0.125f), ROW4(0.0f, 0.5f, 0.5f, 0.375f), ROW4(0.0f, 0.0f, 0.25f, 0.375f), ROW4(0.0f, 0.0f, 0.0f, 0.125f) };
CVec4F g_uiSplitRightRows[4] = { ROW4(0.125f, 0.0f, 0.0f, 0.0f), ROW4(0.375f, 0.25f, 0.0f, 0.0f), ROW4(0.375f, 0.5f, 0.5f, 0.0f), ROW4(0.125f, 0.25f, 0.5f, 1.0f) };
static __forceinline CVec4 ScaleRow(const CVec4 &r, const float &s)
{
    CVec4 o;
    o.v = _mm_mul_ps(r.v, _mm_load1_ps(&s));
    return o;
}
extern inline __declspec(noinline) CVec4 TransformVec4(const CMatrix *m, const float *v)   // esc519: COMDAT
{
    __m128 r0 = m->row[0].v, r1 = m->row[1].v, r2 = m->row[2].v, r3 = m->row[3].v;
    float x = v[0], y = v[1], z = v[2], w = v[3];
    r3 = _mm_mul_ps(r3, _mm_load1_ps(&w));
    r2 = _mm_mul_ps(r2, _mm_load1_ps(&z));
    r1 = _mm_mul_ps(r1, _mm_load1_ps(&y));
    r0 = _mm_mul_ps(r0, _mm_load1_ps(&x));
    CVec4 o;
    o.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(r0, r1), r2), r3);
    return o;
}

// 0x1C0790 has no direct callers: keep it alive and callable through a pointer.
void *volatile g_pinUpdate = (void *)&UpdateUiList;
static __declspec(noinline) void CallA(SUiState *state, SUiView *view)
{
    ALIGN_PROVIDER();
    UpdateUiList(state, view);
}
static __declspec(noinline) void CallB(SUiState *state, SUiView *view)
{
    CVec2 fe_v(3.0f, 4.0f);
    g_esc = &fe_v;
    UpdateUiList(state, view);
    g_fp();
}
// 0x1C0D20 is called from an aligned frame (UiItemDrawLeaf holds CVec2/CVec4 locals).
static __declspec(noinline) void StripCaller()
{
    CVec2 fe_s(5.0f, 6.0f);
    g_esc = &fe_s;
    BuildUiStrip((const SUiSegment *)g_esc, (CVec2 *)g_esc, 2, (CVec2 *)g_esc, g_frameStep);
    g_fp();
}
// 0xD944C ...: `push [color]; ...; push origin; call` with this=ESI, list=EDI.
static __declspec(noinline) void PanelCaller(SUiPanel *panel, SUiItemList *list)
{
    CVec2 fe_o(7.0f, 8.0f);
    CVec2 fe_s(9.0f, 1.0f);
    CVec4 fe_c;
    g_esc = &fe_o;
    g_esc = &fe_s;
    g_esc = &fe_c;
    panel->Init(&fe_o, &fe_s, &fe_c, g_frameStep, 3, list);
    g_fp();
}
extern "C" __declspec(dllexport) void HarnessEntry(int which, SUiState *state, SUiView *view)
{
    CVec2 fe_v(1.0f, 2.0f);
    g_esc = &fe_v;
    if (which == 5) {
        PanelCaller((SUiPanel *)g_esc, view->m_list);
    } else if (which == 4) {
        ALIGN_PROVIDER();
        UiListExtent(view->m_list, (CVec2 *)g_esc);
    } else if (which == 2) {
        ALIGN_PROVIDER();
        DrawUiItem(state, view, (SUiItem *)g_esc, (CTexture *)g_esc, g_esc, (float)g_sink, (float)g_sink);
    } else if (which)
        CallA(state, view);
    else
        CallB(state, view);
}
