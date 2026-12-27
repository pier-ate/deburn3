# Matching notes: src/cg1/online/C_vt_003AC6F8.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The EA lobby client's own file (config/tu_split.csv tu 534, 0x1B8DE0-0x1BD0A0, .CRT$XCU segment
507; vtable 0x3AC6F8, include/cg1/lobbyclient.h). Wave 4 decompiled the memory hooks, the small
virtual slots and the callbacks; the request/response machinery (0x1B8DE0-0x1B9050,
0x1B9230-0x1BA9xx, 0x1BC090-0x1BC710) is not attempted yet. The error switch 0x1BCA20 is at the end (esc95).

`#include "eaonline/onlinemessage.h"`
LobbySessionMessages 0x36F228 (q27x)

## 0x001BA620 CLobbyClient::SendSpam

`LobbySessionSend(m_session, id, g_lobbyRecord, LobbyLoginCallback, this);`
b3x: 0x1BA679 pushes 0x1BA500, the login callback

## 0x001BA970 CLobbyClient::OpenSession

`m_session = LobbySessionCreate(m_lobby, (const char *)LobbySessionMessages);`
q27x: until then "\x01", the table's first word read as a string

## 0x001BB690 CLobbyClient::Vfn16

One player of a game seen from the start of the game: a row of the player table with the table's offset in front (n12x; the game's row pointer in 0x1BB6B0
is game + i * 0x64, without the table's 0x1C0).

## 0x001BB6B0 CLobbyClient::QueryPlayers

FUNCTION: 0x001bb6b0 (n12x 31 -> MATCH, plain C++. "No game" calls GetRequestStatus() and returns on its own: that call's scratch register (EAX) is the ring step
n9x looked for in front of the first loop; the block is merged with the function's last one only after the registers are given out, so it leaves no instruction. The search
leaves its two loops by `break` and the result is tested behind them; with `goto found` the "not found" call comes after the second report loop in the ring (74 in the
plain compile). The row's id is tested through the table, the row pointer is made after it. docs/research/ltcg-matching.md "n12x"; older forms (31 to 194): docs/research/batches/n12x.md)
Slot 19: reports the players of game `id` to `cb` (the callback of ListPlayers). While connected
that is our own game, otherwise the game with that id in the request's or the buddy's list.

## 0x001BBAE0 CLobbyClient::PopMessage

FUNCTION: 0x001bbae0 (i4s 14 -> MATCH: the queue starts at 0x49F148 and is indexed [count - 1], the count in a local. History: f38w: inline helpers for the row (LobbyMsgTop() / LobbyMsgAt(n) / a Get(n, text, size) setter: 14, same; a Pop() helper or a post-decrement index 27-28); regalloc: game builds the pointer with lea edx,[ecx+base] then loads text into ECX, ours loads text into EDX first and adds base to ECX; store order now = game; tried: n local, msg local, count-- forms, <<7/*0x80/&[0][off] indexing, struct row, store orders, if-wrapping; w54d: idx local, post-decrement index, char* arithmetic (14, same), pointer-to-row, msg local before the count store (28), != 0 block (36), and the data defined in a non-/GL harness object (lea/add form unchanged); suspect: g_lobbyMsgCount unescaped in the harness (escaping it costs 0x1B9480); best score 14)

## 0x001BCA20 LobbyTranslateError

FUNCTION: 0x001bca20
The result is read back through a reference to the local (esc95). It compiles away, but LTCG's mod/ref summary
is taken before that, so callers see a function that reads memory and writes none, as in the game:
LobbyGameCallback 0x1BAF10 keeps its m_failed/m_busy stores after the call, LobbyNewCallback 0x1BC310 keeps
m_46C+'new0' in EDX across it. A plain `return status;` is memory-free and lets 0x1BAF10 hoist the stores;
a write through a pointer makes 0x1BC310 recompute the sum.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`LobbyApiRoomT g_lobbyPlayInfo;`
0x0049F550 (p8x: 0x4E0 bytes, was char[292] and four parts)

---- online_007.cpp before the merge (tools/filemerge.py) ----
External linkage (not static) so that the final link's /ORDER can place them (LNK4037); same code either way.

## 0x001BDE00 BuddyStateCallback

`case 1: error = 0;    break;`
(q32x) 1 and 2 have codes of their own: the table leads past the default's two tests (0x1BDE2D, 0x1BDE60)
