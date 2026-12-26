// audio_r579: the game's source file of row 579 of config/xcu/header_profiles.csv, so far only its header constants and two values of its own, with their
// start-up functions (0x2CC070 on). Its functions still stand in audioengine.cpp (q25x; config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/randomfloat.h"
#include "core/consts/fifty.h"
#include "core/startvalue.h"

float g_2dTextSlant = StartValue(0.6f);                     // 0x00752F70 (until q25x in movieplayer.cpp)
float g_2dByteScale = StartValue(1.0f / 255.0f);            // 0x00752F74
