// audio_r578: the game's source file of row 578 of config/xcu/header_profiles.csv, so far only its header constants with their start-up function
// (0x2CC050) and its own constant. Its function 0x1C9600 still stands in audioengine.cpp (q25x; config/xcu/row_functions.csv, evidence medium).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"

extern const float g_k3A7ED8 = 0.01f;                    // 0x003A7ED8 (q37x: the copy all code reads; from audioengine.cpp)
