// CB3VOptionsSelectComponent: the vertical menu of an options screen, whose items have a value beside them
// (g_widgetMgr+0xB9C, size 0xF0).
#ifndef FRONTEND_VOPTIONSSELECT_H
#define FRONTEND_VOPTIONSSELECT_H

#include "frontend/feheap.h"

struct CItem4C8                         // an entry of the menu at CB3VOptionsSelectComponent::m_body
{
    char          m_00[0x0D];
    unsigned char type;                 // +0x0D 0 = action, 6 = separator, 7/8 = no colour
    bool          disabled;             // +0x0E
    char          m_0F[0x14 - 0x0F];
};

class CB3VOptionsSelectComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xEFF90
    void Release();                     // 0xF0910
    void Init();                        // 0xEF060 (this EAX; called from 0x60784)
    // 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack, ret 4; returns true. Builds the menu from a
    // description (include/frontend/menudesc.h).
    bool OpenList(const struct SMenuHeader *header, float centreX, const struct SMenuBody *body);
    // 0xEF600: sets an item's value (an index, a number or 0/1); this on the stack, scale in XMM5, ret 0xC.
    void SetItem(int item, int on, float scale);
    __forceinline void SetItem(int item, bool on, float scale) { SetItem(item, (int)on, scale); }
    // 0xF0CB0 (this=EDX, item=ECX, `on` on the stack, ret 4): SetItem for the item's
    // type unless it is an action (0) or a separator (6); the scale comes from krItemTextCentreX.
    void SetItemOn(int item, int on);
    __forceinline void SetItemOn(int item, bool on) { SetItemOn(item, (int)on); }
    // 0xF0D30 (this=ESI, on=AL, item=EDI): shows an item as disabled (!on) and refreshes it.
    // item must stay before on.
    void SetItemEnabled(int item, bool on);
    // 0xF0CF0 (this=EDX, item=EAX, value on the stack, ret 4): for a separator (type 6) item,
    // SetItem(item, !value, krItemTextCentreX[6]).
    void SetSeparatorOn(int item, bool value);
    // 0xEFED0 (this=EAX, t on the stack, ret 4): moves the highlight bar t (0..1) of the way to
    // the selected item (the same job as CB3VSelectComponent::MoveBar).
    void MoveBar(float t);
    // 0xEF450 (this, item, first word of the item's sprite, selected on the stack, ret 0x10).
    void LayoutLabel(int item, int firstWord, bool selected);
    // 0xEFC60: shows (or, for a disabled / non-selectable
    // item, frees) the two arrow sprites at m_leftArrow/m_rightArrow beside the item; this=EAX, item on the
    // stack, x=XMM5, ret 4.
    void UpdateArrows(int item, float x);
    // The item records at m_body (0x14 bytes each).
    struct CItem4C8 *Items() const { return (struct CItem4C8 *)m_body; }


    int   m_header;
    int   m_body;
    void *m_lists[4][9];                // +0x14
    int   m_leftArrow;
    int   m_rightArrow;
    void *m_extra[9];                   // +0xAC
    int   m_bar;
    int   m_valueNode;
    int   m_root;
    char  m_DC[0xF0 - 0xDC];
};

#endif
