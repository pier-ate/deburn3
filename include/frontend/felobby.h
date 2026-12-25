// The lobby/player-list state the front end widgets read (placeholder layout, W4D). The object
// is at 0x5560F0; the globals around it (0x556000-0x5560A0) belong to the same screen state.
#ifndef FRONTEND_FELOBBY_H
#define FRONTEND_FELOBBY_H

struct CFeLobbyPlayer
{
    char          m_00[0x69];
    unsigned char count;                // +0x69 (the modulus of a slot's index)
};

struct CFeLobbyEntry                    // 12 bytes
{
    CFeLobbyPlayer *player;             // +0x00
    unsigned char   m_04[3];            // +0x04
    unsigned char   flag;               // +0x07
    signed char     index;              // +0x08
    char            m_09[3];
};

// An entry seen from the start of its 12-byte stride (the slot's offset +0xC): how the slot code
// indexes the list (SlotIndex adds the slot * 12 first and the field offset after).
struct CFeLobbyRow
{
    char            m_00[0x0C];
    CFeLobbyPlayer *player;             // +0x0C
    unsigned char   m_10[3];
    unsigned char   flag;               // +0x13
    signed char     index;              // +0x14
};

struct CFeLobby
{
    char            m_00[0x0C];
    CFeLobbyEntry   m_entries[40];      // +0x0C (two groups of 20; flag of entry i+20 at +0x103)
    char            m_1EC[0x234 - 0x1EC];
    int             m_234;              // +0x234 (0x556324)
    int             m_state;            // +0x238 (0x556328; 3 and 4 are the in-race states)
    char            m_23C[0x244 - 0x23C];
    int             m_selected;         // +0x244 (0x556334)

    // 0xBEB10 (this=ECX, slot=EAX): a slot's index modulo its player's count (0 in states 3, 4).
    int SlotIndex(int slot);
    // 0xBEA70 (this=ECX, slot=EAX; p19_fe, placeholder name): the car id of a slot (0 when out of range).
    unsigned __int64 SlotCar(int slot);
    // 0xBE140 (this=ECX; p120_fe, placeholder name): the selected slot's variant + 1 modulo its player's count (max 6).
    void NextVariant();
    // 0xBE1B0 (this=ECX, ret 4; not yet decompiled): stores the selected slot's variant.
    void SetVariant(int variant);
};

#include "core/inobject.h"
#define g_feLobby IN_OBJECT(g_widgetMgr, 0x61c0, CFeLobby *)  // 0x005560F0

// esc71: the lobby's cursor 0x55609E, busy flag 0x556094 and per-slot pairs 0x556000 are fields of
// g_widgetMgr.m_w60C0 (CB3CarViewComponent at 0x555FF0: m_slotB +0xAE, m_a4 +0xA4, m_phys +0x10); the code reads
// them as members (frontend/widgetmgr.h). mvploop11 found the standalone cursor was a second copy that stayed 0
// while the widget's own field was -1 (FeLobbyCursorHasVariants faulted).

#endif
