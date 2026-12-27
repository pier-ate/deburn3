# Matching notes: src/eaonline/lobbysession.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

LobbyApi* come from eaonline/lobbyapi.h (ea10e); LobbySessionT::pApi is untyped, SESSION_API casts it

## 0x0021B7D0 LobbySessionTransition

FUNCTION: 0x0021B7D0 _LobbySessionTransition (ea18e: the search sets a found flag (a `goto found` matches too):
the game leaves the loop straight to the epilogue; with `if (i >= 3) return;` after a break ours re-tests i)
