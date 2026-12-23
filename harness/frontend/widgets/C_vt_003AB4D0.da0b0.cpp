// Callee stand-ins of CB3SatNavComponent::Func_DA0B0 (0xDA0B0): CHudSprite::SetPromptText (0x5AA60) and
// FormatTitleText (0x5A920). Own file: hud/hudwidget.h's CFont clashes with render/eatrax.h that
// widget_standins.h pulls in (same reason as C_vt_003AB478.prompt.cpp).
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"
#include "hud/timerwidget.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_pa0Clob)();
static volatile int g_pa0Sink[4];
static volatile float g_pa0SinkF;

// The real body (src/cg1/string/string_001.cpp), for FormatTitleText below.
static wchar_t *Da0b0NCpy(wchar_t *dst, const wchar_t *src, int size)
{
    { const void *sizeAddr = &size; (void)sizeAddr; }
    wchar_t *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}

// 0x5A920: h9w: the real body (src/hud/hud_016.cpp). The two-store stand-in left EAX untouched, so the callers reused it
// as the text pointer after the call; the game keeps the pointer in EDI (0xDA461).
void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    const wchar_t *end = src;
    while (*end) {
        if (*end == '\\') {
            Da0b0NCpy(dst, src, size);
            return;
        }
        end++;
    }
    const wchar_t *last = src;
    if (lastWord) {
        last = end;
        while (last > src) {
            last--;
            if (*last == ' ') {
                last++;
                break;
            }
        }
    }
    bool wordStart = true;
    wchar_t *out = dst;
    wchar_t font = L'4';
    do {
        bool space = *src == ' ';
        if (!space) {
            wchar_t f;
            if (wordStart || (*src >= '0' && *src <= '9') || *src == '!' || *src == '?') {
                f = src < last ? L'2' : L'4';
                wordStart = false;
            } else {
                f = src < last ? L'1' : L'3';
            }
            if (f != font) {
                if (out - dst >= size - 1)
                    break;
                *out++ = '\\';
                *out++ = f;
                font = f;
            }
            if (*src == '-')
                space = true;
        }
        if (space)
            wordStart = true;
        if (out - dst >= size - 1)
            break;
        *out++ = *src++;
    } while (src < end);
    *out = 0;
}

// CHudSprite::SetPromptText (0x5AA60): the real body, C_vt_003AB4D0.prompt.cpp (h16w).
