// Harness driver for src/frontend/screens/screens_024.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_R7B      // esc160: SetText/Refresh/Func_D4700 are NEED, so Activate is NEED (0x6B380 pads for it)
#include "screen_standins.h"
#include "cg1/wstring.h"
#include "frontend/menudesc.h"
#include "frontend/C_vt_003AB4C8.h"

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

int g_fe_391C8C[16] = { 0, 1, 0x2b8, 0x2b7, 0, 1, 0x1a0, 0x1a1, 0x1a0, 0x1a1 };
float g_fe_572104[9];
void *volatile g_escape024[] = { g_fe_391C8C, g_fe_572104 };
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
bool CB3VOptionsSelectComponent::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
{
    CONV_STACK(body);
    g_ssSink[6] = (int)header;
    g_ssSink[11] = header->columns;
    g_ssF[0] = centreX;
    XmmBusy1();
    g_ssF[1] = centreX;
    g_ssSink[7] = (int)body + (int)this;
    g_ssClob();
    g_ssSink[8] = (int)this;
    return true;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    g_ssF[2] = scale;
    XmmBusy5();
    g_ssF[3] = scale;
    g_ssSink[9] = item + on;
    g_ssClob();
}
// 0xF0D30: this=ESI, on=AL, item=EDI (both kept across calls).
void CB3VOptionsSelectComponent::SetItemEnabled(int item, bool on)
{
    char *p = (char *)this;
    g_ssSink[10] = on;
    g_ssClob();
    g_ssSink[12] = p[1] + p[2];
    g_ssClob();
    g_ssSink[13] = p[3] + item;
    g_ssClob();
    g_ssSink[14] = p[4] + item;
}
// 0xF0910 Release (slot 1, called directly): this=ECX.
void CB3VOptionsSelectComponent::Release() { ((CSsPinned *)this)->Touch(); }
volatile float g_timeNow;
bool CPad::IsComboHeld() { return g_ssSink[20] != 0; }
#include "../../../src/game/game_001.cpp"
#include "../../../src/game/game_002.cpp"

// 0xD5DA0 (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::Func_D5DA0(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK(ab);
    CONV_STACK(c);
    g_ssSink[0] = a + b + c;
    g_ssClob();
    g_ssSink[1] = ((volatile int *)this)[1];
    g_ssSink[2] = ((volatile int *)this)[2];
}
// 0x141400 (this=EAX).
void CSfxPlayer::Func_141400() { m_enabled = false; g_ssClob(); }
void C_vt_003AC0E0::Slot1() { g_ssClob(); }
void C_vt_003ABFE4::Slot1() { g_ssClob2(); }

C_vt_003AC0E0 g_s0E0;
C_vt_003ABFE4 g_sFE4;

// esc160: the game's caller 0x6B380 realigns (`and esp,-8`) and pads for Activate: a provider like it.
__declspec(noinline) bool ActivateFromProvider()
{
    ALIGN_PROVIDER();
    return g_s0E0.Activate();
}

extern "C" __declspec(dllexport) bool HarnessEntry(int n)
{
    CScreen *s = &g_s0E0;
    CScreen *t = &g_sFE4;
    if (n == 0) {
        s->Slot0();
        return false;
    }
    if (n == 1)
        return ActivateFromProvider();
    if (n == 2) {
        g_s0E0.Func_85AC0();
        return false;
    }
    if (n == 3) {
        g_s0E0.Func_85DB0();
        return false;
    }
    t->Slot0();
    return false;
}
