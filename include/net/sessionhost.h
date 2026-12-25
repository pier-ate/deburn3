// Session host test, inlined in the game modes (0x28310, 0x288A0, 0x2A440), CB3OnlineStage::Stop
// (0x1ADF0) and the front end (0x8AFF0): in a game, its owner; else the host. esc33/esc41 merged
// five static copies into this one.
#ifndef NET_SESSIONHOST_H
#define NET_SESSIONHOST_H

#include "core/inobject.h"
#include "net/netsession_min.h"

#define g_fe_5A375A IN_OBJECT(g_netSession, 0x30dda, bool *)  // 0x005A375A (in a game; cleared when leaving the online lobby)

// The game calls IsGameOwner through the lobby's vtable, so `lobby` is a pointer (a CLobbyClient,
// or the game modes' CLobbyIface view of the same object): a direct call devirtualises. Inlined,
// its two returns are jump-threaded into the caller's test (esc23 'Block layout').
template <class Lobby>
__forceinline bool IsSessionHost(Lobby *lobby)
{
    if (g_fe_5A375A)
        return lobby->IsGameOwner();
    if (g_netSession.m_hostPlayerId == g_netSession.m_localPlayerId)
        return true;
    return false;
}

#endif
