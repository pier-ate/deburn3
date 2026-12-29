// CB3BuddyDisplayComponent: the table of the player's friends in the online menus, offline ones too: two icons, the name and what
// the friend is doing (g_widgetMgr+0x4BF0, size 0xE90).
#ifndef FRONTEND_BUDDYDISPLAY_H
#define FRONTEND_BUDDYDISPLAY_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "frontend/felist.h"            // CFeListPos

#include "frontend/fegrid.h"            // CFeGrid, CFeStyledCell

struct SBuddyRowSlot                    // 0x30: four cells (icon, icon, name, state)
{
    CFeGridCell cell[4];
};
struct SBuddyIcon                       // 0x40: draw context of a row icon
{
    CVec4 colour;                       // +0x00
    CVec2 size;                         // +0x10
    CVec2 pivot;                        // +0x18
    CVec2 uv0;                          // +0x20
    CVec2 uv1;                          // +0x28
    int   texture;                      // +0x30
    char  m_pad34[0x40 - 0x34];
};

class CB3BuddyDisplayComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xBB320
    void Release();                     // 0xBBB10
    bool Prepare(int arg);           // 0xBAB00 (this ECX, arg EAX; returns true)
    void PlaceCursorBar();                  // 0xBC3E0 (this EAX)
    bool GetSelectedName(char *out);         // 0xBC490 (this=ECX, ret 4): buddy name of the selected entry
    bool UpdateCursor();                  // 0xBC2F0 (this=EAX): list navigation by the menu pad
    void RefreshPage(bool keepCursor);   // 0xBBB90 (this=EDI, ret 4; the flag is read as a byte, `mov al,[ebp+8]`)

    int           m_numOffline;             // +0x0C number of friends OFFLINE at the last refresh
    bool          m_hadMsg;             // +0x10 one of the visible friends had a message at the last poll
    char          m_pad11[0x18 - 0x11];
    CFeGrid       m_table;              // +0x18
    CFeGridMetric m_rowDims[10];        // +0x38
    CFeGridMetric m_colDims[4];         // +0xB0
    SBuddyRowSlot m_hdrRow;             // +0xE0 header row (cells 2 and 3 used)
    SBuddyRowSlot m_rows[9];            // +0x110
    SBuddyIcon    m_icons[9];           // +0x2C0 first icon of each row
    SBuddyIcon    m_headsetIcons[9];          // +0x500 second icon of each row: the friend has a headset
    CFeStyledCell m_states[9];           // +0x740 the column with what the friend does
    CFeStyledCell m_names[9];          // +0xA10 the column with the friend's name
    char          m_padCE0[0xD80 - 0xCE0];
    CFeStyledCell m_titles[2];          // +0xD80 the headings of the two text columns
    unsigned short *m_stateText[9];         // +0xE20 text of m_states (what the friend does)
    unsigned short *m_nameText[9];         // +0xE44 text of m_names (the friend's name)
    unsigned short *m_textEnd;              // +0xE68 behind these buffers: where the table shortens texts that are too long
    CFeSpriteDef *m_tableSprite;               // +0xE6C on layer m_layer + 2
    CFeSpriteDef *m_panel;                // +0xE70 on layer m_layer
    CFeSpriteDef *m_root;               // +0xE74 root node
    CFeListPos    m_list;               // +0xE78 selection and entry count
    CFeSpriteDef *m_cursorBar;                // +0xE7C on layer m_layer + 1
    int           m_scroll;             // +0xE80 first visible roster entry
    bool          m_inputEnabled;                // +0xE84 input enabled
    char          m_padE85[0xE90 - 0xE85];
};

extern CVec2 g_buddyPanelSize;               // 0x00406780 (.data, 544.0, 272.0: the panel size)
extern CVec2 g_buddyTableSize;               // 0x00406788 (.data, 536.0, 272.0: the table size)
extern CVec2 g_buddyListPosition;               // 0x00406790 (.data, 48.0, 112.0: the root position)

#define BUDDY_OFF(m) ((int)&((CB3BuddyDisplayComponent *)0)->m)
typedef char CheckOff_BuddyHdrRow[BUDDY_OFF(m_hdrRow) == 0xE0 ? 1 : -1];
typedef char CheckOff_BuddyRows[BUDDY_OFF(m_rows) == 0x110 ? 1 : -1];
typedef char CheckOff_BuddyIcons2[BUDDY_OFF(m_headsetIcons) == 0x500 ? 1 : -1];
typedef char CheckOff_BuddyNames[BUDDY_OFF(m_states) == 0x740 ? 1 : -1];
typedef char CheckOff_BuddyNameA[BUDDY_OFF(m_stateText) == 0xE20 ? 1 : -1];
typedef char CheckOff_BuddyTable[BUDDY_OFF(m_table) == 0x18 ? 1 : -1];
typedef char CheckSize_BuddyWidget[sizeof(CB3BuddyDisplayComponent) == 0xE90 ? 1 : -1];

#endif
