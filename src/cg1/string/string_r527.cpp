// string_r527: the game's source file of row 527 of config/xcu/header_profiles.csv, so far only its header constants and one more, with their start-up
// functions (0x2CBEB0 on). Its functions still stand in unicode.cpp, and so do its tables and strings (q25x; config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"     // (q38x: the file has a third set of axes, 0x00417D60)
#include "core/startvalue.h"

// (q27x) The place values of an id's twelve characters (CgsIDFromString 0x1AEAA0, base 40) and the kinds of a tuning file's entries; nothing reads them.
extern const unsigned __int64 kCgsIDPlaceValues[13] = {  // 0x003A6510
    1ui64, 40ui64, 1600ui64, 64000ui64, 2560000ui64, 102400000ui64, 4096000000ui64, 163840000000ui64, 6553600000000ui64, 262144000000000ui64,
    10485760000000000ui64, 419430400000000000ui64, 16777216000000000000ui64,
};
extern const char kValueKindNames[8][32] = {             // 0x003A6578
    "", "Header", "Value", "Array", "None", "SignedInteger", "UnsignedInteger", "SingleFloat",
};

const float krStringUnit =StartValue(1.0f / 65535.0f);     // 0x00752F40; nothing reads it (our name)
