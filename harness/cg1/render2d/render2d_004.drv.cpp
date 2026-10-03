// Harness driver for src/cg1/render2d/render2d_004.cpp.
#include "cg1/uilist.h"
#include "common/pin.h"
#include "core/vec4.h"
#include "core/vec2.h"

static void (*volatile g_fp)();
static void *volatile g_esc;
static volatile int g_sink;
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


// 0x1C07F0: recursive, cdecl with seven stack arguments.
void DrawUiItem(SUiState *state, SUiView *view, SUiItem *item, int a, void *sub, int c, int d)
{
    CVec4 aligned;
    g_esc = &aligned;
    g_esc = state; g_esc = view; g_esc = item; g_esc = sub;
    g_sink = a + c + d;
    g_fp();
}
PIN_FUNC(DrawUiItem);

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
extern "C" __declspec(dllexport) void HarnessEntry(int which, SUiState *state, SUiView *view)
{
    CVec2 fe_v(1.0f, 2.0f);
    g_esc = &fe_v;
    if (which)
        CallA(state, view);
    else
        CallB(state, view);
}
