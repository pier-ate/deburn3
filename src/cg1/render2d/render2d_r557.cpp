// render2d_r557: the game's source file of row 557 of config/xcu/header_profiles.csv, so far only its constants (q37x). Its function 0x1C1060 still stands in
// render2d_005.cpp (config/xcu/row_functions.csv).
#include "core/consts/mathconsts.h"
#include "core/consts/smallranges.h"

// The file's own constants (0x3A7AA0): the header's two values once more, no reader known.
const float krTextRangeLowA  = -3.0f;
const float krTextRangeHighA = 3.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants557(float r) { return r * krTextRangeLowA + r * krTextRangeHighA; }
