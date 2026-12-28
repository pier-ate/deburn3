// The two descriptor structs the options-style menu widget CB3VOptionsSelectComponent is set up from
// (0xEF170); the owning screen keeps them at +0x24 / +0x28.
#ifndef FRONTEND_MENUDESC_H
#define FRONTEND_MENUDESC_H

struct SMenuHeader                      // 4 bytes
{
    unsigned short row;                 // +0x00 the selected row (OpenList keeps the header as a CFeListPos)
    unsigned short numRows;             // +0x02 (1 for the 0x8D590 screen)
};

struct SMenuBody                        // 0x14 bytes
{
    const unsigned short *title;        // +0x00
    int                   shortened;         // +0x04
    void                 *items;        // +0x08 the item records
    unsigned char         style;        // +0x0C
    unsigned char         kind;         // +0x0D
    unsigned char         m_disabled;         // +0x0E
    int                   m_choiceDisabled;         // +0x10
};

#endif
