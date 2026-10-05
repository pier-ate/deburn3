// Harness driver for src/cg1/render2d/render2d_004.cpp.
#include "cg1/uilist.h"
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
CRaceClock g_uiClock;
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
void UiItemDrawLeaf(SUiItem *item, SUiView *view, int a, SUiState *state, void *sub, int d)
{
    CONV_STACK(state); CONV_STACK(sub); CONV_STACK(d);
    ALIGN_NEED();
    int t = g_ret;
    g_esc = item;
    g_esc = view;
    g_fp();
    g_sink = a + t;
    g_ret = a;
    g_sink = t + 3;
    g_ret = t + 4;
    g_sink = t;
    g_sink = t + 1;
    g_esc = state; g_esc = sub;
    g_sink = d;
}
// 0x1622C0 TransformVec4: v=ECX, m=EDX, hidden result slot on the stack (caller-pop).
CMatrix g_uiSplitLeft, g_uiSplitRight;
static __forceinline CVec4 ScaleRow(const CVec4 &r, const float &s)
{
    CVec4 o;
    o.v = _mm_mul_ps(r.v, _mm_load1_ps(&s));
    return o;
}
CVec4 TransformVec4(const CMatrix *m, const float *v)
{
    float x = v[0], y = v[1], z = v[2], w = v[3];
    return Vec4Add(Vec4Add(Vec4Add(ScaleRow(m->row[0], x), ScaleRow(m->row[1], y)), ScaleRow(m->row[2], z)), ScaleRow(m->row[3], w));
}

// 0x1C0790 has no direct callers: keep it alive and callable through a pointer.
void *volatile g_pinUpdate = (void *)&UpdateUiList;
static __declspec(noinline) void CallA(SUiState *state, SUiView *view)
{
    CVec2 fe_v(1.0f, 2.0f);
    g_esc = &fe_v;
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
    } else if (which == 3) {
        StripCaller();
    } else if (which == 4) {
        ALIGN_PROVIDER();
        UiListExtent(view->m_list, (CVec2 *)g_esc);
    } else if (which == 2) {
        ALIGN_PROVIDER();
        DrawUiItem(state, view, (SUiItem *)g_esc, g_sink, g_esc, g_sink, g_sink);
    } else if (which)
        CallA(state, view);
    else
        CallB(state, view);
}
