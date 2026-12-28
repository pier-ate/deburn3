// CB3VOptionsSelectComponent: the vertical menu of an options screen, whose items have a value beside them
// (g_widgetMgr+0xB9C, size 0xF0).
#ifndef FRONTEND_VOPTIONSSELECT_H
#define FRONTEND_VOPTIONSSELECT_H

#include "frontend/feheap.h"
#include "frontend/felist.h"
#include "frontend/menuoption.h"        // COption

struct CFeSpriteDef;

class CB3VOptionsSelectComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xEFF90
    void Release();                     // 0xF0910
    void Init();                        // 0xEF060 (this EAX; called from 0x60784)
    // 0xEF170: this=ESI, header=EAX, centreY=XMM1, body on the stack, ret 4; returns true. Builds the menu from the
    // screen's header (include/frontend/menudesc.h) and rows; it keeps the pointers to both.
    bool OpenList(const struct SMenuHeader *header, float centreY, const COption *body);
    // 0xEF600: sets an item's value (an index, a number or 0/1) and draws it at the column `x`; this on the stack, x in
    // XMM5, ret 0xC.
    void SetItem(int item, int value, float x);
    __forceinline void SetItem(int item, bool value, float x) { SetItem(item, (int)value, x); }
    // 0xF0CB0 (this=EDX, item=ECX, value on the stack, ret 4): SetItem at the column of the item's kind (krItemTextCentreX),
    // unless it is an action (0) or a yes / no item (6).
    void SetItemValue(int item, int value);
    __forceinline void SetItemValue(int item, bool value) { SetItemValue(item, (int)value); }
    // 0xF0D30 (this=ESI, on=AL, item=EDI): shows an item as disabled (!on) and refreshes it.
    // item must stay before on.
    void SetItemEnabled(int item, bool on);
    // 0xF0CF0 (this=EDX, item=EAX, value on the stack, ret 4): sets a yes / no item (6), and no other:
    // SetItem(item, !value, krItemTextCentreX[6]).
    void SetYesNo(int item, bool value);
    // 0xEFED0 (this=EAX, t on the stack, ret 4): closes the bar's two arrows t (0..1) of the way around
    // the selected item's label (the same job as CB3VSelectComponent::MoveBar).
    void MoveBar(float t);
    // 0xEF450 (this, item, x as the bits of a float, selected on the stack, ret 0x10).
    void LayoutLabel(int item, int xBits, bool selected);
    // 0xEFC60: shows (or, for a disabled item or one with nothing
    // to choose, frees) the two arrow sprites at m_leftArrow/m_rightArrow beside the item; this=EAX, item on the
    // stack, x=XMM5, ret 4.
    void UpdateArrows(int item, float x);
    COption *Items() const { return m_items; }

    CFeListPos    *m_list;              // +0x0C the selected row and the number of rows (the screen's SMenuHeader)
    COption       *m_items;             // +0x10 the screen's rows
    CFeSpriteDef  *m_labels[9];         // +0x14 (layer + 1)
    CFeSpriteDef  *m_boxes[9];          // +0x38 behind the values (layer + 2)
    CFeSpriteDef  *m_values[9];         // +0x5C (layer + 3)
    CFeSpriteDef  *m_levels[9];         // +0x80 the lit part of a volume bar, the mark of a balance (layer + 4)
    CFeSpriteDef  *m_leftArrow;         // +0xA4 beside the value of the selected row
    CFeSpriteDef  *m_rightArrow;        // +0xA8
    unsigned short *m_numbers[9];       // +0xAC the texts of the numbers (type 5)
    CFeSpriteDef  *m_bar;               // +0xD0 the two arrows around the selected row's label
    CFeSpriteDef  *m_valueClip;         // +0xD4 a node without children: its rectangle clips the value texts (layer + 3)
    CFeSpriteDef  *m_root;              // +0xD8 the parent of all the sprites
    int            m_shown;             // +0xDC the row shown as selected, or -1
    float          m_flashTime;         // +0xE0 the label's flash after a move, 0 to 0.4 (-1 = none)
    float          m_top;               // +0xE4 the height of row 0
    float          m_arrowTime;         // +0xE8 the arrows move out and back, 0.4 s each way
    float          m_arrowDirection;    // +0xEC 1 or -1
};
typedef char CheckSize_CB3VOptionsSelectComponent[sizeof(CB3VOptionsSelectComponent) == 0xF0 ? 1 : -1];

#endif
