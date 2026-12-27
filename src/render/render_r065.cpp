// render_r065: the game's source file of row 65 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
// (0x25EB00 on). Its function 0x32810 still stands in render_004.cpp, its own constants are one table (q25x, q37x; config/xcu/row_functions.csv,
// evidence low).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "render/flareghost.h"

// (q37x: from render_006.cpp; it lies among this file's constants. A table of this size stands on 8 bytes: the zero in front of it is padding.)
extern const SFlareGhost g_flareGhostTab[12] = {         // 0x00386A70
    { 1.48f, 0.12f, 0.25f, 0.2f, 0.25f, 2 }, { 1.4f, 0.09f, 0.18f, 0.27f, 0.38f, 2 }, { 0.5f, 0.2f, 0.18f, 0.15f, 0.13f, 0 },
    { 0.3f, 0.12f, 0.22f, 0.21f, 0.19f, 2 }, { 0.11f, 0.16f, 0.18f, 0.15f, 0.13f, 0 }, { 0.05f, 0.25f, 0.18f, 0.15f, 0.13f, 1 },
    { -0.16f, 0.12f, 0.18f, 0.15f, 0.13f, 0 }, { -0.3f, 0.1f, 0.18f, 0.15f, 0.13f, 2 }, { -0.4f, 0.2f, 0.18f, 0.15f, 0.13f, 0 },
    { -0.55f, 0.12f, 0.15f, 0.18f, 0.19f, 2 }, { -0.7f, 0.4f, 0.09f, 0.15f, 0.19f, 1 }, { -1.0f, 0.8f, 0.16f, 0.1f, 0.07f, 0 },
};
