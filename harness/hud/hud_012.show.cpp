// Stand-ins for src/hud/hud_012.cpp's CBarEntry::Show (0x57FA0): the text layout calls and the globals it reads.
#include "hud/hudwidget.h"
#include "frontend/feicons.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"

static void (*volatile g_showClob)();
static volatile int g_showSink[8];
static volatile float g_showF[2];

CFont *g_font;                          // 0x4D6180
// g_hudManager (its colourHi, 0x54FA20): defined in hud_012.drv.cpp
UTF16 g_barTitleBuf[0x50];              // 0x463A50

// A callee that writes XMM0-5 and the three caller-saved GPRs, nothing else (SetupTextBox's clobber set in the game).
static __declspec(noinline) void ShowClobXmm05()
{
    XmmBusy6();
    __asm xor eax, eax
    __asm xor ecx, ecx
    __asm xor edx, edx
}

// 0x5A920 FormatTitleText: dst=EAX, src=ECX, size and lastWord on the stack, caller-pop; a leaf.
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    CONV_STACK(size);
    CONV_STACK(lastWord);
    dst[0] = src[0];
    dst[size - 1] = lastWord;
}

// 0x5AA60 CHudSprite::SetPromptText: font=EAX, text=ECX, this=EDI, nine on the stack, ret 0x24.
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    // h3s: no pins on pos / pivot / colour, as in src/game/game_010.cpp (0x57FA0 168 -> 161)
    CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    ALIGN_NEED();
    g_showSink[0] = *(int *)font;
    g_showSink[0] += *text;
    g_showClob();
    g_showF[0] = *(float *)font;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_showSink[0]; i++)
        g_showClob();
}

// (CHudSprite::SetText 0xF68E0 is already a stand-in in hud_012.standins.cpp.)

// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_showF[0] = height;
    XmmBusy6();
    g_showF[1] = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    char *p = (char *)this;
    g_showSink[4] = p[8];   // esc609: `this` read on both sides of the call (ESI, as the game)
    ShowClobXmm05();        // w49n: the game's body writes XMM0-5 + EAX/ECX/EDX only (xmmclobber.py), XMM6/XMM7 survive
    g_showSink[5] = p[10];
    g_showSink[6] = (int)text + (int)params + (int)fade + a + b + (int)pos + (int)pivot;
    g_showSink[7] = p[9];   // esc609: `this` live to the end so ESI is never reused (written): this=ESI direct
}
