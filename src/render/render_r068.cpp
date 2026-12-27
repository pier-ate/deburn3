// render_r068: the game's source file of row 68 of config/xcu/header_profiles.csv, so far only its constants (q37x). Its function 0x35EA0 still stands in
// render_007.cpp (config/xcu/row_functions.csv, evidence low).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/smallranges.h"

// The file's own constants, in the game's order (0x386C90). Nothing is known to read them; the names only number them.
const float krShapeFileValueA0 = 0.5f;
const float krShapeFileValueA1 = 1.0f;
const float krShapeFileValueA2 = 1.0f;
const float krShapeFileValueA3 = 0.8f;
const float krShapeFileValueA4 = 0.8f;
const float krShapeFileValueA5 = 0.6f;
const float krShapeFileValueA6 = 0.6f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants68(float r) { return r * krShapeFileValueA0 + r * krShapeFileValueA1 + r * krShapeFileValueA2 + r * krShapeFileValueA3 + r * krShapeFileValueA4 + r * krShapeFileValueA5 + r * krShapeFileValueA6; }
