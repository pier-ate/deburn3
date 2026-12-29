// CB3ChatDisplayComponent: the chat lines in a room and in the online lobby (g_widgetMgr+0x4160, size 0x870).
#ifndef FRONTEND_CHATDISPLAY_H
#define FRONTEND_CHATDISPLAY_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "frontend/fegrid.h"            // CFeGrid, CFeStyledCell

class CB3ChatDisplayComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xC1E60
    void SetOrientation(int style);         // 0xC1630 (this=EDI, style=EAX)
    void Prepare(int mode);          // 0xC1970 (this=EAX, mode on the stack, ret 4)
    bool PrepareWithoutStrings(int mode);          // 0xC1BD0 (this=EAX, mode on the stack, ret 4; returns true)
    void AddNewMessage(const unsigned short *text, const char *tag);   // 0xC1ED0 (this and tag on the stack, text=EDX, ret 8)
    void CheckTextLengths(int rows);          // 0xC21F0 (rows=EAX, this on the stack, ret 4): wraps the text rows wider than the box

    enum { ROWS = 10, COLUMNS = 2 };    // a row is a name and a text
    enum                                // the place of the box: SetOrientation's `style` and Prepare's `mode`; nobody uses 0
    {
        STYLE_ROOM        = 1,          // the right half of the screen, in a room
        STYLE_LOBBY_HOST  = 2,          // across the whole screen near the top, in the lobby
        STYLE_LOBBY_GUEST = 3           // the same, a little taller
    };

    char           m_pad0C[0x10 - 0x0C];
    CFeGrid        m_table;             // +0x10
    CFeGridMetric  m_rows[ROWS];        // +0x30
    CFeGridMetric  m_columns[COLUMNS];  // +0xA8
    CFeGridCell    m_cells[ROWS * COLUMNS];         // +0xC0
    CFeStyledCell  m_cellTexts[COLUMNS][ROWS];      // +0x1B0
    unsigned short *m_names[ROWS];      // +0x7F0 17 characters each
    unsigned short *m_texts[ROWS];      // +0x818 64 characters each
    CVec2          m_position;          // +0x840 of the box
    CVec2          m_pivot;             // +0x848
    CVec2          m_boxSize;           // +0x850
    CVec2          m_textSize;          // +0x858 the size of the table
    CFeSpriteDef *m_tableSprite;                // +0x860 on layer m_layer + 1
    CFeSpriteDef *m_panel;                // +0x864 on layer m_layer
    CFeSpriteDef *m_root;               // +0x868 the node that cuts the table off at the edges of the box
    char          m_pad86C[4];
};
typedef char CheckSize_CB3ChatDisplayComponent[sizeof(CB3ChatDisplayComponent) == 0x870 ? 1 : -1];

#endif
