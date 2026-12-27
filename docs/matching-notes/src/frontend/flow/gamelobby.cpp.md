# Matching notes: src/frontend/flow/gamelobby.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

The online race block 0x463B0C-0x463BCF as the game addresses it: the player count, then one CgsID
(two ints) and one race argument per player. The game treats it as one object: HandleResult
(0x6DAC0) reloads the player count after every per-player store. A view of a part of g_eventRequest
(+0x1C: NumPlayers, m_cars at +0x80, m_colours at +0xC0; o4x).

A 64-bit id from its two halves (stored apart in the lobby records). The union form matters: a shift / or composes
the value in registers, dword stores into the target schedule differently (0x6D100 22 -> 0).

## 0x0006D4C0 C_vt_003AC1E4::OnMessage

FUNCTION: 0x0006d4c0 ?OnMessage@C_vt_003AC1E4@@ (k2s 79 -> MATCH: the joined-game block written in each of its three
arms, both ids through JoinId, the name by value. h15c: 79, about 1,000 climbed forms (with both arms storing +0x13A8
before m_done the arms merge as in the game, but the scratch registers rotate from +0x27F: 114); h12c: 80 holds, 366 climbed forms; h11c 122 -> 80: `prev` is the CState pointer, its id read at each
compare (the game's `cmp [esi+8]`); both g_tourEvent words stored before Open; the 64-bit id tested as `!= 0`. Left: ApplyResult's
this in ECX (game EDX), EAX / ECX / EDX rotations, Joined's split load/or/store. esc420 193 -> 122: the c==2 arm ends in its own `return;` (143 -> 122: the game keeps the c==0 copy of Show(0x44F) and jumps back from c==2; without the return both arms are one block placed at c==2);case 5 calls RejoinResult, a second function with JoinResult's body (the game keeps the case 4 and 5 blocks apart; the linker folded the callees) 193 -> 156; the Joined block's m_done/0x13A8 stores written in the other order so it no longer merges whole with the first arm 156 -> 143 (the game cross-jumps only the tail from the 0x13A8 store; ours now keeps two full copies; either block reordered scores the same). Left: the game's Joined does load/or/store around the push where ours does `or [mem],1`; prev in ESI vs EAX in the kState compares; ApplyResult's this in ECX (game EDX; it is NONMATCHING in this TU). Tried for the c chain: goto into the c==0 arm (same), switch (jump table, worse). Before:
frame (and esp,-8, sub esp,0x1dc) and dispatch match; the game merges the c==2 Show(0x44F) into the c==0 block (je back), ours keeps a second copy; the lobby-record stores/loads schedule differs around GetGameParams (game: push before mov ecx; or [mem],1 directly in the first arm), all stand-in conventions read the same; tried: CONV_ALIGN_NEED, text[92]->[100] (frame size), CgsID without 64-bit compose, unsigned char info bytes)
Message handler of the online lobby-flow state: msg 5 forwards a screen result (b) to the handler of
the sub-state in the byte at +0x18 (CLobbyFlowState); msg 3 (enter) opens the lobby screen for the
game that was joined (or re-shows its car pick) and logs the buddy client in; msg 4 (update) opens it
once the lobby game turns system-owned.

the pair 0x463B70 / 74, through the block's one name here and below (esc696)

## 0x0006D9C0 CLobbyFlowState::ApplyHostResult

FUNCTION: 0x0006d9c0 ?ApplyHostResult@CLobbyFlowState@@
esc168: the three staged copies are written b70, b74, tourRaceArgs: c2 emits the last of the three
independent global copies first (written tourRaceArgs first, the game's order came out b74, tour, b70:
score 12, address mapping only). esc158: push ebx at entry (Open stand-in ALIGN_NEED: the game's frame
is aligned) and a plain `SLobbyGameInfo info` (frame 0x40).
Applies a hosted-lobby request's result: 0..2 takes the staged settings, 3 reads the game parameters;
both then open the lobby screen.

## 0x0006DAC0 CLobbyFlowState::HandleResult

FUNCTION: 0x0006dac0 ?HandleResult@CLobbyFlowState@@
(esc84: standalone `info` then `bool found` gives the game's frame. esc88: the per-player stores go
through the SLobbyRaceBlock view of 0x463B0C, so the loop bound reloads the count after each store.)
Acts on a result code of the lobby screen (this=EAX, result=ECX): 0..2 collects the lobby's players
into the tour tables and leaves the lobby, the rest open the next screen or state.

esc696: every access of the block goes through the one g_lobbyRace view (m_ids[0] = g_fe_463B70/74,
m_raceArgs = g_tourRaceArgs): two names for one game object in one function are two objects in the
whole-program link (esc694 rule 2).

BEHAVIOUR FIX (b2x): the page's game record is at +0x12E0 (0x6DCAC passes 0x55DE80), not +0x1270

## 0x0006DD70 CLobbyFlowState::ApplyResult

FUNCTION: 0x0006dd70 (h15c 21 -> 0: both ids through JoinId, which also moves `this` to EDX. Before: this arrives in ECX not EDX, so the m_done store is scheduled before the GetGameParams arg setup and push ebx is shrink-wrapped; tried: swapped params, dummy param, member, store order, asm clobber stand-in, > 2 / == 3 order, sv59_08: no copy local, lobby/params pointer locals (28), extra folded scr param (67); suspect: something live in ECX across the m_done store in the original arm 3; best score 28; esc298 at 21: removing the driver's extra direct g_state.ApplyResult call (the game has one site, in 0x6D4C0) changes nothing; m_done stored after GetGameParams (39))
Applies a lobby request's result: 0..2 copies the tour settings, 3 reads the game parameters.

## 0x0006DE50 CLobbyFlowState::ShowLobbyCar

FUNCTION: 0x0006de50 ?ShowLobbyCar@CLobbyFlowState@@
h11c 217 -> 0. Driver: the GetGameInfo stand-in kept its `out` pointer (CONV_STACK(out)), which the real body does not, so
info.m_mode got a second home; OpenCarShow takes all ten arguments on the stack. Source: one `lobby` pointer, info.m_mode read
at each use, the car lookup whole in each arm, the 64-bit id tested in the argument itself.
Picks the vehicle class the lobby game uses (the host's, or ours) and opens the car-show screen on it.
