// Fixed-step frame timer on QueryPerformanceCounter, src/cg1/timer/timer.cpp. The game's instance
// is in the game object at +0x2E198 (0x4D5338); Init with 16.667 or 20 ms from CB3Game::Init (0x15B87) and with the frame time
// of the stage, which can be twice that, from CB3Game::StartTask (0x16ED1); Update(1, 4) or (2, 8) once per frame from 0x16C31
// (result stored at game+0x2E20C).
#ifndef CG1_FRAMETIMER_H
#define CG1_FRAMETIMER_H

#include <xtl.h>

// CFrameTimer::m_mode, set from the stage's wish (g_frameTimerMode).
enum EFrameTimerMode
{
    TIMERMODE_FIXED     = 0,    // every picture is the same number of steps: the game slows down with the drawing
    TIMERMODE_CATCH_UP  = 1,    // more steps when the drawing was slow, but time beyond the most steps is given up
    TIMERMODE_KEEP_TIME = 2,    // the same, and that time is made up for later
    TIMERMODE_NO_OVERRIDE = 3   // only in CB3Game::timerModeOverride: take the stage's timerMode
};

// Says how many steps of the game to work out before the next picture is drawn, so that the game keeps its speed when drawing
// is slow. What becomes of the time beyond the most steps that a frame may have, m_mode says.
class CFrameTimer
{
public:
    void Init(float stepMs, float maxBehindMs);         // 0x1B5880 (this=ESI, ret 8)
    int  Update(int minFrames, int maxFrames);          // 0x1B58E0 (this=ESI, ret 8)

public:
    int           m_mode;               // +0x00 EFrameTimerMode
    int           m_pad04;
    LARGE_INTEGER m_lastCount;          // +0x08 the counter at the last Update
    __int64       m_ticksPassed;        // +0x10 all the time passed since the start, in the counter's ticks, less what was given up,
                                        //       plus the length of every bonus step
    __int64       m_maxBehind;          // +0x18 how far the game may be behind that before Update adds steps
    __int64       m_stepTicks;          // +0x20 what one step lasts
    int           m_lastFrames;         // +0x28 the steps of the last Update, without the bonus steps
    int           m_stepsDone;          // +0x2C all steps worked out since the start, without the bonus steps; -1 after Init
    int           m_bonusFrames;        // +0x30 steps to add at the next Update; lost if that one has steps to add for time already.
                                        //       Set to 1 online when another console's clock is ahead (net/networkplayer.cpp)
    bool          m_paused;             // +0x34
};

#endif
