// Stand-ins for the callees of COnlineScreen3ABF9C::Func_B0D20 (0xB0D20), p192_fe: the rank request
// and the two id lookups (cdecl, a search loop that clobbers EAX/ECX/EDX).
#include "frontend/online/screens_C_vt_003ABF9C.h"
#include "net/netsession_min.h"
#include "assets/vehicledb.h"
#include "camera/tracktables.h"
#include "common/conv.h"

static volatile int g_rkSink[16];
static void (*volatile g_rkClob)();
int g_rankBoardIds[16];                 // 0x003EB0A8
CgsID g_rkIds[8];

int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < 8; i++)
        if (g_rkIds[i] == id)
            return i;
    return -1;
}
int FindVehicleIndex(CgsID id)
{
    for (int i = 0; i < 8; i++)
        if (g_rkIds[i] == id + 1)
            return i;
    return -1;
}
// 0x1BD2D0: this=ESI, three stack arguments, ret 0xC.
int CLobbyClient::RequestRankSelf(int board, int column, int sort)
{
    CONV_STACK(board); CONV_STACK(column); CONV_STACK(sort);
    g_rkSink[0] = board + column + sort;
    g_rkClob();
    g_rkSink[1] = m_busy;
    return m_error;
}

// ---- 0xB23F0 FormatRankField callees ----
#include "frontend/fetext.h"
#include "frontend/fecommon.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "cg1/lobbyclient.h"
#include "common/pin.h"
#include <stdlib.h>

static volatile int g_rkSink2[16];
UTF16 g_minusSign = '-';
UTF16 g_thousandSep = ',';
void *volatile g_rkEsc[] = { &g_thousandSep };

// Non-LTCG RankQuery library: cdecl, pointers escape, buffers written.
int RankQueryCount(RankQueryT *q) { g_rkSink2[0] = (int)q; g_rkClob(); return g_rkSink2[1]; }
int RankQueryGetField(RankQueryT *q, int column, int entry, char *buf, int size)
{
    g_rkSink2[2] = (int)q + column + entry + size;
    g_rkClob();
    buf[0] = (char)entry;
    buf[1] = 0;
    return 0;
}
PIN_FUNC(RankQueryCount);
PIN_FUNC(RankQueryGetField);
// The CRT atol (0x243A41), cdecl.
long (__cdecl *volatile g_rkAtol)(const char *);
extern "C" long __cdecl atol(const char *s) { g_rkSink2[3] = (int)s; return g_rkAtol(s); }
PIN_FUNC(atol);
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    dst[0] = 0;
    g_rkSink2[4] = (int)src + size;
    g_rkClob();
}
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack. The real body (a leaf,
// src/cg1/string/string_001.cpp, MATCH): a sink stand-in came out value=EDX and moved FormatRankField's neg/copy.
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    UTF16 digits[16];
    int group  = 0;
    int count  = 0;
    int length = 0;
    do {
        unsigned rest = value / 10;
        digits[length] = (UTF16)(value - rest * 10 + '0');
        if (rest == 0) {
            count++;
            length++;
            break;
        }
        if (separator != 0 && ++group == 3) {
            group = 0;
            digits[++length] = separator;
        }
        count++;
        length++;
        value = rest;
    } while (count < 12);

    while (minDigits > count) {
        *dst++ = '0';
        count++;
    }
    while (length > 0)
        *dst++ = digits[--length];
    *dst = 0;
    return dst;
}
// 0x81800 FormatDistanceText: dst=ESI, metres on the stack.
void FormatDistanceText(UTF16 *dst, float metres)
{
    CONV_STACK(metres);
    g_rkClob();
    dst[0] = (UTF16)metres;
    dst[1] = 0;
}
// 0x63FD0 FormatTime: seconds=XMM0, out on the stack.
static volatile float g_rkF[2];
static __declspec(noinline) void XmmBusyHi()   // w49v/w49y: clobbers XMM1..XMM7 only, so a float held over it stays in XMM0
{
    __asm xorps xmm1, xmm1 __asm xorps xmm2, xmm2 __asm xorps xmm3, xmm3 __asm xorps xmm4, xmm4
    __asm xorps xmm5, xmm5 __asm xorps xmm6, xmm6 __asm xorps xmm7, xmm7
}
void FormatTime(UTF16 *out, float seconds)
{
    CONV_STACK(out);
    g_rkF[0] = seconds;            // w49y: seconds held in XMM0 across XmmBusyHi (screens_030.drv.cpp recipe)
    XmmBusyHi();
    g_rkF[1] = seconds;
    g_rkClob();
    out[0] = 0;
}
static void __fastcall RkFast(int a, int b) { g_rkSink2[10] = a + b; g_rkClob(); }
PIN_FUNC(RkFast);
// 0x63F50 FormatMoney: out=EAX, value=EDX.
void FormatMoney(UTF16 *out, int value)
{
    g_rkSink2[9] = (int)out;
    RkFast(0, value);
}
