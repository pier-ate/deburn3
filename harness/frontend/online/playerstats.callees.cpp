// Stand-ins for the callees of CB3OnlinePlayerStatsPage::FormatValue (0xAEE30), p365_fron.
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "camera/cartables.h"
#include "frontend/fecommon.h"
#include "frontend/fetext.h"
#include "frontend/drivermenu.h"
#include "common/conv.h"
#include "common/pin.h"

static volatile int g_ecSink[16];
static void (*volatile g_ecClob)();
UTF16 g_thousandSep = ',';
UTF16 g_minusSign = '-';
extern const int g_carTextIds[67] = { 0x611 };
extern const int g_trackTextIds[36] = { 0x524 };

// 0x63F50 FormatMoney: out=EAX, value=EDX.
// w55c: no clobbering call: the game's FormatMoney only reads g_minusSign / g_thousandSep and writes through out,
// so ShowSummary keeps both in SI / DI across it.
static void __fastcall EcFast(int a, int b) { g_ecSink[0] = a + b; }
PIN_FUNC(EcFast);
void FormatMoney(UTF16 *out, int value)
{
    g_ecSink[1] = (int)out;
    EcFast(0, value);
}
// 0x7BDD0 FormatBankText: cdecl.
void FormatBankText(unsigned short *out, ...)
{
    g_ecSink[2] = (int)out;
    g_ecClob();
}
PIN_FUNC(FormatBankText);
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack.
// w55c: the game's IntToWStr is a leaf that writes only through dst: a clobbering stand-in made ShowSummary reload
// g_minusSign / g_thousandSep per site (the game keeps them in SI / DI).
#define INTTOWSTR_REAL_BODY
#include "common/inttowstr_leaf.h"
// 0x158AA0 GetCarId: index=ECX, returns EDX:EAX.
// j1o: the real leaf bodies of camera/cartables and string/wstring (index=ECX; dst=EAX src=ECX), needed by 0xAEE30.
CgsID GetCarId(int index)
{
    if (index == -1 || index >= NUM_CARS)
        return g_carIds[0];
    return g_carIds[index];
}
// 0x158A60 FindCarIndex: cdecl.
int FindCarIndex(CgsID id) { g_ecSink[7] = (int)id + (int)(id >> 32); g_ecClob(); return g_ecSink[8]; }
// 0x1B2E20 WStrNCpy: dst=EAX, src=ECX, size on the stack.
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
{
    { const void *sizeAddr = &size; (void)sizeAddr; }
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}
// 0x817D0 FormatPercentText: cdecl.
void FormatPercentText(UTF16 *dst, int value) { g_ecSink[10] = (int)dst + value; g_ecClob(); }
PIN_FUNC(FormatPercentText);
// 0x81800 FormatDistanceText: dst=ESI, metres on the stack.
void FormatDistanceText(UTF16 *dst, float metres)
{
    CONV_STACK(metres);
    g_ecClob();
    dst[0] = (UTF16)metres;
    dst[1] = 0;
}

// 0x1B2DF0 WStrCopy (wstring.cpp): the plain copy of WStrCpy (R6e), real body.
UTF16 *WStrCopy(UTF16 *dst, const UTF16 *src)
{
    *dst = *src;
    while (*src != 0) {
        src++;
        dst++;
        *dst = *src;
    }
    return dst;
}
