// "LOBBY SELECT", CB3OnlineLobbySelectPage (0xA4900-0xA52F0): the list of up to 100 lobbies in which players meet. The same screen,
// without its list, takes the player to a lobby that is already known. The names here also call a lobby a "room".
#ifndef FRONTEND_ONLINE_LOBBYLIST_H
#define FRONTEND_ONLINE_LOBBYLIST_H

#include "frontend/online/onlinescreens.h"

// A lobby as the server reported it.
struct SOnlineListEntry                 // 0x30 bytes
{
    int            id;                  // +0x00
    char           name[0x24];          // +0x04
    int            players;             // +0x28 shown as "<players> players in room of <limit>"
    int            limit;               // +0x2C
};

class CB3OnlineLobbySelectPage : public CScreen
{
public:
    enum EState
    {
        STATE_LEAVING_GAME,             // 0 the lobby is entered after that
        STATE_LIST,                     // 1
        STATE_ENTERING,                 // 2 a lobby
        STATE_FAILED                    // 3 an error message
    };

    void Update();                       // 0xA4CB0
    void Release();                       // 0x20CD0 (the shared empty function)
    bool Activate(int roomId, bool toFriend);       // 0xA4900 (this and both on the stack, ret 0xC); -1: the list
    void RefreshCounts();               // 0xA5250 (this ESI)

    int               m_roomId;             // +0x04 the lobby that was chosen
    SOnlineListEntry  m_entries[100];   // +0x008
    unsigned short   *m_rows[100];      // +0x12C8 row text buffers
    unsigned short   *m_text;           // +0x1458 the help text: how full the selected lobby is
    struct { unsigned short *text; bool flag; } m_cells[100];   // +0x145C
    unsigned short    m_pos;            // +0x177C the selected entry
    unsigned short    m_last;           // +0x177E the number of entries (used together with m_pos as a CFeListPos)
    int               m_count;          // +0x1780 entries shown
    int               m_filled;         // +0x1784 entries received since the list was last asked for
    int               m_timer;          // +0x1788 frames until the list is asked for again
    char              m_state;          // +0x178C EState
};

// 0xA4BC0: the callback of CLobbyClient::ForAllLobbys (cdecl; ctx = the screen).
bool OnlineListEntryCb(int id, const char *name, int players, int limit, bool last, void *ctx);

#endif
