// Widget C_vt_003AB4C8 (g_widgetMgr+0xB9C, size 0xF0; slots 0xEFF90/0xF0910).
// Included by include/frontend/widgetmgr.h (it replaced the opaque declaration there).
#ifndef FRONTEND_C_VT_003AB4C8_H
#define FRONTEND_C_VT_003AB4C8_H

#include "frontend/feheap.h"

struct CItem4C8                         // p12_fe: an entry of the menu at C_vt_003AB4C8::m_10
{
    char          m_00[0x0D];
    unsigned char type;                 // +0x0D 0 = action, 6 = separator, 7/8 = no colour
    bool          disabled;             // +0x0E
    char          m_0F[0x14 - 0x0F];
};

class C_vt_003AB4C8 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xEFF90
    void Release();                     // 0xF0910
    void Init();                        // 0xEF060 (this EAX; called from 0x60784)
    // 0xEF170 (p13_fe added): this=ESI, header=EAX, centreX=XMM1, body on the stack, ret 4; not
    // decompiled (include/frontend/menudesc.h).
    void Func_EF170(const struct SMenuHeader *header, float centreX, const struct SMenuBody *body);
    // 0xEF600: sets an item's on/off value; this on the stack, scale in XMM5, ret 0xC.
    void SetItem(int item, bool on, float scale);
    // p23_fe (added overload; MERGE ITEM: the real 0xEF600 takes `on` as a full int): the callers push the
    // dword they have as is.
    void SetItem(int item, int on, float scale);
    // 0xF0CB0 (this=EDX, item=ECX, `on` on the stack, ret 4; W4B added): SetItem for the item's
    // type unless it is an action (0) or a separator (6); the scale comes from g_fe_572104.
    void SetItemOn(int item, bool on);
    // p521_mix (added overload; MERGE ITEM: the real 0xF0CB0 takes `on` as a full int, callers push the
    // dword as is: 0x9A3A0, 0x9A8D0).
    void SetItemOn(int item, int on);
    // 0xF0D30 (this=ESI, on=AL, item=EDI; W4C added): shows an item as disabled (!on) and refreshes it.
    void SetItemEnabled(bool on, int item);
    // p12_fe (added; MERGE ITEM, placeholder names):
    // 0xF0CF0 (this=EDX, item=EAX, value on the stack, ret 4): for a separator (type 6) item,
    // SetItem(item, !value, g_fe_572104[6]).
    void SetSeparatorOn(int item, bool value);
    // 0xEFED0 (this=EAX, t on the stack, ret 4): moves the highlight bar t (0..1) of the way to
    // the selected item (the same job as C_vt_003AB558::MoveBar).
    void MoveBar(float t);
    // 0xEF450 (this, item, first word of the item's sprite, selected on the stack, ret 0x10):
    // not decompiled.
    void Func_EF450(int item, int firstWord, bool selected);
    // 0xEFC60 (p367_fron added; placeholder name): shows (or, for a disabled / non-selectable
    // item, frees) the two arrow sprites at m_A4/m_A8 beside the item; this=EAX, item on the
    // stack, x=XMM5, ret 4.
    void Func_EFC60(int item, float x);
    // The item records at m_10 (0x14 bytes each).
    struct CItem4C8 *Items() const { return (struct CItem4C8 *)m_10; }


    int   m_0C;
    int   m_10;
    void *m_lists[4][9];                // +0x14
    int   m_A4;
    int   m_A8;
    void *m_extra[9];                   // +0xAC
    int   m_D0;
    int   m_D4;
    int   m_D8;
    char  m_DC[0xF0 - 0xDC];
};

#endif
