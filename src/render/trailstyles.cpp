// The settings of the six types of flying sparks (CTrailSparkDef, render/trails.h; the sparks themselves are in trails.cpp).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/smallranges.h"
#include "render/trails.h"

// The file's own constants, in the game's order (0x386DC0): the numbers the table below is made of. The game reads two of them from here, the
// gravity and the length, only in the start-up function 0x261360 that fills the table. The gravity is three times 9.8 downwards: the product
// has the game's bits, the number -29.4 has not.
// Type 0, the sparks of the cars:
const float krSparkGravity          = -29.4000015f;
const float krSparkRestitution      = 0.5f;
const float krSparkLength           = 0.0491666682f;
const float krSparkWidth            = 0.012f;
// Types 1 to 5, the coloured ones:
const float krColourSparkGravity     = -29.4000015f;
const float krColourSparkRestitution = 0.9f;
const float krColourSparkWidth       = 0.125f;
const float krColourSparkLength      = 0.0491666682f;
// Their colours. The table has each number times the share of its ring (0.9 of krYellowSparkRed and so on).
const float krRedSparkRed           = 1.0f;
const float krRedSparkGreen         = 0.3f;
const float krRedSparkBlue          = 0.1f;
const float krOrangeSparkRed        = 1.0f;
const float krOrangeSparkGreen      = 0.7f;
const float krOrangeSparkBlue       = 0.0f;
const float krYellowSparkRed        = 0.9f;
const float krYellowSparkGreen      = 1.0f;
const float krYellowSparkBlue       = 0.2f;
const float krGreenSparkRed         = 0.2f;
const float krGreenSparkGreen       = 1.0f;
const float krGreenSparkBlue        = 0.4f;
const float krBlueSparkRed          = 0.5f;
const float krBlueSparkGreen        = 0.5f;
const float krBlueSparkBlue         = 1.0f;
// How long the sparks of the four rings live.
const float krColourSparkLife0      = 0.6f;
const float krColourSparkLife1      = 0.3f;
const float krColourSparkLife2      = 0.4f;
const float krColourSparkLife3      = 0.2f;

// Keeps the constants in the file, like the headers' inline functions: the table has the finished products as numbers.
inline float UnplacedConstants70(float r)
{
    return r * krSparkGravity + r * krSparkRestitution + r * krSparkLength + r * krSparkWidth + r * krColourSparkGravity + r * krColourSparkRestitution
         + r * krColourSparkWidth + r * krColourSparkLength + r * krRedSparkRed + r * krRedSparkGreen + r * krRedSparkBlue + r * krOrangeSparkRed
         + r * krOrangeSparkGreen + r * krOrangeSparkBlue + r * krYellowSparkRed + r * krYellowSparkGreen + r * krYellowSparkBlue + r * krGreenSparkRed
         + r * krGreenSparkGreen + r * krGreenSparkBlue + r * krBlueSparkRed + r * krBlueSparkGreen + r * krBlueSparkBlue + r * krColourSparkLife0
         + r * krColourSparkLife1 + r * krColourSparkLife2 + r * krColourSparkLife3;
}

// The product with krUnitScale must stay: the game too fills the table in a start-up function (0x261360).
CTrailSparkDef g_trailSparkDefs[6] = {                                // 0x00418EA0
#include "traildefs.inc"
};
