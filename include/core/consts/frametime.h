// The time of one picture of a film (NTSC, 29.97 a second; the game's own step is g_frameStep, cg1/raceclock.h) and the
// lengths of the two training films in seconds: Crash Training has 2952 frames, Race Training 3708
// (read by frontend/flow/preeventvideos.cpp and training.cpp).
#ifndef CORE_CONSTS_FRAMETIME_H
#define CORE_CONSTS_FRAMETIME_H

const float krHalfFrame         = 0.5f;             // optional: 20 files
const float krSecondsPerFrame   = 1.0f / 29.97f;
const float krShortMovieSeconds = 2952.0f * krSecondsPerFrame;     // 98.5
const float krLongMovieLength   = 3708.0f * krSecondsPerFrame;     // 123.7

#endif
