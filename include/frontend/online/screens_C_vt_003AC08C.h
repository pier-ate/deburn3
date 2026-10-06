// The online list screen C_vt_003AC08C (config/tu_split.csv tu 259, 0xA4900-0xA52F0). Layout from
// the member offsets in 0xA4900 / 0xA4CB0 / 0xA5250: a scrolling list of up to 100 entries filled by
// a lobby-library callback.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003AC08C_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003AC08C_H

#include "frontend/online/onlinescreens.h"

struct SOnlineListEntry                 // 0x30 bytes
{
    int            id;                  // +0x00
    char           name[0x24];          // +0x04
    int            a;                   // +0x28 (negative: shown with the minus sign)
    int            b;                   // +0x2C
};

class COnlineScreen3AC08C : public CScreen
{
public:
    void Slot0();                       // 0xA4CB0
    void Slot1();                       // 0x20CD0 (the shared empty function)
    bool Activate(int a, bool c);       // 0xA4900 (this, a and c on the stack, ret 0xC)
    void RefreshCounts();               // 0xA5250 (this ESI)

    int               m_04;             // +0x04
    SOnlineListEntry  m_entries[100];   // +0x008
    unsigned short   *m_rows[100];      // +0x12C8 row text buffers
    unsigned short   *m_text;           // +0x1458 text buffer for the selected entry
    struct { unsigned short *text; bool flag; } m_cells[100];   // +0x145C
    unsigned short    m_pos;            // +0x177C
    unsigned short    m_last;           // +0x177E
    int               m_count;          // +0x1780
    int               m_filled;         // +0x1784
    int               m_timer;          // +0x1788
    char              m_state;          // +0x178C
};

// 0xA4BC0: the ListBuddies callback (cdecl; ctx = the screen).
bool OnlineListEntryCb(int id, const char *name, int a, int b, bool last, void *ctx);

#endif
