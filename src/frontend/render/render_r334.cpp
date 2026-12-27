// render_r334: the game's source file of row 334 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
// (0x2B5AA0 on). Its function 0xF9170 still stands in render_007.cpp, its 6 own constants are here since q37x (q25x; config/xcu/row_functions.csv,
// evidence medium).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"

// (q37x) The file's own constants, in the game's order (0x399510): shares of a texture (5/128, 15/64, 3/64). The game reads the last one from here,
// in CB3VOptionsSelectComponent::SetItem 0xEF600; for the others no reader is known and the names only number them.
const float krTextureShare1        = 0.0390625f;
const float krTextureShare2        = 0.0390625f;
const float krTextureShare3        = 0.0390625f;
const float krTextureShare4        = 0.234375f;
const float krTextureShare5        = 0.046875f;
extern const float g_k399524       = 0.046875f;          // 0x00399524 the copy all code reads

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants334(float r)
{
    return r * krTextureShare1 + r * krTextureShare2 + r * krTextureShare3 + r * krTextureShare4 + r * krTextureShare5;
}
