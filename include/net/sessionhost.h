// Whether this console is in charge of the session: in the online menus the owner of the lobby's game, during an event the
// host. Used by the game modes (0x28310, 0x288A0, 0x2A440), CB3OnlineStage::Release (0x1ADF0) and the menus (0x8AFF0).
#ifndef NET_SESSIONHOST_H
#define NET_SESSIONHOST_H

#include "core/inobject.h"
#include "net/netsession_min.h"

#define g_onlineMenus IN_OBJECT(g_netSession, 0x30dda, bool *)  // 0x005A375A in the online menus; false during an online event and offline

// `lobby` must stay a pointer (a CLobbyClient, or the game modes' CLobbyIface view of the same object), so that IsGameOwner is
// called through the virtual table; the two returns must stay.
template <class Lobby>
__forceinline bool IsSessionHost(Lobby *lobby)
{
    if (g_onlineMenus)
        return lobby->IsGameOwner();
    if (g_netSession.m_hostPlayerId == g_netSession.m_localPlayerId)
        return true;
    return false;
}

#endif
