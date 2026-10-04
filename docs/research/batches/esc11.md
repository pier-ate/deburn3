esc11: the XMM register-choice cluster (nmclusters --show xmm, 32 notes)
===========================================================================

Method: tryfn on all 32 (build/agent_esc11/t_<va>.txt), then a classifier (build/agent_esc11/classify.py)
that counts the differing lines raw, with XMM numbers masked, and with every register masked. Only 7 notes
differ in XMM numbering (or hoist order) alone. The other 25 mention an XMM register but differ mainly in
scheduling, convention or drafting. None is "R8 applied wrongly in a driver" for a float parameter. One
(0x56200) was R8's clobber half: a stand-in clobbered too few XMM registers.

Kinds
-----
K1 copy-before-branch web weight (SOLVED, new rule R8b)
K2 emission order of hoisted loop-invariant loads (same XMM numbers; unsolved)
K3 two-address add: destroy vs copy (unsolved)
K4 constant placement in a leaf moves a float param's XMM (unsolved)
K5 copy roles of a value that is live across a call (unsolved)
K6 stand-in XMM clobber set (R6/R8): fixable in the harness
K7 structural/draft/scheduling; the XMM register is incidental (not XMM work; route to the permuter or a redraft)

Triage table
------------
va         | size | status      | attempts | kind | note
0x00169490 |  -   | NONMATCHING | 17 | K3 | reading now back through m_startTime gives the game's numbers (duration XMM0, now XMM2) but the add becomes movaps xmm1,xmm2; addss xmm1,xmm0
0x00170100 |  -   | NONMATCHING | 0  | K7 | multiply chains interleaved (56 lines)
0x00156ab0 |  -   | NONMATCHING | 0  | K7 | first draft (151 lines)
0x0013e640 |  -   | NONMATCHING | 0  | K7 | 63 lines; not XMM-only
0x00163440 |  -   | NONMATCHING | 0  | K7 | ESI/EDI plus frame 8 vs 0xC
0x00159240 |  -   | NONMATCHING | 0  | K7 | EBX vs EDX role (clobber of SetGains)
0x001c8870 |  -   | NONMATCHING | 0  | K7 | 109 lines
0x000f9410 |  -   | NONMATCHING | 0  | K7 | 132 lines
0x0007a1c0 |  -   | NONMATCHING | 0  | K7 | exit-block scheduling (XMM5 already solved by esc3)
0x00083270 |  -   | NONMATCHING | 0  | K6/K7 | draft; the 0xEF600 stand-in's XMM5 is unverified: check it with XmmBusy5
0x000d7730 |  -   | NONMATCHING | 6  | K4 | game loads 0.5 into XMM2 after the zero compare; ours loads 3 constants at entry, so t moves XMM1->XMM2
0x000d7e00 |  -   | NONMATCHING | 0  | K7 | 53 lines (colour copy through ESI/EDI)
0x000e1130 |  -   | MATCH       | 4  | K1 | `on` loaded once, `CVec4 c; c = on;` at the top of each arm
0x000c3550 |  -   | NONMATCHING | 5  | K3 | addss xmm0,[mem] (destroys dt) vs our load+add
0x000f1fc0 |  -   | NONMATCHING | 0  | K7 | push edi placement
0x000d4080 |  -   | NONMATCHING | 8  | K5 | game: load into XMM1, copy to XMM6, x computed in place; ours: load into XMM6, copy for x
0x000ec920 |  -   | NONMATCHING | 0  | K3 | the trim sum destroys w; the game copies
0x000179d0 |  -   | NONMATCHING | 9  | K2 | dead zone vs zero hoist order (2 lines)
0x00017c50 |  -   | NONMATCHING | 0  | K7 | g_timeStep memory operand vs hoisted
0x00024a40 |  -   | NONMATCHING | 13 | K2 | size/rate hoist and store order; numbers already right
0x0004f520 |  -   | NONMATCHING | 0  | K7 | 55 lines
0x00051fe0 |  -   | NONMATCHING | 0  | K7 | un-CSE'd t/60
0x00056200 |  -   | NONMATCHING | 1  | K6 | XMM4 zero FIXED (SetupFontText stand-in now does XmmBusy4); 19 lines left (parent-load scheduling)
0x000ff160 |  -   | NONMATCHING | 0  | K7 | load order of the vectors
0x000fa5f0 |  -   | NONMATCHING | 0  | K7 | 73 lines
0x000fe6f0 |  -   | NONMATCHING | 0  | K7/K3 | sum roles and compare orientation
0x001654f0 |  -   | NONMATCHING | 0  | K6/K7 | 0x159E80 stand-in convention (ECX=1, EDX=pos, XMM0=180)
0x000380d0 |  -   | NONMATCHING | 6  | K2 | constant hoist order; `pointsBig * (0.6666667f * inv)` fixes the life-into-XMM4 shape but swaps sum/inv (15 lines)
0x00121b50 |  -   | NONMATCHING | 0  | K7 | note says dummy float params put x in XMM2: maybe a real missing parameter
0x001066a0 |  -   | NONMATCHING | 0  | K7 | vector load order
0x0010b400 |  -   | NONMATCHING | 5  | K5 | lo/hi copy roles plus Vec4Min stack slots; copy-shape variants all ~64 lines
0x0010c220 |  -   | NONMATCHING | 0  | K7 | convention (plane in ECX)

Counts: 1 matched (0xE1130) / 11 attempted / 32 assigned; plus 0x56200 improved (XMM part fixed).

New matching rules
------------------
R8b (docs/research/ltcg-conventions.md "R8b", one line in docs/RULES.md):
- XMM numbers inside a body follow reference weight, not declaration order. A float/CVec4 copied
  BEFORE a branch and reassigned/used on both sides is one long web and takes the lower XMM. The copy
  made at the top of each arm (two short webs) leaves XMM0 to the long-lived source. Lexical scope does
  not matter on its own: a top-level `float c;` assigned in each arm gives the same code.
  Evidence: build/agent_esc11/x1/x1.cpp (Top: c=XMM0, on=XMM1; Inner/TopSplit: on=XMM0, c=XMM1);
  0xE1130 MATCH (c_eq_on with a top-level copy still gave c=XMM0; per-arm copy matched).
- Same XMM numbers but hoisted constants or globals loaded in another order is NOT register
  allocation. Operand order, compare direction, locals, inline body shape, the driver's global
  definition order and the escape set all leave it unchanged (0x179D0, 0x24A40, 0x380D0). Leave it to the permuter.
- K6 reminder (existing R6/R8): a value live across a call whose XMM register is one too low means the
  stand-in clobbers too few XMMs. Read the real callee's highest XMM and end the stand-in with XmmBusy<n+1>()
  (0x56200 / 0x1C1B20 writes XMM0-3 -> zero in XMM4).

Source/harness changes
----------------------
- src/frontend/widgets/C_vt_003AB4D0.cpp: MovePrev 0xE1130 rewritten (on at the top, c per arm): MATCH; TU 6/10 (was 5/10).
- harness/hud/strikeout.drv.cpp: SetupFontText stand-in ends with XmmBusy4() (+ include common/xmmparam.h); TU 10/14 unchanged, 0x56200 diff 20 -> 19 lines.
- NONMATCHING notes extended with the esc11 attempts: 0x169490, 0x24A40, 0x179D0, 0xC3550, 0xD7730, 0xD4080, 0x380D0, 0x56200.
- A gamemodes_007 driver probe (global order, escape set) and a render_007 constant-order probe were reverted.
- No shared header changed.

Split corrections: none.
Merge items for header owners: none.
Suggested follow-ups for batch agents:
- 0x83270: check the 0xEF600 stand-in's XMM5 with XmmBusy5 (K6).
- 0x1654F0: 0x159E80 stand-in convention (K6).
- 0x121B50: the dummy float params that fix x=XMM2 suggest a missing real parameter: check the callers.
- Run the permuter on K2/K3 (0x179D0, 0x24A40, 0x169490, 0xC3550, 0xEC920).
- Look for other "copy before branch" CVec4/float pairs (K1) in near-misses: grep for `c = g_...; ... if (...) c = ...`.

symbols.csv rows: none (no new addresses).
