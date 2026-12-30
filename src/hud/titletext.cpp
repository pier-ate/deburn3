// FormatTitleText: puts the codes for the letter sizes of a title into a text (hud/stylisedtext2d.cpp reads them).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "hud/timerwidget.h"
#include <float.h>
#include <stdio.h>
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "core/conv.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krTitleWords = 10.0f;
const float krTitleThird = 0.33333334f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants119(float r) { return r * krTitleWords + r * krTitleThird; }

// FUNCTION: 0x0005a920
// Copies src and puts a code (a backslash and a digit 1 to 4) in front of each change of the letter size: the first letter of a
// word, digits, ! and ? are larger (4) than the rest (3), and with lastWord the words before the last one are smaller than it
// (2 and 1). A word also begins behind a hyphen. A text that has codes already is copied as it is.
// `size` is the room in dst; what does not fit is cut off. A code that is written into the last two places leaves none for the 0,
// which then goes one behind the end: a slip of the game that needs a text which fills dst with its codes.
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
    wchar_t font = L'4';                    // the size in use; a text begins with 4 without a code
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
