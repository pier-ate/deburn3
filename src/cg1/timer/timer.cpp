// The frame timer (CFrameTimer): how many fixed steps each displayed frame simulates.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/maths.h"
#include "cg1/frametimer.h"

// The file's own constants, in the game's order.
// 0x003A69E8 (its strings, 0x3AC204..0x3AC22C, follow this file's vtable 0x3AC1E4): locale codes by g_language.
extern const char *const g_onlineLocales[12] = {
    "en", "en", "ja", "de", "fr", "es", "it", "ko", "en", "pt", "nl", "sv",
};

// FUNCTION: 0x001b5880
void CFrameTimer::Init(float stepMs, float maxBehindMs)
{
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    m_stepTicks = (__int64)(freq.QuadPart * stepMs * 0.001f);
    QueryPerformanceFrequency(&freq);
    m_maxBehind = (__int64)(freq.QuadPart * maxBehindMs * 0.001f);
    m_stepsDone     = -1;
    m_bonusFrames = 0;
}

static __forceinline __int64 ReadTicks()
{
    LARGE_INTEGER ticks;
    QueryPerformanceCounter(&ticks);
    return ticks.QuadPart;
}

static __forceinline void AddTo(int &value, int amount) { value += amount; }
static __forceinline void AddTo(__int64 &value, __int64 amount) { value += amount; }
static __forceinline void SubFrom(__int64 &value, __int64 amount) { value -= amount; }

// FUNCTION: 0x001b58e0
// Returns how many fixed steps to simulate this frame: minFrames, plus enough to catch up when the clock is more than
// m_maxBehind ahead of the steps already simulated, at most maxFrames.
int CFrameTimer::Update(int minFrames, int maxFrames)
{
    __int64 now = ReadTicks();
    __int64 behind;
    if (!m_paused) {
        m_stepsDone += m_lastFrames;
        if (m_stepsDone > 0) {
            // ONLY-MATCHING: equal arms, no code comes out of the condition
            __int64 last = m_lastCount.QuadPart;
            __int64 passed = this ? now - last : now - last;
            AddTo(m_ticksPassed, passed);
            behind = m_ticksPassed - m_stepTicks * m_stepsDone;
        } else {
            m_lastCount.QuadPart = now;
            m_lastFrames = minFrames;
            return minFrames;
        }
    } else {
        behind = -1;
    }
    m_lastCount.QuadPart = now;

    // Steps to catch up. Those above maxFrames are given up, unless the mode keeps their time for later.
    int frames = minFrames;
    if (behind > m_maxBehind)
        frames = (int)((behind - m_maxBehind + m_stepTicks - 1) / m_stepTicks) + minFrames;
    if (frames > maxFrames) {
        frames = maxFrames;
        if (m_mode != TIMERMODE_KEEP_TIME) {
            if (m_paused)
                goto done;              // paused: no time to give up, and m_lastFrames stays
            __int64 kept = m_stepTicks * (maxFrames - minFrames);
            SubFrom(m_ticksPassed, behind);
            AddTo(m_ticksPassed, kept);
        }
    }
    if (!m_paused)
        m_lastFrames = frames;
done:
    if (m_mode == TIMERMODE_FIXED)
        frames = minFrames;
    // ORIGINAL BUG: the time of the bonus steps is added below, but the steps are not counted (m_lastFrames is set already). Except in
    // TIMERMODE_FIXED the game then seems to be that much behind and makes the same number of steps once more.
    if (m_bonusFrames > 0 && frames == minFrames) {
        int extra = Min(m_bonusFrames, maxFrames - minFrames);
        m_bonusFrames = extra;
        // ONLY-MATCHING: equal arms, no code comes out of the condition
        if (frames > (int)this)
            frames += extra;
        else
            frames += extra;
        m_ticksPassed += m_stepTicks * extra;
    }
    m_bonusFrames = 0;
    return frames;
}
