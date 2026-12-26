// string_r526: the game's source file of row 526 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
// (0x2CBE50 on). Its function 0x1B2C60 still stands in unicode.cpp (q25x; config/xcu/row_functions.csv, evidence low).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "cg1/wstring.h"

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// (q31x) Which of the cg1 files between debug/entitymgr and cg1/render2d/render2d_006 has these is not known. g_minusSign (0x3F7B0C) stands
// between the third and the fourth in the game; it is in core/pooldata.cpp because its value must stay hidden.
UTF16 g_thousandSep = ',';                               // 0x003F7B00
UTF16 g_decimalPoint = '.';                              // 0x003F7B04
UTF16 g_plusSign = '+';                                  // 0x003F7B08
int g_3F7B10 = -1;                                       // 0x003F7B10 (q27x: nothing reads it)
bool g_flag3F7B14 = true;                                // 0x003F7B14
// ==== end of data ====
