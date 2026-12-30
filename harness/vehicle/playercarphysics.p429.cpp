// p429_mix stand-ins for 0x119D60 (virtual slot 8 of C_vt_003B1160, pinned in the driver).
#define OWN_g_nearRampKinds            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_onlineCoOpCrash
#define OWN_g_onlineCompCrash
#include "common/pin.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "core/random.h"
#include "core/vec4.h"

// Out-of-line Max (0x11510) as the real callee: the game calls it out of line from 0x119D60.
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#pragma inline_depth()

static void (*volatile g_fp429)();
static volatile int g_s429;
extern CRandom g_playerCarRandom;
static volatile float s_part[2];            // start-up values of wreckparts.cpp
extern const float krSettleSpinSpeed = s_part[0], krPartRipOffLimit = s_part[1];
#include "core/vec4init.h"
static volatile float s_kPartAxisX[4]; extern const CVec4F kPartAxisX(s_kPartAxisX[0], s_kPartAxisX[1], s_kPartAxisX[2], s_kPartAxisX[3]);  // 0x0040ADE0
static volatile float s_kPartAxisY[4]; extern const CVec4F kPartAxisY(s_kPartAxisY[0], s_kPartAxisY[1], s_kPartAxisY[2], s_kPartAxisY[3]);  // 0x0040ADF0
void *volatile harness_escape_p429[] = { &g_playerCarRandom };

// 0x120800: this=ECX, one stack argument, ret 4 (virtual; pinned in the driver).
void CCarView::DoCrashBreaker(int arg)
{
    CONV_STACK(arg);
    g_s429 = arg;
    g_fp429();
    g_s429 = (int)this;
}
typedef void (CCarView::*PFN_120800)(int);
PIN_METHOD(CCarView, DoCrashBreaker, PFN_120800);
