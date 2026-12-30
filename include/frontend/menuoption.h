// A row of the options-style menus (0x14 bytes): a label, a kind and the values to choose from. The screens keep an
// array of them and hand it to CB3VOptionsSelectComponent::OpenList (0xEF170), which works on the screen's own rows.
#ifndef FRONTEND_MENUOPTION_H
#define FRONTEND_MENUOPTION_H

// The bounds of a range option. The screens keep two unsigned shorts, the minimum and the maximum, and hand them over as this
// struct, which sees only their low bytes. That is enough: InitRange takes nothing but the difference (1900 to 2004: 104), and
// the screen itself keeps the value within the bounds.
struct COptionRange
{
    char min;                           // +0x0
    char m_pad01;
    char max;                           // +0x2
};

enum EOptionKind
{
    OPTION_ACTION  = 0,                 // no value
    OPTION_TEXT    = 1,                 // one text, without arrows
    OPTION_FIELD   = 2,                 // one text, with arrows
    OPTION_TEXTS   = 3,                 // a list of texts
    OPTION_CHOICE  = 4,                 // a list of text ids
    OPTION_RANGE   = 5,                 // a number
    OPTION_YES_NO  = 6,
    OPTION_VOLUME  = 7,                 // a bar
    OPTION_BALANCE = 8                  // a bar with a mark that moves
};

struct COption
{
    const unsigned short *label;        // +0x00 (text bank string)
    unsigned short       *shortened;    // +0x04 room for a value text that is too long, or 0
    union                               // +0x08 the values, by kind
    {
        const void                  *choices;
        const unsigned short        *text;      // OPTION_TEXT, OPTION_FIELD
        const unsigned short *const *texts;     // OPTION_TEXTS
        const int                   *textIds;   // OPTION_CHOICE
        const COptionRange          *range;     // OPTION_RANGE
    };
    unsigned char         count;        // +0x0C number of values
    unsigned char         kind;         // +0x0D EOptionKind
    bool                  disabled;     // +0x0E
    char                  m_pad0F;
    const bool           *choiceDisabled;   // +0x10 which values can't be picked, or 0

    // 0x78D50 (this=EAX, the rest on the stack, ret 0x14): a list of `count` choices.
    void InitChoice(int textId, const void *choices, char count, bool disabled, const bool *choiceDisabled);
    // 0x78D90 (this=EAX, range=ECX, textId=ESI, the last two on the stack, ret 8).
    void InitRange(const COptionRange *range, int textId, bool disabled, const bool *choiceDisabled);
    // 0x7A4B0 (this=EAX, the rest on the stack, ret 0xC): a plain action entry.
    void InitAction(int textId, bool disabled, const bool *choiceDisabled);
    // 0x8DC60 (this=EAX, the rest on the stack, ret 0xC): a yes / no entry.
    void InitYesNo(int textId, bool disabled, const bool *choiceDisabled);
};
typedef char CheckSize_COption[sizeof(COption) == 0x14 ? 1 : -1];

#endif
