// Stand-ins for CScoreMessage::GetText's callees (0x17A720) and its globals.
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
#include <stdio.h>
#include "common/conv.h"
#include "common/pin.h"
#include "score/scoremessage.h"
#include "core/textbank.h"

CTextBank *g_textBank;
int g_language;
extern const CScoreMessageType g_scoreMessageTypes[];
void *volatile harness_escape_score003[] = {&g_language};
static void (*volatile g_msgFp)();
volatile int g_msgSink;
const void *volatile g_msgEsc[8];

// 0x58A40: value=EAX, dst/fmt/unit on the stack (caller-pop).
void FormatIntUnit(const int *value, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    CONV_STACK(unit);
    g_msgSink = *value;
    g_msgFp();
    g_msgEsc[0] = dst;
    g_msgEsc[1] = fmt;
    g_msgEsc[2] = *unit;
}

// 0x589E0: value=EAX, dst/fmt on the stack.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_msgSink = *value + 1;
    g_msgFp();
    g_msgEsc[3] = dst;
    g_msgEsc[4] = fmt;
}

// 0x17C0A0: unit=EAX, str=ECX, dst/fmt on the stack.
void FormatStrUnit(const UTF16 *str, UTF16 *dst, const UTF16 *fmt, const UTF16 **unit)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    const UTF16 *u = *unit;
    g_msgEsc[6] = str;
    g_msgEsc[5] = u;
    g_msgFp();
    g_msgEsc[7] = dst;
    g_msgEsc[0] = fmt;
}

// CRT sprintf (cdecl, outside LTCG): lets the buffer escape and writes it.
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_msgEsc[1] = buf;
    g_msgFp();
    buf[0] = *fmt;
    return 0;
}
PIN_FUNC(sprintf);

// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall UtfSink003(int a, const char *b) { g_msgSink = (int)b + a; }
PIN_FUNC(UtfSink003);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_msgEsc[2] = dst;
    UtfSink003(0, src);
    while (*src && size > 1) {
        *dst++ = (UTF16)(unsigned char)*src++;
        size--;
    }
    *dst = 0;
}
