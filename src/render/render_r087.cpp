// render_r087: the game's source file of row 87 of config/xcu/header_profiles.csv, so far only its header constants with their start-up functions
// (0x263580 on). Its function 0x43EF0 still stands in shadow.cpp, its 7 own constants are one table (q25x, q37x; config/xcu/row_functions.csv, evidence low).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include <xtl.h>

extern const DWORD g_blurVSDecl[7] = {                   // 0x00387CD4 (q37x: from radialblur.cpp; read by InitBlurEffects 0x2EF90)
    0x20000000, 0x40320000, 0x50010000, 0x40220009, 0x40440003, 0x50010000, 0xffffffff,
};
