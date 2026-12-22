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

// FUNCTION: 0x001b58e0  (NONMATCHING h8a 177 unchanged, ~2400 generated forms (the game's 8-byte frame only at 190-226; minFrames
// goes to EBX where the game re-reads it from the stack); w50e 177 (no change):the game's accum low half stays in EBX across __allmul and the high half is re-read from m_accum (`mov ebx,[esi+0x14]`), frame 8; `m_accum += d` or `m_accum = m_accum + d; behind = m_accum - ..` give the memory `adc [esi+0x14],edi` and 210; esc427 254 -> 177: `if (m_pending > 0) {..} else { return }` puts the early return after the main path as in the game (210), the accum sum through an __int64 local stored once (177, but the frame grows 8 -> 0x10 as accum lives across __allmul; the `+=` form keeps 8 and scores 210); left: minFrames is kept in EBX (the game re-reads it from the stack) which shifts every register home; first draft. Logic and field use follow the game; f13c: what the game's code shows and two forms that did not help: (a) the game keeps now.hi in EDI from the top, adds in registers, stores accum hi then lo, RE-READS m_pending for the multiply and after __allmul re-reads accum.hi (`mov ebp,ebx; mov ebx,[esi+0x14]`), frame 8; `m_accum += now - m_lastCount; behind = m_accum - ..` gives frame 8 but `adc [esi+0x14],edi` straight to memory and no re-read: 229; (b) the clamp arm is `sub ecx,behind.lo; store lo; sbb; add ecx,eax; store hi; adc [esi+0x14],edx; store lo` with the multiply called first: `skipped = (__int64)(max - min) * step; m_accum -= behind; m_accum += skipped;` 226; (c) the game loads m_pending before m_lastFrames and tests m_mode == 0 with a branch (ours cmove); not tried: a `volatile`-free way to keep minFrames on the stack)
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
