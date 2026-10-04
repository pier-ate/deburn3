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

// 0xB1080: this=EDI (kept); the loop takes ESI.
void COnlineScreen3ABF9C::Func_B1080()
{
    ALIGN_NEED();
    char *p = (char *)this;
    g_sfClob();
    for (int i = 0; i < 4; i++) {
        g_sfClob();
        g_sfSink[0] += p[i];
    }
    g_sfSink[1] = (int)this;
}
// 0xB0D20: this=EAX.
void COnlineScreen3ABF9C::Func_B0D20() { ALIGN_NEED(); g_sfSink[2] = (int)this; g_sfClob(); }
// 0xB0AC0: this on the stack, ret 4.
void COnlineScreen3ABF9C::Func_B0AC0() { CONV_STACK_THIS(); ALIGN_NEED(); g_sfSink[3] = (int)this; g_sfClob(); }
// 0xB0E50: this=EAX.
void COnlineScreen3ABF9C::Func_B0E50() { ALIGN_NEED(); g_sfSink[4] = (int)this; g_sfClob(); g_sfSink[5] = 1; }
// 0xB1190: this=EAX.
void COnlineScreen3ABF9C::Func_B1190() { ALIGN_NEED(); g_sfSink[6] = (int)this; g_sfClob(); g_sfSink[7] = 2; }
// 0xB06F0: this=EAX.
void COnlineScreen3ABF9C::Func_B06F0() { g_sfSink[8] = (int)this; g_sfClob(); g_sfSink[9] = 3; }
