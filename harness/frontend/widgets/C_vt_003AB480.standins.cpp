// Stand-ins for src/frontend/widgets/C_vt_003AB480.cpp: the real WStrFormat/WStrNCpy bodies, the
// matched FormatTitleText, Utf8ToUnicode (0x1B2C60) and the CRT's sprintf (0x243215).
// esc512: XMM0-7 clobbers at the end of the real IntToWStr cost 0xC4AC0 196 -> 207 here; esc514's `extern inline`
// IntToWStr (src, a COMDAT: clobber-all) leaves it at 196.
#include "../../../src/cg1/string/string_001.cpp"
#include "cg1/unicode.h"
#include "common/conv.h"
#include "common/pin.h"
#include "../../hud/hud_title_standins.h"

static void *volatile g_e480[8];
static int g_e480Sink;
static void (*volatile g_e480Fp)();

static void __fastcall Utf8Sink480(int a, const char *src) { g_e480Sink += *src + a; }
PIN_FUNC(Utf8Sink480);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_e480[5] = dst;
    Utf8Sink480(1, src);
    g_e480Fp();
    g_e480Sink += size;
}

extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    g_e480[6] = buf;
    g_e480[7] = (void *)fmt;
    g_e480Fp();
    buf[0] = 0;
    return g_e480Sink;
}
PIN_FUNC(sprintf);
