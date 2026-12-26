// string_r527: the game's source file of row 527 of config/xcu/header_profiles.csv, so far only its header constants and one more, with their start-up
// functions (0x2CBEB0 on). Its functions still stand in unicode.cpp, and so do its tables and strings (q25x; config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/startvalue.h"

const float krStringUnit = StartValue(1.0f / 65535.0f);     // 0x00752F40; nothing reads it (our name)
