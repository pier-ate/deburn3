// Stand-ins for the phase handlers called by COnlineScreen3ABF9C::Slot0 (0xB0A30), p123_fe. They are
// not decompiled yet; conventions from convprobe on the original.
#include "frontend/online/screens_C_vt_003ABF9C.h"
#include "common/conv.h"
#include "common/align.h"
#include "core/vec4.h"

static void (*volatile g_sfClob)();
static volatile int g_sfSink[16];
static CVec2 *volatile g_sfAligned;
#define SF_ALIGNED() CVec2 sf_v(1.0f, 2.0f); g_sfAligned = &sf_v

// 0xB0AC0 is defined in src/frontend/online/C_vt_003ABF9C.cpp (p441_fe).
// 0xB06F0: this=EAX.
