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

// The list layout object at screen+0xAB0 (0x134 bytes) that C_vt_003AB4A8::Func_ECB60 reads.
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
    char    m_pad44[0x440 - 0x44];
    int     m_440;                      // +0x440
    char    m_pad444[0x60c - 0x444];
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
extern float g_fe_56F20C;               // 0x0056F20C (p472_fe: the list box width 0xAE320 passes to SetupDefault)
#endif
