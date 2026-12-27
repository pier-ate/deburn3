# Matching notes: include/cg1/lobbyclient.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The 53 slots of vtable 0x3AC6F8, in order, bodies in C_vt_003AC6F8.cpp (q28x: slots 1, 2, 4, 7, 8, 10, 12-14, 18, 19, 28, 37-39, 42,
44-48 and 50 were VfnNN placeholders without a body next to a plain member with the real one, so CNetSession's per-frame poll through
slot 2 did nothing in a linked game). Calls on `g_netSession.m_lobby` itself are direct, as in the game; through a `CLobbyClient *`
they go through the table unless they are written `lobby->CLobbyClient::F()`.

`void SendSpam(bool agreed, bool accepted);`
0x1BA620 (this=ESI, agreed=EDX, accepted=ECX; esc122: declared in the SPAM flag order, the only call site sets ECX up first)

`extern struct LobbyApiRoomT g_lobbyPlayInfo;`
0x49F550 (p8x) the record of the game being played (eaonline/lobbyroom.h, 0x4E0 bytes)

`extern char g_lobbyMessages[8][0x80];`
0x49F148 (i4s: the real start of the queue, 8 texts up to g_lobbyRecord 0x49F548)
