// Texts for the screens: money, times and distances in the way of the language, and texts with places to fill in.
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "frontend/fetext.h"
#include "core/rdataconst.h"
#include "frontend/flow.h"              // ELanguage

// The file's own constants, in the game's order.
const float krSecondsPerMinute = 60.0f;

// Negative values get the language's minus sign in front.
static inline UTF16 *FormatSigned(UTF16 *out, int value, int minDigits, UTF16 separator)
{
    if (value < 0) {
        value = -value;
        *out++ = g_minusSign;
    }
    return IntToWStr(out, value, minDigits, separator);
}

static inline void AppendText(UTF16 *dst, const UTF16 *src)
{
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (*src != 0) {
        src++;
        dst++;
        *dst = *src;
    }
}

// FUNCTION: 0x00063f50
// "$1,234", "$ 1.234" or "1.234 $" depending on the language.
void FormatMoney(UTF16 *out, int value)
{
    bool after = false;
    switch (g_language) {
    case LANGUAGE_FRENCH:
    case LANGUAGE_SPANISH:
        after = true;
        break;
    case LANGUAGE_ITALIAN:
        out[0] = '$';
        out[1] = ' ';
        out += 2;
        break;
    default:
        *out++ = '$';
        break;
    }
    out = FormatSigned(out, value, 1, g_thousandSep);
    if (after) {
        out[0] = ' ';
        out[1] = '$';
        out[2] = 0;
    }
}

// FUNCTION: 0x00063fd0
// Minutes, seconds and hundredths through the language's time format.
void FormatTime(UTF16 *out, float seconds)
{
    UTF16 minText[6];
    UTF16 secText[6];
    UTF16 hunText[6];
    int minutes = (int)(seconds * (1.0f / krSecondsPerMinute));
    const UTF16 *fmt = g_textBank->strings[TEXT_TIME_FORMAT];
    seconds -= (float)minutes * krSecondsPerMinute;
    int secs = (int)seconds;
    seconds -= (float)secs;
    int hundredths = (int)(seconds * kHundred);
    FormatSigned(minText, minutes, 1, 0);
    FormatSigned(secText, secs, 2, 0);
    FormatSigned(hunText, hundredths, 2, 0);
    FormatArgs(out, fmt, minText, secText, hunText);
}

// FUNCTION: 0x000640b0
// Metres, or feet in English, followed by the unit name; German, French and Spanish have a space between the two.
void FormatDistance(UTF16 *out, float metres)
{
    int language = g_language;
    int value;
    int unit;
    if (language == LANGUAGE_ENGLISH_UK || language == LANGUAGE_ENGLISH) {
        value = (int)(metres * krMetresToFeet);
        unit = TEXT_UNIT_FEET;
    } else {
        value = (int)metres;
        unit = TEXT_UNIT_METRES;
    }
    UTF16 *end = FormatSigned(out, value, 1, g_thousandSep);
    if (language >= 3 && language <= 5) {
        UTF16 space[2];
        space[0] = ' ';
        space[1] = 0;
        WStrCat(end, space);
    }
    AppendText(end, g_textBank->strings[unit]);
}

// FUNCTION: 0x00064180
UTF16 *CFeStringPool::AddTime(float seconds)
{
    UTF16 *s = m_next;
    FormatTime(s, seconds);
    m_next += WStrLen(s) + 1;
    return s;
}

// An optional string argument: a null pointer reads as "".
struct CTextArg
{
    UTF16        empty[30];
    const UTF16 *text;

    CTextArg(const UTF16 *s) { empty[0] = 0; text = s; }
    const UTF16 *Get() { return text ? text : empty; }
};

// FUNCTION: 0x000641c0
// WStrFormat with up to three arguments; missing ones become empty strings.
void FormatArgs(UTF16 *dst, const UTF16 *fmt, const UTF16 *a, const UTF16 *b, const UTF16 *c)
{
    CTextArg argA(a);
    CTextArg argB(b);
    CTextArg argC(c);
    WStrFormat(dst, fmt, argA.Get(), argB.Get(), argC.Get(), 0);
}
