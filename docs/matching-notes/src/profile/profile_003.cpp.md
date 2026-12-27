# Matching notes: src/profile/profile_003.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000219C0 CInput::ReleasePlayer

FUNCTION: 0x000219c0 (h5p 19 -> MATCH: every use indexes by the byte parameter itself, also in the inlined SendRumble;
SendRumble(int) makes a second copy of it. History: w21a: twins 0x21B40/0x21920 (the same inlined SendRumble) show no new shape; pad-pointer walk `pad = &padOfPlayer[p]; pad[2] = 0; pad[0] = player;` (ReleasePlayers' form) reads player late: convention loses BL (22, stack param); esc582: 19; any read of `player` after the calls (final store, SendRumble(player))
moves player to the stack (`mov al,[esp+4]`, ret 4: 69-75) although the game keeps it in BL to the end; esc304: stop[p] stored before SendRumble gives the game's store order, 23 -> 19; player is in BL now; left: the game keeps BL (player) and the index in EBP (push ebp), ours reuses EBX for the index; reading `player` again at the end (padOfPlayer[p] = player, or every index by player) homes it on the stack (69/75); the driver with the game's two constant `bl=1` sites changes nothing; earlier: the original keeps player in BL (ret, caller-pop) and the index in EBP, and stores stop[] before the UpdateRumble call; tried: index local before/after SendRumble, stop/m_b3b/padOfPlayer by player vs index, inline SendRumble, unsigned index; suspect: the byte param's single read at entry homes it on the stack (R2); best score 23)

## 0x00021A50 CInput::Poll

FUNCTION: 0x00021a50
esc386: harness PollDevices is the real body (this on the stack), dp read once, own down-counter n,
re-read state tests (111 -> 6). esc388: explicit pointer walks p/a/d incremented in the source in the
game's order (a, d, p) and initialised in its order (p, a, d): MATCH. An index form leaves the
strength-reduced pointers' increment order to the compiler (reverse of first use), 8 orders stayed at 6.
Opens newly inserted controllers and closes removed ones, then runs the per-frame update.
