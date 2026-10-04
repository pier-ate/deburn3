// The online option-list screen C_vt_003AC094 (g_screenMgr+0xBDA0, size <= 0xC20, src/frontend/
// online/C_vt_003AC094.cpp, 0xAE320-0xAF4D0): a scrolling list of 15 captions drawn as seven rows
// around the selected one. Layout from the member offsets in 0xAF380. MERGE ITEM (screenmgr.h
// owner): replace the opaque class C_vt_003AC094 by `typedef COnlineScreen3AC094 C_vt_003AC094;`.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003AC094_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003AC094_H

#include "frontend/online/onlinescreens.h"
#include "cg1/wstring.h"

class COnlineScreen3AC094 : public CScreen
{
public:
    void Slot0();
    void Slot1();
    void UpdateList();                  // 0xAF380 (this on the stack, ret 4): refills the seven rows
    // 0xAEE30 (this=EAX, index=ECX, dst and flag on the stack, ret 8): not decompiled.
    void Func_AEE30(int index, UTF16 *dst, int flag);

    char    m_pad04[0x60c - 0x04];
    UTF16  *m_other[0x95];              // +0x60C
    UTF16  *m_text[0xE1];               // +0x860 row captions
    CFeSpriteDef *m_sprites[7];         // +0xBE4 the rows' text sprites
    int     m_index;                    // +0xC00 the selected caption
    char    m_pad0c04[0xc20 - 0xc04];
};

extern float g_fe_56F230;               // 0x0056F230 colour fall-off per row
#endif
