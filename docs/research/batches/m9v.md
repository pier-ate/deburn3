m9v: vehicle, profile, cg1 math / render2d / audio / string (successor of m8v)

RESULT: 1 new MATCH (0x18D790 27 -> 0, in the harness and in the relink), 0 lost. 22 functions in the brief plus 3 more from the same
folders; 15 of the 25 got variant builds, 564 builds in all (the "0 builds" rows are listed as such).

va | before -> after | variant builds | note
0x18D790 | 27 -> MATCH | 155 | equal arms with three conditions (rule m9v-1), then the order of the member stores
0x1C340 | 23 -> 23 NONMATCHING | 19 of 40 | volatile `g` in both arms 57-162, second-loop bound in equal arms 151-279
0x1AF280 | 6 -> 6 NONMATCHING | 8 | side 2's distance between the x load and its store 11-235
0x1CBE00 | 6 -> 6 NONMATCHING | 0 | read only (over 480 earlier forms)
0x1C1CB0 | 8 -> 8 NONMATCHING | 16 | equal arms on c[1] / c[2] / c[3] 8-335
0x1AFC90 | 10 -> 10 NONMATCHING | 22 | 10-102
0x1AF980 | 15 -> 15 NONMATCHING | 14 | 74-126
0x1C1060 | 15 -> 15 NONMATCHING | 53 | 13 only with m4c's volatile read
0x1CC910 | 17 -> 17 NONMATCHING | 35 | 1000.0 from memory in the compare, literal in the store: 38, one masked row (a reload)
0x11ECF0 | 23 -> 23 NONMATCHING | 63 | 23-191
0x105BD0 | 51 -> 51 NONMATCHING | 28 | 51-157
0x10FCE0 | 89 -> 89 NONMATCHING | 30 | all on the `w` form, which stays 99: the spelling of the later dots compiles to the same code; locals 203-331
0x11AEF0 | 144 -> 144 NONMATCHING | 15 | 116 again with the volatile count store, its combinations 116-451
0x1B2F90 | 16 -> 16 NONMATCHING | 42 | not in the brief; 16-46
0x1C8510 | 71 -> 71 NONMATCHING | 19 | not in the brief; 69-123
0x1F450 | 51 -> 51 NONMATCHING | 45 | not in the brief; 51-309
0x1084E0 0x1C8870 | 56, 93 | 0 | source and diff read only
0x112E70 0x118410 | 119, 116 | 0 | score and link comparison only
0x115130 | 159 -> 159 NONMATCHING | 0 | k9.py not run; game against link listed below
0x18F060 0x123FD0 | 368, 338 | 0 | structure list below
0x11C7C0 0x11D460 | - | 0 | not worked (0x11D460: only the link comparison)
0x1CC130 now scores 0: that is m9l's commit, not this batch.

OVER THE LIMITS: 0x18D790 155 builds against the hard limit of 60 (it kept falling 27, 19, 15, 14, 10, 6, 0), 0x11ECF0 63. The 155 forms also
mean the final form was picked out of many: that it scores 0 and matches in the link is solid, that the original was written this way is not.

HARNESS OR LINK (fullscore.py on build/ltcgfull_i16)
- better in the link: 0x115130 (harness 159, link 109), 0x123FD0 (338, 310): judge these two in the link.
- worse in the link: 0x118410 (116, 230), 0x11D460 (602, 606), 0x18F060 (368, 375). 0x1C340 showed 191, but the snapshot predates m8v's change.

NEW RULE
m9v-1 (0x18D790; extends 24 / 30 / 76). In an equal-arm condition the ORDER of the `&&` operands sets the EAX / ECX / EDX order: each variable
in it gets one more use and takes the first free scratch register, in the written order; values left out stay in the rotation.
`(CKeyCtx *)(idx && flag && key ? &m_40 : &m_40)`: idx EAX, flag ECX, key EDX. Same place: `key` 19, `key && idx` 15, `idx && key && flag` 14,
`idx && flag && key` 10. The arms must be an address computation or a memory expression; a ternary between the same plain variable is folded
first and does nothing. Proven in ONE function. No effect in 0x1B2F90, 0x105BD0, 0x1C1060, 0x11ECF0 (values used many times across loops,
parameters in memory).
LEADS (one function each)
m9v-2. Registers right but rows left: retry the order of the plain member stores behind the call (0x18D790: key, node, flag, out 10 -> 0).
m9v-3. A constant's two uses split into one memory read and one literal changes its XMM rank, at the price of a reload (0x1CC910).

STRUCTURE (register and slot rows left out)
0x18F060 (717 instructions, game 723; frame 0x1b4)
- +0x11..+0x4e: the game copies the tag's +0x48, +0x4c, +0x50 in that order and converts +0x78 / +0x7c later; ours +0x50 first.
- +0x286..+0x317: the game keeps extra copies (`movaps xmm1,xmm0`, `movaps xmm6,xmm2`, `movaps xmm0,xmm1`) and does the subtraction before
  the second product; ours has the two products in the other order and the subtraction last.
- +0x6b2, +0x894: one more movaps copy each in the game.
- +0x934..+0x9bb: the four edge values are computed in another order; the game has one more constant load and store (0x3b1690 into +0x58).
- +0xbc9..+0xbed: the order of the two products with +0x16c4 (game: the 0x3b17c8 product first).
- +0xce2 / +0xd11: argument set-up order.
0x123FD0 (940 instructions, game 938; frame 0x2e4)
- +0x204..+0x209: the game stores two products (+0x50, +0xc0), ours one.
- ours has an extra reload of [esp+0x3c] and an early `lea esi,[edi-0x20]`.
- +0xac4..+0xad4, +0xb07..+0xb31: the game keeps the inner loop's list pointer in ECX, ours goes through [esp+0x3c]; the loop's three running
  values are loaded and stored in another order, and the game steps the +0x10 pointer in ESI.
- +0xc48: the two pointer steps exchanged; +0xd22: 0x4e8 and the counter stored in the other order.
0x115130 in the link (881 instructions, game 878)
- `add eax,30h` before the position copy (ours folds +0x30 into each load), one fmul order.
- slots 0x80 / 0x90 (nd, pos) exchanged; the three clamp slots 0x44-0x54; the three arm vectors 0xd0 / 0x100 / 0x110 with the arms' order.
None of these looks like different behaviour: constset, fieldcheck and argroles have no row for the three.

MERGE ITEMS: none. No shared header or harness file changed.
BEHAVIOUR: no difference from the game found, none introduced. 0x18D790's equal arms are plain C++ and safe for a modern compiler.
SYMBOLS / SPLIT: none.

CHECKS
- relink m9v_d790 (1 of 2 used) on ltcgfull_i16 with vehiclemodel.cpp replaced: 4048 -> 4049, gained 0x18D790 (and 0x1824C0, annotation only),
  lost 0x12AD60 (rename only).
- progress.py on my folders after the last edit: all compile. tuscore --cmp on the 13 TUs with a baseline: 0 lost. The baselines of profile_002,
  render2d_006 and string_001 are m8v's.
- argroles 0x18D790: no rows; switchcheck vehiclemodel SAME; annbind 0 rows. branchmap and fieldcheck skip matching functions, so they
  checked nothing for 0x18D790.

FILES CHANGED
code: src/vehicle/vehiclemodel.cpp
notes only: src/vehicle/{playercarrumble,surfaces,vehicle_001}.cpp, src/profile/{profile_001,profile_002}.cpp, src/cg1/math/{math_001,geometry}.cpp,
  src/cg1/audio/audioengine.cpp, src/cg1/render2d/{render2d_005,render2d_006}.cpp, src/cg1/string/string_001.cpp
Specs and per-form scores: build/agent_m9v/ (builds.log).
