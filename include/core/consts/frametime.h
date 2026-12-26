// NTSC frame time and two movie lengths in seconds (block H2). 2952 and 3708 frames: which movies is unknown.
#ifndef CORE_CONSTS_FRAMETIME_H
#define CORE_CONSTS_FRAMETIME_H

const float krHalfFrame         = 0.5f;             // optional: 20 files
const float krSecondsPerFrame   = 1.0f / 29.97f;
const float krShortMovieSeconds = 2952.0f * krSecondsPerFrame;     // 98.5
const float krLongMovieLength   = 3708.0f * krSecondsPerFrame;     // 123.7

#endif
