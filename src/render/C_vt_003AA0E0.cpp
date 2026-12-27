// C_vt_003AA0E0: the game's source file of row 70 of config/xcu/header_profiles.csv, so far only its constants (q37x). Its function 0x36220 still stands in
// render_007.cpp (config/xcu/row_functions.csv, evidence low).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/smallranges.h"

// The file's own constants, in the game's order (0x386DC0). The game reads two of the values from here: -29.4 (three times 9.8 downwards, so a gravity: the
// product has the game's bits, the number -29.4 has not) and 0.0491667, both only in start-up code of other files. For the others no reader is known; the
// names only number them.
const float krPuffGravity       = -29.4000015f;
const float krPuffFileValue01   = 0.5f;
const float krPuffFileValue02   = 0.0491666682f;
const float krPuffFileValue03   = 0.012f;
const float krPuffGravityB      = -29.4000015f;
const float krPuffFileValue05   = 0.9f;
const float krPuffFileValue06   = 0.125f;
const float krPuffFileValue07   = 0.0491666682f;
const float krPuffFileValue08   = 1.0f;
const float krPuffFileValue09   = 0.3f;
const float krPuffFileValue10   = 0.1f;
const float krPuffFileValue11   = 1.0f;
const float krPuffFileValue12   = 0.7f;
const float krPuffFileValue13   = 0.0f;
const float krPuffFileValue14   = 0.9f;
const float krPuffFileValue15   = 1.0f;
const float krPuffFileValue16   = 0.2f;
const float krPuffFileValue17   = 0.2f;
const float krPuffFileValue18   = 1.0f;
const float krPuffFileValue19   = 0.4f;
const float krPuffFileValue20   = 0.5f;
const float krPuffFileValue21   = 0.5f;
const float krPuffFileValue22   = 1.0f;
const float krPuffFileValue23   = 0.6f;
const float krPuffFileValue24   = 0.3f;
const float krPuffFileValue25   = 0.4f;
const float krPuffFileValue26   = 0.2f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants70(float r)
{
    return r * krPuffGravity + r * krPuffFileValue01 + r * krPuffFileValue02 + r * krPuffFileValue03 + r * krPuffGravityB + r * krPuffFileValue05
         + r * krPuffFileValue06 + r * krPuffFileValue07 + r * krPuffFileValue08 + r * krPuffFileValue09 + r * krPuffFileValue10 + r * krPuffFileValue11
         + r * krPuffFileValue12 + r * krPuffFileValue13 + r * krPuffFileValue14 + r * krPuffFileValue15 + r * krPuffFileValue16 + r * krPuffFileValue17
         + r * krPuffFileValue18 + r * krPuffFileValue19 + r * krPuffFileValue20 + r * krPuffFileValue21 + r * krPuffFileValue22 + r * krPuffFileValue23
         + r * krPuffFileValue24 + r * krPuffFileValue25 + r * krPuffFileValue26;
}
