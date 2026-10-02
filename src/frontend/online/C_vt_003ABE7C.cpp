// Online friends list C_vt_003ABE7C (config/tu_split.csv tu 257, 0x9C330-0x9EA20, .CRT$XCU segment
// 244: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003ABE7C.h"

// FUNCTION: 0x0009cb10 ?IsEntryJoinable@COnlineScreen3ABE7C@@
// An entry can be joined if it has room, is not blocked or full-flagged, is valid, and matches the
// region flag the entry's 0x10 / 0x20 bits ask for.
int COnlineScreen3ABE7C::IsEntryJoinable(int index)
{
    if (m_listB[index].cur < m_listB[index].max && (m_listB[index].flags & 5) == 0 && m_listB[index].valid) {
        if ((m_listB[index].flags & 0x10) && g_fe_4D617E)
            return 1;
        if ((m_listB[index].flags & 0x20) && !g_fe_4D617E)
            return 1;
    }
    return 0;
}

// FUNCTION: 0x0009e590 ?SetRowIcon@COnlineScreen3ABE7C@@
// Shows or hides the icon of column 0 of a table row and tints the row's bar by whether the entry
// can be joined.
void COnlineScreen3ABE7C::SetRowIcon(bool on, int row)
{
    if (on) {
        Cell(row * 5 + 5).drawText = FeDrawIconText;
        Cell(row * 5 + 5).draw = FeDrawIcon;
    } else {
        Cell(row * 5 + 5).draw = 0;
        Cell(row * 5 + 5).drawText = 0;
    }
    char ok = IsEntryJoinable(row);     // the callee returns a full int, the callers test AL
    if (ok)
        Bar(row).colour = g_feFade.colour;
    else
        Bar(row).colour = g_feColourHighlight;
}

// FUNCTION: 0x0009e600 ?SetRowHeader@COnlineScreen3ABE7C@@
// Sets the caption of column 2 of a table row (one of five texts, or nothing) and tints it by
// whether the entry can be joined.
void COnlineScreen3ABE7C::SetRowHeader(int row, int kind)
{
    Cell(row * 5 + 7).drawText = FeDrawCellText;
    Cell(row * 5 + 7).draw = FeDrawCell;
    switch (kind) {
    case 0:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c5];
        break;
    case 1:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c8];
        break;
    case 4:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c9];
        break;
    case 3:
        Label(row * 5 + 7).text = g_textBank->strings[0x2c6];
        break;
    case 2:
        Label(row * 5 + 7).text = g_textBank->strings[0x2ca];
        break;
    case 5:
        Label(row * 5 + 7).text = 0;
        Cell(row * 5 + 7).draw = 0;
        Cell(row * 5 + 7).drawText = 0;
        break;
    default:
        Cell(row * 5 + 7).draw = 0;
        Cell(row * 5 + 7).drawText = 0;
        break;
    }
    char ok = IsEntryJoinable(row);
    if (ok)
        Label(row * 5 + 7).colour = g_feFade.colour;
    else
        Label(row * 5 + 7).colour = g_feColourHighlight;
}

// FUNCTION: 0x0009e740 ?SetRowLabel@COnlineScreen3ABE7C@@
void COnlineScreen3ABE7C::SetRowLabel(int row, int textIndex)
{
    if (textIndex == -1) {
        Cell(row * 5 + 8).drawText = 0;
        Cell(row * 5 + 8).draw = 0;
        return;
    }
    Label(row * 5 + 8).text = g_textBank->strings[g_onlineRowTexts2[textIndex]];
    Cell(row * 5 + 8).drawText = FeDrawCellText;
    Cell(row * 5 + 8).draw = FeDrawCell;
    char ok = IsEntryJoinable(row);
    if (ok)
        Label(row * 5 + 8).colour = g_feFade.colour;
    else
        Label(row * 5 + 8).colour = g_feColourHighlight;
}

// FUNCTION: 0x0009ea00 ?HideDialog@COnlineScreen3ABE7C@@
void COnlineScreen3ABE7C::HideDialog()
{
    if (m_state == 5)
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}
