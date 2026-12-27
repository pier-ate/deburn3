# Matching notes: src/eaonline/lobbyapi.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

EA online SDK: LobbyApi core (create, send, update) (.text 0x215A30-0x219020, config/tu_split_eaonline.csv ea5).
Non-/GL C compiled as C++ with C linkage (tools/srcsets.py). ea2b: the cdecl entry points that do not depend on
the register-convention statics of 0x217360.

(p4x) .data 0x3C5DA8: the server's refusal codes, each with a zero. Nothing in the game reads the table (public, or the
compiler would drop it), so which file of 0x2147A0-0x21C3E0 holds it is open: none of the others has initialised data.

---- static helpers: register conventions of their own (ea3e) ----

## 0x00216D50 LobbyApiOnce

FUNCTION: 0x00216D50 _LobbyApiOnce (ea18e: the record set-up is its own `if (pOnce != 0)` block and the failure
test a second if: the game pops the memset's EDI at the end of that block, before the handler call)

## 0x00216F50 LobbyApiConnect

FUNCTION: 0x00216F50 _LobbyApiConnect (ea18e: the game's flush loop tests the list twice per pass (bottom `jne`
back to an aligned head that reloads and tests it again): a do-while around `p = head; if (head != 0) {..}`; the
inner test reads the member, not p (29 -> 10 -> MATCH, the last step found by the permuter))

## 0x00217360 LobbyApiUpdate

FUNCTION: 0x00217360 _LobbyApiUpdate (ea18e: the 'snap' test is a flag local, `bSnap = (..); if (bSnap)`; with
the plain `if (a && --n == 0 && b)` the '+rom' strcpy far below came out `[ecx+edi]` for the game's `[edi+ecx]`)
The lobby's message pump (docs/research/game-architecture.md "EA online SDK"): connection state machine
('init' -> 'rdir' redirector -> 'conn' lobby server -> 'skey' -> 'idle'), timeouts and the server clock, then
every queued ProtoAries packet: matched to the oldest pending request, offered to the handlers, then decoded by
kind into the api record and the list slots.

one flat `&&` chain (ea10e): the nested form hoists the `push pRank` both arms share
