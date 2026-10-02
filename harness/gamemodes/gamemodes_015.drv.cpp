// Harness driver for src/gamemodes/gamemodes_015.cpp.
#include "common/conv.h"
#include "common/pin.h"
#include "gamemodes/modetext.h"

// 0x1B2C60 Utf8ToUnicode stand-in: dst=EAX, src=EDX (ECX is busy at entry in the original, which
// starts `mov cl,[edx]`), size on the stack; leaf.
int g_utfShift, g_utfBits;
const char *volatile g_utfSrc;
void __fastcall UtfSink(int a, const char *b) { g_utfSrc = b + a; }
PIN_FUNC(UtfSink);
UTF16 *volatile g_utfDst;
void Utf8ToUnicode(UTF16 *dst, const char *src, int size)
{
    CONV_STACK(size);
    UtfSink(0, src);                    // src's first use wants EDX (pinned __fastcall)
    g_utfDst = dst;
    while (*src && size > 1) {
        *dst++ = (UTF16)(unsigned char)*src++;
        size--;
    }
    *dst = 0;
}

int   g_sink;
UTF16 g_out[0x80];
const UTF16 *g_fmts[4];

extern "C" __declspec(dllexport) void HarnessEntry(char *obj, int k)
{
    // 0x2BD1E: mov [esp+0x14],0x57C398; push fmt; push obj+0x74; lea ecx,[esp+0x14]; call
    CUtf8Text name;
    name.text = "Name";
    FormatWithText(name, (UTF16 *)(obj + 0x74), g_fmts[k]);
    g_sink++;
}
