// A source file of the game of which only the constants of its headers and two values of its own are here (their start-up
// functions: 0x2CC070 on). Its functions stand in audioengine.cpp.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/randomfloat.h"
#include "core/consts/fifty.h"
#include "core/startvalue.h"

float g_2dTextSlant = StartValue(0.6f);                     // 0x00752F70
float g_2dByteScale = StartValue(1.0f / 255.0f);            // 0x00752F74

char g_unknown4A1BD0[0x10];                                 // 0x004A1BD0 nothing touches it
