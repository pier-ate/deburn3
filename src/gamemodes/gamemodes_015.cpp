// Game-mode message text (provisional; config/tu_split.csv tu 47, 0x2C080-0x2C0D0, .CRT$XCU
// segment 41; header blocks H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "gamemodes/modetext.h"

// FUNCTION: 0x0002c080  (NONMATCHING: `name` arrives in ECX in the game, EAX here; the WStrFormat argument loads are scheduled differently as a result)
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    CWideText text(name);
    WStrFormat(dst, fmt, text.Get(), 0, 0, 0);
}
