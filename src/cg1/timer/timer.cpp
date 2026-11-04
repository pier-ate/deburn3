// Frame timer, config/tu_split.csv tu 529. 0x1B57A0 and 0x1B57E0 at the start of the CSV range
// are input code (pad manager) and live in src/cg1/input/pad.cpp.
#include "core/maths.h"
#include "cg1/frametimer.h"

// FUNCTION: 0x001b5880
void CFrameTimer::Init(float stepMs, float maxBehindMs)
{
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    m_stepTicks = (__int64)(freq.QuadPart * stepMs * 0.001f);
    QueryPerformanceFrequency(&freq);
    m_maxBehind = (__int64)(freq.QuadPart * maxBehindMs * 0.001f);
    m_pending     = -1;
    m_bonusFrames = 0;
}

// FUNCTION: 0x001b58e0  (NONMATCHING esc427 254 -> 177: `if (m_pending > 0) {..} else { return }` puts the early return after the main path as in the game (210), the accum sum through an __int64 local stored once (177, but the frame grows 8 -> 0x10 as accum lives across __allmul; the `+=` form keeps 8 and scores 210); left: minFrames is kept in EBX (the game re-reads it from the stack) which shifts every register home; first draft. Logic and field use follow the game)
// Returns how many fixed steps to simulate this frame.
int CFrameTimer::Update(int minFrames, int maxFrames)
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    __int64 behind;
    if (!m_paused) {
        m_pending += m_lastFrames;
        if (m_pending > 0) {
            __int64 accum = m_accum + (now.QuadPart - m_lastCount.QuadPart);
            m_accum = accum;
            behind = accum - m_stepTicks * m_pending;
        } else {
            m_lastCount  = now;
            m_lastFrames = minFrames;
            return minFrames;
        }
    } else {
        behind = -1;
    }
    m_lastCount = now;

    int frames = minFrames;
    if (behind > m_maxBehind)
        frames = (int)((behind - m_maxBehind + m_stepTicks - 1) / m_stepTicks) + minFrames;
    if (frames > maxFrames) {
        frames = maxFrames;
        if (m_mode != 2) {
            if (m_paused)
                goto done;
            m_accum = m_accum - behind + (__int64)(maxFrames - minFrames) * m_stepTicks;
        }
    }
    if (!m_paused)
        m_lastFrames = frames;
done:
    if (m_mode == 0)
        frames = minFrames;
    if (m_bonusFrames > 0 && frames == minFrames) {
        int extra = Min(m_bonusFrames, maxFrames - minFrames);
        m_bonusFrames = extra;
        frames += extra;
        m_accum += m_stepTicks * extra;
    }
    m_bonusFrames = 0;
    return frames;
}
