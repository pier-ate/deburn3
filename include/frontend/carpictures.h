// The row of car pictures on SELECT CAR and on the screens of the REWARDS menu (widget g_carousel at 0x5560F0): another view of
// the widget class in widgetmgr.h.
#ifndef FRONTEND_CARPICTURES_H
#define FRONTEND_CARPICTURES_H

// What is known of a car's picture (its CTexture): how many colours the car comes in.
struct CCarouselPicture
{
    char          m_pad00[0x69];
    unsigned char numColours;                // +0x69 (the modulus of a slot's index)
};

// A car (or another picture) in the row: CB3CarouselComponent::Entry in carousel.h, which has all its members.
struct CCarouselEntry                   // 12 bytes
{
    CCarouselPicture *tex;             // +0x00
    unsigned char   m_pad04[3];            // +0x04
    unsigned char   unlocked;               // +0x07
    signed char     colour;              // +0x08
    char            m_pad09[3];
};

// An entry seen from the start of its 12-byte stride (the slot's offset +0xC): how the slot code
// indexes the list (SlotIndex adds the slot * 12 first and the field offset after).
struct CCarouselRow
{
    char            m_pad00[0x0C];
    CCarouselPicture *tex;             // +0x0C
    unsigned char   m_pad10[3];
    unsigned char   unlocked;               // +0x13
    signed char     colour;              // +0x14
};

// The row itself, a partial description of CB3CarouselComponent (carousel.h) with the functions that step through colours.
struct CCarouselView
{
    char            m_pad00[0x0C];
    CCarouselEntry   m_entries[40];      // +0x0C (two groups of 20; flag of entry i+20 at +0x103)
    struct CFeSpriteDef *m_pictures[4]; // +0x1EC the visible rows
    char            m_pad1FC[0x234 - 0x1FC];
    int             m_kind;              // +0x234 (0x556324)
    int             m_state;            // +0x238 (0x556328; 3 and 4: the class changes)
    char            m_pad23C[0x244 - 0x23C];
    int             m_selected;         // +0x244 (0x556334)
    int             m_count;            // +0x248
    int             m_countB;           // +0x24C entries of the second group
    char            m_pad250[0x260 - 0x250];
    int             m_onlyCar;          // +0x260 the one car to show, -1 = all

    // 0xBEB10 (this=ECX, slot=EAX): a slot's index modulo its player's count (0 in states 3, 4).
    int SlotIndex(int slot);
    // 0xBEA70 (this=ECX, slot=EAX): the car id of a slot (0 when out of range).
    unsigned __int64 SlotCar(int slot);
    // 0xBE140 (this=ECX): the selected slot's variant + 1 modulo its player's count (max 6).
    void NextColour();
    // 0xBE1B0 (this=ECX, ret 4): stores the selected slot's variant.
    void SetColour(int variant);
};

#include "core/inobject.h"
#define g_carousel IN_OBJECT(g_widgetMgr, 0x61c0, CCarouselView *)  // 0x005560F0

// The globals in front of it, 0x55609E, 0x556094 and 0x556000, are fields of the car's 3D view
// g_widgetMgr.m_carView (CB3CarViewComponent at 0x555FF0: m_slotB +0xAE, m_a4 +0xA4, m_phys +0x10).

#endif
