// 0x5A920 FormatTitleText stand-in (dst=EAX, src=ECX, size and lastWord on the stack, caller-pop):
// the matched body of src/hud/hud_016.cpp. Include after hud_text_standins.h (WStrNCpy).
#include "hud/timerwidget.h"

void FormatTitleText(wchar_t *dst, const wchar_t *src, int size, bool lastWord)
{
    const wchar_t *end = src;
    while (*end) {
        if (*end == '\\') {
            WStrNCpy(dst, src, size);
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
