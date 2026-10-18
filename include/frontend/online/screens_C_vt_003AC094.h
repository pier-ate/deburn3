// The online option-list screen C_vt_003AC094 (g_screenMgr+0xBDA0, size <= 0xC20, src/frontend/
// online/C_vt_003AC094.cpp, 0xAE320-0xAF4D0): a scrolling list of 15 captions drawn as seven rows
// around the selected one. Layout from the member offsets in 0xAF380. MERGE ITEM (screenmgr.h
// owner): replace the opaque class C_vt_003AC094 by `typedef COnlineScreen3AC094 C_vt_003AC094;`.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003AC094_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003AC094_H

#include "frontend/online/onlinescreens.h"
#include "cg1/wstring.h"

struct CFont;

// A styled text cell of a row (0x50 bytes; the same record as CFeStyledCell in cg1/render2d).
struct CListCell
{
    char                  m_pad[0x20];
    CVec4                 colour;       // +0x20
    CVec2                 pivot;        // +0x30 (0, 0.5) left or (1, 0.5) right aligned
    CVec2                 scale;        // +0x38
    float                 height;       // +0x40
    CFont                *font;         // +0x44
    const UTF16          *text;         // +0x48
    unsigned int          style;        // +0x4C
};
typedef char CheckSize_CListCell[sizeof(CListCell) == 0x50 ? 1 : -1];

// The list layout object at screen+0xAB0 (0x134 bytes) that CB3TableComponent::Func_ECB60 reads.
struct CListItem { float x, y; bool flag; };                        // 0xC
struct CListFooter { float a, b; bool c; float d, e; bool f; };     // 0x18
struct CListRow                                                     // 0x18: two (draw, text, cell) triples
{
    void *draw0, *text0;
    CListCell *cell0;
    void *draw1, *text1;
    CListCell *cell1;
};
struct CListState
{
    float        posX, posY;            // +0x00 (-1, -1)
    int          count;                 // +0x08
    int          mode;                  // +0x0C
    CListItem   *items;                 // +0x10
    CListFooter *footer;                // +0x14
    CListRow    *rows;                  // +0x18
    int          m_1c;                  // +0x1C
    CListItem    itemArr[7];            // +0x20
    CListFooter  footerObj;             // +0x74
    CListRow     rowArr[7];             // +0x8C
};
typedef char CheckSize_CListState[sizeof(CListState) == 0x134 ? 1 : -1];

// The 0xAE800 layout: the same state as CListState with six items and six rows (0x110 bytes).
struct CListState6
{
    float        posX, posY;            // +0x00 (-1, -1)
    int          count;                 // +0x08
    int          mode;                  // +0x0C
    CListItem   *items;                 // +0x10
    CListFooter *footer;                // +0x14
    CListRow    *rows;                  // +0x18
    int          m_1c;                  // +0x1C
    CListItem    itemArr[6];            // +0x20
    CListFooter  footerObj;             // +0x68
    CListRow     rowArr[6];             // +0x80
};
typedef char CheckSize_CListState6[sizeof(CListState6) == 0x110 ? 1 : -1];

struct CTitleMark                       // 0x18, referenced by the title cell
{
    CVec2        pos;                   // +0x00
    float        height;                // +0x08
    float        scale;                 // +0x0C
    CFont       *font;                  // +0x10
    short        a, b;                  // +0x14
};
struct CTitleCell                       // 0x30: the car name cell drawn by 0x1C4030
{
    CVec4        colour;                // +0x00
    CVec2        pivot;                 // +0x10
    float        w, h;                  // +0x18
    const UTF16 *text;                  // +0x20
    CTitleMark  *mark;                  // +0x24
    int          m_28, m_2c;            // +0x28
};
typedef char CheckSize_CTitleCell[sizeof(CTitleCell) == 0x30 ? 1 : -1];
struct CIconCell                        // 0x30: the car icon drawn by 0x1C4320
{
    CVec4        colour;                // +0x00
    CVec2        pivot;                 // +0x10
    CVec2        m_18;                  // +0x18
    CVec2        m_20;                  // +0x20
    CVec2        m_28;                  // +0x28
};
typedef char CheckSize_CIconCell[sizeof(CIconCell) == 0x30 ? 1 : -1];
struct CTexture;

extern float g_fe_56F228;               // 0x0056F228 cell text height
extern CFont *g_fontSmall;              // 0x004D6188

class COnlineScreen3AC094 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    void UpdateList();                  // 0xAF380 (this on the stack, ret 4): refills the seven rows
    bool Func_AF090();                  // 0xAF090 (this=ESI): builds the list layout and shows it
    void Func_AE800();                  // 0xAE800 (this=EBX; p472_fe: declared only, not decompiled)
    // 0xAEE30 (this=EAX, index=ECX, dst and flag on the stack, ret 8): not decompiled.
    bool Func_AEE30(int index, UTF16 *dst, int flag);

    int     m_04, m_08, m_0c, m_10, m_14, m_18, m_1c, m_20;   // +0x04 option values read by Func_AEE30
    int     m_24, m_28, m_2c, m_30, m_34, m_38, m_3c, m_40;   // +0x24
    // +0x44..0x608: the first layout (0xAE800): six captions and value buffers, six rows of two cells,
    // a title cell, an icon cell, and a six-row list state (the same records as m_list below).
    const UTF16 *m_caption[6];          // +0x44 text bank strings
    UTF16  *m_buf[6];                   // +0x5C value text buffers
    char    m_pad74[0x80 - 0x74];
    CListCell m_cells[12];              // +0x80 two cells per row
    int     m_440;                      // +0x440
    char    m_pad444[0x450 - 0x444];
    CTitleCell m_title;                 // +0x450
    CTitleMark m_titleMark;             // +0x480
    char    m_pad498[0x4a0 - 0x498];
    CIconCell m_icon;                   // +0x4A0
    CTexture *m_iconTex;                // +0x4D0
    char    m_pad4d4[0x4e0 - 0x4d4];
    CListState6 m_list6;                // +0x4E0
    CFeSpriteDef *m_sprites6[6];        // +0x5F0
    int     m_608;                      // +0x608 the row count handed to the text box
    UTF16  *m_other[7];                 // +0x60C
    char    m_pad628[0x630 - 0x628];
    CListCell m_cellB[7];               // +0x630 the value cells
    UTF16  *m_text[7];                  // +0x860 row captions
    char    m_pad87c[0x880 - 0x87c];
    CListCell m_cellA[7];               // +0x880 the caption cells
    CListState m_list;                  // +0xAB0
    CFeSpriteDef *m_sprites[7];         // +0xBE4 the rows' text sprites
    int     m_index;                    // +0xC00 the selected caption
    CFeListPos m_pos;                   // +0xC04 (0xAE320: up/down/accept through Prev/Next)
    char    m_c08[0x14];                // +0xC08 the menu items 0xAE320 hands to SetupDefault
    signed char m_c1c;                  // +0xC1C the screen's state (0xAE320 switches on it; movsx)
    char    m_pad0c1d[0xc20 - 0xc1d];
};

extern float g_fe_56F230;               // 0x0056F230 colour fall-off per row
extern float g_fe_56F208;               // 0x0056F208 (p491_fe: the icon cell's pivot x)
extern float g_fe_56F1F4;               // 0x0056F1F4 (p491_fe: the icon cell's pivot y)
extern float g_fe_56F20C;              // 0x0056F20C (p472_fe: the list box width 0xAE320 passes to SetupDefault)
#endif
