// The race clock (CRaceClock) and the globals of the frame clock.
#include "core/consts/barrier.h"

const float krTickRange = 4294967300.0f;                                // 2^32; must stand in front of the maths constants

#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include <xtl.h>
#include "cg1/raceclock.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krTickRangeA = 4294967300.0f;                               // 2^32: the high half of a 64-bit number as a float
const float krTickRangeB = 4294967300.0f;
const float krTickRangeC = 4294967300.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants541(float r) { return r * krTickRange + r * krTickRangeA+ r * krTickRangeB + r * krTickRangeC; }

// FUNCTION: 0x001b5a80
// Must return true, although the only caller ignores it.
bool CRaceClock::Init()
{
    m_startFrame = g_frameCount;
    m_tickTime = g_frameStep;
    m_lastFrame = 0;
    m_lastElapsed = 0;
    m_stoppedFrames = 0;
    m_ticks = 0;
    m_subTicks = 0;
    m_rate = 1;
    m_newRate = 1;
    m_running = false;
    m_time = 0.0f;
    return true;
}

// FUNCTION: 0x001b5ac0
// Counts the frames that went by since the last call; a second call in the same frame changes nothing. While the clock is stopped
// they go to m_stoppedFrames, not to the time.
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

// FUNCTION: 0x001b5b60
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

// The frame clock's globals (game/gameobj.cpp sets them). In memory they stand here, between the data of cg1/fs and
// cg1/online.
int g_frameInterval;                                     // 0x0049C11C the same in whole milliseconds, 16 or 20
float g_frameStep;                                       // 0x0049C120 seconds: 1/60, or 1/50 for a PAL console
int g_unknown4A1EB0 = 0;                                 // 0x004A1EB0 nothing touches it
int g_frameCount = 0;                                    // 0x004A1EB4 the frame steps so far
extern int g_frameCountNext;
int g_frameCountNext = 0;                                // 0x004A1EB8
