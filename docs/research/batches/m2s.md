m2s (Opus): slot differences, tree-wide table; edits in AI, audio, world, traffic, game modes, race, profile, track, assets, app
STATUS: finished (every file compiles). RESULT: 0 new MATCH, 1 improved and applied (0x175B10 54 -> 42, link 54 -> 42), 0 lost.

TOOL (scratch, build/agent_m2s/slotmap.py; no compile, ~2 min tree-wide, `--va 0x.. --detail tu.cpp` for one function)
Aligns the game's and our last harness listing, tracks the push depth and pairs every [esp+X]: game slot -> our slot(s) with the
instruction range of each part. slotscan.py finds 20 functions; this finds 45 with at least 20 % slot rows.
Slots below are relative to the frame bottom (push depth removed): S+4*n = the [esp+X] in the listing after n callee-saved pushes.

A. SLOT TABLE (all unmatched functions with >= 20 % slot rows; score at 2026-12-24, others' folders may have moved since)
va | score | slot rows / all | frame game/ours | class | what differs (game slot -> ours, [instruction range]) and the lead
GROW: the game's frame is larger by whole vectors (rule 33: one block / helper vector belongs to the function)
0xB6F90 DrawTallySprite | 217 | 51/138 | C4/B4 | GROW 0x10 | one vector (or two CVec2) too few; game 0x4C and 0x34 are two slots, ours one (0x34/0x4C trade at 188..414); 0x1D/0x1E: the two bools have the reverse reference count
0xDB4E0 SatNav | 237 | 151/205 | 74/54 | GROW 0x20 | ours packs game 0x3C and 0x40 (36 and 40 uses) into 0x4C / 0x50 from 154 on: two pairs of CVec2 that must be function scope; 0x14 -> 0x4C only at 244
0xC6720 Globe::Slot0 | 395 | 110/293 | 54/44 | GROW 0x10 | game 0x1C and 0x24 (41 and 47 uses) stay apart, ours shares: 0x24 -> 0x14 at 215, 0x34 at 524, 837; game 0x34..0x40 (4 floats, 200..203, one vector) is 0x24..0x30 in ours = that vector shares there
SHRINK: ours is larger (one variable of ours must share: rule 35)
0x5C380 StrikeSpriteDraw | 124 | 82/92 | 154/164 | SHRINK 0x10 | the per-quad CVec2 origins 0x50 0x60 0x70 0x80 lie in neighbouring slots in the game, in ours at 0x78 0x58 0x88 0x98 with holes; game 0x68 is two slots in ours (0x74 at 179, 0x78 at 338)
0x12B390 | 337 | 198/244 | 294/2A4 | SHRINK 0x10 | game 0x1C and 0x20/0x24/0x28 each are two slots in ours (249 against 467; 199/514; 210/507; 171/542): three float triples reused by a later block (m1p has this)
PERM: same frame, slots exchanged one to one, nothing else (reference count or web order; w6a)
0x2C640 | 4 | 4/5 | 154/154 | PERM | 0x14C <-> 0x150, two floats spilled side by side at 446..450 (the two scale temporaries of the last ribbon); 13 more forms: see C
0x149DB0 | 6 | 4/6 | 4C/4C | PERM | 0x40 <-> 0x44 is only the y / z store order of one vector copy, not a frame difference (0x10 / 0x14 the same)
0x41480 FeViewPassA | 9 | 9/9 | 2D8/2D8 | PERM | 0x24 (n5, 41..295) <-> 0x28 (n4, 30..283): in the game the value with more uses is LOWER, in ours higher; ours' o1 needs one more reference or x1 one less
0x367C0 DrawLightTrails | 12 | 12/12 | 204/204 | PERM | 0x64 (n6) <-> 0x70 (n4, a packed colour, its byte 2 read at 519 and 1109): same sign as 0x41480, the 6-use value is lower in the game
0x4D310 MessagesUpdate | 16 | 4/8 | B4/B4 | PERM | 0x4 <-> 0x8, stored at 73 / 74 and read at 267 / 268; both n3: the tie goes to the earlier LAST read
0x1834E0 FxBurst | 46 | 24/32 | 144/144 | PERM | cycles 0x44<->0x54, 0x64->0x74->0x84->0x64, 0x94<->0xB4, 0xA4<->0xC4, 0xF4->0x114->0x104: one more read of the vectors of the lower slots; 0x0C -> 0x40 at 306 is a share
0x175B10 UpdateTarget | 54 | 12/32 | 34/34 | PERM | 0x0 (n8, 120..177) <-> 0x4 (n6, 22..166): dseg / next of the walk; the game has the 8-use one lower
0x115130 | 88 | 68/76 | 114/114 | PERM | 0x0C <-> 0x1C (n28 / n18: whole vectors), 0x20 / 0x24 with them; 0x3C 0x40 0x44 -> 0x40 0x44 0x3C (a rotation of three scalars)
0x41EC0 FeViewPassB | 79 | 71/73 | 2EC/2EC | PERM | all named scalars are 0xC higher in ours: 0x18->0x20, 0x20->0x14, 0x3C->0x30, 0x40->0x34, 0x4C->0x40: three neighbours that ours ranks last; try the tap offsets as one array (l1b's form for the twin 0x41480, 31 -> 9)
0x10AC20 CollideHulls | 36 | 36/38 | FF8/FF8 | PERM | frame through a register (ebp-); not mapped here, see m1w / m1p leads
0x123FD0 | 345 | 133/276 | 2E4/2E4 | PERM | the scalars from 0x14 to 0x30 are one step (8) lower in ours: one 4-byte + one bool slot more in front in the game (0x8 and 0xF -> 0x0 and 0x7)
0x18F060 DrawTagSprite | 389 | 78/262 | 1B4/1B4 | PERM | 0x14..0x20 are 8 lower in ours (0xC and 0x10 land in 0x1C / 0x20), the byte slots 1/2/3 rotated
0x32020 BuildEffectDome | 107 | 23/70 | ABC/ABC | PERM | every spilled scalar one place on; 16 register rows first
0x4A740 | 329 | 44/203 | 1A4/1A4 | PERM | not a pure slot problem (48 missing / extra rows)
GSHARE: one game slot serves two places that are two slots in ours (rules 33 / 35)
0xED530 DrawFeIconRow | 4 | 4/4 | 24/24 | GSHARE | game 0x04 / 0x08 at 16..23 is `s`, ours 0x14 / 0x18: a hole of 8 bytes on the other side of `at` (alignment, not a share); see C
0x54700 Refresh | 13 | 13/13 | 28/28 | PERM | bool 0x3 -> 0x7, extra 0x4 -> 0x8, row 0x8 -> 0x18: ours keeps its 4-byte hole at the bottom; row must fill it (row is the last placed: it needs fewer references than `special` and `extra`, or a type of 4 bytes with no hole = pos not 8-aligned in front of it)
0xB1EA0 | 14 | 4/10 | 44/44 | GSHARE | 0x8 <-> 0x10 only at 281..293 (last use of two loop spills); the first five uses agree
0xA4220 OnlineArrowsDraw | 18 | 12/14 | F4/F4 | GSHARE | temporaries at 150..166 rotate through 0x14/0x18, 0x24/0x28 against 0x1C/0x20: three CVec2 temporaries of one call built in another order
0xB53F0 DrawFeBar | 33 | 14/19 | BC/BC | PERM | bytes 0..3 (inner) in 0x0C and its product in 0x5C; ours has inner / outer and ci / co exchanged: the game multiplies inner first; see C
0x4E450 HudDrawPopupBar | 35 | 12/20 | 114/114 | GSHARE | from 173 to 194 four CVec2 are 8 higher in ours (0x1C 0x2C 0x38 0x3C 0x94): one CVec2 variable too many alive there, reuse the first one of the function
0x461C0 DrawScreenBlur | 59 | 22/46 | 184/184 | GSHARE | game 0x94 is two of ours (27 and 346..728), 0x98 -> 0x94, 0x9C 0xA4 0xA0 -> 0xA8 0xA0 0xA4...: the value stored at 27 and the later one are ONE variable
0x146530 AmbientSlotUpdate | 64 | 32/48 | A4/A4 | GSHARE | see B
0x118410 | 116 | 30/78 | 124/124 | GSHARE | 0x24 0x34 trade three times (360..369, 371..430, 434..562); game 0x94 -> 0x34 at 546..560: one scalar variable is reused at the end
0x112E70 | 119 | 27/93 | 2B4/2B4 | GSHARE | 0x40 is 0x20 until 360 and 0x1C at 386; 0x58..0x6C one 16-byte place on
0x459C0 BlurSetup | 114 | 43/99 | C8/C8 | GSHARE | 0x18 / 0x28 / 0x0 / 0x4 / 0x8 each two or three of ours: scalars reused per arm
0x1C59A0 DrawFeCameraSprite | 119 | 56/82 | 74/74 | GSHARE | everything 0x10 higher from 57 to 232: one 16-byte local of ours is placed below that lies above in the game
0xD8530 | 40 | - | 58/58 | - | m2c / m1x fixed the slots (155 -> 40)
0xF9CE0 DrawFeTextSprite | 262 | 36/161 | 94/94 | GSHARE | 0x14/0x18 and 0x24/0x28 trade at 65..87 (two CVec2 temporaries)
0x5B670 PromptDrawB | 291 | 137/204 | 134/134 | OSHARE | the pair 0x8/0xC moves: game 0x10..0x24 -> ours 0x8..0x1C, 0x8/0xC -> 0x20/0x24: one CVec2 whose reference count is too low in ours; 0x50 -> 0x60, 0x60 -> 0x70
0x11C7C0 | 599 | 100/369 | 124/124 | GSHARE | the tail block 467..505 uses the low vector 0x14..0x20 in the game, a slot of its own (0x54..0x60) in ours
0x11D460 | 602 | 152/461 | 2F4/2F4 | GSHARE | two bytes 0xE / 0xF -> 0xB / 0xA; 0x64 is two of ours (0x94 until 285, 0x84 from 385)
0xF31E0 | 1391 | 510/859 | 374/374 | PERM | scalars only
0x16D420 AIAddSweptBox | 449 | 64/282 | 64/64 | GSHARE | see B
0x125E20 | 141 | 37/87 | 1E8/1E8 | PERM | see B
Slot rows that are no frame problem: 0xFAE00 54 (4 rows, order of pushes).
Of the brief's candidates these have NO slot problem: 0x13FE10, 0x145F60 (now 2), 0x178630 (14), 0x16EC70, 0x156AB0, 0x107950.
(0x175B10 in the table: FIXED here, all its slots agree now, see R1.)

B. OWN FOLDERS
va | size | status | builds | note
0x175B10 | 363 insns | NONMATCHING 54 -> 42 | 56 | over the 40-build limit (the first 18 gave the 42, the rest nothing). APPLIED (src/ai/ai_016.cpp): one `unsigned short next` for both clear walks, handed to the two inlined helpers by reference. Then 47-191: the node read once after ClearAhead (that does put the game's load in front of the jne, but the row index is built another way), plain node read, reference loop variable, compare forms
0x146530 | | NONMATCHING 64 | 50 | over the 40-build limit. In the game `t` is spilled into the dead slot of vector `a`. Best not-kept lead 60: plain `else` for the second kind test + the dead lerp as a volatile store to its own local, `base` beside `name`; 334 instructions as in the game, but other registers (soft 11 against 3). t as array / union / struct / vector, dp squared in place, one shared `base *= t`, volatile t: 61-267
0x125E20 | 359 insns | NONMATCHING 141 | 21 | the slot chain is a consequence, not a cause: `right` is in XMM3 in the game (XMM4 here), so our len gets one more slot read and ranks lowest. Results as references, products in steps, equal arms, volatile reads: 141-332
0x145F60 | | NONMATCHING 2 | 21 | 2-246; order of the count / j reloads after AssignAmbientSlot
0x16EC70 | | NONMATCHING 34 | 20 | 34-174
0x149DB0 | | NONMATCHING 6 | 8 | 12-50
0x2C640 | | NONMATCHING 4 | 12 | 4-139
0x1A13F0 | 653 insns | NONMATCHING 5 | 46 | over the 40-build limit. Confirmed: length, force, damping, height + a literal 5000.0f = 1 row, but the literal costs 0x17DBE0 in the link (f39d), so not applied; g_k3A3408 in equal arms 7, volatile 95. The last row ([eax+edx] / [edx+eax] in the m_110 clear) did not move in 34 forms: k first, raw offsets, member / free / reference helpers, walking pointer, loop variables outside
0x1A4710 | 913 insns | NONMATCHING 5 | 29 | the four LOD rows (global loaded first, then * view+0x90): operand order, view pointer as a local, members of either object, array, one struct object, escaped globals: all 5 or 31-676
0x19D400 | 183 insns | NONMATCHING 26 | 6 | 26-343
0x16D420 | 1174 insns | NONMATCHING 449 | 0 | slots read only: game 0x24 = ours 0x44 (288..789), game 0x34 / 0x44 trade; 12 instructions differ first
not attempted: 0x13FE10 39, 0x178630 14, 0x156AB0 45, 0x107950 65 (no slot problem, see A), 0x19B890 15 (earlier batches: needs JunctionAllClear to count as writing XMM0)

C. SCRATCH TESTS IN OTHER FOLDERS (7 of 10 used; nothing matches, so no merge item)
va | score | builds | result
0xED530 | 4 | 8 | {size,pos} as one aligned object 79-115, padded structs 47-65
0xB53F0 | 33 | 28 | the game multiplies the inner colour first; with ci first the slots are right, but VC still evaluates the outer product first (56)
0x10AC20 | 36 | 38 | in the game worldDirA and dirA share one slot (-0x90), tmpB has its own (-0xA0). tmpB at function scope 46; one variable for dirA / worldDirA 57-75
0x41480 | 9 | 12 | `p[2] = o3` puts both slots right but changes the code (215)
0xDAED0 | 1 | 27 | the box point result lies in the tint's slot in the game, in ours in that of `zero`. Shared zero / half 74-219, own result objects 45-108, opaque callee 91-116, wrappers 20-100
0x54700 | 13 | 21 | equal arms, volatile and scope of row / flagA / pos: 13-125, slots never move
0x4D310 | 16 | 10 | a volatile read `low = *(volatile float *)&low - 26.0f` puts both slots right, but the score is 62
0xDB4E0 was read only: every by-value CVec2 result has its own slot in the game (frame +0x20), the same question as 0xDAED0.

RULES
R1 (one function, 0x175B10 54 -> 42): two sibling inlined helpers, each with its own local, where the game uses one stack slot that
   ranks LOWER than ours: declare ONE variable in the caller and pass it to both by reference. Separate locals share the slot too, but
   ours then ranked above a neighbour with fewer reads, as if each local were counted alone. Sign: slotmap class PERM, the game's lower
   slot has more reads and they lie in two expansions of helpers. The width matters: unsigned short 42, int / unsigned 79.
R2 (no gain, 0x125E20): scalar slots that are all "one place on" can come from ONE value kept in memory instead of a register. Fix
   the register first.
R3 (checked in 0x175B10, 0xDAED0, 0x54700, 0x4D310): declaration order and scope of the exchanged scalars did not move them, except where
   the scope also changed which variables are shared.

CHECKS
tuscore of src/ai/ai_016.cpp and the comparison of all 1708 functions of my folders with the start: only 0x175B10 changed by me (0x1B58E0
47 -> 14 is another agent's edit in cg1/timer). branchmap --slack 0: no row for 0x175B10. argroles: no row. annbind: clean.
constset: no differing constant in 0x175B10. switchcheck lists nothing for it (its switch has no table). gate: 0 errors, 0 warnings.
Build counts in B and C are approximate (within 3).
Relink m2s_a (1 of 2) on ltcgfull_i13 with ai_016 replaced: 4001 -> 4000, gained 0, listed as lost 0x19F1C0: it is "not emitted"
because the annotation in the source is newer than the snapshot, as m2c / m2v / m1x report too; not a real loss.
BEHAVIOUR DIFFERENCES: none found in 0x175B10 (same instructions apart from scheduling and registers); no other source changed.
FILES CHANGED: src/ai/ai_016.cpp (WalkToDriverWhileClear, WalkToDriverWhileClearAgain, UpdateTarget and its note).
UNSAFE FORMS ADDED: none. MERGE ITEMS: none. SPLIT CORRECTIONS: none. SYMBOLS: none.
