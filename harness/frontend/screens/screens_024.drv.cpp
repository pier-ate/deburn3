// Harness driver for src/frontend/screens/screens_024.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#include "cg1/wstring.h"

UTF16 g_minusSign;
CTextBank *volatile *const g_ssTextEscape = (CTextBank *volatile *)&g_textBank;

// 0xCBDC0 CFeListPos::Next (this in EAX, leaf): the real body.
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}

// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits/separator on the stack (cdecl); a leaf.
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    UTF16 digits[16];
    int length = 0;
    do {
        unsigned rest = value / 10;
        digits[length++] = (UTF16)(value - rest * 10 + '0');
        value = rest;
    } while (value != 0 && length < 12);
    for (int i = length; i < minDigits; i++)
        *dst++ = '0';
    while (length > 0)
        *dst++ = digits[--length] + separator;
    *dst = 0;
    return dst;
}

// 0x85880 (this=EAX, a on the stack, ret 4), 0x85AC0 (this=EDI), 0x85DB0 (this=ESI).
void C_vt_003AC0E0::Func_85880(int a)
{
    CONV_STACK(a);
    g_ssSink[21] = (int)this;
    g_ssClob();
    g_ssSink[22] = a;
}
void C_vt_003AC0E0::Func_85AC0()
{
    volatile int *p = &g_ssSink[g_ssSink[23]];
    g_ssClob();
    p[0] = (int)this;
    g_ssClob();
    p[1] = (int)this;
}
void C_vt_003AC0E0::Func_85DB0()
{
    g_ssClob();
    g_ssSink[24] = (int)this;
    g_ssClob();
    g_ssSink[25] = (int)this;
}
void C_vt_003AC0E0::Slot1() { g_ssClob(); }
void C_vt_003ABFE4::Slot1() { g_ssClob2(); }

C_vt_003AC0E0 g_s0E0;
C_vt_003ABFE4 g_sFE4;

extern "C" __declspec(dllexport) bool HarnessEntry(int n)
{
    CScreen *s = &g_s0E0;
    CScreen *t = &g_sFE4;
    if (n == 0) {
        s->Slot0();
        return false;
    }
    if (n == 1)
        return g_s0E0.Activate();
    t->Slot0();
    return false;
}
