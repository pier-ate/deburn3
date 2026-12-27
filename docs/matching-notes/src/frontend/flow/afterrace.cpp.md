# Matching notes: src/frontend/flow/afterrace.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0006A130 SENT

FUNCTION: 0x0006a130 ?Func_6A130@C_vt_003AC150@@ (k2s 8 -> MATCH: the player loops count in `value`, the first `out`
declared in the block of its call. Before: h15c 15 -> 8 (driver: PackPeer's real body); left: two stack slots exchanged, 330 climbed forms. h10c: 15 after 150 forms (scopes, pins, the slot loop as an inline).
h5p 27 -> 15: the slot search is the inline FindSlotOf(pl) (numSlots / id registers); the i / out2 slots and the
msg[11] store are left. ~900 more forms (message fill through inlines, i and out2 at other scopes, without the
value / screen pins) stay at 15.)
f10d 61 -> 27: the second arm tests the racer's kind field again (`racer->kind == 1`, a re-read)
instead of the `kind` local: with the local VC knows kind == 0 on the first arm's failure paths and threads
them to the latch; with the re-read it keeps the game's `cmp eax,1` re-test and compares the SENT byte
against AL. That removes (1) below. Left at 27: the player loops' numSlots/id in EDX/ECX (ours ECX/EDX),
i spilled to this's home 0x5c with out2 in 0x1c / value's 0x64 (game i -> 0x64, out2 -> 0x5c in both
loops), and msg[11] stored before Key's vtable load (game after). Tried f10d: AssignRef on the msg[11]
stores (no change), out2 at function scope (46, frame 0x4c).
esc415 186 -> 61: each racer arm carries its own Key/Reset/SENT tail (the game tail-merges
them; one shared tail after the if-chain with `continue` gave net=EBP/this=EDI everywhere, 186).
Left: (1) ours threads the kind-0 arm's has/SENT failures straight to the latch, the game re-tests
kind == 1 (cmp eax,1), so its SENT test compares against AL (kind, known 0) with this in EDX;
(2) the player loops spill i to this's home [esp+0x5c] and out2 to a new 0x1c / value's 0x64 slot,
the game i -> value's 0x64, out2 -> this's 0x5c. Tried esc415: one function-scope `out` for every
Send (199), out2 at function scope (79), arm B's `has` written as the load (80), the same two-tail
form in 0x6A480 (97 -> 161). Older tries: net view class with real vcalls, per-arm second loop,
SENT macro, stand-ins without W4A, plain noinline caller.
Posts the session's peers to the results widgets once each (m_20 + n = the per-player "sent"
byte). value set: the local player's record (g_block73B8A0), else the race's racers followed by
the session's player slots. The sibling 0x6A480 posts to a screen object instead.
The second loop is written out in both arms (the game does not merge them).
matching (k2s): the player loops count in the `value` parameter, whose test is over by then (its slot [esp+0x64]).

## 0x0006A480 __declspec

FUNCTION: 0x0006a480 ?Func_6A480@C_vt_003AC150@@ (h5p 90 -> MATCH: the slot search is the inline FindSlotOf(pl), each racer arm has its own msg / Key / Post / sent tail (the compiler merges them), blk is set before has and kind, the sent byte is compared with `== 0`, no pins on screen and flag. History: f10d 97 -> 90: the second arm re-reads the racer's kind field as in 0x6A130, so the first arm's failures reach the game's `cmp eax,1` re-test instead of the latch; ours then tests the sent byte as `cmp [..],al` where the game has `mov dl,[..]; test dl,dl` (the EAX/ECX/EDX rotation is off from the player loops on: numRacers EAX in the game, EDX ours); the first test re-read instead (90) and both re-read (88, but memory compares) are not kept; AssignRef on msg[11]: no change. esc397 129 -> 97:the racer loop's msg[11] store is one statement after the kind 0 / kind 1 arms (`sent` local; the game tail-merges it at the join). Left: the player loops keep i in ESI (ours EDI) and the slot search n/slot in EBP, id in ECX (ours EAX/ECX/EDX rotated); at each Post the game loads screen's vtable before the msg[12] store; the kind 0 arm's `sent` is EDX in the game (ours EAX). Tried esc397: FindSlotInline (early-return form) for the slot search: 148, 135 with `id` read first (the numSlots bound moves to ESI): reverted)
Posts the peers of the online session to the results screen once each: every player slot that
is ready and not yet sent, and (flag clear) the racers of the race. m_20 + n is the per-player
"sent" byte.

## 0x0006AAC0 C_vt_003AC150::Enter0

FUNCTION: 0x0006aac0 ?Enter0@C_vt_003AC150@@
h10c 17 -> 0: f38l's form (the byte loop of Enter1 / OnMessage, and cases 0 and 2 with an arm each, as Enter1 has
them). Older history (the m_20/m_24 zero stores use ECX (xor ecx,ecx before push esi) and EBX is cleared later (xor ebx,ebx after the slot count load); ours shares one zero in EBX and clears it first, which shifts everything after; case bodies and call set-ups look the same; tried: m_20 = m_24 = 0, stores after the loop; p64: one u64 zero store, a forceinline ClearStepFlags helper (both identical to before). In the game the zero is defined before the esi load (eax still holds g_session, so ECX is picked) and the loop counter takes EAX later; ours defines it after the load; sv1_01 also tried: int i=0 hoist (17), stores before the mode load (33), m_24 first (17), memset 8 bytes and a zeroed 8-byte struct copy (both DO give the game's separate ECX zero, but then the m_20/m_24 stores no longer count toward the EBX zero register: EBX, its push and the push-ecx pad vanish, 103-115); suspect: the zero is a separate web in the game (a value the IL does not see as the literal 0 until late), likely a shared inline helper (same block in OnMessage, Enter1, Func_6AE80); esc222: m_20/m_24 are m_sent[8], and the 8-step byte loop that matched OnMessage/Enter1/Func_6AE80 gives here the game's ECX zero for the two stores but no EBX zero at all (every later 0 an immediate, the push-ecx pad gone: 92); the same with the slot loop/mode load reordered (121), `int zero` for the later zeros (92), returns per case (92); the int stores kept: 17; esc291: the game's `push ecx` has no [esp] use: it is the R7b parity pad that follows the EBX push (push ebx + push esi + ret = 12), so pad and EBX vanish together; the byte loop reproduces the game's first 0x16 bytes exactly but the zero-register heuristic then no longer fires (cmp ecx,ebx -> test ecx,ecx, every later 0 an immediate: 92); the game must count one more zero use somewhere or the 8 byte stores toward EBX; best score 17)
f38l (17, source unchanged): the EBX zero needs FOUR dword zero stores counted before identical arms merge. The
8-step byte loop (Enter1's form, the game's ECX zero) leaves three (`m_mode = 0` in cases 0/2, 3, 4): 92. The byte
loop plus `case 0:` and `case 2:` as two separate arms, each `Activate(); m_mode = 0; break;` (as Enter1 has two
arms for the same cases), scores 0 with no other function of the TU changed (build/agent_f38l/s6aac0_b.py c1).
Not applied: two identical arms are a form the batch policy excludes; coordinator's call. No other fourth store
found: a dead `unsigned __int64 statusMask = 0` (with or without the StatusMaskA/B results assigned) 92, a `bool` /
`int` zero local for the later zeros 92, loop forms (while, do-while, shared counter, slot pointer) 92-100.
Starts the online results step: clears the per-player flags and opens the screen the mode's
replay type calls for (0 and 2: the commit screen; 3, 4 and 5: the status mask screen).

## 0x0006B2D0 C_vt_003AC150::StatusMaskB

FUNCTION: 0x0006b2d0 ?StatusMaskB@C_vt_003AC150@@
(esc343: matches in StatusMaskA's form: one result variable assigned in an if/else-if chain per
case, break, case 0 first; the flag test is the first arm of each chain, not an early return.)
