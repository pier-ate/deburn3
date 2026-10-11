// Widget C_vt_003AB560 (g_widgetMgr+0x4BF0, size 0xE90). Only the fields the decompiled
// functions use are named. (Included by widgetmgr.h.)
#ifndef FRONTEND_C_VT_003AB560_H
#define FRONTEND_C_VT_003AB560_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "frontend/felist.h"            // CFeListPos

struct SBuddyRowText                    // 0x50: one coloured text line of the roster
{
    CVec4                 colour;       // +0x00
    char                  m_10[0x28 - 0x10];
    const unsigned short *text;         // +0x28
    char                  m_2C[0x50 - 0x2C];
};
struct SBuddyRowSlot                    // 0x30
{
    int  m_00;                          // +0x00
    char m_04[8];
    int  m_0C;                          // +0x0C
    char m_10[0x30 - 0x10];
};

class C_vt_003AB560 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xBB320
    void Release();                     // 0xBBB10
    void Func_BAB00(int arg);           // 0xBAB00 (this ECX, arg EAX) (W4C: added)
    void Func_BC3E0();                  // 0xBC3E0 (this EAX) (W4C: added)
    bool Func_BC490(char *out);         // 0xBC490 (this=ECX, ret 4): buddy name of the selected entry
    bool Func_BC2F0();                  // 0xBC2F0 (this=EAX): list navigation by the menu pad
    void Func_BBB90(int arg);           // 0xBBB90 (this=EDI, ret 4): not decompiled

    int           m_online;             // +0x0C number of buddies online at the last refresh
    char          m_10[0x110 - 0x10];
    SBuddyRowSlot m_rows[9];            // +0x110
    char          m_2C0[0x760 - 0x2C0];
    SBuddyRowText m_names[9];           // +0x760
    SBuddyRowText m_states[9];          // +0xA30
    char          m_D00[0xE20 - 0xD00];
    unsigned short *m_nameA[9];         // +0xE20 display name buffers
    unsigned short *m_nameB[9];         // +0xE44 roster name buffers
    char          m_E68[4];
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

#endif
