// esc416: the real bodies of CRaceClock::Update 0x1B5AC0 and CRaceClock::ApplyRate 0x1B5B60 (MATCH in
// src/cg1/timer/timer_001.cpp; keep in step). Update calls only ApplyRate; the game's write set is
// xmm0,xmm1,xmm2,eax,edx (no ECX): its callers keep `this`/a pointer in ECX across it (xmmclobber --gp MORE!:
// 0x15F10), which an opaque g_fp() stand-in forbids. The including TU defines g_frameCount and g_frameStep.
#pragma once
#include "cg1/raceclock.h"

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
