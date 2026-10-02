// Online list screen C_vt_003AC08C (config/tu_split.csv tu 259, 0xA4900-0xA52F0, .CRT$XCU segment
// 246: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003AC08C.h"
#include "cg1/wstring.h"

// FUNCTION: 0x000a5250 ?RefreshCounts@COnlineScreen3AC08C@@
// Writes the selected entry's two signed counts, separated by a caption, into the text buffer and
// shows it in the caption widget.
void COnlineScreen3AC08C::RefreshCounts()
{
    unsigned short minus = g_minusSign;
    int value = m_entries[m_pos].a;
    unsigned short *out = m_text;
    if (value < 0) {
        value = -value;
        *out++ = minus;
    }
    out = IntToWStr(out, value, 1, 0);
    out = WStrNCat(out, g_textBank->strings[0x390], 0x20);
    value = m_entries[m_pos].b;
    if (value < 0) {
        value = -value;
        *out++ = minus;
    }
    IntToWStr(out, value, 1, 0);
    g_widgetMgr.m_w0D08.SetText(m_text, 0, 0, 80.0f);
}
