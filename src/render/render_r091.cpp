// render_r091: the game's source file of row 91 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
// (0x263A20 on). Its function 0x458C0 still stands in render_022.cpp, its own constant is not here yet (q25x; config/xcu/row_functions.csv,
// evidence medium).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

extern const float g_k387EF8 = 0.0254f;                  // 0x00387EF8 (q37x: an inch in metres; the copy all code reads, sparks.cpp too)

#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
