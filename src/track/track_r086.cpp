// track_r086: the game's source file of row 86 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
// (0x263360 on) and its own constants (q37x). Its function 0x43EC0 still stands in track_002.cpp (q25x; config/xcu/row_functions.csv, evidence medium).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

extern const float g_k387C04 = 0.06f;                    // 0x00387C04 (q37x: the copy all code reads; from audio/C_vt_003AD188.cpp)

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

// (q37x) The file's own constants behind the headers, in the game's order (0x387C84). No reader is known; the names only number them.
const float krTrackFileValue1 = 0.0f;
const float krTrackFileValue2 = 0.7f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants86(float r) { return r * krTrackFileValue1 + r * krTrackFileValue2; }
