// render_r093: the game's source file of row 93 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
// (0x263F30 on). Its function 0x45EE0 still stands in render_023.cpp (q25x; config/xcu/row_functions.csv, evidence medium).
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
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

extern const float k38811C = 0.53125f;                   // 0x0038811C the file's own constant, 17/32 (q27x: nothing reads it)
