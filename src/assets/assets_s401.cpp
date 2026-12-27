// assets_s401: a source file of the game between assets_002.cpp and vehiclelist.cpp of which nothing is left but the two movie lengths of
// core/consts/frametime.h (start-up segment 401, 0x2BED20 and 0x2BED40). It has no header constants in .rdata, so no row in
// config/xcu/header_profiles.csv (q25x; the name is ours).
// (q37x) Every other file with core/consts/frametime.h has the frame time too (0.0333667); this one has only the two lengths, so they were plain numbers here.
#include "core/consts/barrier.h"
#include "core/startvalue.h"

const float krShortMovieSeconds = StartValue(98.4985046f);      // 2952 frames of 1 / 29.97 s
const float krLongMovieLength   = StartValue(123.72373f);       // 3708 frames
