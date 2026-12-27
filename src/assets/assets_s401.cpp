// A source file of the game between assets_002.cpp and vehiclelist.cpp of which nothing is left but two movie lengths, set at start-up
// (0x2BED20 and 0x2BED40). The name of the file is ours. core/consts/frametime.h has the same two and the frame time; this
// file has no frame time, so it must not include that header.
#include "core/consts/barrier.h"
#include "core/startvalue.h"

const float krShortMovieSeconds = StartValue(98.4985046f);      // 2952 frames of 1 / 29.97 s
const float krLongMovieLength   = StartValue(123.72373f);       // 3708 frames
