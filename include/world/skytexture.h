// The heights of the sky picture's bands as texture coordinates (64 texels high). Three files start with these four constants, in this order
// and at the same .bss places: render_004.cpp (the sky dome, 0x32020), render_006.cpp (the sun's flare) and world/environment.cpp, which still
// writes them itself under other names. The dome shows what they are: its upper half goes from krSkyDomeStart at the rim to krSkyTop, the
// mirrored lower half from krMirrorV0 to krLowerSkyV1. The names decide the .bss places: in render_006.cpp a constant of its own stands between
// the third and the fourth, so the fourth needs a lower bucket than the third.
#ifndef B3_WORLD_SKYTEXTURE_H
#define B3_WORLD_SKYTEXTURE_H

#include "core/consts/unitscale.h"      // krUnitScale

const float krSkyDomeStart = 49.0f / 64.0f * krUnitScale;               // the horizon
const float krSkyTop       = krUnitScale / 64.0f;                       // the top of the sky, one texel from the picture's edge
const float krMirrorV0     = 49.0f / 64.0f * krUnitScale;               // the horizon again, for the lower half
const float krLowerSkyV1   = 65.0f / 64.0f * krUnitScale;               // the bottom, one texel past the picture's end

#endif
