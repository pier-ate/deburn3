// Fixed-step frame timer on QueryPerformanceCounter, src/cg1/timer/timer.cpp. The game's instance
// is in the game object at +0x2E198 (0x4CF338); Init(16.667 ms or 20 ms, ...) from 0x15B87,
// Update(1, 4) or (2, 8) once per frame from 0x16C31 (result stored at game+0x2E20C).
#ifndef CG1_FRAMETIMER_H
#define CG1_FRAMETIMER_H

#include <xtl.h>

// CFrameTimer::m_mode, set from the stage's wish (g_frameTimerMode).
enum EFrameTimerMode
{
    TIMERMODE_FIXED     = 0,    // every picture is the same number of steps: the game slows down with the drawing
    TIMERMODE_CATCH_UP  = 1,    // more steps when the drawing was slow, but time beyond the most steps is given up
    TIMERMODE_KEEP_TIME = 2     // the same, and that time is made up for later
};

// Says how many steps of the game to work out before the next picture is drawn, so that the game keeps its speed when drawing
// is slow. Beyond the most steps that a frame may have, the rest of the time is given up: then the game does slow down.
class CFrameTimer
{
public:
    void Init(float stepMs, float maxBehindMs);         // 0x1B5880 (this=ESI, ret 8)
    int  Update(int minFrames, int maxFrames);          // 0x1B58E0 (this=ESI, ret 8)

public:
    int           m_mode;               // +0x00 EFrameTimerMode
    int           m_pad04;
    LARGE_INTEGER m_lastCount;          // +0x08
    __int64       m_accum;              // +0x10 ticks not yet simulated
    __int64       m_maxBehind;          // +0x18
    __int64       m_stepTicks;          // +0x20
    int           m_lastFrames;         // +0x28
    int           m_pending;            // +0x2C, -1 after Init
    int           m_bonusFrames;        // +0x30
    bool          m_paused;             // +0x34
};

#endif
