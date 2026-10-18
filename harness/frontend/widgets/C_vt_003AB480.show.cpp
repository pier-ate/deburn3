// Callee stand-ins of CB3EventSummaryComponent::Show (0xC4AC0): IntToWStr (0x1B2EF0), FormatInt (0x589E0), the
// matched FormatMoney / AddTime (flow_001.cpp), GetStats (vehicle_010.cpp) and MeasurePromptText (0x5DFD0).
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

// 0x5DFD0 MeasurePromptText: scale=EAX, view on the stack, caller-pop; an EBP frame holding an 8-aligned local.
// esc184: the real body is a leaf, so no g_show480Clob() call here (an opaque call makes LTCG assume every
// global may change, and Show then parks kCentreB in a stack slot instead of re-reading it); the asm clobbers
// stand in for the body's XMM/ECX/EDX use without a memory effect (298 -> 279).
struct CPromptTextView;
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view)
{
    CONV_STACK(view);
    ALIGN_NEED();
    g_show480Sink[1] = (int)scale;
    __asm { xorps xmm0, xmm0 }
    __asm { xorps xmm1, xmm1 }
    __asm { xorps xmm2, xmm2 }
    __asm { xorps xmm3, xmm3 }
    __asm { xorps xmm4, xmm4 }
    __asm { xorps xmm5, xmm5 }
    __asm { xorps xmm6, xmm6 }
    __asm { xorps xmm7, xmm7 }
    __asm { xor ecx, ecx }
    __asm { xor edx, edx }
    g_show480Sink[2] = (int)view;
    return g_show480Sink[3];
}
struct CHudSprite;
void PromptDrawA(CHudSprite *spr, void *ctx) { g_show480Sink[4] = (int)spr; }
float g_hudPromptTable[16];
struct CUiFadeEntry { float a, b; };
CUiFadeEntry g_uiFadeTable[16];
void *volatile g_show480Esc[] = { g_hudPromptTable, g_uiFadeTable, (void *)&PromptDrawA };
