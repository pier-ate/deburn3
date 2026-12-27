# Matching notes: src/frontend/screens/C_vt_003AC0A4.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

---- screens_005.cpp until q2x (tools/filemerge.py) ----
Slot 38 of the session's mode object (g_session + 0x1B8) read as a bool; the 38 dummies place it.

## 0x00072A30 Func_72A30

FUNCTION: 0x00072a30 Func_72A30 (matches with the ddc src/driver (esc239: the driver passes &g_screenMgr.m_s0D90 as the game's caller does, and escapes g_feFlag_55927D); earlier notes: esc188 276 -> 161: the Func_CA3A0 stand-in gave this=ECX (game EBX); two locals live across its clobbers now take ESI/EDI and `this` arrives in EBX, which brings back the game's split EBX zero web. Left: register homes after the session test (game `cmp al,bl`, a zero in EBX across the vcall). Earlier note, one attempt only: logic follows the disassembly, but the frame/register homes differ (game and esp,-16 with push ecx, ours and esp,-16 with EBX/EBP pushes and the session test first) and the 16-aligned callee stand-ins/Slot38 vcall are untuned; tried: single compile)
Makes the results screen (g_screenMgr.m_s0D90) current (phase 2), opens the fader and the prompt
widgets, shows the two-line caption for the local result and clears the row queue
(layout: C_vt_003AC0A4.cpp CRowQueue).
Enters the two-player-aware frontend screen: resets fade/state, starts the fader, sets the title text and clears the per-player rows.

## 0x00072FE0 C_vt_003AC0A4::Func_72FE0

b3x: +0xD8 is loaded first (0x72FEB), +0xD4 added: a last sum loads its operands in source order

## 0x00073490 C_vt_003AC0A4::Func_73490

FUNCTION: 0x00073490 ?Func_73490@C_vt_003AC0A4@@QAEX_N@Z
(k3s 35 -> MATCH: `unsigned char a` and the SetRowArg(.., 7) call written in both arms of the split-screen test. VC merges the
two calls after counting their uses, which keeps i in EDX; with one call after the test the byte counter alone is 239, the
two calls with an int counter 25. History of the older drafts: i3s 142 -> 106: the entry number is a byte passed to
inlined row setters with an unsigned char parameter (the game's movzx per use), the mode read before the split-screen
test (~3,000 forms climbed). Left: with `a` itself unsigned the game's `movzx edi,al` appears but every home turns (239-252);
one register row in the first arm, `inc al` one block early. h13d 148 -> 142: the flag byte read through a reference, the maximum as ?: (~790 forms climbed). h10d 168 -> 148: `most` set after the player count, `any` right
before the second loop, the breaker flag read last, a walked flag pointer. h8d 312 -> 168: the player indices picked again in
the split-screen arm (-> 245 alone), PickRow on bytes, the flag bytes in locals, rb in if / else, the first loop
indexed. Left: the game keeps rowKind in EBP and spills players; `most = 0` is stored after players there. w50f 392 -> 312 (338 vs 344 insns; `bool any = false; int most = 0;` declared FIRST in the function (before the splitScreen if/else) gives the game's frame slots [esp+0xf] any / [esp+0x10] most / [esp+0x14] players: declared before loop 2 (353) or before the max loop (327-340) the slots and homes differ, and `bool any; ... any = false;` later is 353 again); `Kind[a + start] = q->splitScreen ? 0xA : 9` is an if/else of two stores (the ternary made setne/add), and idxA/idxB are one if/else assigning both (the ternaries made setne/sete): the second half now has the game's branch shapes; the pointer-walked first loop keeps start in BL as the game. Tried w50f: start declared first (404), most declared first (366), `m` read at each PickRow call (370), the first loop indexed (388, zero register ebx hoisted), `char any`. Still: the game keeps players in EAX (spilled to [esp+0x14], most [esp+0x10]), rowKind in EBP, any in [esp+0xf] and start in EBX through loop 2; ours has players EDX, rowKind EAX, start in BL plus a spill copy at [esp+0xf], `most = 0` through a zero register (the game stores the immediate) and any in DL. Earlier note: the game keeps rowKind in EBP and spills players/most/any, with start in EBX after the first loop; ours keeps players in EBX, spills rowKind and start, and emits cmovg for the max; the logic, branch shapes and constants agree; tried: players/rowKind as setne vs if/else, start declared first vs after the max loop, == 2 compare in PickRow)
Queues the takedown rows (flags 1/2/4 of each player's racer, swapped when `flag`), then the rows
that name the winning combinations (kinds 0xB, 3, 0xC, 0xD).

## 0x000739F0 C_vt_003AC0A4::Func_739F0

FUNCTION: 0x000739f0
esc294: the three-way choice is written as three arms that each store Arg and Value; cl
tail-merges the stores into one block with the value in ECX (`mov ecx,8; jg; mov ecx,9` after
the shared compare). One `v` variable assigned in the arms hoisted `mov 8` above the jne (19).
