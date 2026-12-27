// game_s004: a source file of the game between locks.cpp and game_009.cpp of which nothing is left but the two movie lengths of
// core/consts/frametime.h (start-up segment 4, 0x257AA0 and 0x257AC0). It has no header constants in .rdata, so no row in
// config/xcu/header_profiles.csv (q25x; the name is ours).
// (q37x) Every other file with core/consts/frametime.h has the frame time too (0.0333667); this one has only the two lengths, so they were plain numbers here.
#include "core/consts/barrier.h"
#include "core/startvalue.h"

const float krShortMovieSeconds = StartValue(98.4985046f);      // 0x004D5464 2952 frames of 1 / 29.97 s
const float krLongMovieLength   = StartValue(123.72373f);       // 0x004D5460 3708 frames
