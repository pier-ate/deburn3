// CB3VOptionsSelectComponent: the vertical menu of an options screen, whose items have a value beside them
// (g_widgetMgr+0xB9C, size 0xF0).
#ifndef FRONTEND_VOPTIONSSELECT_H
#define FRONTEND_VOPTIONSSELECT_H

#include "frontend/feheap.h"
#include "frontend/felist.h"

struct CFeSpriteDef;

// A row of the menu: what the screens fill in as an SMenuBody (menudesc.h).
struct COptionsItem
{
    const unsigned short *label;        // +0x00
    unsigned short       *shortened;    // +0x04 room for a value text that is too long, or 0
    union                               // +0x08 the texts of the values, by type
    {
        const unsigned short        *text;      // 1, 2
        const unsigned short *const *texts;     // 3
        const int                   *textIds;   // 4
    };
    unsigned char         value;        // +0x0C
    unsigned char         type;         // +0x0D 0 = action, 5 = number, 6 = yes / no, 7 = volume, 8 = balance
    bool                  disabled;     // +0x0E
    char                  m_pad0F[0x14 - 0x0F];
};
typedef char CheckSize_COptionsItem[sizeof(COptionsItem) == 0x14 ? 1 : -1];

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
    COptionsItem *Items() const { return m_items; }

    CFeListPos    *m_list;              // +0x0C the selected row and the number of rows (the screen's SMenuHeader)
    COptionsItem  *m_items;             // +0x10
    CFeSpriteDef  *m_labels[9];         // +0x14 (layer + 1)
    CFeSpriteDef  *m_boxes[9];          // +0x38 behind the values (layer + 2)
    CFeSpriteDef  *m_values[9];         // +0x5C (layer + 3)
    CFeSpriteDef  *m_levels[9];         // +0x80 the notches of a volume or balance (layer + 4)
    CFeSpriteDef  *m_leftArrow;         // +0xA4 beside the value of the selected row
    CFeSpriteDef  *m_rightArrow;        // +0xA8
    unsigned short *m_numbers[9];       // +0xAC the texts of the numbers (type 5)
    CFeSpriteDef  *m_bar;               // +0xD0 behind the selected row
    CFeSpriteDef  *m_valueNode;         // +0xD4 root node of the value texts
    CFeSpriteDef  *m_root;              // +0xD8 root node of everything else
    int            m_shown;             // +0xDC the row shown as selected, or -1
    float          m_flashTime;         // +0xE0 the label's flash after a move, 0 to 0.4 (-1 = none)
    float          m_top;               // +0xE4 the height of row 0
    float          m_arrowTime;         // +0xE8 the arrows move out and back, 0.4 s each way
    float          m_arrowDirection;    // +0xEC 1 or -1
};
typedef char CheckSize_CB3VOptionsSelectComponent[sizeof(CB3VOptionsSelectComponent) == 0xF0 ? 1 : -1];

#endif
