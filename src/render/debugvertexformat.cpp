// The vertex format of the debug drawing's shader (g_debugVertexShader; the car model has nothing to do with it). The constants of
// the headers below have their start-up functions here (0x263580 on). In the game this is probably one file with 0x43EF0, which
// stands in shadow.cpp.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include <xtl.h>

extern const DWORD g_debugVSDecl[7] = {                   // 0x00387CD4 (read by InitViewsAndFonts 0x2EF90)
    0x20000000, 0x40320000, 0x50010000, 0x40220009, 0x40440003, 0x50010000, 0xffffffff,
};
DWORD g_debugVertexShader;                               // 0x00460764 the shader itself (InitViewsAndFonts creates it)
