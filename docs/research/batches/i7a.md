i7a (Opus escalation): AI, audio, scoring
=========================================
STATUS: complete. 1 new MATCH, 4 improved, 0 lost.
Link (score-only relink of score.cpp, vehicleaudio.cpp and ai_014.cpp on build/ltcgfull_i5): 3,878 -> 3,878,
+0x1959A0, "lost" 0x1314D0. physics_002.cpp was not replaced in this relink and is not mine. Most likely a naming
artefact: its annotation in the working tree now names i7p's new parameter order (PartBoxProbe first) while the
snapshot object still has the old one. Inferred from the annotation, not proven; check it at the next full link.

va | insns | status | forms | note
0x1959A0 | 171 | MATCH (25 -> 0; matches in the link too) | ~125 | dead test on the old target's pointer 25 -> 4, frame time read first (MATCH_VOLATILE) 4 -> 0
0x1935F0 | 663 | NONMATCHING 92 -> 41 | ~210 | dead test on the tailgated racer's pointer; reset block written as plain stores
0x192EA0 | 366 | NONMATCHING 42 -> 7 (link 30 -> 7) | ~800 | dead test on the racer store, typed split records, real ai_016 bodies in the harness
0x13DE10 | 449 | NONMATCHING 76 -> 66 | ~430 | the sample rate is added in each arm
0x16D420 | 1174 | NONMATCHING 817 -> 640 | ~280 | see below
0x176290 | - | NONMATCHING 322 | ~310 | 248 / 258 with a dead test on a 16-bit node value, but that leaves real instructions: not used. 320 (slot0 as unsigned) not applied
0x175B10 100, 0x176AF0 97, 0x177B90 37, 0x171E30 72, 0x178E10 44 | | NONMATCHING, unchanged | 62-160 each | dead-test sweep only
0x146530 69, 0x154A70 28, 0x1CC910 17, 0x1CC130 22, 0x16C4B0 52, 0x145F60 32, 0x136610 28, 0x1987A0 26, 0x152400 23,
0x14A710 96, 0x169E80 29, 0x16A3E0 9, 0x175190 17, 0x178630 14, 0x1792F0 9, 0x16EC70 34, 0x198E60 9, 0x1CA9A0 10,
0x1CBE00 6, 0x16AAC0 1 | | NONMATCHING, unchanged | 25-313 each | dead-test sweep only
0x16FCD0 6 | | NONMATCHING | 0 | read, nothing built. Idea: swap the operand order of the MaxF temporaries per loop, with the a-first stores (9 now)
0x13FE10 39, 0x149B30 6 | | NONMATCHING | - | diffs read; the setter idea for 0x13FE10 was NOT tried
0x169540, 0x195DD0 | | not attempted | |

What still differs
- 0x192EA0: scratch register of the last split read (`lea` against the nodes load); ~40 tail forms the same.
- 0x1935F0: our -1 is hoisted into EBX for the whole function; the game loads it into EAX for the two stores at +0x496.
  An 8-byte 0xFF loop gives the game's `or eax,-1` but hoists the zero instead (193). Rest: one `lea` operand order and the
  g_frameTime + timer load order (a volatile read there gives 39; not used).
- 0x13DE10: `mov al,[m]; movsx ecx,al` for the row byte; the 2^-16 constant loaded before IsPlaying.
- 0x16D420: the flags call has its arguments pushed in each walk arm in the game (three push groups, one shared call). Written as
  a call per arm our compiler does not merge them (1023 and up). The other half of the score is frame slots.
- 0x171E30: one copy of the car pointer in AISteerSliding. 0x178E10: c0 / e0 in ESI / EDI swapped, m_racer loaded early.

Harness convention scan (step 1): no wrong `this` register found; remaining rows are the known _RwSoundSetCallback +4 read
(0x151D30, 0x151B70, 0x13DE10). ptrescape / pinprune were done by i4a and were not repeated. foldaudit: g_gameCurrent is split
in 0x1935F0; reading it through g_game.current is worse (92 -> 109).

New rules
1. `X = expr ? expr : 0;` on a pointer (same value, no instruction left) makes a block-local temporary live across blocks and
   changes its register: 0x1959A0 25 -> 4, 0x192EA0 42 -> 24, 0x1935F0 92 -> 51. On a 16-bit value the test is NOT removed (0x176290).
   Sweep tool: build/agent_i7a/dead.py. 25 other functions did not move, so aim it at a pointer read once just before a store.
2. A callee that never reads one of its register parameters (KeyLookup's ECX): link the real body; a pinned stand-in shifts the
   caller's stack slots (0x192EA0 24 -> 7 with rule 3).
3. Read a table through a typed record, not through a pointer local (0x192EA0 link 12 -> 7).
4. A value added in both arms instead of after the join raises its reference count and fixes its slot rank (0x13DE10 76 -> 66).
5. CONV_EXPOSE fails to compile for a variable named `seg` (assembler keyword): rename it. Earlier "seg exposed" results may have
   been compile failures.
6. A 3-object sublink (the function's TU plus its callee TUs from the snapshot) gave 0x192EA0's link score in 1.5 s.

Unsafe forms: none added (no dead temporaries, no uninitialised reads).
MATCH_VOLATILE added, all commented: 0x1959A0 g_frameTime (one read, as in 0x197260); 0x16D420 m_racer in SweepKey (two reads the
game also makes, 0x16D468 / 0x16D47A) and the `map` parameter at A and B. The 0x16D420 ones are in a function that does NOT match:
they buy 177 points of score, not a match; drop them if the volatile policy is only for matches.

Behaviour bugs: none found.
Checks: progress --force and tuscore compare on the 3 TUs (0 lost); switchcheck SAME; constset, storec --sites and annbind 0 rows.

Files changed: src/score/score.cpp, src/audio/vehicleaudio.cpp, src/ai/ai_014.cpp, harness/score/score.keys.cpp (now includes
../../src/ai/ai_016.cpp). score.drv.cpp was tried and restored (a global's definition order did not matter).
Merge items for header owners: none. Symbols rows: none. Split corrections: none.
