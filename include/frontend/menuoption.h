// An entry of the in-game options menus (0x14 bytes), as the menu builders at 0x8F580 and
// 0x905xx construct them: a label, a kind (0 = action, 4 = choice list, 5 = range) and the value
// the option edits. The three initialisers are 0x78D50 and 0x78D90 (tracksetup.cpp) and 0x7A4B0
// (screens_013.cpp).
#ifndef FRONTEND_MENUOPTION_H
#define FRONTEND_MENUOPTION_H

// The bounds of a range option: bytes 0 and 2 are the minimum and the maximum.
struct COptionRange
{
    char min;                           // +0x0
    char m_pad01;
    char max;                           // +0x2
};

enum EOptionKind
{
    OPTION_ACTION = 0,
    OPTION_CHOICE = 4,
    OPTION_RANGE  = 5,
};

struct COption
{
    const unsigned short *label;        // +0x00 (text bank string)
    int                   shortened;         // +0x04 (cleared)
    const void           *m_choices;         // +0x08 the choices (OPTION_CHOICE) or the bounds (OPTION_RANGE)
    char                  count;        // +0x0C number of values
    char                  kind;         // +0x0D EOptionKind
    char                  m_disabled;         // +0x0E
    int                   m_choiceDisabled;         // +0x10

    // 0x78D50 (this=EAX, the rest on the stack, ret 0x14): a list of `count` choices.
    void InitChoice(int textId, const void *choices, char count, char b, int c);
    // 0x78D90 (this=EAX, range=ECX, textId=ESI, b and c on the stack, ret 8).
    void InitRange(const COptionRange *range, int textId, char b, int c);
    // 0x7A4B0 (this=EAX, the rest on the stack, ret 0xC): a plain action entry.
    void InitAction(int textId, char b, int c);
};

#endif
