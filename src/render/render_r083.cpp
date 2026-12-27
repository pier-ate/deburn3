// render_r083: the game's source file of row 83 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
// (0x262EA0 on). Its function 0x43BF0 still stands in shadow.cpp, its 2 own constants are here since q37x (q25x; config/xcu/row_functions.csv, evidence low).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"

// (q37x) The file's own constants, in the game's order (0x387A5C). No reader is known; the names only number them.
const float krShadowFileValue1 = 3.0f;
const float krShadowFileValue2 = 24.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants83(float r) { return r * krShadowFileValue1 + r * krShadowFileValue2; }
