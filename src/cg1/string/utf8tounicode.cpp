// A source file of the game of which only the constants of its headers are here (their start-up functions: 0x2CBE50 on),
// with the characters used to write numbers. Its function, probably 0x1B2C60, stands in unicode.cpp.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "cg1/wstring.h"

// ==== data this file owns (values and order from the XBE) ====
// Which file of the game really had these is not known. g_minusSign (0x3F7B0C) stands
// between the third and the fourth in the game; it is in core/pooldata.cpp because its value must stay hidden.
UTF16 g_thousandSep = ',';                               // 0x003F7B00
UTF16 g_decimalPoint = '.';                              // 0x003F7B04
UTF16 g_plusSign = '+';                                  // 0x003F7B08
int g_3F7B10 = -1;                                       // 0x003F7B10 (nothing reads it)
bool g_is60Hz = true;                                // 0x003F7B14 game/gameobj.cpp sets it to false on a 50 Hz console
// ==== end of data ====
