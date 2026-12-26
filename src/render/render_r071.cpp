// render_r071: the game's source file of row 71 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
// (0x261AC0 on). Its functions 0x36250-0x389E0 still stand in render_006.cpp to render_008.cpp, its 7 own constants are not here yet (q25x;
// config/xcu/row_functions.csv, evidence low).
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

extern const float k386EFC = 0.5f;                       // 0x00386EFC one of them (q27x: nothing reads it)
