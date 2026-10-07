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
    void SetVariant(char variant);
};

extern CFeLobby g_feLobby;              // 0x005560F0

// 0x556000: per-cursor positions of the lobby's list (8-byte records).
struct CFeLobbyPair { float x, y; };
extern CFeLobbyPair g_feLobbyPairs[];   // 0x00556000
extern int          g_feLobbyBusy;      // 0x00556094
#ifdef B3_MVP
// MVP (mvploop11): 0x55609E is g_widgetMgr.m_w60C0.m_slotB (g_widgetMgr+0x616E, C_vt_003AB4E8::m_slotB, set by
// the car-show loader 0xC0230). A separate global here was a second copy that stayed 0 while the widget's own
// field was -1, and FeLobbyCursorHasVariants faulted on a car slot with no model. MERGE ITEM: use the member.
class CWidgetMgr;
extern CWidgetMgr g_widgetMgr;          // 0x0054FF30
#define g_feLobbyCursor (*(signed char *)((char *)&g_widgetMgr + 0x616E))
#else
extern signed char  g_feLobbyCursor;    // 0x0055609E
#endif

#endif
