// CFeListPos: which entry of a menu's list is selected, and how many there are. A screen holds it and moves it; the widgets
// that show the list (the menu, the help bar, the scroll bar) keep a pointer to it and follow.
#ifndef FRONTEND_FELIST_H
#define FRONTEND_FELIST_H

struct CFeListPos
{
    unsigned short pos;                 // +0x0
    unsigned short count;               // +0x2

    // Both are in src/frontend/widgets/listpos.cpp and return whether the position changed.
    bool Prev();                        // 0xCBDA0 (this in ECX): one up, unless at the top
    bool Next();                        // 0xCBDC0 (this in EAX): one down, unless at the end
};

// One entry of a vertical menu (built for CB3VSelectComponent::Setup).
struct CMenuItem
{
    const unsigned short *text;         // +0x0
    bool                  disabled;     // +0x4 greyed out, can't be picked
    bool                  isNew;        // +0x5 shows "NEW" above it
};

#endif
