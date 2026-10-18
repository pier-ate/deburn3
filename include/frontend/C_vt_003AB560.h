// Widget CB3BuddyDisplayComponent (g_widgetMgr+0x4BF0, size 0xE90). Only the fields the decompiled
// functions use are named. (Included by widgetmgr.h.)
#ifndef FRONTEND_C_VT_003AB560_H
#define FRONTEND_C_VT_003AB560_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "frontend/felist.h"            // CFeListPos

struct CFont;
struct SBuddyRowText                    // 0x50: one coloured text line of the roster (starts at the
{                                       // colour, +0x20 into the game's 0x50 record)
    CVec4                 colour;       // +0x00
    CVec2                 pivot;        // +0x10
    char                  m_18[0x20 - 0x18];
    float                 height;       // +0x20
    CFont                *font;         // +0x24
    const unsigned short *text;         // +0x28
    int                   m_2C;         // +0x2C
    char                  m_30[0x50 - 0x30];
};
struct SBuddyCell                       // 0xC: draw callbacks and their data
{
    void *draw;                         // +0x00
    void *drawText;                     // +0x04
    void *data;                         // +0x08
};
struct SBuddyRowSlot                    // 0x30: four cells (icon, icon, name, state)
{
    SBuddyCell cell[4];
};
struct SBuddyIcon                       // 0x40: draw context of a row icon
{
    CVec4 colour;                       // +0x00
    CVec2 size;                         // +0x10
    CVec2 pivot;                        // +0x18
    CVec2 uv0;                          // +0x20
    CVec2 uv1;                          // +0x28
    int   texture;                      // +0x30
    char  m_34[0x40 - 0x34];
};
struct SBuddyDim                        // 0xC: size of a row or column of the table
{
    float a;                            // +0x00
    float b;                            // +0x04
    bool  c;                            // +0x08
    char  m_09[3];
};
struct SBuddyTable                      // 0x20 (at +0x18 of the widget)
{
    CVec2      size;                    // +0x00
    int        rows;                    // +0x08
    int        cols;                    // +0x0C
    SBuddyDim *rowDims;                 // +0x10
    SBuddyDim *colDims;                 // +0x14
    SBuddyRowSlot *cells;               // +0x18
    unsigned short *textEnd;            // +0x1C
};

class CB3BuddyDisplayComponent : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xBB320
    void Release();                     // 0xBBB10
    bool Func_BAB00(int arg);           // 0xBAB00 (this ECX, arg EAX; returns true: `mov al,bl` / `mov al,1` at both exits) (W4C: added)
    void Func_BC3E0();                  // 0xBC3E0 (this EAX) (W4C: added)
    bool Func_BC490(char *out);         // 0xBC490 (this=ECX, ret 4): buddy name of the selected entry
    bool Func_BC2F0();                  // 0xBC2F0 (this=EAX): list navigation by the menu pad
    void Func_BBB90(bool keepCursor);   // 0xBBB90 (this=EDI, ret 4; the flag is read as a byte, `mov al,[ebp+8]`)

    int           m_online;             // +0x0C number of buddies online at the last refresh
    bool          m_hadMsg;             // +0x10 a buddy had a message at the last poll
    char          m_11[0x18 - 0x11];
    SBuddyTable   m_table;              // +0x18
    SBuddyDim     m_rowDims[10];        // +0x38
    SBuddyDim     m_colDims[4];         // +0xB0
    SBuddyRowSlot m_hdrRow;             // +0xE0 header row (cells 2 and 3 used)
    SBuddyRowSlot m_rows[9];            // +0x110
    SBuddyIcon    m_icons[9];           // +0x2C0 first icon of each row
    SBuddyIcon    m_icons2[9];          // +0x500 second icon of each row
    char          m_740[0x760 - 0x740];
    SBuddyRowText m_names[9];           // +0x760
    SBuddyRowText m_states[9];          // +0xA30
    char          m_D00[0xE20 - 0xD00];
    unsigned short *m_nameA[9];         // +0xE20 display name buffers
    unsigned short *m_nameB[9];         // +0xE44 roster name buffers
    unsigned short *m_E68;              // +0xE68 end of the name buffers
    CFeSpriteDef *m_E6C;               // +0xE6C on layer m_layer + 2
    CFeSpriteDef *m_E70;                // +0xE70 on layer m_layer
    CFeSpriteDef *m_root;               // +0xE74 root node
    CFeListPos    m_list;               // +0xE78 selection and entry count
    CFeSpriteDef *m_E7C;                // +0xE7C on layer m_layer + 1
    int           m_scroll;             // +0xE80 first visible roster entry
    bool          m_E84;                // +0xE84 input enabled
    char          m_E85[0xE90 - 0xE85];
};

extern float g_fe_406788;               // 0x00406788 (.data, 536.0)
extern float g_fe_40678C;               // 0x0040678C (.data, 272.0: with g_fe_406788 the table size)
extern float g_fe_406780, g_fe_406784;  // 0x00406780, 0x00406784 (.data, 544.0, 272.0: the panel size)
extern float g_fe_406790, g_fe_406794;  // 0x00406790, 0x00406794 (.data, 48.0, 112.0: the root position)

#define BUDDY_OFF(m) ((int)&((CB3BuddyDisplayComponent *)0)->m)
typedef char CheckOff_BuddyHdrRow[BUDDY_OFF(m_hdrRow) == 0xE0 ? 1 : -1];
typedef char CheckOff_BuddyRows[BUDDY_OFF(m_rows) == 0x110 ? 1 : -1];
typedef char CheckOff_BuddyIcons2[BUDDY_OFF(m_icons2) == 0x500 ? 1 : -1];
typedef char CheckOff_BuddyNames[BUDDY_OFF(m_names) == 0x760 ? 1 : -1];
typedef char CheckOff_BuddyNameA[BUDDY_OFF(m_nameA) == 0xE20 ? 1 : -1];
typedef char CheckOff_BuddyTable[BUDDY_OFF(m_table) == 0x18 ? 1 : -1];
typedef char CheckSize_BuddyWidget[sizeof(CB3BuddyDisplayComponent) == 0xE90 ? 1 : -1];

#endif
