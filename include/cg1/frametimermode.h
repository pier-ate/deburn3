// The ways the frame timer (CFrameTimer, cg1/frametimer.h) deals with drawing that is too slow. In a file of its own for the stages and
// game modes, which choose one (g_frameTimerMode, app/racetask.h) and don't see the timer.
#ifndef CG1_FRAMETIMERMODE_H
#define CG1_FRAMETIMERMODE_H

// CFrameTimer::m_mode, set from the stage's wish (g_frameTimerMode).
enum EFrameTimerMode
{
    TIMERMODE_FIXED     = 0,    // every picture is the same number of steps: the game slows down with the drawing
    TIMERMODE_CATCH_UP  = 1,    // more steps when the drawing was slow, but time beyond the most steps is given up
    TIMERMODE_KEEP_TIME = 2,    // the same, and that time is made up for later
    TIMERMODE_NO_OVERRIDE = 3   // only in CB3Game::timerModeOverride: take the stage's timerMode
};

#endif
