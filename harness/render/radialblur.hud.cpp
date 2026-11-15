#include "common/pin.h"
// Stand-ins for the 2D library callees of src/render/radialblur.cpp (0x2FFE0).
#include "core/vec2.h"
#include "core/vec4.h"
#include "core/conv.h"
#include "common/align.h"

static void (*volatile g_hudFp)();
static volatile int g_hudSink;
unsigned int g_2dBatchCount;
// esc676: HudBeginBatch = the real render2d_006.cpp body (r2d6 case file).
