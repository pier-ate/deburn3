# Matching notes: include/net/netsession_min.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(q35x) The object has at least 0x30E28 bytes. It was declared up to here, and netsession.cpp's writes to the fields below (Init, Func_FC9F0,
Func_FDAC0, NetPollLobbyPeer) went into whatever the linker put behind g_netSession.

`CNetSession();`
0x0FC3D0 (this=EBX; p425_net; dp1: until then Func_FC3D0): the link's, the lobby's and the players' (vtables of the link, lobby and 8 player records)

0x0045B9C0 g_pal50Hz is declared in input/options.h.
Session events go to the front-end menu flow's current state: the game reads g_menuFlow.m_current
(0x00567174) and g_menuFlow.m_context (0x00567178) and calls the state's OnMessage(kind, context, code,
value) (esc132; were the separate globals g_netEventSink / g_netEventArg, class CNetEventSink).
