// audio_r391: the game's source file of row 391 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
// (0x2BBA70 on). Its function 0x13E4F0 still stands in vehicleaudio.cpp (q25x; config/xcu/row_functions.csv, evidence low).
// (q37x) All code reads this file's copy of the header's pi (0x0039BF24): its name for the other files.
#define krPi g_k39BF24
extern const float g_k39BF24;
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
