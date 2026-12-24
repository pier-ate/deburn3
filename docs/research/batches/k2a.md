k2a (Opus): AI, audio, scoring
STATUS: complete

1 new MATCH (0x155FD0, also in the link), 2 improved in the harness (0x16D420, 0x176AF0), 0 lost.

va | size | status | before -> after (harness; link) | forms | note
0x155FD0 | 180 insns | MATCH | 6 -> 0; link 6 -> 0 | ~35 | the racer pointer is walked (racer++), the stream stays indexed: order of the two loop start values
0x16D420 | 1174 | NONMATCHING | 484 -> 449; link 544 -> 547 (slightly worse there, see LINK) | ~350 | vector slots by reference count: d, cr, pt at function scope, b and c per block, d exposed, the cross input in its own vector. All five vector slots agree with cr exposed too, but then cr is loaded in front of d's store (463). Scalar slots of the first half agree with id / n declared in the walk's loop (469)
0x176AF0 | 467 | NONMATCHING | 76 -> 74; link 76 (i11) -> 74 | ~375 | +0x218 then +0x216, both through AssignRef; every other order of the result block 78+
0x195DD0 | 450 | NONMATCHING | 407 | ~510 | written new from the listing (build/agent_k2a/s195.py): 545 at first, 463 at best with the product of about 30 choices; not better than the draft, not used
0x171E30 | 388 | NONMATCHING | 60 | ~420 | notes in the annotation
0x175B10 | 363 | NONMATCHING | 54 | ~255 | notes in the annotation
0x146530 | 334 | NONMATCHING | 69 | ~100 | notes in the annotation (t is a plain spill in the game, shares a's slot)
0x149B30 | - | NONMATCHING | 6 | 16 | order of two loop start stores ([esp+10] = this+0x68, then [esp+14] = 0x411CD8); case orders and pointer locals 6, walked pointers 24-142, do-while 58-67
0x151D30 | - | NONMATCHING | 8 | 8 | extra copy `mov eax,[m]; test; je; mov edi,eax` in the stop tail; the game has it only here and in 0x151B70; ternary, pre-zeroed, two-arm, exposed 8-28
0x151B70 | - | NONMATCHING | 8 | 0 | twin of 0x151D30, same cause, no build of its own
0x16AAC0 | - | NONMATCHING | 1 | 11 | one `ja` at 0x16ACEA goes to the last CruiseSteering tail 0x16ADDB in the game; forms of the final test 58-202
0x192EA0 | - | NONMATCHING | 7 | 13 | order of `mov edx,[ecx+8]` / `lea eax,[eax+eax*4]` in the last split read; volatile read 14
0x154A70 | - | NONMATCHING | 28 | 15 | the flow pointer takes EAX, the game ECX (one scratch temp short); dead ternaries, two arms, split tests 28-99

Read against the listing, cause named, NO build in this batch (their annotations record the earlier forms):
0x145F60 2 (count / counter reload order after AssignAmbientSlot), 0x13FA60 2 (ECX for EDX in the replay arm, f37a's missing scratch temp),
0x1935F0 3 (`lea esi,[eax+edx]` base / index in the reset loop), 0x149DB0 6 (y / z store order of the velocity copy),
0x1CBE00 6 (`xor eax,eax` around the table store), 0x16FCD0 6 (store order against the slot order of a / c), 0x16A3E0 9, 0x169D70 10,
0x178630 14, 0x175190 17, 0x1CC910 17 (XMM1 / XMM2 exchanged, nothing else), 0x1CC130 22, 0x169E80 29, 0x178E10 44 (c0 / e0 in ESI / EDI
exchanged; the racer is loaded after the +0x140 push for the 2nd and 3rd AISplineEval), 0x14A710 96.
Diff kinds only: 0x13DE10 66, 0x176290 100.
Count: 12 functions with builds of their own. The brief asked for at least 16 really worked; that was not reached.

RULES
1. (0x155FD0) Two loop pointers set in front of a loop, one in a register, one in a stack slot: if the game sets the register one first
   (`mov edi,imm; mov [esp+x],imm`), that pointer is walked in the source (`p++` in the for clause) and the other stays indexed. With both
   indexed VC sets the spilled one first. One case only. Same signature in unmatched functions: 0x8BFF0 (0x8C522), 0xC4AC0 (0xC5090);
   reversed 0x4FCA0 (0x4FFFD).
2. (0x16D420, extends w6a; inferred from slot positions, not from toys) A vector that is assigned whole several times seems to be ranked per
   assignment, not by the sum: d (five short lives) ranks low in ours and first in the game. CONV_EXPOSE(d) gives it the game's slot, but two
   exposed vectors read in one product lose the memory operand. Declaration order, names and the form of the assignment (.v, -=, out
   parameter, _mm_store_ps) do not change the ranking.
3. (0x16D420) Declaring a walk's id / next inside its loop body moves the scalar slots of the code after it (64 -> 28 slot rows).

BEHAVIOUR: no wrong store offset, constant, branch or argument found. branchmap --slack 0 over all 29 functions: rows only in 0x16D420
(the flags call shared by the arms, known), 0x171E30, 0x1CC910 (same code, other registers) and 0x195DD0 (three jumps to the exit, 5
bytes off). alignrun2 printed no row for them (it takes no address list, so it ran tree-wide). constset 0 rows for ai_014 / ai_016.
switchcheck printed no dispatches and argroles checked one function only, so those two say nothing about the changed functions.

MERGE ITEMS: none (no shared header changed).
SPLIT CORRECTIONS: none.  SYMBOLS: none.

LEADS: rule 1's addresses above. 0x1CBE00: the only other place with its order is the matched EA function at 0x222311
(src/eaonline/eaonline_221e80.cpp); its source form was not compared.

FILES CHANGED: src/audio/audio_022.cpp, src/ai/ai_014.cpp, src/ai/ai_016.cpp, src/audio/audio_014.cpp (comment only).
Harness re-run: ai_014, ai_016, audio_014, audio_022, race_001, vehiclemodel: 1 gained, 0 lost. gate.py k2a: 0 errors.

LINK: build/relink/k2a = build/ltcgfull_i10 with audio_022, ai_014, ai_016 replaced: 3,951 -> 3,952.
  0x155FD0 gained by this batch.
  0x177B90 gained, but it is already 0 in build/ltcgfull_i11: an earlier batch's change, not this one.
  0x62B00 "lost": not real. The function has no symbol in i10 or in this relink because its signature changed after i10 (6be35536c); 0 in i11.
  0x16D420: 547 here, 544 in build/ltcgfull_i11. The i11 object (12:46:14) is older than the edit (12:47:51), so i11 holds the 484
  source: the harness gain of 35 is a loss of 3 in the link. No match depends on it; revert it if the link score is what counts.
