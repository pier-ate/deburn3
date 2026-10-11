// Stand-ins for src/frontend/screens/screens_026.cpp's C_vt_003ABEA4::Slot2 (0x88CF0, p490_fe): the callees
// it calls and the board tables it fills (owned by other TUs).
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/online/onlinefe.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetextrecord.h"
#include "frontend/fetext.h"
#include "cg1/wstring.h"
#include "common/conv.h"
#include "common/pin.h"
#include <stdlib.h>

static void (*volatile g_a4Clob)();
static volatile int g_a4Sink[16];
static void *volatile g_a4Esc[8];

bool g_fe_55490A;
char g_fe_56D810[16];
CVec4 g_feColourSelected, g_feCaptionColour;
CFeTextRecord g_fe_56D850;
CFeTextRecord g_fe_56C850[9][5];
struct SFeStep026 { int a; int b; int c; };
SFeStep026 g_fe_467760[9][5];
UTF16 g_fe_467A28[9][5][35];
UTF16 g_minusSign = '-';
void *volatile g_a4Escape[] = { &g_fe_55490A, g_fe_56D810, &g_feCaptionColour, &g_fe_56D850, g_fe_56C850, g_fe_467760,
                                g_fe_467A28, &g_feColourSelected };

// 0x1C3A80 DrawFeCellFitA (callback; only its address is stored).
void DrawFeCellFitA() { g_a4Sink[0] = 3; }

// CRT qsort (0x2434C0, outside LTCG): cdecl, pointer arguments escape.
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_a4Esc[0] = base;
    g_a4Sink[1] = n + size;
    g_a4Sink[2] = cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);

// 0x8A2B0: `this` unused, the argument on the stack (ret 4).
void COnlineScreen3ABF84::ApplyDecrease(int arg) { CONV_STACK(arg); g_a4Sink[3] = arg; g_a4Clob(); }

// 0xED140 C_vt_003AB4A8::Func_ED140: this=ECX.
void C_vt_003AB4A8::Func_ED140() { g_a4Sink[4] = 1 << (int)this; g_a4Clob(); }
// 0xED6C0: this on the stack (ret 4), calls out; realigns the frame.
void C_vt_003AB4A8::Func_ED6C0()
{
    CONV_STACK_THIS();
    CVec4 al;
    al.x = 1.0f;
    g_a4Esc[1] = &al;
    g_a4Sink[5] = m_10;
    g_a4Clob();
}
// 0x63FD0 FormatTime: seconds=XMM0, out on the stack.
void FormatTime(UTF16 *out, float seconds)
{
    CONV_STACK(out);
    g_a4Sink[6] = (int)seconds;
    g_a4Clob();
    out[0] = 0;
}
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller pops).
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_a4Sink[7] = (int)dst;
    g_a4Sink[8] = value;
    g_a4Clob();
    g_a4Sink[9] = minDigits + separator;
    return (UTF16 *)g_a4Sink[7];
}
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall A4Utf8Sink(int a, const char *src) { g_a4Sink[10] += *src + a; }
PIN_FUNC(A4Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_a4Esc[2] = dst;
    A4Utf8Sink(1, src);
    g_a4Clob();
    g_a4Sink[10] += size;
}
