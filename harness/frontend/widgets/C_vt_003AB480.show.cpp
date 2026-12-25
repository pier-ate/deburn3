// Callee stand-ins of CB3EventSummaryComponent::Show (0xC4AC0): IntToWStr (0x1B2EF0), FormatInt (0x589E0), the
// matched FormatMoney / AddTime (flow_001.cpp), GetStats (vehicle_010.cpp) and MeasurePromptText (0x5DFD0).
#include "core/inobject.h"
#include "frontend/fetext.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "score/scoremessage.h"

int           g_language;
UTF16         g_thousandSep = ',';
UTF16         g_minusSign = '-';
CFeStringPool g_feStrings;

// IntToWStr (0x1B2EF0) comes from C_vt_003AB480.standins.cpp (string_001.cpp).
extern const float g_k3A2928 = 100.0f;  // 0x003A2928 (rdataconst.h; flow_001.cpp reads it)
#include "../../../src/frontend/flow/flow_001.cpp"
#include "../../../src/vehicle/vehicle_010.cpp"

static void (*volatile g_show480Clob)();
static volatile int g_show480Sink[8];

// 0x589E0 FormatInt: value=EAX, dst and fmt on the stack, caller-pop.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_show480Sink[0] = *value;
    g_show480Clob();
    dst[0] = fmt[0];
}

// 0x5DFD0 MeasurePromptText, PromptDrawA and SetPromptText: the real bodies (C_vt_003AB480.prompt.cpp, h8w).
// g_fe_5A3759 escapes in the whole-program link (Show 148 -> 141 with it).
#define g_fe_5A3759 IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
void *volatile g_show480Esc[] = { &g_fe_5A3759 };
