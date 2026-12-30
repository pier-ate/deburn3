// A source file of the game of which only the constants of its headers are here; without them all constants behind it would lie
// 0x40 bytes too low. Its function 0x13B20 stands in mathcopies.cpp.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

// A buffer and its description, which nothing in the game reads: the code that did is gone. They stand in front of the CPU monitors
// (0x420BE0) and of appstate.cpp's texts, so they can belong to one of the files in front of this one too.
char g_unusedBuffer[256];                                       // 0x00420AE0
struct SUnusedBuffer
{
    char *buffer;
    int   size;
    int   unknown8;
    int   unknownC;
};
SUnusedBuffer g_unusedBufferDesc = { g_unusedBuffer, sizeof(g_unusedBuffer), 1, 5 };    // 0x003C7DC0

int g_cpuMonitors[31];                                       // 0x00420BE0 (ResetCpuMonitors, mathcopies.cpp; CB3Game::Init)
