# Matching MSVC 7.1 LTCG code (`/GL` + `/LTCG`)

Practical notes on byte-matching code that was compiled with whole-program optimisation, learned on
Burnout 3. They should carry over to any XDK title built with VC 7.1 LTCG. Each claim cites a harness
case in `research/phase1/harness/` that demonstrates it.

<!-- docsplit:index-begin -->
## Section index

This doc is split by era (`tools/docsplit.py`, esc650) so that no file passes the merge gate's 1 MB limit. The oldest sections live in the part files listed below, unchanged; the newest follow this index, and **new sections are appended at the end of this file** as before. A citation `ltcg-matching.md "<name>"` names a section heading: search the table for it and open the listed file. Re-run `python tools/docsplit.py` after adding sections to refresh the table (it also archives the oldest sections into a new part once this file grows too big); `--check` verifies the split.

- [ltcg-matching-1.md](ltcg-matching-1.md): the early notes (before esc numbering), then esc2 to esc145, dated headings 2026-10-07 .. 2026-10-15; 150 sections, 436 KB
- [ltcg-matching-2.md](ltcg-matching-2.md): esc146 to esc399, dated headings 2026-11-02 .. 2026-11-04; 128 sections, 434 KB
- [ltcg-matching-3.md](ltcg-matching-3.md): esc400 to esc532, dated headings 2026-11-04 .. 2026-11-06; 132 sections, 432 KB
- [ltcg-matching-4.md](ltcg-matching-4.md): esc533 to esc688, dated headings 2026-11-06 .. 2026-11-17; 134 sections, 401 KB
- this file: esc689 to esc698, dated headings 2026-11-17 .. 2026-12-30; 119 sections, 331 KB

| # | Section | File |
|---|---|---|
| 1 | What LTCG changes | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 2 | The harness (`tools/harness.py`) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 3 | Rules of thumb so far | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 4 | Header inline functions (from `pilot-core.md`) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 5 | Cross-file inlining needs `inline` | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 6 | Folded vtables (whole-program ICF) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 7 | Convention selection | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 8 | Pinning a callee's convention | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 9 | Rules found by the permuter (`permuter.md`) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 10 | More rules (from `flags-investigation.md`, 15 more functions matched) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 11 | Rules from consolidation 3 (`consolidation-3.md`) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 12 | CRandom step: statement boundaries survive reassociation (esc2) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 13 | XMM parameter registers and side findings (esc3) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 14 | Argument order, returned pointers and aggregate aliasing (esc4) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 15 | Shared return tail: one `return -1` for several paths (esc6) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 16 | Address-taken functions and stack alignment (esc7, R7c) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 17 | Tail-merged inline copies: one call per branch (esc8) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 18 | Inlining budget: why the game calls some `inline` functions out of line (esc9; mechanism superseded by esc27 "Inliner thresholds scale with whole-program size") | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 19 | Whole-program link (ltcgfull) versus harness (esc12) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 20 | One function, two names: forwarders (esc13) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 21 | Constant registers: when 0 / 1 goes into a register (esc17) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 22 | Inline asm: when and how (esc18) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 23 | Vtable slots: signatures, ICF bodies and virtual overrides (esc20) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 24 | Dead stores: when VC7.1 keeps a store it could kill (esc21) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 25 | Flags (current best guess) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 26 | Function layout under LTCG | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 27 | Open questions | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 28 | Switch lowering (esc22) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 29 | Block layout (esc23) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 30 | Lazy saves (esc23, open) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 31 | Copy locals move register homes (esc24) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 32 | Disabled callees: the convention comes from the callee's own body (esc25) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 33 | Float parameters in the wrong XMM: look at the body first (esc26) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 34 | Matrix transposes come from XGMatrixTranspose (p230_rend) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 35 | Inliner thresholds scale with whole-program size (esc27; replaces the esc9 "global budget") | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 36 | esc29: EBX/EDI `this` direct needs a non-AE caller; ALIGN_UNTRUSTED_CALL fails under an aligned HarnessEntry | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 37 | esc31: hidden return slot on the stack = the callee calls something; COMDAT callees clobber integer registers too | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 38 | esc32: a missing zero register is often a register stolen by a wrongly cached global | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 39 | esc33: block placement of returns and shared tails | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 40 | esc34: frame-shape audit and realigning functions with no local | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 41 | esc37: wrong `this`/param register is usually a symptom (2026-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 42 | esc38: "XMM numbering only" diffs that were not register ties | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 43 | esc39: one helper both expanded and called = two definitions (CSoundParams / CgsSoundParams, 2026-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 44 | esc41: consolidating dual helpers, shared inlines and stand-in audits (2026-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 45 | esc43: re-enabling disabled bodies without losing a neighbour's MATCH (2026-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 46 | esc44_parked: four parked bodies, one enabled (2026-10-11) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 47 | esc51: the "inline-operator temporaries" frame class is inline helpers with reference parameters (2026-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 48 | esc47: frame SIZE (`sub esp,N` off by 4..0x60) (2026-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 49 | esc46: stack-slot layout (which local gets which [esp+x]) (2026-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 50 | esc50_slots: stack-slot order, labs and what they rule in/out (2026-10-12) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 51 | esc45: frontend register homes (2026-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 52 | esc50: constant zero in a callee-saved register (`xor ebx,ebx` + `push ebx`/`mov [x],bl`) (2026-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 53 | Callee identity: the harness does not check it (mvp_loop7, 2026-10-07) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 54 | match_m6: the loop-test load and asm-escaped locals (0x12C3F0, 0x1C1060; 2026-10-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 55 | match_m9: register stand-ins without writes, ICF folding, member conventions (2026-10-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 56 | match_m13: `vector constructor iterator` reproduced (FlushFlareA 0x33130; 2026-10-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 57 | match_m15: register-argument order, value vs address-taken vector, tunables in .data (2026-10-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 58 | match_m17: store-before-load ordering, escaped running-best globals, body-shaped stand-ins (2026-10-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 59 | match_m20: operand order of float adds, branchy bool stores (2026-10-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 60 | match_m21: the online screens' text-box block is an inlined C_vt_003AB550::Func_EDA80 (2026-10-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 61 | match_m23: stored permuter matches, pointer copies for store order, SIB base/index order (2026-10-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 62 | match_m25: a bound `const CVec4 &` local takes a register; SIB base = earlier-declared variable (2026-10-10) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 63 | match_m28 (near-miss round) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 64 | match_m29 (drifted-NONMATCHING round) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 65 | match_m30 (standinaudit fixes) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 66 | match_m31 (retry of NONMATCHING functions whose note blames a callee/stand-in) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 67 | match_m32: frontend first-pass register-home gap (no single shared cause; three harness/shape causes found) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 68 | match_m33: two "pure scheduling" near-misses were a call set-up cause (2 recovered, 5 open) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 69 | match_m34: applying the M33 rule across the scheduling cluster (1 recovered of ~12 tried) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 70 | match_m35 (2026-10-11): `this` is set up last | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 71 | match_m36 (2026-10-11): the M35 order rule applied across the tree | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 72 | match_m37 (near-miss round, ranks 26+ of the permuter list) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 73 | match_m38 (near-miss ranks 81-160): +3 | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 74 | match_m39 (near-miss ranks 161-240) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 75 | match_m40 (near-miss ranks 241-320, 2026-10-11) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 76 | match_m41: applying the M40 driver finding (no new matches) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 77 | Frames exactly 0x10 too big (p486-p490, 2026-10-11) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 78 | p476_near: the equiv.py "reorder/regalloc" near-misses (1 of 10, 2026-10-11) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 79 | esc45_thiseax: `this` arriving in EAX and copied, where ours arrives direct (2026-10-11) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 80 | esc80: score-6 near-misses, negative results (2026-10-15) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 81 | esc83_close: score 7-12 near-misses (2026-10-15) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 82 | esc79: score 4-5 near-misses (2026-10-15) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 83 | esc78: closest near-misses (2026-10-15) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 84 | esc46_sib: SIB base/index order, the remaining cluster (2026-10-12) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 85 | esc48_constsched: where a shared constant register is loaded (2026-10-12) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 86 | esc49_setcc: setcc vs branch diamond (2026-10-12) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 87 | esc51_xmm: XMM numbering of constants and fields (2026-10-12) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 88 | esc52_frame16: frames exactly 0x10/0x20 off; CONV_STACK on a pointer parameter escapes the caller's locals (2026-10-12) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 89 | p5_link1: linker facts for the final link (2026-10-12) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 90 | esc61: linker facts for data placement, and what the harness can't see (2026-10-13) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 91 | esc77: stand-in convention audit (`standinaudit.py --conv`) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 92 | esc81_close: frontend near-misses (score 7-12) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 93 | esc82_close: near-misses (score 7-12) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 94 | esc84_close | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 95 | esc85_close | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 96 | esc86_close | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 97 | esc87_close: near-misses (score 4-29) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 98 | esc89_close: near-misses (score 13-23) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 99 | esc88_close: leaf stand-ins for 0xD5AD0, one object for 0x463B0C | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 100 | esc90_close | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 101 | esc95: LTCG's mod/ref summary is taken before the callee is optimised | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 102 | esc96: read a callee's W class off the callers that do NOT align for it | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 103 | esc97: the NEED test runs before inlining (an inline wrapper hides a W callee) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 104 | esc98: the esc97 rule across the tree (providers) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 105 | esc99: the "suspect: inlining" cluster is mostly not inlining | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 106 | esc101: argument set-up order, tree-wide (tools/argorder.py) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 107 | esc102: more set-up-order fixes; `this`/slot placement decides member vs free; explicit __fastcall | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 108 | esc103: callee memory effects vs. store/load scheduling around calls (tools/storesched.py) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 109 | esc104: `volatile` in src/ and include/ vs. the CONV_* idioms | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 110 | esc105: "game passes in a register, ours on the stack" (build/scan/conv_game_passes_in_a_register_ours_on_the_st.txt) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 111 | esc106: block-by-block work on big near-misses (tools/blockdiff.py) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 112 | esc107: block-level matching, second batch | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 113 | esc108: block-level matching, third batch | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 114 | esc109: block-level matching, fourth batch | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 115 | esc110: block-level matching, fifth batch | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 116 | esc111: the inlined fader block (CB3BackgroundComponent::Open(8)) is register allocation, and source-invariant | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 117 | esc112: the fader block is a source form after all (separate `m_layer + 1` / `m_layer + 2` reads, +1 first) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 118 | esc113: the fader rule applied across the copies; the layer-kept-live variant | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 119 | esc114: block-level matching, sixth batch | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 120 | esc115: the AddChild/FeResetRect store order is set by what FOLLOWS the block (alias edges of the next loads) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 121 | esc116: block-level matching, seventh batch | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 122 | esc117: a callee's register-argument order can push a caller's `this` onto the stack | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 123 | esc118: argorder.py's top callees revisited after esc117 | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 124 | esc119: a CMatrix returned by value is assigned to a declared local (`CMatrix rot; rot = f(...);`) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 125 | esc120: the SSE asm point transform inlined; inline find/region helpers; cross-jumped switch cases | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 126 | esc121: the online text-box block is ShowTextPanel inlined (two texture reads); SetupTextBox stand-ins | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 127 | esc122: stand-ins that read the pointee; argument-list reads; a product in its own local | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 128 | esc123: harness escapes, a callee's convention from its last `this` use, compound release, unnamed reads | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 129 | esc124: a store pair through its own pointer stays above a loop guard; a stand-in's last use picks EDX; one flags word | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 130 | esc125: x87 offset in its own statement, a forwarded member re-read, the pushed parameter declared first | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 131 | esc126: real leaf bodies for register stand-ins, a provider for an aligned-mode target, helper store order | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 132 | esc127: stand-ins shaped like the game's body; aligned-mode callers re-home a register param | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 133 | esc128: a local's address passed through a pointer local; `this` kept in EAX by `this`-relative tables | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 134 | esc129: block-level matching, thirteenth batch (score-8 near-misses) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 135 | esc130: globals that are members of a bigger object (HUD palette, g_game interiors) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 136 | esc131: g_trackList and g_crashSetup2P as g_game members, tree-wide | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 137 | esc132: more interior globals as members (g_menuFlow, g_localPlayerKey, g_sfx) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 138 | esc133: block-level matching, fourteenth batch (score 9-11 near-misses) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 139 | esc134: block-level matching, fifteenth batch (score 8-12 near-misses) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 140 | esc135: the GetTrafficCar `test` cluster narrowed; a store kept late by a pointer local | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 141 | esc136: block-level matching, sixteenth batch (score 13-51 near-misses) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 142 | esc137: block-level matching, seventeenth batch (score 5-6 near-misses) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 143 | esc138: block-level matching, eighteenth batch (score 6-7 near-misses) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 144 | esc139: two R9 declaration swaps landed (ButtonAPressed, SetupAnchoredRect) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 145 | esc140: block-level matching, nineteenth batch (score 6-14 near-misses) | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 146 | esc141: strength-reduced loop bases, a dead float home, the help-bar text local | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 147 | esc142: the help-bar form across frontend/screens; the shared SetHelp stand-in's convention | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 148 | esc143: the help-bar form across frontend/online; SetHelp's help on the stack is the caller's alignment | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 149 | esc144: block-level matching, twentieth batch (score 16-32); the SetHelpOne bool merge item | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 150 | esc145: per-arm screen exits; where a deleted alignment double sits; source-invariant ties | [ltcg-matching-1.md](ltcg-matching-1.md) |
| 151 | esc146: SetHelpOne/SetHelp `b` as bool in one step (esc144's merge item) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 152 | esc147: a callee's store through a plain pointer kills the caller's forwarding (Jitter's `int *seed`) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 153 | esc148: the ClearAhead block (`movzx lea mov and add cmp je`): an unsigned short counter decremented first | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 154 | esc149: a register `this` set up last = a member function; one source-invariant free-list tie | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 155 | esc150 (block batch of near-misses) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 156 | esc151: the SetupTextBox cluster (`movss xmm6; push x7; mov esi,eax; mov [m_30],eax; call 0x1C2790`) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 157 | esc152: callee-first on three blocked callers (TriProject, PickOffset, FxSub188600) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 158 | esc153: the online text-box cluster, second pass (ShowTextPanel written out and by reference) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 159 | esc154 (block batch of near-misses): driver call-site count, virtual stand-ins, `a \|\| b` as an int | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 160 | callsiteaudit.py (single-call-site specialisation) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 161 | esc156: call-site lever results | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 162 | esc158: late pushes (answers "Lazy saves") | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 163 | esc160: the alignment fix for late pushes needs both halves | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 164 | esc163: validating callsiteaudit --alignfix on its five flagged rows | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 165 | esc155: dead stores to stack locals | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 166 | esc157: the esc155 name struct on the other WStrFormat callers; the IsTrackOpen lead | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 167 | esc159 (block batch of near-misses): field reloads, x87 constant folds, bool params | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 168 | esc161: large functions (two front-end functions with a bigger budget) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 169 | esc162: the buddy list (CB3BuddyDisplayComponent) Prepare and SetupBuddyData | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 170 | esc164: loop rotation | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 171 | esc165: the track-region cluster (CgsIDToString 0x1AECC0 + `cmp al,'A'/'E'/'U'`) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 172 | esc166: loop-head padding and the merged pointer walk | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 173 | esc167: trackregion.h consolidation and the loader wait loops | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 174 | esc168: three scheduling/convention near-misses closed | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 175 | esc169: the done-flag wait loop | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 176 | esc170: the WStrFormat1 wrapper and the other WStrFormat callers | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 177 | esc171: the done-flag form for walks and pumps | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 178 | esc172: the two esc161 large functions, second session | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 179 | esc174: audit of stand-ins for out-of-line header-inline copies | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 180 | esc173: volatile policy | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 181 | esc175: Lerp 0x340E0's convention and NormaliseLength 0x2C0D0's stand-in form | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 182 | esc176: the 2D text-draw cluster (offsets passed by reference to draw helpers) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 183 | esc178: the Set2DTexture compare schedule is the font pointer read into a local | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 184 | esc177: the `mov mov mov mov xor xor cmp jg` cluster is FeSetPrompt, and has no shared cause | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 185 | esc179: a by-value result read through EAX = a direct call, assigned (no inline wrapper) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 186 | retslot.py (return-slot reads) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 187 | esc180: the `fabs` + compare cluster, and the one-slot unit sign | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 188 | esc181: the `push lea push push mov lea call` cluster is the draw call itself, already right | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 189 | esc182: return-slot read forms, applied from retslot.py | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 190 | esc184: the two large front-end functions, third session | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 191 | esc185: the last mile (score 1-3): three callee-side causes | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 192 | esc186: fixing the standinaudit --leaf rows (how reliable the flag is) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 193 | esc187: the last mile (score 4-6): one alignment pad, one load order | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 194 | esc189: standinaudit --leaf, second round (what the flag misses) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 195 | esc188: the SetCurrentScreen head `mov; call; xor; mov; jmp` (split EBX zero web) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 196 | esc190: two callsiteaudit --padshape rows | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 197 | esc192: labs for the zero registers of Show 0xC4AC0 and Prepare 0xBAB00 | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 198 | esc193: two blockscan clusters: TransformPoint out of line, and the expanded CInput::Jolt | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 199 | esc194: the `push ebp; mov; and esp; sub; mov; test; push; push; jne` entry cluster (four causes, not one) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 200 | esc195: the CB3PostEventComponent row set-up clusters are one EBX re-home (FeRowSetLabel 0xE4340) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 201 | esc196: CB3PostEventComponent row helpers: the field read order picks the scratch register params | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 202 | esc197: the table column loop cluster (`movss; movss; mov; add; dec; jne`) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 203 | esc198: CB3SatNavComponent (World Tour map): a CVec2 temporary as the EBX thief, and the dt-first float param | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 204 | esc200: physics/partdamage (part effects): member reloads, source-before-destination copies, GetBox expansions | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 205 | fieldcheck.py (wrong fields and constants) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 206 | esc202: CB3PostEventComponent third round: an `__m128` copy as the entry pad, the bar set-up form, arm order | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 207 | esc201: cg1/audio/audioengine: loop shape (rolled loops, index in the body), a stand-in register, R9 order | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 208 | esc204: fieldcheck.py's top findings checked (15 functions): one wrong literal, the rest addressing forms | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 209 | esc208: fieldcheck IMM/FLOAT rows: constants are the high-yield class; rounded literals tree-wide | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 210 | esc203: race/crashcamera (flow camera): stand-ins first, then .rdata const objects | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 211 | esc207: net/networkplayer (net player): constant-register votes by value, a COMDAT clobber, ushort params | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 212 | esc205: render2d/batch2d (2D library): CSE copies are re-read expressions, two-temporary divides, a d3d stand-in local | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 213 | esc206: SetHelp 0xCA090 returns bool (esc204's merge item) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 214 | esc209: CFeCamera::Setup / SetupScaled re-declared tree-wide (esc205 merge items); sink stand-ins had the wrong convention | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 215 | esc212: floatlits findings applied (deg->rad object, rounded literals) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 216 | esc211: audio/trafficaudio (vehicle/ambient sound): missing pads, real callee bodies, and an EBX param lost to two CVec4 callers | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 217 | esc210: ai/aiplanner (AI road/lane code): re-read the table pointer at every use; a stack-arg order with register params last | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 218 | esc213: frontend/online C_vt_003ABF34 (lobby screen): block-scoped scratch structs, stores after a clamp | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 219 | esc215: audio/trackaudio (track audio): source-level call duplicates, the esc147 seed pointer, a dead annotation | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 220 | esc214: audio/trafficaudio: FindSound's EBX id is three R11 edges, and inline_depth(2) helpers replace inline_depth(0) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 221 | esc217: world/trafficsystem (whole TU): unrolled inits, walking pointers, materialised table pointers | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 222 | esc216: render2d/sprites (2D text/icon layout): walking pointers, temp-then-copy CVec2 locals, early reads | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 223 | esc218: vehicle/playercarphysics: stand-in conventions, then UpdatePlayerControls 803 -> 447 | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 224 | esc219: fx/effectsmanager (crash effects): stand-in `this` homes, register params after stack ones, an x87 fold | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 225 | esc220: the last unannotated starts; FeDrawListBar 0xF9850 (a select of two globals becomes cmov) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 226 | esc221: TriProject's entry tie (register param after the stack param), an SSE intrinsic compare | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 227 | esc222: carstats, C_vt_003AC150 (online flow step), gameobj: a byte-array clear loop | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 228 | esc223: environment, strikeout, score (no new MATCH; 0x197040 31 -> 27, a real stack-role bug in 0x197680) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 229 | esc225: vehicle C_vt_003B1108 and traffic C_vt_003B1188 (Mat3Mul is a COMDAT; 0x1084E0's register params) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 230 | esc226: esc223's merge items (+5 MATCH: RegisterNetworkSlam 0x197680 and the four SpawnFlare callers) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 231 | esc224: register params after the stack params, tree-wide (the order among them: EAX last) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 232 | esc228: the mixconv untried rows: most are not declaration-order cases | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 233 | esc231: physics/partdamage round 2 and ai/aiavoidance: a store through a second base pointer orders the stores around it | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 234 | esc232: a hidden CMatrix return slot in EBX = every caller goes through a `return f(..)` forceinline forwarder | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 235 | esc234: render2d/sprites: an earlier int copy of `p->y` flips the y half of a later `*p * *q` | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 236 | esc235: C_vt_003AB500 (row widget): a dead CVec2 for top-of-frame bools, R11 through the driver | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 237 | esc237: render2d/batch2d (2D library) round 3: two store-order (alias) causes | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 238 | esc236: C_vt_003AB4D0 (picker): driver escapes alias, R11 forwarders down a chain | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 239 | The source file split and link order decide a caller's call order (demo_ltcg main, ground truth) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 240 | esc321: SIB base/index order follows CSE, not the address form (2026-11-02) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 241 | foldaudit.py: folded and split harness callees (esc330, 2026-11-02) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 242 | esc334: global counter reads, inline-call evaluation order, early field stores (2026-11-02) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 243 | esc336: score regressions bisected (esc305 un-escapes, esc230 forceinline view) (2026-11-02) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 244 | esc346: xmmclobber.py (callee clobber sets, game vs our stand-ins) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 245 | unresaudit.py: unresolved symbols in harness links (esc350, 2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 246 | esc352: standinaudit --conv attribution fixes; float params kept on the stack by `(int)f` | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 247 | esc358: stand-in sink forms that decide register params (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 248 | constset.py, constdiff.py, deadscan.py, driftnotes.py: constant, dead-copy and drift leads (esc349/esc345, tools in esc360) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 249 | esc367: drift list triage; the opaque 1.0 pool read g_k3B168C[0] (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 250 | esc368: shared result slot = out-pointer callee (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 251 | esc370: read-only callees keep the caller's loads across the call (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 252 | esc372: rocallee.py (read-only callee audit) and what read-only stand-ins are worth (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 253 | esc374: a "void" function's constant in EAX is its return value; float params of stand-ins (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 254 | esc376: a guarded int-returning accessor widens the compare and re-weights registers (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 255 | esc375: an aligned grand-caller behind a "wrong" stand-in register, duplicated tails, kept dead stores (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 256 | esc377: index a global array at each use; re-derive a pointer after an opaque copy (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 257 | esc378: "the game never uses its bottom 8 stack bytes" = we have 8 bytes of locals too many (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 258 | esc379: which asm Lerp form, GPR CVec4 copies, an if/else of two constants that hoists calls (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 259 | esc380: asm that names a parameter pins it to the stack; the out-of-line Lerp's convention (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 260 | esc381: a lerp written out vs LerpF, a second seed pointer, per-arm format calls (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 261 | esc382: real callee body plus stand-ins for its callees; a wrong pushed argument (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 262 | esc383: the out-of-line Lerp is its own noinline function (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 263 | esc384: unread aggregate params survive LTCG; float expressions get reassociated; a re-read member pointer (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 264 | esc385: per-arm copies that tail-merge pick the constant register; header-row tables (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 265 | esc386: a loop's separate down-counter, re-read tests that block constant propagation, first-use XMM params | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 266 | esc387: masked global addresses hide wrong fields; loads before aliasing stores; `ready \|\| m` stores (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 267 | esc388: explicit pointer walks fix increment order; stdcall stack params kept; jump-threaded flag tests (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 268 | esc389: fieldcheck.py ABSFIELD / ABSSYM: wrong globals behind masked addresses (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 269 | esc391: alignment-free set views find what the paired checks mispair (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 270 | esc390: CVec4 member stores pin float evaluation order; re-read fields through element pointers (2026-11-03) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 271 | esc393: fieldcheck.py --args (constant call arguments); the esc391 leads closed (2026-11-04) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 272 | esc392: `#pragma inline_depth` switches per statement; asm AbsInt; explicit `return 0` pops (2026-11-04) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 273 | esc394: byte-offset indexing, sums rebuilt from spilled sums, bool parameter widening, provider realign (2026-11-04) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 274 | esc395: guarded accessors keep element pointers unfolded; asm on a local copy; re-read call arguments (2026-11-04) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 275 | esc396: two index forms of one element; store order keeps a load in its arm (2026-11-04) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 276 | esc397: jump tails that hide statements; inlined AddChild + double reset; per-statement inline_depth for raw-SSE bodies (2026-11-04) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 277 | esc398: a register argument reloaded from the wrong spill; CVec2 locals end and-esp frames; if/else byte stores (2026-11-04) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 278 | esc399: re-read globals are escaped; by-value helper params hold a global across a call; per-call CVec2 scopes (2026-11-04) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 279 | esc400: inlined helpers on a sub-object; out-pointer stand-ins that hide memory effects; values per case, one call (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 280 | esc401: copy kinds name the source form; two slots from one lea; temporaries in declaration order (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 281 | esc406: fieldcheck.py --codeargs (code addresses used as data) (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 282 | esc404: a stack param from a body with too FEW memory re-reads; const draw tables hide wrong callbacks; untrusted calls for providers (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 283 | esc403: memset intrinsics do not feed the zero register; tail-merged return blocks (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 284 | esc402: a stack `this` from one hoisted member load; explicit switch cases; macro vs function arg order (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 285 | esc405: a spilled result flag means one shared exit; ECX stand-ins; dead stores that disagree per caller | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 286 | esc408: a call inside another call's argument list; a register param chosen by the callee's body; symstarts.py (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 287 | esc407: an unsigned short register param goes to the stack; index-form reads escape CSE; in-place float helpers (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 288 | esc409: one local per index offset (rematerialised, not folded); escaped globals keep a store first (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 289 | esc410: member displacement folded into a scaled index; inline pops that return 0; bool locals (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 290 | esc411: indexed arrays, not hand-walked pointers; recomputed loop bounds; inline wcscat shape (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 291 | esc412: CVec2 temp-then-copy, per-arm calls give the packed frame, push-driven 0x10 shifts (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 292 | esc413: one-path param reassignment, single stores after a conditional, switch on a global (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 293 | esc414: real leaf bodies for MORE! callees, hoisted conversions, per-arm call first (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 294 | esc420: which copy of a shared block survives; duplicate stores and calls the game keeps (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 295 | esc418: working the strict live-across rows (xmmclobber --gp `!`) (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 296 | esc416: real leaf bodies for xmmclobber MORE rows: only live-across rows move (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 297 | esc415: per-arm tails, member-array views, fresh zero temporaries, exact-clobber stand-ins (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 298 | esc417: driver inliner threshold per TU, per-function address exposure, dead-param slot reuse | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 299 | esc419: CONV_EXPOSE, and the -inlT57/58 boundary (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 300 | esc421: char loop counters, one zero register per unrolled loop, shared flag blocks (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 301 | esc422: compound CVec2 assignment, per-member writes, an aligned driver that moved `this` (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 302 | esc423: how far the aligned-driver lever (esc422) reaches; a param the game re-reads from its member (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 303 | esc424: a sibling's alignment+exposure pair, a dead copy-out, struct copies from stack locals, 64-bit ids (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 304 | esc425: inline_depth(0) vector copies, a per-unit stand-in convention, shared loop counters (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 305 | esc426: member pointers never cached, values beside address-taken copies, one in-place temp (2026-11-04) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 306 | esc427: re-read fields, one full-expression per return pair, out-of-line arms (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 307 | esc428: do-while loops, short fall-through arms, element-wise CVec2 stores (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 308 | esc429: per-unit stand-in conventions, library calls that LTCG re-registers, k-indexed loops (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 309 | esc430: old convention claims, SSE-vs-x87 fractions, memory-operand truncation (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 310 | esc431: duplicated stand-ins with the wrong convention (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 311 | esc432: caller-pop register-`this` functions, double identity, by-value component copies (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 312 | esc433: `0 - a*K` folding, CMatrix assignment through a pointer, forceinline helpers (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 313 | esc434: block-scoped frame overlay, range-test layouts, CVec2 operand load order (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 314 | esc435: constant folds within one expression; `constset.py --signpairs` (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 315 | esc436: inline_depth(0) blocks __forceinline; stand-ins that never read `this`; unsigned rng (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 316 | esc437: exposed loop counters, inline_depth(0) ctor calls, out-param helpers (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 317 | esc439: forceinline views under inline_depth(0), driver argument order, folded addends (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 318 | esc438: dead sibling clamps, depth-0 wrapper definitions, folded `x*0.5+0.5` (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 319 | esc440: per-arm sums, values built before a call, twin text builders (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 320 | esc442: range locals reused as loop temporaries, R11 reaches stand-in helpers (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 321 | esc441: COMDAT callees seen from the caller, escaped globals, inlined matched bodies (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 322 | esc443: per-range hi/lo pairs, inlined Normalise, right-to-left Vec4Add args (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 323 | esc444: out-of-line static helpers the game inlines, early-read register params, product temps (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 324 | esc445: intrinsic stores as scheduling barriers, fall-through failure paths, argument checks (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 325 | esc446: per-entry init helpers, spilled base pointers, member-typed struct copies (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 326 | esc447: inline-vs-call sweep, our own helpers the game expands (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 327 | esc448: union copies, per-statement pointer re-reads, argument slots, rep movsd and `this` (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 328 | esc449: inline-vs-call sweep, continued: operator style, function-wide depth 0, expanded members (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 329 | esc450: functions under inline_depth(0), call counts game vs ours (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 330 | esc451: CVec2 operator form, unnamed float arguments, do-while pointer loops (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 331 | esc452: rep block copies, game vs ours, in both directions (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 332 | esc453: where the CVec2 operator form helps, and where it does not (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 333 | esc454: register-argument order, dead tests from merged arms, dynamic-init statics (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 334 | esc455: harness drift from a neighbour's NEED change; CVec4 operator form in the front-end draw callbacks (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 335 | esc456: an EBX-homed param is never a register param on an aligned call edge (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 336 | esc458: else-if arm layout, call-first by-value operands, forced asm inlines in depth islands (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 337 | esc459: values live across a call steal the callee-saved param home; asm helpers pin locals in memory (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 338 | esc460: unrolled MVP drafts, per-comparison sign slots, reference params and CONV_STACK (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 339 | esc461: scalar drafts of vector code; unresolved callees; EBX params under an aligned caller (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 340 | esc462: drift leads from a mixed-age scores table (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 341 | esc464: table-indexed inline helpers, `.v` vector copies, pinning a vtable slot after a draft | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 342 | esc463: asm helpers decide register homes; unrolled counted loops; real callee bodies | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 343 | esc466: constant stand-ins for .data flags, open-coded MATCH callees, asm truncation (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 344 | esc465: depth-0 bodies inside a normal TU; harness-built single callers; draft halves rewritten per arm (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 345 | esc467: a register-stealing body behind a B3_MVP guard, CVec2 temporaries, guarded statics (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 346 | esc468: one out-of-line call through a depth-0 helper; scalar stores that let a loop unroll; per-arm slots (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 347 | esc469: auditing B3_MVP-guarded game bodies (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 348 | esc471: hidden draft bodies that cost a neighbour: a callee stand-in's register, and which param holds EAX (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 349 | esc470: HUD text draw callbacks in CVec2 operator form, inline CosV, render_007 vector-ctor pin | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 350 | esc473: member-indexed row arrays, register-forwarded member stores, a re-read on one path | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 351 | esc472: dword-typed record copies in loops, offline front-end leftovers (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 352 | esc474: VC folds float constants across one expression, block-scoped CVec2 locals, layout of `<=` arms | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 353 | esc475: constructor-return CVec2 subtraction, aligned stack constants, unrolled blur taps (2026-11-05) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 354 | esc476: 64-bit loop counters unroll, member views for big set-up functions (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 355 | esc477: two copies of one Lerp result, both R11 holders, store order in an unrolled loop (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 356 | esc478: switch arm order beats everything, the second dword copy picks a loop pointer base (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 357 | esc479: which param gets the one EAX slot of an aligned draft (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 358 | esc480: harness context first (aligned entry, unresolved callees), FindState tails, int-returning level reads (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 359 | esc481: the scratch-register slot goes to the param used first in evaluation order (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 360 | esc483: compare call lists first; callees expanded several levels deep; arm order (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 361 | esc482: one callees file for every unresolved register callee; case labels inside an arm; aliased globals (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 362 | esc484: call-set scan, both directions (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 363 | esc485: per-arm int->float conversions (float CSE before int CSE); callees lever in two more TUs (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 364 | esc486: call-set hit list, gameplay rows; the inline budget (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 365 | esc487: hidden drafts that cost a neighbour (SetItem, PickEventCar, Func_D2020); g_gravity4 (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 366 | esc488: packed-SSE drafts; per-TU out-of-line d3d8ltcg calls; call-set scan starts (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 367 | esc489: Func_D2020 un-guarded (register entry from the body's register budget), g_gravity4 shared, full-link census (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 368 | esc490: callset.py; CONV_STACK_THIS pins `this` in memory (forceinline body wrapper) (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 369 | esc491: one declaration per symbol; an opaque view can hide a convention (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 370 | esc492: per-site d3d8ltcg inlining from the link threshold; template flags and loop unrolling (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 371 | esc493: a second caller fixes a one-TU COMDAT convention; SetVertexData4f register 0 (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 372 | esc494: a naked asm stand-in hides an XMM clobber; IsRacerIdFree re-homes under any aligned ancestor (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 373 | esc495: a late register write decides EAX-copied entries; flag-threaded else placement; folded literals (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 374 | esc496: an expanded inline-asm helper takes ESI/EDI from the whole function; naked CRT clobbers (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 375 | esc497: the esc44 wrapper answers the esc19 "by-address" question; an unread stand-in param moves homes (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 376 | esc498: IsRacerIdFree's EBX id: what does NOT decide it (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 377 | esc499: esc497's wrapper on the particle/spark adders; inline setters for load-all-then-store copies (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 378 | esc500: the aligned context does not cross an inline candidate (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 379 | esc501: esc497's wrapper on src callers: two convention DIFFs fixed; when the wrapper does nothing (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 380 | esc502: esc500 applied tree-wide: the stand-in body first, then the inline path (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 381 | esc503: the score 41-45 near misses against the esc480-esc501 levers (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 382 | esc504: esc500 on the offline frontend: three wrappers, two stand-in homes, a dead constructor store (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 383 | esc505: two loads of one field the game does not CSE; LICM of a bound behind a real body; stand-in register roles | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 384 | esc506: escaped globals reload after member stores; a shared pointer local lets VC cross-jump store tails | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 385 | esc507: score 115-129 re-attack: slot-sharing blocks, a stand-in's shift count, memory-form reads (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 386 | esc508: default-then-override floats swap XMM homes; arm-local returns; call-free clobber stand-ins (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 387 | esc509: induction bases, arm placement, and stand-in `this` homes (scores 145-173) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 388 | esc510: real callee bodies from other TUs; per-case re-reads off the table row; XMM-clobbering string leaves (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 389 | esc511: W4A "drift" was an inline forwarder hiding a W callee; first-copy tails need if/else chains (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 390 | esc512: which string leaves count as XMM0-7 clobbers for their callers (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 391 | esc513: esc54_names2 forwarder audit; two other ways to lose a provider frame (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 392 | esc514: `extern inline` in the owning module: a COMDAT callee at its own place in the module (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 393 | esc515: stand-in `this` copied from EAX; callees of COMDAT copies are memory-opaque (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 394 | esc516: which plain functions are COMDATs: the spill-across test, not "0 of N kept" (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 395 | esc517: GetQuatOf for 0x11B10 call sites; the memory-opaque ToMatrix as a shared harness header (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 396 | esc522: stand-ins whose param must avoid ESI; memset loops are split out of one loop; goto-shaped arm joins (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 397 | esc520: a callee-saved register taken by the wrong value is often a source-shape cause (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 398 | esc519: spillscan rows applied; where the COMDAT form helps and where it can't (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 399 | esc518: two access paths keep `base - base`; real callee bodies for a camera path; 3-byte buffers (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 400 | esc521: an unused local array survives as its vector-constructor call; block scopes for by-address temps (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 401 | esc523: tail-merged calls, unrolled member-array stores, char locals that hold a callee-saved register (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 402 | esc524: a header inline the game calls out of line decides a pointer param's register (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 403 | esc525: per-loop constant splats, stores before an opaque call, the iterator needs the inline budget (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 404 | esc526 | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 405 | esc527: interior globals in the harness, argument push order through a wrapper (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 406 | esc528: where a parameter's last use sits decides slots; float params read before the value they join (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 407 | esc529: imm16 word compares, the element pointer's lea base, read order of a register-word field (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 408 | esc530: statement placement steers the list scheduler (copy right after its producer, split x87 chains) (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 409 | esc531: second access path after a call, row locals, pivot first, `mov al,1` = bool (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 410 | esc532: R11 in the driver for a "this=EAX" convention note, __m128 copies, int locals for ushort fields (2026-11-06) | [ltcg-matching-3.md](ltcg-matching-3.md) |
| 411 | esc533: two struct-returning calls in one full expression get two temporaries (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 412 | esc534: float products sharing factors, read-once loop bounds, block-scoped argument locals (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 413 | esc535: argument-list CVec2 temporaries, a late text local, per-item pointers (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 414 | esc537: ushort pass-through params, a member pair passed by value (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 415 | esc536: a corner pair as an array, one reused copy local, a row pointer for a table walk (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 416 | esc538: narrow table locals, a bool setter for `a \|\| b` stores, splat-store order, a message's live words (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 417 | esc539: naked /GL CRT stand-ins read as memory-clean, named CVec2 operands, a missing null test | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 418 | esc541: a memory-writing Length stand-in, reload-after-store by a second path, `x*k + k` folding, esc164 walks (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 419 | esc542: a default arm that keeps the case-0 test, colour scaling through a float[4], esc500 confirmed (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 420 | esc543: a reference accessor keeps a neighbour load below a store, `short` node values, a memory-opaque real callee (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 421 | esc544: a dead store kept by a second access path, a by-value __m128 sharing a return slot, esc542's dispatch scan (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 422 | esc545: a shared load cannot be sunk into one arm, a COMDAT TransformPoints, one ternary per switch case (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 423 | esc547: a pragma-scoped wrapper instead of a function-wide inline_depth(0) (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 424 | esc546: a local that reuses a dying param's register costs the register param (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 425 | esc548: lifting function-wide inline_depth(0) regions tree-wide (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 426 | esc549: a stack-only stand-in hides a register-param target; pointer walks with the counter first (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 427 | esc551: one header-inline copy that differs = a TU-local copy; retry real callee bodies after big fixes (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 428 | esc550: the remaining function-wide inline_depth(0) regions (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 429 | esc552: header CVec4 operators for scalar broadcasts; buffer sizes from the frame; param-relative stores (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 430 | esc553: two-dword argument pairs as one 8-byte local; re-read ternaries; variants.py fixes (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 431 | esc554: dead scan loops kept by identical arms; loads above global stores (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 432 | esc555: member pointers that take a callee-saved register; base-pointer field runs; work on the copy (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 433 | esc556: hoisted-constant register order; values read back through the reference; expanded out-of-line callees (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 434 | esc557: ushort:8 bitfields, inlined predicate switches, inline pops with an early return (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 435 | esc558: one pointer per array element; one struct local for consecutive values (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 436 | perm2: a redundant parenthesis around a cast operand changes the code (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 437 | esc559: a callee's pointer escape decides the caller's return-temp slot; `cmp [mem], reg` (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 438 | esc560: SIB/lea operand order follows the CFG before the optimiser folds it; caller-interleaved register args (2026-11-06) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 439 | esc561: a stack argument's scratch register reveals where the register params are declared; offsets through a local reorder a commutative add (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 440 | esc562: `this` is not an ordinary pointer: member-call forms, an always-true `this` test, named members vs arrays (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 441 | esc563: the free-list push register tie is one class across 9 functions; skip it (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 442 | esc564: promoting a caller's member form to the shared header is safe; a +4 table view as a macro (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 443 | esc565: escape decisions go stale; a load pinned below a global store; a stack-`this` member (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 444 | esc566: a volatile self-store as the only exact form; spill homes follow the first param store (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 445 | esc567: escprune.py, a sweep of stale escape decisions (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 446 | esc569: a real body hidden behind a placeholder name; a punned member store through a pointer local (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 447 | esc571: shadowscan.py; punned stores through pointer locals, tree-wide (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 448 | esc573: one value at two uses, named at one; store groups through one struct pointer; escape conflicts (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 449 | esc574: by-value results: an [eax] read and a shared slot exclude each other; R11 counterexample (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 450 | esc576: a field copied into a local, and sums of globals that only the data check sees (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 451 | esc578: the data-operand scan (`datacheck.py --report`), sum operand order, the esc561 lever on Setup (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 452 | esc579: large near misses that stay (scheduler latency fill, register-priority splits) (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 453 | esc580: a cold default arm from merged ternaries; a value the game keeps in the push-ecx slot (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 454 | esc581: a neighbouring loop's compare moves a loop tail; escape status is per object, not per function (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 455 | esc582: dead base-class vtable stores shape folding and scheduling (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 456 | esc584: the esc582 sweep found no more vtable-store runs; a ternary argument for a 64-bit conditional replacement (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 457 | esc583: a repeated field block is one inline helper; commutative operand order follows the operand's path; a store kept above a global load = an escaped global (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 458 | esc585: a two-variable register swap goes with a copy-only local; esc561 on a three-arg member (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 459 | esc586: a scope that closes before the trailing call hoists loads; two-outcome pointer arguments; float-store hill-climb (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 460 | esc588: a callee expanded at some sites only; a hub callee's register `this`; exact-clobber stand-ins keep EAX busy (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 461 | esc589: a store into a local aggregate fences its later loads; the loop pointer follows the first constant store (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 462 | esc590: a sunk member store goes through a named slot; split aggregate stores (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 463 | esc592: commutative float operands with a register-held value; the esc590 slot form elsewhere (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 464 | esc594: sumorder.py; an inlined member body through its class pointer; a store through the other pointer (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 465 | esc596: memory-memory operand order of CVec2 component ops; a grid over temporaries; a value named before its test (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 466 | esc597: sumorder --mem leads again: two counters loaded before either store, `?:` vs if/else, a do-while loop (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 467 | esc599: global store order picks the value's register; the 360 literal reassociated behind pi/180 (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 468 | esc601: a stand-in that ignores `this`; the slot lever on a pointer member store; leaf stand-in argument mapping (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 469 | esc603: most `conventions differ` verdicts in esc601's scan were probe artefacts; a draft callee's convention costs its caller (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 470 | esc604: a single-site callee's register `this` depends on which values its body keeps in callee-saved registers (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 471 | esc605: an inline Init's arguments are evaluated before its body; a named object pointer before a by-value member call (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 472 | esc606: a stand-in that keeps `this` in EBP gets a stack `this`; read the stand-in's own disassembly (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 473 | esc607: member-pointer pins make thiscall; read-only params stay in callee-saved registers (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 474 | esc608: a pointer local taken before a by-value call hoists its lea; a cast copy of a register parameter moves loop homes (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 475 | esc609: a stand-in must keep its callee-saved `this` live to the end; inline asm in a stand-in body costs its register params (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 476 | esc610: a CVec2 member pair stored through a named CVec2 pointer (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 477 | esc612: the inlined CGt2dFrame::AddChild (0x1C1530) node set-up: sub-object pointers and the block advance (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 478 | esc613: esc612's lever on the remaining AddChild sites; sub-object pointers beyond CVec2 (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 479 | esc611: what one more permuter run does on the nearest misses (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 480 | esc615: one object constructed per path for one frame slot; constset.py finds a wrong literal (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 481 | esc616: the named-pointer lever on HUD u/v pairs and tail stores; a void declared function that returns true (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 482 | esc617: when VC7.1 shares a frame slot between scoped locals (loop bodies); frame-size leads (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 483 | esc618: a biased view reference is a second base pointer; a hoisted load before a bool test; mov al,1 again (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 484 | esc619: audit false positives on the gameplay near-miss pool; two negative results (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 485 | esc620: argument order under register conventions; out-pointer vs by-value return; return-temp slots (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 486 | esc623: switch layouts made by jump threading and by tail-merging calls written per arm (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 487 | esc624: a bump allocator advanced with `+=` on the global, not `g = t + n` (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 488 | esc625: esc624's bump-allocator rule applied tree-wide; when `lea` is the game's form (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 489 | esc622: the store-order levers in gameplay code: integer stores among float stores (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 490 | esc626: `storescan.py --mode intfloat`, esc622's int slot on its rows (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 491 | esc629: frame-slot sharing across types; three small-frame causes that are not slot sharing (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 492 | esc628: the rest of the intfloat rows; a local that swaps two loads' registers; param copies and SIB order (2026-11-07) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 493 | esc630: behaviour-bug audit of the large gameplay functions; constset --tunables / --cmpimm (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 494 | esc631: push/pop placement follows dead inlining tuples that live until after scheduling (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 495 | esc632: behaviour audit of the small gameplay and offline front-end functions; constset --matches (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 496 | esc634: behaviour audit of codeargs / callset / deadscan / lo-confidence fieldcheck rows; uninitialised-local scan (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 497 | esc633: where the esc631 dead-tuple lever reaches, and where it does not (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 498 | esc635: tools/warnscan.py (compiler-warning behaviour scan); switch defaults that skip the shared tail (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 499 | esc637: lo/near-confidence fieldcheck FIELD/FIELDR/IMM rows are not a behaviour lead (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 500 | esc636: the dead-tuple lever moves a constant's materialisation too; colour slots in 0xBFCB0 (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 501 | esc638: where esc636's constant-load lever reaches; storescan --mode constload (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 502 | esc640: the ECX/EDX free-list push tie is VC's local-temp rotation; no source form reaches it (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 503 | esc642: which values advance VC7.1's scratch-register rotation (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 504 | esc643: an address the game computes BEFORE a call from a reloaded pointer param = the param is memory (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 505 | esc645: VC propagates `x == K` into the then-block; test through a `const int &` to keep x live (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 506 | esc646: drift sweep; a direct call of an aligned function turns its caller into a NEED callee (2026-11-08) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 507 | esc649: an aligned frame in a not-AE function = the provider rule plus a dead CVec4 (2026-11-10) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 508 | esc651: address-taken callbacks lose the NEED pad; a dead CVec4 doesn't realign an aligned-entry function (2026-11-11) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 509 | esc653: a "body differences dominate" draft rewritten in the game's shape (0x18CBC0 676 -> 182) (2026-11-11) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 510 | esc654: reading a struct layout off a member-wise copy; loop unrolling of small arrays (0x118E60 2003 -> 40) (2026-11-11) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 511 | esc656: same-typed parameters swapped between header and definition are invisible to the harness (2026-11-14) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 512 | esc657: a pointer local read twice, a double local, one result variable (2026-11-14) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 513 | esc658: forward substitution of a call result; diamond results take EDI; one-block orders (2026-11-14) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 514 | esc659: a register-pair "free function" that is really a member (2026-11-14) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 515 | esc660: an aggregate copy is an unforwarded load (`cmp [mem], reg`); memcpy vs struct-assignment set-up order (2026-11-14) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 516 | esc661: argument-order scans over pinned callees and the whole-program link; COMDAT callees keep EDI (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 517 | esc662: cmpform.py; register-register compares are 64-bit compares, not aggregate copies (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 518 | esc663: argument evaluation order as a declaration lead; wraps change a shared callee's other callees (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 519 | esc664: reading an unnamed by-value temporary twice; the test-then-copy tail (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 520 | esc666: a flag re-test that reuses the loop's load; a value moved out of its variable; struct locals above the temporaries (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 521 | esc665: the reset tail vs the select; where to cut an aligned context; survey, don't bisect (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 522 | esc667: an address-taken local frees its slot at the end of its scope; a destination overwritten by a nested sum that reads it (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 523 | esc668: the scope rule on inlined reference arguments; function-scope loop locals; swapped arguments shown as slot rows (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 524 | esc669: stack slots that follow identifiers (locals of inlined __asm helpers); a pointed-at value is its own local (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 525 | esc670: what triggers identifier-ordered stack slots; the names are solved, not searched (tools/namesearch.py) (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 526 | esc671: the constant-in-register compare; ten mid-score functions that hold; namesearch over the remaining __asm-helper callers (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 527 | Host note: CL.exe leaks kernel File handles on drive C: (2026-11-15) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 528 | esc672: the register copy of a live pointer is a pair of re-reads (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 529 | esc673: an unfaithful stand-in is fixed with the real body, not a read-through sink (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 530 | esc674: vtable-only entry, exported entry alignment, and real callee pairs (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 531 | esc675: 2D batch-draw stand-ins, a wrong ALIGN_NEED two levels down, and the esc674 sweeps (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 532 | esc676: real 2D batch draws in 19 harnesses, copy propagation vs CSE (0x55400), and the ALIGN_NEED audit (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 533 | esc677: real BuildFrustumPlanes / SetupTextBox in the harness, crossed parameter roles (0x1AF280), and drivers without an inline threshold (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 534 | esc678: inline helpers the whole-program link calls (11 ltcgfull MATCHes), a repair that loses a MATCH for the right reason (0xE1AF0), and FULL-WORSE harnesses (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 535 | esc679: the remaining `3+` helper rows: 15 real, 26 name pairing / tail jumps / twins; tools/gap3.py (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 536 | esc680: TAIL rows = dead base-class virtuals; a callee's convention two levels down (CGearbox::Select); ButtonAPressed's wrapper (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 537 | esc681: final-link losers ranked by convention root (tools/convroots.py); four more dead base-class virtuals, a virtual-only view for vptr-less structs (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 538 | esc682: hubs scanned by call-graph layer (tools/hubscan.py): IntToWStr and WStrFormat closed; const tables from the XBE (tools/gentables.py) (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 539 | esc683: FindSound closed in one hubscan pass; the wrapper inside the forwarders (SfxPlayInline in the cue members); plain helpers only (2026-11-16) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 540 | esc684: SetText's convention from the asm helper's form; CB5F0's EBX from its second caller; hubscan --try / --calls (2026-11-17) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 541 | esc685: Func_10DD20 visible with the game's convention; forwarder wrappers; D3D CIL libraries in ltcgfull (2026-11-17) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 542 | esc686: ltcgfull links the XDK CIL libraries by default; native references pin library conventions; LTCG's walk order and call cycles (2026-11-17) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 543 | esc687: a linker alias pins a callee's declared convention; cuts below a must-stay-direct edge; judging a wrapper by its loser (2026-11-17) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 544 | esc688: an unread aggregate parameter pins a plain convention; a static inline helper kept out of line only by the whole-program link (2026-11-17) | [ltcg-matching-4.md](ltcg-matching-4.md) |
| 545 | esc689: a /GL CRT leaf stand-in and two unescaped read-only globals; libleaf.py, escadd.py (2026-11-17) | this file |
| 546 | esc690: a real callee body fixes an XMM-numbering residue (0xCB040); libleaf and escadd follow-ups (2026-11-17) | this file |
| 547 | esc691: real callee bodies for FULL-BETTER rows: 12 functions to their whole-program scores, no MATCH (2026-11-17) | this file |
| 548 | esc692: one cut inside the hub's forwarder; unread params as one-member PODs; the 2D callback tables; dead-asm stack pins (2026-11-17) | this file |
| 549 | esc693: native references to D3D globals; decorated names for nativerefs; CONV_STACK pins on roots (2026-11-17) | this file |
| 550 | esc694: one view per game object, real types, stdcall members; main must be referenced; fullwhy.py (2026-11-17) | this file |
| 551 | esc695: a W function realigns itself only with one call site; main referenced by default (2026-11-17) | this file |
| 552 | esc696: alignment pads follow link order; dead doubles in the target; one view per block (2026-11-17) | this file |
| 553 | esc697: address order is ltcgfull's default; caller order decides aligned entry; sub --cc fixed (2026-11-17) | this file |
| 554 | esc698: the alignment walk and the provider threshold; address order kept (2026-11-18) | this file |
| 555 | w6a: stack slot order (2026-11-18) | this file |
| 556 | w13a: a variable index inside one expression moves the frame (2026-11-18) | this file |
| 557 | w16a: register allocation order (2026-11-18) | this file |
| 558 | w17: limits of the register-allocation rules | this file |
| 559 | r1: `[pointer + stepped offset]`: a source offset inside the zero-trip guard; register-pair order is history (2026-11-21) | this file |
| 560 | w48i: a CVec4 helper that returns by value leaves a second slot; write it through a reference (2026-11-21) | this file |
| 561 | switchcheck.py: switch tables the harness cannot see (2026-11-25) | this file |
| 562 | argroles.py: crossed call arguments the harness cannot see (2026-11-25) | this file |
| 563 | f41a: a callee draft's CVec2 pads its caller in the whole-program link (2026-11-27) | this file |
| 564 | f42a: near misses with few attempts: what the audits did and did not explain (2026-11-27) | this file |
| 565 | f42b: induction variables set up behind the loop guard; row loads pinned by a dead matrix copy (2026-11-27) | this file |
| 566 | f42c: a bump allocator inlined on its global; a dead int store is an exposed block local (2026-11-27) | this file |
| 567 | f42d: a global read as a nested member shares an induction value; a re-read member is not threaded (2026-11-27) | this file |
| 568 | f42h: a double store to one field, a record's IV base, and an unset local that homes a parameter (2026-11-28) | this file |
| 569 | f42g: loads ahead of a store group are locals; a guard around a loop moves its count; audit leads that were not causes (2026-11-28) | this file |
| 570 | f42i: per-arm loads, per-arm tail calls, int flag arguments, CVec2 globals (2026-11-28) | this file |
| 571 | f42j: a hoisted local must be read through the pointer its stores go through (2026-11-28) | this file |
| 572 | f42l: store order is source order in the link; folded twins; an empty object passed by value (2026-11-28) | this file |
| 573 | f42k: statement-position sweeps on mid-score functions; an indexed loop over a keys pointer (2026-11-28) | this file |
| 574 | f43a: a MATCHing sibling's statement form for the same maths; splat constants above a loop guard (2026-11-28) | this file |
| 575 | f43b: an arm that knows a flag has no test in the source; sums through a reference local; a 16-byte char buffer and the frame (2026-11-28) | this file |
| 576 | f43c: a walk whose variable is the outer object (the reassigned pointer parameter), not the member it reads (2026-11-28) | this file |
| 577 | f43d: a dead register copy before `lea r,[copy-1]` is a second read of the member; record bases and a walked id pointer (2026-11-28) | this file |
| 578 | f43f: stores at the head of both arms behind a compare; a format-argument record; a counter declared first (2026-11-28) | this file |
| 579 | f43h: one int character variable for two lookups; a spill in the wrong parameter slot; stores to locals that kill memory values (2026-11-28) | this file |
| 580 | f43g: a really exposed variable stored in a loop kills the indirect loads (CONV_EXPOSE for a CONV_STACK pin) (2026-11-28) | this file |
| 581 | f43i: the exposure sweep over the front end and fx; exposed CVec2 locals (2026-11-28) | this file |
| 582 | f43j: the exposure sweep over LOCALS; an assigned matrix whose first row is copied onto itself (2026-11-28) | this file |
| 583 | f43k / f43l: local exposure over the 81-300 bands; how to decide a hit (2026-11-28) | this file |
| 584 | ea1: the EA online SDK is non-/GL code | this file |
| 585 | ea3e: static helpers in non-/GL code get register conventions | this file |
| 586 | ea8e: a whole non-/GL module at once; array-of-struct loops index the element directly | this file |
| 587 | ea10e: a non-/GL static's parameter order picks its registers; base/index order; flat && chains | this file |
| 588 | ea11e: non-/GL modules inline their own getters; dead stores are inlined locals | this file |
| 589 | ea14e: non-/GL helpers called in one function and expanded in others; statics change the caller's convention | this file |
| 590 | ea17e: a message-type if chain laid out backwards is a switch with the default first; case bodies equal to the default | this file |
| 591 | ea16e: non-/GL cursors are local copies; a shared name copy is an inline function; a test in a flag local | this file |
| 592 | ea19e: a non-/GL static's register parameters follow its own body; an escaping message buffer reloads fields | this file |
| 593 | ea20e: one stepped variable plus a copy; unsigned indices; masked int sums; a member stored through a pointer | this file |
| 594 | ea22e: XDK byte-array structs; the found arm first; out-parameter getters; break where the game skips the loop test | this file |
| 595 | ea23e: forceinline helpers with calls, void returns, a reused address-taken result, forwarder argument roles | this file |
| 596 | ea24e: a result variable with two values stays in a register; a stack slot read in "three uses" is three parameters | this file |
| 597 | wave h: digest of the 2026-12-22/23 near-miss wave (3,574 -> 3,818 harness matches) | this file |
| 598 | s1x: how C2.Dll orders stack slots (2026-12-25) | this file |
| 599 | t2x: register choice, and when a constant gets a register (2026-12-25) | this file |
| 600 | m31w: the literal pool (2026-12-25) | this file |
| 601 | t1x: operand order (2026-12-25) | this file |
| 602 | t4x: the instruction scheduler and the scratch registers (2026-12-25) | this file |
| 603 | m40x: computing a register-role leftover (2026-12-25) | this file |
| 604 | t6x: reload order and the destination of mulps (2026-12-25) | this file |
| 605 | m42x: a callee's parameter order decides the caller's registers (2026-12-25) | this file |
| 606 | m50x: pointer steps, reload order, stack alignment and pushes from C2.Dll (2026-12-25) | this file |
| 607 | m46x: 0x18F060, every instruction right (2026-12-25) | this file |
| 608 | n4x: a named copy of a pointer parameter is a write for the callers (2026-12-26) | this file |
| 609 | n2x: rows that only the harness shows (2026-12-26) | this file |
| 610 | n3x: named constants as symbol numbers, components of globals, the real D3D library (2026-12-26) | this file |
| 611 | m65x: pointers read in place, two-memory compares (2026-12-25) | this file |
| 612 | m62x: named element pointers, x87 chains between SSE, where a common value gets its number (2026-12-25) | this file |
| 613 | m67x: loop pointers of two-dimensional arrays, the slot model run backwards (2026-12-25) | this file |
| 614 | m59x: copied common tails, one variable with two meanings, slot sort undone (2026-12-25) | this file |
| 615 | m61x: registers that flip with every edit, by-value products, opaque callees (2026-12-25) | this file |
| 616 | m60x: value numbers from bool helpers, re-reads that belong to the call site (2026-12-25) | this file |
| 617 | m54x: volatile in a matching callee, reads through the helper's own parameter (2026-12-25) | this file |
| 618 | m56x: functions that match alone and differ in the whole-program link (2026-12-25) | this file |
| 619 | m55x: the 100-block limit, arrays against named objects, values without a variable (2026-12-25) | this file |
| 620 | m52x: equal keys, slot sharing, load operands (2026-12-25) | this file |
| 621 | m48x: four near misses that many batches had left (2026-12-25) | this file |
| 622 | m45x: the operand key of a load (2026-12-25) | this file |
| 623 | m41x: chunks of symbol numbers, and merged locals (2026-12-25) | this file |
| 624 | k2x: why a load pair follows the number of symbols in front of the file (2026-12-25) | this file |
| 625 | k3x: compile order in the link, and what the scheduler and the slot pass say about the source (2026-12-25) | this file |
| 626 | m43x: the function compiled before, joined pops, and a called function in the middle of a big one (2026-12-25) | this file |
| 627 | m47x: webs and temporaries, and pins that show only in the link (2026-12-25) | this file |
| 628 | m53x: what "it wants 500 symbols more" means (2026-12-25) | this file |
| 629 | m43y: equal beginnings, hidden references, and symbol numbers from dead first values (2026-12-25) | this file |
| 630 | m58x: choose the form by its forced score, and pins that hold loads back (2026-12-25) | this file |
| 631 | m57x: a loop body as an inlined function, and distances between pointer numbers (2026-12-25) | this file |
| 632 | m63x: the callee's shape decides the caller's registers (member, by-value result), and operand keys of references (2026-12-25) | this file |
| 633 | m64x: by-value setters, and the order in which a global's components get their numbers (2026-12-25) | this file |
| 634 | n1x: product temporaries all or nothing, and dead assembler in a callee as a memory write (2026-12-26) | this file |
| 635 | n6x: the home of a float literal, and which of two spilled variables a compare keeps in memory (2026-12-26) | this file |
| 636 | n5x: a vector's components get early numbers when the function names them itself, late ones through inlined functions (2026-12-26) | this file |
| 637 | p1x: the EA SDK's last function; native objects compared byte by byte (2026-12-26) | this file |
| 638 | o3x: an aligned entry whose aligned caller left no code; constant flag arguments keep a loop rolled (2026-12-26) | this file |
| 639 | o2x: a pin in a matched callee keeps its caller open (2026-12-26) | this file |
| 640 | n14x: struct or two vectors, symbol numbers solved without a link, and the address chains (2026-12-26) | this file |
| 641 | n15x: named constants fill the globals' chunk; look at the third value (2026-12-26) | this file |
| 642 | n13x: the shape of the flow graph decides which operand stays in memory; one data object (2026-12-26) | this file |
| 643 | n8x: a large gap solved from the game's stack order, without a link (2026-12-26) | this file |
| 644 | n10x: where the save of a callee-saved register stands (2026-12-26) | this file |
| 645 | n9x: symbol numbers as inequalities, accessors as numbers, and an address fold that follows from the registers (2026-12-26) | this file |
| 646 | n7x: number and register decisions read from a plain compile, reciprocals in two steps, and who reads a named constant (2026-12-26) | this file |
| 647 | n12x: values split at a full point, loads hoisted and put back, struct against 64-bit results, and return paths that leave no code (2026-12-26) | this file |
| 648 | n11x: 0 in the harness and wrong in the link with no guilty object, a float value's home in another file, and slot counts that show code written in both arms (2026-12-26) | this file |
| 649 | o4x: one game object, one object of ours: the event request; ties on symbol numbers in a relink (2026-12-26) | this file |
| 650 | o5x: what the profile works out (0x44CFC8, 0x278 bytes) is one object; what changes when 30 globals become members (2026-12-26) | this file |
| 651 | p3x: the front end's request 0x463C78 and the two profile copies are one object each; census of the parts that still stand alone (2026-12-26) | this file |
| 652 | o1x: a vector that only inlined functions touch has late numbers; force the orders before hunting for numbers; give a global its own place in the address chains (2026-12-26) | this file |
| 653 | p7x: what a `const float` in a header becomes, and what keeps LTCG from folding it (2026-12-26) | this file |
| 654 | p8x: split objects made one typed object, and what that does to the functions (2026-12-26) | this file |
| 655 | q1x: one address per float value: the first function compiled decides which (2026-12-26) | this file |
| 656 | q17x: wrong objects behind masked MATCHes, and forms that keep a function when an object is corrected (2026-12-26) | this file |
| 657 | q19x: what decides where a constant is loaded: value, memory or another file's copy (2026-12-26) | this file |
| 658 | q23x: what a load-order tie depends on, and how to settle all of them in one run (2026-12-26) | this file |
| 659 | i56: a load that moves only in the whole-program link, found with links of 74 files (2026-12-28) | this file |
| 660 | num6: an enum constant in place of a number is not always the same code (2026-12-29) | this file |
| 661 | tv3: the name of a local can change the code (2026-12-29) | this file |
| 662 | pa2: a 16-bit global read with a 32-bit load (2026-12-30) | this file |
| 663 | Core maths types: what the original's code shows (from the core pilot) | this file |

<!-- docsplit:index-end -->

## esc689: a /GL CRT leaf stand-in and two unescaped read-only globals; libleaf.py, escadd.py (2026-11-17)

Harness 3440 -> 3442 (0x5A640, 0x4F520), 0 lost; ltcgfull (libraries) 3314 unchanged. Report:
docs/research/batches/esc689.md. Of the 70 near misses (score <= 12) exactly three are FULL-MATCH in
`tools/fullscore.py` (0x5A640, 0x4F520, 0xCB040): harness faults, not source work.

1. **A CRT stand-in written as a /GL leaf is transparent** (0x5A640, 6 -> MATCH). hud_text_standins.h's `_snprintf`
   was a call-free C body compiled with /GL, so LTCG knew exactly what the "library" reads, writes and clobbers, and
   CB3HUDTimer::Refresh's `m_shown` store moved one instruction earlier (`movss [ebx+0x30],xmm0` before
   `subss xmm3,xmm2`); ~25 source forms and two permuter runs had all scored 6. The same body in
   `harness/hud/timer.snprintf.nogl.cpp` (no /GL; opt-in macro `HUD_SNPRINTF_NOGL`) matches. Signature: FULL-MATCH,
   one or two moved rows in a block that ends in a CRT / RenderWare call. Naked clobber-only stand-ins behaved the
   same in both forms (`_CIacos` ai/aiplanner, `_CIpow` profile/profile, naked `_stricmp` C_vt_003AB568).
2. **Globals the game escapes must escape in the harness even when the function only reads them** (0x4F520,
   11 -> MATCH). SetLabel reads g_hudManager.colourLo/Hi and g_textBank->strings and writes only stack locals; with
   the two unescaped, the Lerp-result copy's four dword stores interleaved with the pushes in another order. Fix:
   `void *volatile g_escHud689[] = { &g_hudManager, &g_textBank };` in crashstyle.standins.cpp. Not a sweep: escaping
   every driver data symbol (escadd ALL) over the 64 near-miss TUs gained 0 and lost MATCHes in most TUs; in hud/crashstyle
   g_hudGridLeft/Right must stay unescaped (0x4F020 8 -> 33 / 25).
3. **fullscore.py first.** Only the FULL-MATCH rows were harness faults; two fell in a few builds each after 25-40
   recorded source forms.
4. 0xCB040 stays 9 in the harness (0 in ltcgfull; only XMM numbers of four hoisted constants differ) after non-/GL
   `_stricmp`, escadd ALL, -inlT56/64, driver first and literal-order probes; sublinks lose `this`=EBX everywhere.
   Next: the real CFeSprite::SetText (render_004) in its driver. 0x149510: 12 AssignRef variants, none below 2.

Tools: `tools/libleaf.py` (call-free /GL `extern "C"` stand-ins outside `.nogl.cpp` files -> build/reports/libleaf.tsv,
33 rows tree-wide), `tools/escadd.py` (reverse of escprune.py: escapes driver data symbols through
`/alternatename:_escadd_N=<decorated>` aliases, which count as escapes for LTCG, in build/escadd/; `--each` one per
build; 13 of 64 TUs fail to link in ALL mode: use `--skip`).

## esc690: a real callee body fixes an XMM-numbering residue (0xCB040); libleaf and escadd follow-ups (2026-11-17)

Harness 3442 -> 3443 (0xCB040), 0 lost; ltcgfull (libraries) 3314 unchanged. Report: docs/research/batches/esc690.md.

1. **A stand-in for a callee that takes the addresses of the caller's locals must be the real body when the caller
   is FULL-MATCH** (0xCB040, 9 -> MATCH in one build). C_vt_003AB568::Refresh passes `&pos`, `&pivot`, colours and
   floats to CFeSprite::SetText 0xF68E0; the driver's stand-in stored three fields and called opaque code, and the
   residue was only the XMM numbers of four hoisted constants, insensitive to ~1000 source variants and 7 harness
   variants. `harness/frontend/widgets/trackselector.settext.cpp` includes `src/frontend/render/textsprites.cpp`
   (+ a `g_font` definition, `// HARNESS-LINK: /FORCE:UNRESOLVED`) and gives the game's code. The real SetText is
   itself NONMATCHING (6), which did not matter: the caller needs its read/write/clobber summary and convention. An
   "XMM register tie, skipped" label on a FULL-MATCH function is a harness fault, not a tie.
2. **The naked /GL `_stricmp` is not always neutral** (correction to "esc689" rule 1): replaced by the opaque non-/GL
   form in five TUs, 0 lost, one better (0xEF600 427 -> 412), no gain. libleaf rows are safe to convert (0 lost in
   7 TUs) but only hud/timer's was a match lever.
3. **Single escapes from `escadd.py --each`:** no MATCH gained; engine-wide singletons help alone (g_frameTime
   0x11F890 123 -> 91, g_font 0xF7C20 700 -> 631 / 0xF6DC0 1098 -> 1040 = their ltcgfull scores, g_audioTime
   0x15C130 889 -> 838, g_aiTuning in ai/aiavoidance 0x16E5E0 96 -> 80, g_textBank + g_fontSmall 0xBC4F0 263 -> 245).
   Must stay unescaped: `g_k<addr>` float constants and plain state the game stores directly (playercarrumble
   g_k39B2B0, g_k3A69B4, g_audio3EBFD0, g_contactLock; ai/aiavoidance g_k3A2808, g_ai3F72D4; C_vt_003AB508 g_font).
4. hud/crashstyle: g_textBank alone is the 0x4F520 lever.

escadd.py now skips symbols already in an escape array (`--all-symbols` keeps them) and retries an ALL build without
aliases that fail to link (NOLINK rows). Don't edit a TU's driver during its `--each` run.

## esc691: real callee bodies for FULL-BETTER rows: 12 functions to their whole-program scores, no MATCH (2026-11-17)

Harness 3443 unchanged, 0 lost; ltcgfull 3314 unchanged; harness-only batch. Report: docs/research/batches/esc691.md.
fullscore.py had no FULL-MATCH row left, so a faithful harness only brings a function to its ltcgfull score.

1. **The esc690 lever is reliable for FULL-BETTER rows that have a `tools/ptrescape.py` ESCAPES-OURS row**: 6 of 8
   TUs reached (or came within a point of) the whole-program score in one build each (0x585B0 157 -> 108, 0x18D790
   121 -> 78, 0xCF820 157 -> 111, 0x123790 113 -> 92, 0x15F0A0 68 -> 63, 0xEDDC0 820 -> 775). Recipe: guard the
   stand-in with a `<TU>_<NAME>_REAL` macro, add `harness/<dir>/<tu>.<name>.cpp` with `// HARNESS-LINK:
   /FORCE:UNRESOLVED` and an `#include` of the callee's src TU; LNK2005 names the other stand-ins that TU also
   defines (guard them with the same macro). widget_standins.h has an opt-in `FE_R2D6_REAL` guard.
2. 0x59D20 went below its ltcgfull score (49 -> 18, ltcgfull 26): left for source work.
3. **Not on a function that is not FULL-BETTER**: hud/buttonprompt 0x51230 24 -> 91 with the real SetText (its stand-in is
   tuned to it). fullscore.py decides, not ptrescape.py alone.
4. **The included TU can resolve other callees**: vehiclemodel + carview.cpp moved 0x18DA00 19 -> 97. Score the
   whole TU (tuscore --cmp); rename unwanted functions away (`#define X X_unused` before the include, as in
   playercarphysics.math001.cpp) or copy the one leaf body.
5. **One real body is not always enough**: worldtime 0x1A1E0 180 -> 205 with only IntToWStr real (ltcgfull 153).
6. `_ftol2` as a non-/GL naked stand-in is neutral for render/trackmesh 0x38D10.

Open: 0x38D10 Render_Begin (174; ltcgfull 43): harness frame 0x54 vs 0x64 and the dirty count loaded late; untried:
the RW state globals unresolved (as in ltcgfull) instead of defined + pinned in rw.standins.cpp, and dropping
`&g_environment` / `&g_graphicsManager` from g_pinStates. 0x755E0 (31; ltcgfull 6): try the real cg1/string/unicode
body. 0xCF2E0 (286; 141) and 0x57FA0 (245; 220): another stand-in.

## esc692: one cut inside the hub's forwarder; unread params as one-member PODs; the 2D callback tables; dead-asm stack pins (2026-11-17)

ltcgfull (libraries) 3314 -> 3333 (+19 incl. the 0xB4B10 flipper, 0 lost); harness 3443 unchanged. Report:
docs/research/batches/esc692.md. No behaviour change.

1. **Cut a hub inside its forwarder, not in every aligned caller.** AddHint 0xD3F30 and Func_D45E0 (this=EBX) are
   only called by Func_D4700 0xD4700, a plain frame with ~190 callers. hubscan (`--depth 2 --with` the callee
   objects) named 13 single culprit objects and one set; wrapping the forwarder's own calls to the hub in a plain
   `static __forceinline` helper fixed all of them at once: 0xD3F30, 0xD45E0 and 0xD4700 itself (236 -> 0: it kept
   `this` in ESI only because its callees no longer wanted it in EBX). The same cut in the four plain callers of the
   keyboard's three this=EBX members gained 0xCDAD0, 0xCFDE0, 0xCFCC0, 0xCDDD0, 0xD0060; SetupMeter 0xFA4E0's one
   caller too. When a register loser has few DIRECT callers and they are plain frames, wrap those calls first;
   hubscan is for hubs whose direct callers are themselves aligned.
2. The cut fails where the direct caller's harness MATCH depends on its frame: FeViewDrawPasses 0x42AD0 (R7b pad)
   went 0 -> 17 with a wrapper around FeViewPassA. Check `tuscore.py --cmp` on the caller's TU first.
3. **An unread scalar parameter (or an unused `this`) is dropped by the whole-program link with the caller's push.**
   Signature: harness MATCH through PIN_FUNC, ltcgfull `ret` for the game's `ret N` (convroots: game `stack[+4] ret
   0x4`, ours `stack[-]`). A one-member POD by value keeps `ret 4` (esc688's aggregate rule, stdcall too):
   0x88230 `SMaskViewArg`, 0x1E180 `SProfileArg`.
4. **A READ parameter the game keeps on the stack where the full link picks a register:** `CONV_STACK_ASM(param)` /
   `CONV_STACK_THIS()` (core/conv.h, dead asm) in the body; the harness had the stack form only through a driver pin.
   0xC3D00, 0xA5EE0 (+0xA5500), 0x44860 (convention only).
5. **A callback table that only exists as an `extern` is not an address-taking reference.** g_2dTextDraw 0x3A7ADC,
   g_2dTextBoxDraw 0x3A7B18, g_2dTextDrawB 0x3A7B80, g_2dRectDraw 0x3A7BCC were defined nowhere in src/; ltcgfull's
   zero stand-in gave their callbacks register conventions. Defined in src/cg1/render2d/drawtables.cpp (data only,
   no harness): +4. ltcgfull's `address_taken()` never saw them because the XBE flags .rdata / .data executable;
   `B3_LTCGFULL_DATAREFS=1` (opt-in) treats them as data (13 more functions, 4 of them coincidental dwords; not run
   as a full link).
6. ltcgfull links without ICF. `B3_LTCGFULL_ICF=1` adds `/OPT:ICF`: +0x6E730 +0x6EEE0 (the twin flow handlers, which
   the game's linker folded) +0x1B3190, -0x1516C0 -0x1A9930 (unresolved callees make distinct functions identical).
7. progress.py takes ONE filter argument; a second is an argparse error and leaves stale rows in progress.json.

## esc693: native references to D3D globals; decorated names for nativerefs; CONV_STACK pins on roots (2026-11-17)

ltcgfull (libraries) 3333 -> 3347 (+15, -1 = the 0xB4B10 flipper); harness 3443 unchanged. Report:
docs/research/batches/esc693.md. No behaviour change.

1. **Library globals that the game's native code references must escape in the whole-program link.** RenderWare's
   native objects use the XDK's inline state setters, so they reference `D3D__DirtyFlags` 0x35FB50 (99 references),
   `D3D__RenderState` 0x35FB58 (24) and `D3D__TextureState` 0x35D498 (46) directly. With no RenderWare in ltcgfull,
   LTCG saw every reference and hoisted `mov edx,[D3D__DirtyFlags]` above the `rep movsd` into the device
   (SetTransform inlined in BeginShapeParticles 0x43020). The native object now takes their addresses: +0x43020
   +0x44470 +0x38200 +0x3B6B0. `D3D__pDevice` has no native reference and must NOT be listed (lost 0x32810, 0x3C810,
   0x40660). nativerefs.py writes `_Name  # data 0xVA ptrs=N` rows for D3D / XGRPH `data` rows in symbols.csv whose
   notes start with the decorated name; `B3_LTCGFULL_NATIVE_DATA=0` turns them off.
2. **nativerefs can only pin what symbols.csv names with its decoration.** `nativerefs.py --unnamed` lists the native
   call targets without one: D3DResource_Release 0x34C8A0, D3DDevice_SetTransform 0x34D410 (pinned: +0x405F0, the game
   pushes both arguments), the fastcall SetVertexShaderConstant1Fast 0x34F8A0 / SetRenderState_Simple 0x355360
   (`@Name@N` rows, now declared `__fastcall`). C++-named rows pinned through `/ALTERNATENAME` changed nothing.
3. **A NONMATCHING root with a register the game does not have is a one-line pin** (esc692 rule 4 on roots from
   convroots_losers.tsv): CONV_STACK_ASM in 0xE9DA0 (+3), 0x180EE0 (+1), 0x1AE6F0 (+1), 0xB8730 (self). Roots where the
   game has a register ours lacks (0xBFCB0 EBX, 0x12FA40 ECX, 0x1871E0 / 0x19AAC0 / 0x181780 / 0x184BE0) follow their
   own bodies. Forwarder cut CallLayoutBoxEndAt in Func_E12D0: +0x1588A0.
4. **Deny-all relink + blame, once per batch**: `escblame.py cands --deny-ok`, one `relink --deny`, `blame`; keep the
   globals with `L=[]`: 8 data_noescape rows, +0x12790 +0x1C72F0 +0x1C7960 (the deny-all relink itself lost 46).
5. `B3_LTCGFULL_DATAREFS=1`: 9 more exports, 0 gained / 0 lost; no further callback table to define.
6. gap3's NAMING rows for library callees say nothing (the game side is unnamed); read `dllcmp.py --game --mask`, whose
   masked score counts unresolved-array displacements (a function can show 30 and be a MATCH in ltcgfull's compare).

Not fixed: 0x175360 (22 -> 18, seg/node registers), library-internal conventions 0x3BFB0 / 0x3D500 / 0x1C8DA0, 0x1AABD0.

## esc694: one view per game object, real types, stdcall members; main must be referenced; fullwhy.py (2026-11-17)

ltcgfull (libraries) 3347 -> 3351 (+4, 0 lost); with `B3_LTCGFULL_NATIVE_CALLED=1` 3357 (+12, -2), opt-in. Harness
3443 unchanged. Report: docs/research/batches/esc694.md.

1. **Read the diff of every harness-MATCH / ltcgfull-differs function first** (`tools/fullwhy.py`, ~1 min, no
   compile). fullgap / convroots hide the cheapest class, `instructions agree but addresses map inconsistently`
   (9 of 95 rows).
2. `orig A -> new X and Y` = two extern names for one game object used in ONE function: in that TU, a view macro of
   the containing object (0x71AF0: `#define g_feLobby (*(CFeLobby *)&g_widgetMgr.m_w61C0)`; 0x165F0 g_raceClock over
   g_world). Not when the game writes the bytes twice (0x1BFD0: under one name the first store run is dead).
3. `new X <- orig A and B` = an object declared smaller than it is read (0x19AE10: three lock slots `extern int`,
   read as 16-byte CLock). Give it its real type. On a one-past-the-end loop bound it is a false conflict (0x17EE00).
4. An unresolved member call whose `this` the game pushes (`push obj` vs `mov ecx,obj`; the callee body is a draft
   outside the link): declare the member `__stdcall` (0x69340 CExtrasCredits::Show, 0x6EBF0 C_vt_003ABFA4::Activate).
5. **A function with no reference in the whole-program link is treated as called-aligned (R7b)** and never realigns
   as a provider. ltcgfull's main had none (the game's native mainCRTStartup calls it at 0x1D27EF), so it lacked the
   game's `and esp,-8`. `B3_LTCGFULL_NATIVE_CALLED=1` references it: main, Update 0x165F0 and six functions below it
   gain; 0x1C8C10 CRenderTarget::Create (loses its realign; chain main -> Init -> CGraphicsManager::Construct 0x3C8A0
   -> InitBlurEffects -> CreateEffectTargets) and 0x1AA990 (gains a pad) are exposed: they matched only because
   nothing below main was aligned. Make it the default once those two are fixed.
6. A provider needs no W marks in callees the game does not mark: test unmarked objects in a sublink first.
7. convroots' `ebx(fwd ..)` rows next to `__aulldvrm` (returns the remainder in EBX:ECX, unresolved in ltcgfull) are
   false.

## esc695: a W function realigns itself only with one call site; main referenced by default (2026-11-17)

ltcgfull default now references main: 3358 (vs the main-referenced esc694 run 3357: +1 0x1C8C10, 0 lost; vs the old
default 3351: +8, -1 = 0x1AA990, a lowprio debug function that matched only in the unfaithful link). Harness 3443.
Report: docs/research/batches/esc695.md. No behaviour change.

1. **Who aligns for an 8-aligned (W) function is decided on the call graph as written, before inlining, by its
   number of call sites.** ONE call site: the W function realigns itself (`push ebp; mov ebp,esp; and esp,-8`) and
   makes nobody NEED, even when its caller chain is naturally aligned below a provider. TWO OR MORE (two calls from one
   caller suffice): it becomes aligned-entry; its caller and every caller above it, transitively up to the provider,
   become NEED and pad (`sub esp,0x10` for 12 bytes of locals, `push ecx`), and the W function loses its `and esp`.
   Calls through one inline helper count as the helper's single call site. This replaces ltcg-conventions.md R7b's
   "depth 1 only". Toys (chain Entry -> A0 -> A1 -> B2 -> C3, C3 with a live align(8) local): B2 calls C3 once -> C3
   `and esp,-8`, no pads; twice -> C3 no `and`, A0 and B2 padded; members, explicit __stdcall, dead locals alike.
   Toy source in docs/research/batches/esc695.md.
2. **Lever:** an aligned-entry W function in our link that realigns in the game (lost `and esp,-8`, harness MATCH):
   give its callers ONE call site, a TU-local `static inline` wrapper around the call. 0x2ECC0 CreateEffectTargets
   calls CRenderTarget::Create 0x1C8C10 three times; through `CreateTarget()` Create realigns: MATCH. The reverse (ours
   realigns, the game's is aligned-entry with one visible call site) = the game had a second call site (a caller not
   decompiled, or a call the draft dropped).
3. A dead double (CONV_ALIGN_NEED) is not subject to the count: with one call site it still makes an aligned caller
   pad (0x1AA990 pads for ResetLighting 0x188CF0). Use it only where every aligned caller pads in the game.
4. A `// FUNCTION:` annotation binds to the next definition: helpers go above it (tuscore `LOST .. (0 symbols)`).

False leads (do not repeat): stack parity (the game's chain is 8-aligned at every call by frame size, and parity never
makes a callee aligned-entry); link order; Create's own aligned objects (`__declspec(align(8))`, CONV_ALIGN_OBJ,
`extern inline`). esc694's "an unreferenced function counts as called-aligned" does not hold for main: in the old
link nothing below main was aligned at all.

## esc696: alignment pads follow link order; dead doubles in the target; one view per block (2026-11-17)

ltcgfull (default) 3358 -> 3361 (+3, 0 lost); `--order addr` 3366 (+7 -2 against path order: +0x1633F0 +0x174960
+0xFF160 +0x118E30 +0x1C0790 and the flippers 0x5F4A0 / 0xB4B10, -0x76010 -0x8A730), build/esc696_ltcgfull_libs_addr.json.
Harness 3443. Report: docs/research/batches/esc696.md. No behaviour change.

1. **Alignment pads in a whole-program link depend on the order of the objects on the link line.** Whether a function
   is aligned-entry can flip when an object holding another caller of a shared W callee moves in front of or behind
   it. Sublinks with unmodified source: camera/camerarig, camera/cameratuning, race/crashcamera, race/playerflow,
   ai/aiplanner, vehicle/vehiclemodel in game address order: KeyUpdate 0x1633F0 `push ecx; push ebx` (the game's pad);
   reversed: no pad. Of 19 vehicle objects only vehiclemodel (callers of KeyAcquire sharing Score 0x173790 / KeyLookup
   0x175570 with KeyUpdate) flips it. Before giving a function a dead aligned object for a pad missing only in
   ltcgfull, sublink its chain (target, callers up to the provider, other callers of its W callees) in address order
   and reversed: a pad that follows the order is not a source problem.
2. A function whose pad is missing although its callee carries CONV_ALIGN_NEED: a dead double in the target itself
   made its real aligned callers align for it (0x179FD0 SetupBoostFx, 0xE8B70 SetItemsOfType). Unproven whether that
   is the cause or masks an order effect (follow-up: remove and re-run --order addr). Not where the target has three
   or more W callees: the own object makes it a provider (0x174960 KeyAcquire gets `and esp,-8`).
3. A sublink root is an aligned context: alignment sublinks need the chain up to the real provider (CFlowPartState::
   Update 0x165940 and its caller's TU race/playerflow).
4. fullwhy `orig A -> new X and Y` on CODE addresses: check symbols.csv for "ICF-folded twin" first (0x1B3190,
   0x6EEE0, 0x6E730).
5. One function may mix a block's view with its separate extern names in the harness (adjacent stand-ins) but not in
   the whole-program link: all accesses through the view (0x6DAC0 CLobbyFlowState::HandleResult).

Open: CMusicStream::Stop 0x155C00 takes `this` in ESI in the game and ECX in ours; that one root explains five fullwhy
rows (0x155C00, 0x153310, 0x16D00, 0x152ED0, 0x155900). 0x14170 DrawDebugString pads for DrawFontString where the
game does not. 0x152720 / 0x1270D0: one extra 16-byte temporary, not alignment. alignscan.py `--callers` with several
VAs died with a TypeError (line 402; fixed in esc697).

## esc697: address order is ltcgfull's default; caller order decides aligned entry; sub --cc fixed (2026-11-17)

ltcgfull default order is now `addr` (3366; `--order path` / `B3_LTCGFULL_ORDER=path` = 3361, another baseline; the
json carries `"order"`). Harness 3443. No source change. Report: docs/research/batches/esc697.md.

1. **A function with one aligned and one unaligned caller in two different objects is aligned-entry only when the
   aligned caller's object comes BEFORE the unaligned caller's on the link line**; the callee's own position does not
   matter (order-only experiments over all 523 objects). 0x76010 Activate (callers 0x6AAC0 in flow/afterrace,
   aligned, and 0x672C0 in flow/resulttitle, unaligned) and 0x8A730 UpdateOnlineScreen (0x96A90 in
   online/C_vt_003AC084, provider; 0x88CC0 in screens/posteventpage): good with the aligned caller first, bad otherwise.
   That is why both match in path order and not in address order.
2. **Open contradiction:** by address the game has the unaligned caller first in both cases and still the good
   frame. Either the game's link order is not the address order for these objects, or "first" is not the link
   position (first IL reference; our C_vt_*.cpp splits are one vtable's functions, not known source files), or a
   caller differs (0x6AAC0 is NONMATCHING, 17). Address order is the better approximation by count, not proven.
   8 TUs overlap another TU's address range, so no lowest-address key can be exact for them.
3. **`ebxhunt.py sub --cc` appended the fresh object at the end of the line instead of replacing it in place**, so
   every `--cc` verdict measured a move. Fixed. A source variant counts only when its object keeps its place and the
   export list is the run's own (set B3_LTCGFULL_OUT for `sub`); confirm with one full run. Re-check older `--cc` and
   `hubscan --try` verdicts that no full run confirmed.
4. A whole-set sublink (all 523 src objects, address order, ~1.5 min) reproduces the full link's frames for these
   functions; small sublinks (3 objects, or frontend/ only) do not.
5. esc696's two CONV_ALIGN_NEED() lines (0x179FD0, 0xE8B70) are needed in address order too: not an order mask.
6. CMusicStream::Stop 0x155C00: ECX in every order tried, including address order; ESI only with audio/musicstream last and
   Stop above Update together (not separated). The game's direct path main -> 0x165F0 -> 0x170B0 -> 0x13EF40 ->
   0x153E50 -> 0x152F30 -> Update 0x155900 is all in src; which entry LTCG takes first is not established.

escblame.py relink takes the snapshot's order from the json; snapshots from before esc697 need `B3_LTCGFULL_ORDER=path`.
tools/mvplink.py still links in path order.

## esc698: the alignment walk and the provider threshold; address order kept (2026-11-18)

ltcgfull (default, address order) 3366 -> 3369 on the current tree (+0x76010; +0x118E60 / +0x12D460 are wave w1's),
0 lost; harness 3445. Report: docs/research/batches/esc698.md (toys under build/agent_esc698/toy).

1. **Order matters only for a provider-capable callee.** A callee with one aligned and one unaligned caller is
   aligned-entry in every object order unless it has >= 4 W call sites below it (the provider threshold: 2 W callees
   called twice or 4 called once; 1 W callee twice + a dead double, or 3 once: not order-sensitive). esc697's rule 1
   holds only for such callees.
2. **What "first" means:** LTCG walks the call graph preorder from the roots, roots in link order (objects on the
   line, definition order inside an object), children in body order; the first visitor decides. A root is an
   exported or otherwise unreferenced function; a non-exported function called from a later object is reached
   through that caller, not as a root; virtual-only functions count at the objects that define them. The callee's own
   position never matters; /EXPORT order does not either.
3. **Game scan** (build/reports/esc698_f1_alignorder.tsv, 280 callees; esc698_f1_dfs.tsv, the walk on the game's
   direct call graph): "aligned caller first by address" is not a rule of the game (3 strict / 8 loose
   counter-examples, e.g. 0xC8A60), and need not be by rule 1. The walk in address order reaches the 4 not-aligned-
   entry callees first from a non-aligned caller: 0 contradictions (reversed order: 1; path order: 0). Address order
   is supported, not proven. With the .CRT$XCU evidence (xcu-segmentation.md) it stays the default.
4. **A harness CONV_ALIGN_NEED() / CONV_ALIGN_OBJ() is a W object in the whole-program link too** and can push a
   function over the threshold: 0x76010 Activate's own macro made it provider-capable; removed, it matches in address
   order (harness unchanged; 0x76110 36 -> 18). Signature: harness MATCH, ltcgfull diff starts with an extra
   `push ebp; mov ebp,esp; and esp,-8`, the function or a direct callee carries the macro. build/agent_esc698/crutch.py
   lists them (today only 0x73AE0, neutral).
5. The 8 TUs whose address range overlaps another's (render/lensflare, C_vt_003B1108, C_vt_003B1188, playercarrumble,
   surfaces, fx/crashrecorder, corona, score) cannot be ordered right by any whole-object order; the fix is the split.
6. 0x8A730 still differs in address order (5 of its 6 member callees count as W/NEED in ours). The opt-in
   `--order file:config/ltcgfull_order.txt` fixes it but flips 0xB4B10: net 0 (build/esc698_ltcgfull_libs_orderfile.json).

## w6a: stack slot order (2026-11-18)

Corrected by "s1x: how C2.Dll orders stack slots": rules 1, 2, 4 and 5.

Toy-proven rules for where VC 7.1 (harness flags) places address-taken aggregate locals in the frame. Report:
docs/research/batches/w6a.md (probe table and spec labels). Tool: `tools/slotrefs.py` (per-slot reference table of a
game or harness listing).

1. **Order = reference count: the highest count gets the lowest address.** Declaration order, init order, first-use
   order, names and scope of a non-sharing local never matter. Each `&x` call argument counts once, even when the
   compiler later reuses one `lea` for consecutive calls.
2. **A tie goes to the local whose LAST reference is earlier: it gets the lower address** (not the earlier first
   reference; esc46/esc50's "first reference ascending" was this tie-break).
3. **What counts:** a load counts after value numbering (three identical reads = one) and keeps the initial store
   alive, so the first read is worth 2; a dead read counts 0; an object with only dead stores gets no slot; an
   aggregate read directly still gets a memory slot. Loops and branches do not weight the count.
4. **Locals with disjoint lifetimes share one slot, ranked by the MAX count of its members**, not the sum.
5. **Size and type do not segregate the order.** Scalars and 8-byte objects pack into the gap just below a 16-aligned
   object: the allocator places by priority from the top of the frame down, so a realigned frame's padding sits at the
   bottom.
6. Consequence: a frame-order difference is a reference-count or last-use difference, i.e. a source difference in how
   often an object is read / written / passed by address; declaration-order / rename / scope variants cannot move it.
   Compare the game's `slotrefs.py` table with ours. Final-code counts are only a proxy for IL counts: 0x185360's U/A
   pair has the same 6/6 final references and last-use order on both sides yet lands the other way round in ours (an
   extra IL reference, or right-to-left argument order in the last-use measure), and 0x1824C0's `rest` sits above two
   less-referenced temporaries in the game, consistent with an optimizer temporary (loop-invariant hoist) ranked after
   the counted objects. For 0x5CA10 / 0x5B670 the permuter's variable-index lever (w4d) fits rule 3: a variable index
   makes element accesses references to the whole array that are not folded.

## w13a: a variable index inside one expression moves the frame (2026-11-18)

0x5CA10 DrawGradientQuads (stylisedtext2d.cpp) 863 -> 735, frame 0x454 as the game (ours was 0x464), 823 insns vs 825.
Report: docs/research/batches/w13a.md. **Correction (w14b, docs/research/batches/w14b.md): the variable-index result is a
value-numbering accident, not a re-read lever** — the same five sites give 735 or 859 depending on the exact mix of
`c[1]` and `c[k]`, a uniform index gives 850, and only w13a's exact variant reaches 735; do not build on it. The kept
source is a `CutPoint(a, b, f)` forceinline helper (the game's inlined CVec2 Lerp 0x485F0 body) at all 12 cut sites:
863 -> 823. The coordinator did NOT keep the `int second = 1` form in src (an always-1
variable index is not plausible source for a NONMATCHING function): src stays at 863. It is a diagnostic: the game's
frame wants those reads as separate loads, so look for the real source form that re-reads (an aliasing pointer, a
member re-read, a helper taking the element by reference).

1. **The lever is a variable index that makes two reads of the same element different loads inside one expression**:
   `pts[3] = c[1] + (c[3] - c[second]) * f` with `int second = 1;` declared once before the quad loop (not
   a constant, not volatile). The w4d permuter result (716/700) reproduced in plain source: 7 sites 730, only the five
   cut-expression sites (arm 1 `pts[3] tex[3] pts[5] tex[5]`, arm 2 `tex[3]`) 735, only `cols[second] = cols[0]` and
   `pts[1] = c[second]` 863 (no effect). A variable at EVERY `[1]` site is 897, at all sites of the same value
   (`c[second]` for each `c[1]`) no gain: it is the MIX (`c[1]` next to `c[second]`) that is not value-numbered into one load.
2. **What does not work (0x5CA10, each measured)**: an index-parameter helper `Edge(src, i, j, f)` (`__forceinline`,
   literal i/j at the call: the inliner substitutes constants before the reference count; 869); arrays reached through
   pointer locals `CVec4 *cols = colsBuf` (967: the arrays move to the top of the frame but in the order tex, pts, cols,
   the game has cols, tex, pts; init order of the pointers does not matter); a running strip counter `n += 2` with
   `cols[n]`, `pts[n]` (1033: 765 insns, the arms merge differently); a 2-trip `for (j = 0; j < 2; j++)` over the pair
   (VC 7.1 DOES unroll a constant 2-trip loop completely, 824 insns, but the frame shrinks to 0x334 and the pts / tex store
   order interleaves: 978, two loops 1038).
3. **Left in 0x5CA10 (735)**: register homes of the parameters. The game has uvs=EDX and corners on the stack; ours span=EDX,
   corners=ECX, uvs on the stack. Cause (R2: a register parameter needs its register free from entry to its first use):
   our preheader computes `lea edx,[eax+2]; mov eax,0xAAAAAAAB; mul edx` (the /6) before the uvs value is consumed, so EDX is
   not free; the game keeps count in ESI from the `cmp esi,4` onward (`mov esi,[ebp+0x14]`) and does `mul esi` after
   forming corners-uvs and uvs+0xC. No source form found that moves count into ESI (w4d: q placement, declaration order,
   CONV_STACK all unchanged or worse).
4. **PromptDrawB 0x5B670**: `for (i = 0; i < 2; i++) cols[i].v = LerpCall(.., cols[i], t).v` (the variable-index idea on the
   cols[2] array that sits at 0xA0 in ours, 0x60 in the game) 805 -> 960; reverted. tools/slotrefs.py stops at the first
   `ret`, and PromptDrawB has an early return before its frame is used, so its game table is one row: pass
   `--slots` ranges or cut the listing.

## w16a: register allocation order (2026-11-18)

Toy-proven (build/agent_w16a, about 190 toy functions in 13 batteries; report docs/research/batches/w16a.md). Tool:
tools/regwebs.py (webs per callee-saved register, game vs ours; --scan = pure home swaps among the near misses).

1. Inside a block: most uses -> ESI, then EDI, EBX, EBP; ties to the value defined first. A definition counts +1,
   a stack parameter -1 (it needs two more uses than a local). A re-assigned variable is two values.
2. Uses that CSE removes do not count. A read through q = p + K counts for q even when emitted as [p+K+d].
   Moving a field read between a base pointer and a sub-object pointer is the lever (0x172FA0 15 -> 1).
3. Across blocks: a loop use is worth 4-5 plain uses; an if-arm use 0.75-0.87; a value competing with a
   block-local one from another block needs about 2.5 times its uses; equal counts go to the range covering fewer
   blocks. So `this` / a long-lived stack parameter lands in the last register when block-local values are dense.
   (Measured at points; two toy results do not fit one per-block factor: open.)
4. The lowest-ranked value has no register. A stack parameter is re-loaded (looks split); `add r,K` for q = p + K
   means p lost its register to q, `lea` + store means q lost (V04 0x15C130: one counted use apart).
5. A zero used 3+ times across calls is one register value for bytes and dwords, in EBX if any byte store uses
   it; cut by a higher-ranked value it is re-made with a second xor and its byte stores become immediates.
6. Scratch registers rotate EAX -> ECX -> EDX per new short-lived value in source order, across calls and blocks;
   immediates, float ops and memory compares take no turn; a load only tested against zero takes EAX out of turn;
   emission order can differ from allocation order (hoisted loads).
7. A register argument of a pinned callee takes that register before rule 1 (0x113890).

## w17: limits of the register-allocation rules

Wave w17 (2026-11-18) applied the w16a rules to 12 `regwebs.py --scan` near misses (scores 17-70) and found no
MATCH (reports docs/research/batches/w17a.md .. w17d.md). Counter-examples to rule 1 (most uses -> ESI first):
- 0x59D20 CB3HUDTakedowns::Init: the game gives EDI to the player/pool group (2+2+4 uses, pool spilled and
  reloaded) over `view` (5 uses + definition); ours follows the rule.
- 0xBCBA0: the game gives ESI to idx (37) over the entry-pointer reload web (56).
- 0x128D40 CPhysicsDebug::GetBox: equal counts on both sides, part/this swapped ESI/EDI.
- 0x178E10: one c0/e0 ESI/EDI swap; a first-mention tie-break (in the AISplineEval call) is a guess, untested.
Common thread (unproven): the heavier value is spilled-and-reloaded, strength-reduced or starts later than the
lighter one. A toy for "a spilled + reloaded web ranks below the first-defined value" is the next step.
`--scan` false positives: 0x755E0 pairs webs by start order, so same registers with another pre-header init
order (game [46779C, 467B86, 56C850], ours [46779C, 56C850, 467B86]) show as 4 swaps.
Other findings: 0x147800's remaining diff is rule 5 (the game's zero sits in EDI with immediate byte stores, ours
in EBX with `bl`); five source forms left it at 30. A caller's harness MATCH that only passes a register
parameter through is no evidence for the callee's convention (0x1CC130). In an inlined lerp helper,
`const CVec4 &a = pts[i]` costs a dead `add reg,base` per reference: index a `pts` local with `unsigned` index
locals (0x1632E0 111 -> 107). 0x13FE10: the game keeps a `float *vol[8]` stack array that ours promotes to
registers.

## r1: `[pointer + stepped offset]`: a source offset inside the zero-trip guard; register-pair order is history (2026-11-21)

Question (f31a / f32a): the game reads a float array as `[eax+ebx]` (pointer, stepped offset) where every draft gives
`[ebx+eax]`. Toys: build/agent_r1/lab1..lab12.cpp (docs/research/batches/r1.md has the table).

1. A compiler-made strength-reduction temp T for `K + i*4` is the BASE against any pointer held in a register
   (`[T+X]`): named local, CSE'd member re-read, loop-carried variable, inline accessor, any spelling of the sum, any
   loop form, any index type that still strength-reduces (`int`, `unsigned`; `short` / `signed char` do not), /O1,
   /Ox, /Oa, with or without /GL. Only a loop-invariant register (`this`) precedes it. A single-use load folded into
   the address is always the index (`[T+load]`).
2. A SOURCE offset variable is the INDEX against a register pointer (`[X+off]`) and the base against a single-use
   load (`[off+load]`), however the sum is written. Its initialisation sits where the source puts it: before the
   zero-trip test in a `for` init, after it when the variable is set up inside the guard of a do-while:
       i = 0;
       if (count > 0) { int off = K; do { ..; i++; off += 4; } while (i < count); }
   with `count` the same member chain in both places (entry `test cl,cl; jle`, bottom `movsx; cmp; jl`). Game
   signature: `mov reg,K` right after the `jle`, `[ptr+reg]` at the multi-use sites, `[reg+ptr]` where the pointer
   is loaded for one access, `inc i; add reg,4` at the bottom. Mvp_CrashParts_123000 0x123000 5 -> MATCH (both
   damage loops; `off += 4` before `i++` or `++i` in the condition: 12; the guard around a `for`: 94).
3. The same rows with a compiler-made offset exist too (CPartDyn::Func_12C860 0x12C860: one offset register shared
   by four arrays; a source `off` there scores 145-197). In a toy a compiler-made offset turns pointer-first only
   when the function has already strength-reduced loops with the same body: mixed after one such loop, the game's
   whole pattern after two; small earlier loops, straight-line copies, later loops and inline accessors change
   nothing. The base/index order of two register operands is state the optimiser carries through the function, not
   a property of the address expression: stop varying the expression after a handful of forms.
4. Toy hygiene: without an aligned frame the offset lands in EBP and VC emits `[eax+ebp]` whatever the internal
   order (EBP as base costs a displacement byte). Give a base/index toy an aligned local passed to a call.

## w48i: a CVec4 helper that returns by value leaves a second slot; write it through a reference (2026-11-21)

SFxCarRows::Func18A170 (0x18A170, world/vehiclefire) 747 -> 653, instruction count 492 -> 496 (= the game's), harness
world/vehiclefire (0 lost). The streak loop was `CVec4 dir = SphereDir(yaw, pitch, ySquash); dir *= rad;
CVec4 out = dir * velScale; CVec4 p = TransformPoint(box, dir);`. The game has ONE 16-byte local there:
- the three scalar stores of the direction (`movss [esp+0x10],xmm3` ..), `movaps xmm0,[esp+0x10]; mulps` (the `*= rad`),
  `movaps [esp+0x10],xmm0` (stored back in place), `out` read from the register, and after TransformPoint the
  result's dword copy lands in the SAME [esp+0x10] (`mov edx,[esp+0x30]; mov [esp+0x10],edx`), the position stored
  to the segment from [esp+0x10..0x18]: `p = TransformPoint(box, p)`.
- With a by-value returning helper (`SphereDir` -> `SphereDirOf`) ours kept the direction at [esp+0x180], the scaled
  product at [esp+0x70] (the by-value return temp of `operator*=`, which VC7.1 keeps as the variable) and the position
  in a third slot: two extra slots, the by-value argument-copy slot moved to the hot area, 16 bytes of frame.
Lever: `static __forceinline void SphereDirInto(CVec4 &d, float yaw, float pitch, const float &ySquash)` (the trig
struct still passed by value to the inner helper: the game's integer argument-copy rows stay), `p *= rad` (member
`operator*=`, not `dir.v = ...`: the `_mm_set1_ps` form changes the splat set-up), `p = TransformPoint(box, p)`.
747 -> 705 (streak loop) -> 653 (the sparks loop `sv`, same form). Check before using elsewhere: the game's
`movaps [esp+K],xmm0` after a `mulps` goes back to the slot the previous scalar stores wrote.
Not the same thing as the 0x5CA10 LerpAB temps (the game really has seven result slots there).
Also: `seg->inner = 0.0f` before `seg->outer = q2.x` (the game stores +0x24 then +0x20: 747 -> 742). VC sinks the
`seg->time = time` store (a value already in a register) to just before the last constant store whatever its
source position (before/after the pos stores: same 742); the game does not.
Negative: skew vector reusing `wgt`'s slot (685, reverted); 0x12AC0 body = matrix + 0x80 / matrix = body - 0x80
(362 / 334): the allocator ranks the in-place-derived `body` above `matrix` however they are derived.

## switchcheck.py: switch tables the harness cannot see (2026-11-25)

A harness MATCH does not check a switch's case values when the switch compiles to a table. harness.py masks
addresses, and the jump table and byte index table are data that VC 7.1 places after the function's code. A
wrong `case` label gives the same instructions, and only the table differs. FlowOptionsResult 0x674A0 had
`case 65` where the game has `case 64`. The game's `add ecx,-6; cmp ecx,0x47; ja; movzx ecx,[ecx+0x67620];
jmp [ecx*4+0x67604]` has byte table entry 3 for 64 and the default for 65. The function matched in the harness,
but the PC port froze after Crash mode's totals. A compare-tree switch is safe: its case values are `cmp`
immediates, and harness.same compares any number that is not an image address on both sides.

`python tools/switchcheck.py [tu ..] [--va 0x..] [--nonmatching]` works from the last harness builds, with no
compile, in about 15 s for the whole tree. It writes build/reports/switchcheck.tsv. For each `jmp [r*4+T]` on
both sides it walks back to find:
- a byte table `movzx r,byte [s+B]`;
- the range check, one of `cmp r,N` + `ja`/`jae`, `mov edi,N .. cmp r,edi` (0x1A4260), or `and r,M`;
- the bias, one of `add r,-k`, `sub`, `dec`, `inc`, or `lea r,[s-k]`.

If the bound sits in a register set in another block (0x7CF30's `cmp eax,ecx`), the tool reads the byte table up
to the next table or up to the first byte that no dword entry backs.

The tool maps each case value to its arm as an instruction index. In a MATCH the indices are the same on both
sides. In a NONMATCHING function they are aligned through the address-masked instruction diff, so the tool
compares the case partition first.

Kinds, MATCH: CASES (a wrong label), ARMORDER (the arms call the same callee, so only the block order
differs), DEFAULT, RANGE, COUNT, UNRES. Kinds, NONMATCHING: GROUPS (a value shares its arm with values other
than the game's), SHAPE, and ARMS? (weak: mostly alignment noise). Tests: tools/test_switchcheck.py. With
`--build`, the test builds a scratch copy of the TU with `case 65` under build/test_switchcheck/. The harness
says MATCH, and switchcheck says CASES `64: i86@0x675ca / def; 65: def / i86@0x675ca`.

First tree-wide run, 2026-11-25: 286 MATCH functions and 146 NONMATCHING functions have tables.
- **0x722C0** C_vt_003AC054::Open (screens/raceintro): case 4 was text 0xFD and case 5 was 0xFC. The game's byte
  table 0x72468 gives 4 -> 0x72367 (`mov eax,0xFC`) and 5 -> 0x72360 (0xFD). This was a behaviour bug, and an
  earlier attempt had already "tried the case 4/5 labels swapped". The fix keeps the 0xFD arm first in the
  source (`case 5:` before `case 4:`), because VC lays out the blocks in source order. MATCH kept.
- **0x1B43C0** CSaveDevice::TranslateError: the full-disk arm is ERROR_HANDLE_DISK_FULL (39), not
  ERROR_DISK_FULL (112, which falls to the default). This was a behaviour bug, now fixed. MATCH kept.
- **0x68C50** C_vt_003AC1DC::OnMessage: ARMORDER. The game puts case 0x1B's body (Func_7EE90) before case 0x1A's.
  The harness accepted the crossed blocks because it also masks call targets, and the address mapping stayed
  consistent 1:1. The fix writes `case 0x1B` first. MATCH kept.
- **0x76FD0** ForceCompletion (NONMATCHING, GROUPS): the takedown and time arms are cases 3 and 4 (the table at
  0x771B0), not 2 and 3. Cases 2 and 5 do nothing. This was a behaviour bug, now fixed. The score stays 76.
- Open: **0x1BDE00** BuddyStateCallback (MATCH, CASES). Behaviour is the same. The game's table sends 1 and 2
  straight to the `return` and login arms, while ours sends them to the default, whose `if (event == 1/2)`
  tests lead to the same code. Two forms were tried. `case 1: case 2:` labels on the default changed nothing,
  and a second `switch (event)` scored 56. **0x923F0**: ours tail-merges the case 4 and case 19 PollDialog4
  arms, which the game keeps apart. **0x57040** StepBarWidget: ours has a byte+dword table where the game has a
  plain one.

Rule: run switchcheck.py before a play build, and after changing a switch in a harness-MATCH function. When
two arms swap with the same callees (ARMORDER), reorder the case bodies in the source. The table order follows
the case values, and the block order follows the source.

## argroles.py: crossed call arguments the harness cannot see (2026-11-25)

Several front-end drafts passed arguments in the wrong roles and still scored as MATCH or near misses. SetupPanelEx
0xFAD30 got the panel's size as its anchor (C_vt_003AB520::Select 0xEAA10). FeSetPulseRect / CFeFlashSprite::Init
had anchor and size crossed at six sites of 0xDB4E0. FeListUpdate 0xEC2E0 pushed every bar's position as its
size, and C_vt_003AB520::Setup 0xE9DA0 allocated the tab labels on `m_layer` where the game has `m_layer + 1`
(`inc eax` before CFeTexDict::Alloc). The harness cannot see any of this. It masks addresses, so it does not
see which global a vector was built from. Two CVec2 locals passed by address differ only in the stack slot each
register points at. When the slots' contents were swapped together with the names, the code is identical.

`python tools/argroles.py [--tu S ..] [--va 0x..] [--callee 0x..] [--all]` works from the last harness builds, with
no compile, in about 55 s for the whole tree (4230 functions, 17689 paired call sites). It writes
build/reports/argroles.tsv. Every argument of every direct call is described by where its value comes from, on
both sides:
- `I:` integer immediate, `F:` float constant (compared by value), `A:0x..` a global (ours via the harness map
  and symbols.csv / `// 0x` comments, as fieldcheck.py --abs), `M+d` field load, `L+d` field address,
  `in:reg` entry register, `arg+d` incoming stack argument, `ret` a call result, `+k` an add / inc / dec,
  `op:` arithmetic.
- The address of a local is described by what the function stored at +0 / +4 before the call: `S0:` / `S4:`
  tokens. Esp is tracked linearly through pushes, `sub`/`add esp`, callee-pop calls, `and esp` and ebp frames.
  A pushed argument is a store to its slot, so `push` and `mov [esp+k]` set-ups compare alike. Stores made
  after the `lea` / `push` count; SUiPanel::Init's origin at 0xDBE9A is stored after its address is pushed.

The roles are the callee's convention (tools/convprobe.py): its argument registers, XMM argument registers and
stack slots. Sites pair per callee, in order when both sides call it equally often, else greedily by
similarity. The tool reports three kinds of row:
- CROSS: two roles exchanged. Game r1 ~ ours r2 and game r2 ~ ours r1 (Jaccard >= 0.34 each and clearly better
  than the straight assignment; `hi` when both >= 0.6). Or one way exact while neither straight pair shares a
  token (0xDC0B9's zero vector came from xmm6 = 0 of an earlier block).
- ADJ: the same tokens but for an add / inc / dec (the layer bug).
- DIFF (`--all` only): nothing shared.

The conv column reads SAME/DIFF (the register sets), `callee-MATCH`, and `body` or `standin`. `body` means our
DLL's callee has the game callee's mnemonic shape (ratio >= 0.9). Only with `body` does a register mean the same
parameter on both sides. A driver stand-in may assign registers in another order. Stack positions follow the
declaration in either case.

Validation: the pre-fix sources of 8cc2acb8 and 33141712, built into scratch harness dirs (`--dir
build/harness/<dir> --file <copy.cpp>`), give the known bugs:
- Select's SetupPanelEx: CROSS hi;
- all four Alloc layer sites of 0xE9DA0: ADJ;
- 6 of FeListUpdate's 8 CFeBarSprite::Setup sites;
- 5 of 0xDB4E0's 6 FeSetPulseRect / Init sites.

The current tree gives no ADJ row: all 382 Alloc sites agree. The helpers' paired sites are SetupPanelEx 41,
SetupPanel 3, SetupBar 11, CFeBarSprite::Setup 14, CFeTallySprite::Setup 4, CFeFlashSprite::Init 3,
FeSetPulseRect 4, SetupRect 8, SetupAnchoredRect 11, SetupScaledRect 1 and SetupGradientRect 3. All are clean.

Three new behaviour bugs were found, all NONMATCHING. They are fixed, and tuscore lost nothing:
- **DrawFadeQuads 0x5DD40** sites 0x5B63F (PromptDrawA 0x5AC20, 709 -> 700), 0x5BFCA and 0x5C334 (PromptDrawB
  0x5B670, 724 -> 720). The game passes the caller's `span` (0, h) in EAX, the body's `dir`, and `dir` (w, 0) in
  ECX. DrawGradientQuads 0x5CA10 takes them the other way round (dir = EAX = (w, 0)). The draft passed them as
  for DrawGradientQuads, so the strike-colour fade (prompt styles 4/5) ran across the text instead of along it.
- **CSprite::SetScale 0xF31B0** in CB3GlobeComponent::Slot0 0xC6720, sites 0xC7828 (the end of states 5/6) and
  0xC7AA2 (state 7): the game pushes `1.0f` first and EDI (= 0) last, which is SetScale(0, 1). The draft had
  (1, 0), as at the function's other nine sites. 851 -> 839.
- **CB3TableComponent::Func_ECB60 0xECB60** in BoardShow 0x8BD20 (groupboard.cpp), site 0x8BFC3: anchor c (s+8)
  = (x0, y0) and pivot d (s+12) = (0, 0). The draft passed them crossed. 86 -> 82.

Known false-positive classes (read the disassembly before changing anything):
- `standin` register pairs: the driver stand-in's registers are in another order (PickEventCar, LeaveSubState,
  RenderWater, C_vt_003AB5D8::Init, Func_ECB60's eax/ecx, SpawnDebrisPiece, MakeBasis).
- Output pointers: their slots hold stale values (CalcRiskOfPosition / GetChannelRisk's a/b/c floats, 0x16AAC0).
- A parameter home reused as a local reads as `arg+d` on one side only (WStrCopy 0xEFB62's `[ebp+0x10]`,
  FeTallySetMode 0xB6793's mode).
- Callees whose register sets agree while ours maps them differently (CStreak::AddSegment 0x182072).
- Commutative callees (CVec4::Dot).
- Values the linear def search cannot resolve (`in:esi` vs a field address: 0x1769AC).

Rule: run argroles.py before a play build, and after writing or changing calls to helpers that take two or
more same-typed pointers (CVec2 anchor / pivot / size, CVec4 colours) or a layer. For a CROSS row, check the
game's register / push order against the callee's own entry code: which register it loads `.x` from first.

## f41a: a callee draft's CVec2 pads its caller in the whole-program link (2026-11-27)

Report: docs/research/batches/f41a.md. Snapshot build/ltcgfull_f41 (3533), relink f41a_final 3536, 0 lost.

1. **A link-only frame pad of 4 can come from a NONMATCHING callee's vector type.** DetectAndScoreNearMiss 0x194EE0
   matched in its harness and differed in the link by 17 stack-slot rows (`sub esp,0x10`, every local 4 higher; the
   game `sub esp,0xc`). Its callee DetectNormalNearMiss 0x195DD0 (a NONMATCHING draft, link score 707) built its 2D
   vectors with core/vec2.h's CVec2 (`__declspec(align(8))`), so the callee was W / NEED (ltcg-conventions.md R7b)
   and the caller padded for it. With a TU-local 2-float struct without the alignment (`SNearVec2`, same members
   and operators) the callee's code is the same instruction for instruction (707 both ways: its `and esp,-16` comes
   from the CVec4 difference) and the caller's pad is gone: 0x194EE0 link 17 -> 0. The harness never showed it: the
   driver's stand-in for 0x195DD0 holds no aligned object.
   Rule: for a harness-MATCH function whose only link rows are `!s` with a frame 4 bigger, list its direct callees'
   bodies in src/ and look for CVec2 / double / CONV_ALIGN_NEED in the ones that do NOT match; the game's callee is
   not W when the game's caller does not pad. The reverse (a pad the game has and ours lacks) is the same check.
2. **Eager `add esp,N` after every cdecl call, deferred in the game, is the same kind of context difference.**
   ShowDiscError 0x214B0 (link 63): ours cleans the stack after each wsprintfW / RwObjectRelease, the game defers.
   Callee-removal relinks on scratch copies (one call removed each): without D3DDevice_Clear 0x34C2E0 the deferral
   is back, without the two DrawFontString 0x1C1250 calls too; removing RenderWater, HudBeginBatch, Set2DMode,
   Flush2D, HudEndBatch or HudFontTextWidth changes nothing. So the eager clean-up needs BOTH d3d8ltcg's Clear and
   DrawFontString among the callees. Open: which of the two our link treats differently from the game's (Clear is
   library code; DrawFontString scores 0 in the link). Not a source form of ShowDiscError.
3. **Negative, 0x14170 DrawDebugString's pad** (g19 / f38ab's open case): not the `(double)` sprintf arguments of
   its caller AppCallback14470 0x14470. With the three sprintf calls written without the cast, and with them
   removed altogether (relinks f41a_x2 / x3), the pad stays.
4. **Negative, 0x2AEA0 ReceiveSnapshot's memcpy operand loads** (link 2: the game loads the source pointer, then
   the destination; ours the reverse): `src` in a local, and size / src / dst all in locals in the game's order:
   same rows. An unrelated object added early on the link line that only reads g_snapshotInData did not move the
   two loads and flipped the function's OTHER load pair (base / size: 2 -> 7). The order follows the link's symbol
   numbering, not the source: a layout flipper (f38a), leave it.
5. **D3D::BlockOnTime 0x351770** (root of 0x3BFB0, 0x3D500, 0x1C8DA0: game time=EAX + one push, ours two pushes):
   the body is the same code with `time` loaded from the stack into EDI. Our link holds the game's four game-code
   callers (0x322F3 BuildEffectDome, 0x3C029, 0x3D57C, 0x3D5FD: the inlined Lock2 / LockRect bodies) and the same
   library callers, plus library functions nobody calls (D3DDevice_Reset, _PersistDisplay, _SetTile, ..:
   `/OPT:NOREF`). A relink with `/OPT:REF` (`B3_LTCGFULL_LINKFLAGS=-OPT:REF`) drops those dead callers and
   BlockOnTime still takes `time` on the stack: the dead library callers are not the cause. `/OPT:REF` as a whole is
   +3 (the ICF twins 0x6E730, 0x6EEE0, 0x1B3190) -6 (0x2D4B0, 0xFC3D0, 0x16C370, 0x16C390, 0x1A9930, 0x1AD5E0).
   Open; BuildEffectDome 0x32020 is the one game-code caller that does not match (354).
6. **tools/ltcgfull.py "ambiguous"** = the annotation's symbol substring matches two symbols in the whole-program
   map. 0x115C0 `??XCVec4@@` and 0x11610 `??DCVec4@@` also matched the CVec4-operand overloads; with the float
   overloads' full decoration (`??XCVec4@@QAE?AU0@M@Z`, `??DCVec4@@QBE?AU0@M@Z`) both score 0 in the link.

## f42a: near misses with few attempts: what the audits did and did not explain (2026-11-27)

Batch docs/research/batches/f42a.md. Nine functions, no MATCH; one score gain (CStreak::Update 0x35A80 23 -> 19).
The findings are mostly negative and are here so the same leads are not followed again.

1. **Stack packing follows scope, and a copy does not keep two locals apart** (0x35A80). The game's frame has
   `limit` alone at +0x20 while `max`, the `r` locals of the two inlined Vec4Min and `d` share +0x30. With all
   three CVec4 at function scope VC packs `max` with `limit` (the `limit = max` copy stays as a load and a store of
   one slot). `limit` in a block scope with the statements that use it changes the packing (max, limit and d in
   one slot, `r` in the other) and puts the entry `push esi / push edi` where the game has them (23 -> 19); a
   `static __forceinline` helper holding `limit` as its own local is the same code. `max` in its own block (f38m)
   and one scratch variable for max and the direction (limit +0x30, r +0x40, frame 0x44) do not give the game's
   packing. Open: what keeps `max` out of `limit`'s slot in the game.
2. **ptrescape ESCAPES-OURS rows are not a lever when the diff sits after the pointers are dead** (0x17FFF0 with
   CTrail::AddPoint 0x365D0, 0x125100 with ApplyForce / Func_151490): a read-through stand-in left 0x17FFF0 at 8
   and moved 0x182920 158 -> 164. Third negative after esc673.
3. **A register pick after a leaf call is not always the callee's clobber set** (0x18C510: game `xor eax,eax;
   mov al,[0x73A19A]` after Func_10A960 0x10A960, ours ECX): the stand-in as `extern inline __declspec(noinline)`
   (COMDAT, clobber-all) changes nothing in vehicle/vehiclemodel.
4. **`cmp byte ptr [m],imm` + setcc split into `mov r8,[m]; cmp r8,imm`** (0x125100): the split survives removing
   every store around it and the stack argument next to it, so it is not an aliasing barrier. 0x120F30 uses the
   same car fields as `m_20E = (m_216 == -1)` and keeps the compare whole.
5. **fullscore FULL-BETTER can be a scorer difference**: 0x66C40 (harness 34, link 20) has the same 12 register
   rows in both builds (`dllcmp.py --game --mask`). Check the rows before treating such a row as a harness gap.
   0xDE220 (FULL-MATCH 33 -> 0): `subscan.py` over core, cg1 and frontend finds no single object that reproduces
   the link's code (only cg1/render2d/sprites moves the sublink score, 1783 -> 1547): a multi-object context.
6. **VC normalises a shared switch arm's place** (0x5FD30): a backward goto, a loop-back and a `goto done` exit all
   give the same layout (the shared arm after the later case); the game keeps it in the earlier case.

## f42b: induction variables set up behind the loop guard; row loads pinned by a dead matrix copy (2026-11-27)

Batch docs/research/batches/f42b.md. Eight functions looked at, two MATCH (ClipPolyPlane 0x1B0C80 51 -> 0,
SetBlurGeometry 0x315C0 54 -> 0), both from reading where the game's loads sit rather than from more variants of
the form already in the file.

1. **A walk register initialised AFTER the loop guard is the compiler's own induction variable** (0x1B0C80). The
   game's loop walks `src` in EDI and `dst` in EDX, but `mov edx,[ebp+0xc]` (dst) sits behind the `n - 1 > 0` jle,
   in the loop preheader, the output step is `mov ecx,edx; inc eax; add edx,0x10` (pointer taken, count bumped,
   pointer stepped), and the code after the loop indexes again (`mov edx,[esp+0x2c]; shl edx,4; movaps
   xmm0,[edx+edi]` for `src[i]`, `dst[count]` through a fresh `mov esi,[ebp+0xc]`). An explicit `CVec4 *out = dst`
   / `const CVec4 *s = src` before the loop is a real variable: it is initialised before the guard, it is spilled
   at the guard and it competes with `i` for a register (ours gave `i` EDI and reloaded the walk pointer from its
   slot at the loop top: 51). Written indexed, `cur = src[i]` and `dst[count++] = ..`, strength reduction creates
   both pointers itself, in the preheader, and `i` disappears into the count-down: 6, all four rows the order of
   the three carry statements at the loop end (`inPrev = inCur; dPrev = dCur; prev = cur`: 0). The earlier note
   had "plain loop with dst[count++]" as tried: it was tried with the explicit `s++` walk next to it, never with
   both indexed. Signature to look for: a pointer load or `lea` between the guard's jcc and the loop head that the
   source initialises before the loop, plus index arithmetic (`shl r,4` / `[r+r]`) on the same array after the loop.
2. **Row loads that all come first and ascending, multiplies in another order, stores ascending at the end =
   a whole-matrix copy into a second local that later dies** (0x315C0). The game loads the four rows of the
   BuildBlurMatrix result into XMM0-3, then scales rows 3, 2, 1, 0, then stores rows 0-3. With `__m128` or CVec4
   row locals VC sinks each single-use load to its multiply (the old note's "forward-substituted" class, 54-223).
   `CMatrix t; t = *p;` gives four load/store pairs; the stores to `t` are removed late (nothing reads `t` from
   memory), after the loads have been placed, so the loads stay ascending and ahead of everything. The rows are
   then scaled into values, `CVec4 r3 = t.row[3] * scale;` .. `r0`, and written `m.row[i].v = ri.v`: MATCH.
   Scaling `t` in place with `*=` and then `m = t` scores 34 (the products are stored and reloaded in another
   order), and the same in place on `m` 78: the by-value `operator*(float)` matters as much as the copy.
3. Negative results, so they are not repeated: 0x16A3E0 (the game keeps the behaviour in ESI and reloads
   m_target / m_owner after the asm Abs; every form that re-reads them, 11 variants incl. forceinline speed
   helpers, reuse of the parameter variable for the tail and int slot locals, keeps `this` in ECX across the asm
   block: 111 against the file's 73); 0x181610 (the game loads `this->def` twice with no store between, EAX for the
   matrix copy and EDX for the steam list: the second load is what pushes the steam block into ESI and the count
   into AL; no source form found that keeps VC from merging the two loads, and esc369's 49 form still costs
   FxUpdatePoints 0x181900 its MATCH); 0x15D7C0 (`*pos += (*vel += acc) * dt` and a named copy of the returned
   value 88, the damped term as a named local first 104, one sum expression 137: the game's `movaps [eax],xmm1;
   movaps xmm1,[eax]` reload is not the by-value return of operator+=); 0x19B1E0 and 0x36250 read only.

## f42c: a bump allocator inlined on its global; a dead int store is an exposed block local (2026-11-27)

Batch docs/research/batches/f42c.md. Seven functions looked at: one MATCH (CTrailPool::Init 0x36250 55 -> 0),
one large drop (DetectAndScoreTailgating 0x1959A0 47 -> 25), five unchanged.

1. **An allocation cursor is the global itself, inside an inlined allocator.** CTrailPool::Init 0x36250 carves
   four blocks out of g_trailMemory. The draft kept the cursor in a local (`int used = (g_trailMemoryUsed + 15) &
   ~15; ring[0].groups = g_trailMemory + used; used = (used + n0 + 15) & ~15; ..; g_trailMemoryUsed = used;`): 55.
   Its signature against the game: the global is loaded EARLY (ours before ring[2]'s count is computed, the game
   after ring[3]'s life load, with `push ebx; push esi` there), the size sums take another register
   (`lea eax,[eax+eax*8]` for the game's EDX) and the last block's address is rematerialised at the end
   (`lea ecx,[esi+g_trailMemory]` after the life copies) where the game keeps it in EBX across `add esi,eax`.
   The matching source is a `static __forceinline` allocator that works on the global and takes the size:
   `g_trailMemoryUsed = (g_trailMemoryUsed + 15) & ~15; p = g_trailMemory + g_trailMemoryUsed;
   g_trailMemoryUsed += bytes; return p;`, called as `ring[i].groups = AllocTrailGroups(ring[i].count / 4 *
   sizeof (CTrailGroup));` four times. LTCG keeps the global in ESI across the four copies because its address
   is never taken (image references: one load, three stores). Measured (tools/variants.py, build/agent_f42c/
   v_36250.txt): the helper with the size argument MATCH; the same three statements written in line on the
   global, or a helper that takes the ring and reads its count inside, 69; f42b's store-order lead on the local
   form (ring[3].groups first, then life[0], then the global) 74-78.
   The whole-program link needs the same fact: ltcgfull /EXPORTs every data stand-in, so the global is reloaded
   and stored per allocation there (relink f42c_r1: 0 gained). With the row `0x003F7318,g_trailMemoryUsed` in
   config/data_noescape.csv the function matches (escblame relink `--deny 0x3F7318` on a build/ltcgfull_f42
   snapshot with the three new objects: 3542 -> 3545, +3 -0 = f42b's two and 0x36250).
2. **A dead `mov dword [slot],0` into a spill slot is an address-exposed int local of that block.**
   DetectAndScoreTailgating 0x1959A0: the game stores an int zero into the slot that holds the `dist` spill, at
   the head of the target-switch branch, and never reads it. The store is an INT store (`mov dword [esp+0x1c],0`);
   a float `dist = 0.0f` with dist exposed gives `xorps; movss` (50). `int unusedZero = 0;
   CONV_EXPOSE(unusedZero);` INSIDE the branch's block gives the game's instruction in the game's slot: 47 -> 25.
   This corrects esc419's note that an exposed local always gets a slot of its own: a block-scoped exposed local
   shares a slot with a spill whose lifetime does not overlap; the same local declared at function scope does not
   (40). A constant bound to a `const float &` parameter of a forceinline helper leaves no store (47, same code).
   What the original variable was is not known (nothing reads it); the 25 left are EAX/ECX/EDX names in the two
   inlined tracker-close copies (permuter 300 s: 23).
3. Negative results. CVehicleSoundBank::Stop 0x149B30 (52): the game's dead per-entry counter is a plain
   in-memory `inc dword [esp+0x18]`; a one-int struct, a one-element array, `(void)&n`, an unused `int *` to it
   and a counter class with `operator++` are all deleted like the plain int (104); `CONV_EXPOSE(dspCount)` gives
   the `inc [mem]` but moves the zero register into EBX across the loop (`push ebx`, `sub ecx,ebx`, re-zeroed
   after FindSound) and the stream walker into EBP: 167-172, so MATCH_VOLATILE (52) stays. CWorldStream::Follow
   0x19CF20 (62): the game's unfolded `mov eax,ebx; mov [g],eax; cmp eax,ebx` does not come from a conditional
   expression (`g == -1 ? (g = owner) : g`, same code) nor from AssignRef on the global (70, and costs
   CWorldStream::Start its MATCH). CalcCatchupSpeed 0x1734C0 (76): the switch is canonicalised (case order,
   `goto chase` with one `return speed`, same code each), `speed + 45` as a named local before the m_9dc store is
   the same code, `level * K + K` folds to `(level + 1) * K` (80).

## f42d: a global read as a nested member shares an induction value; a re-read member is not threaded (2026-11-27)

Batch f42d (front-end near misses 31-80; docs/research/batches/f42d.md). Three findings, all measured with
tools/variants.py (build/agent_f42d/v_*.txt).

1. **How a global is DECLARED decides the loop's induction values.** C_vt_003AB580::LayoutTexts 0xCD5E0 reads
   `this->numbers[i]` (+0x38) and the two ints at 0x4D4960 in a 2-pass loop. The game has ONE walker
   `edi = this + 0x38 + 4i` and reads the global as `[eax + edi]` with the loop-invariant `eax = 0x4D4928 - this`
   (`mov eax,0x4D4928; sub eax,ebx` in the preheader). 0x4D4928 is not the array's address: it is the address
   minus 0x38. The strength reducer keeps a member access as base + member offset + 4i and shares the
   `0x38 + 4i` induction value between two bases whose innermost member offset is the same.
   - `extern int g_fe_4D4960[2]` (a stand-alone array): the global gets its own pointer in a stack slot, in every
     loop form (explicit walkers, indexed, pointer difference, local pointer, unsigned index): 79-167.
   - a member of a struct global / of a cast object, one level, offset 0x1C8 (`((T *)&g_game.crashSetup2P)->
     m_numbers[i]`): the difference form appears but the walker starts at `m_sprites` (+0x10): 23.
   - a NESTED member whose innermost offset is 0x38 (`((View *)&g_game.crashSetup2P)->m_tally.m_numbers[i]`,
     m_tally at +0x190, m_numbers at +0x38): the game's code, 12 (then two unrelated rows, below). The front end
     does not fold the two member offsets before the optimizer sees them; a local pointer to the +0x190 object
     is 17, an inline getter on it 12, a separate extern object at 0x4D4928 12.
   So a `mov r,<address>; sub r,<pointer>` pair in front of a loop, with `[r + walker]` inside, says: the global
   is a member, and `<address>` is its enclosing object's address when the walker's own displacement is the
   member offset. build/agent_f42d/diffiv.py lists the NONMATCHING functions with that pair (2026-11-27:
   0x9D580 online, 0x5F0A0 game/eventrecords, 0xEAC60 widgets/recordlist twice). The same reasoning may explain
   w59d's "IV base = the member with the most references" (0x88CF0: the game's base is row + 0x34 / rec + 0x18).
   The other two rows of 0xCD5E0: `float c = s_columns[i]; x = c * v->width + v->left` loads the column first
   (both operand orders of the one-line product load the width first), and `CVec2 ts = g_fe_407880 / spr->size`
   (operator/) instead of `CVec2(a.x / b.x, a.y / b.y)` moves one int reload behind the second divide.
2. **A member re-read in a later test is merged with the local only after jump threading.** Func_BDD90 0xBDD90:
   `int mode = w->m_230; if (mode == 0) {..} else {..} if (mode == 1 && ..)` threads the `mode == 0` arm past the
   second test (`cmp edx,1` lands inside the else arm); `if (w->m_230 == 1 && ..)` keeps the test at the join and
   still compares the register (46 -> 38). The same in the on-screen keyboard: `CFeIdPair *p = &m_page;
   if (p->type == 2 && p->index == 0xB)` after `m_page.index = (m_page.index + 1) % 15` re-reads the type and
   stops the fold of the second `(index + 1) % 15` to the constant 12 (Func_CE140 0xCE140, with item 3: 80 -> 50;
   Func_CE080 0xCE080 83 -> 76; the MATCHing siblings 0xCE200 / 0xCE250 already used it).
3. **A constant kept in a register from the top of a function (`mov edx,0xc`, then `cmp ecx,edx`, `push edx`,
   `mov [m],edx`) is the value of an assignment used as a call argument**: `Func(true, m_page.type,
   m_page.index = 12)` in the two arms that store 12 makes the 12 one register value, which VC then also uses
   for the `< 12` compares; `m_page.index = 12; Func(.., m_page)` stores the immediate and reloads it
   (`mov [m],0xc; mov ecx,[m]; push ecx`), which is what the game does in the arm that stores 8. Not yet
   explained: the game re-reads the type before the pushes of the 12 body and cross-jumps the second 12 arm into
   it (ours keeps two bodies: 50), and Func_CE080's `mov eax,1` at the top, shared by AL = true and the int 1.

## f42h: a double store to one field, a record's IV base, and an unset local that homes a parameter (2026-11-28)

Batch f42h (f42d's follow-ups in the front end; docs/research/batches/f42h.md). No new MATCH; four measured
facts, each from a 2 s `tools/progress.py --no-map <tu>.cpp` + `tools/tuscore.py --cmp` build.

1. **The same field stored twice in a row (template value, then the real value) = scalar stores followed by an
   AGGREGATE store.** Slot2 0x88CF0 loop 1 copies the template record into the board record and then sets the
   centre: the game stores [rec+0x30] at 0x88E4C and again at 0x88E86 (and +0x34 twice). VC's dead-store
   removal kills a store only when the later one has the same shape: `int` member copies followed by
   `*(CVec2 *)&rec.m_30 = centre` keep both (the game's code); a CVec2 member copied as an aggregate and
   assigned again: one store (score 523); two scalar stores after two scalar stores (the old int-punned
   form): one store; `float` members: movss copies (543). The reverse sign: where the game has ONE store (loops
   2-4 of the same function, the colour at +0x20 everywhere) the value was written to the template first and
   the copy forwarded it (`tmpl.m_20 = colour; rec = tmpl`: `movaps [rec+0x20],xmm0` with no template load).
2. **The induction base of a record array is set by its aggregate members.** With m_10 / m_18 declared CVec2 and
   copied whole (`rec.m_10 = tmpl.m_10`), the walker is rec + 0x18 as in the game (`mov [esi-8]` ..
   `lea eax,[esi-0x18]`); with four int-punned scalar copies it was rec + 0x14 in every order tried (w59d).
   The 12-byte step record's base follows its LAST store: `.a = draw; .c = &rec` gives the game's base `.c`
   (`mov [ebx],eax; mov [ebx-8],..`), `.c` first gives `.a`. The board row's base (game row + 0x34, ours
   row + 0) is still open; tools/diffiv.py finds no `global - pointer` pair in this function on either side,
   so f42d's nested-member rule is not the cause there.
3. **A loop-invariant local declared INSIDE the loop is initialised behind the loop's guard**: `CVec2 c(0.0f,
   0.5f)` in loop 1's body puts the two stores after the `jle` (the game: jle at 0x88D52, the stores from 0x88D58); declared before the loop
   they sit in front of the compare and the frame grows by 8.
4. **`default: local = (T)param` in a switch homes the parameter in a callee-saved register from the entry**
   (FeListScroll 0xEAC60: `mov ebx,[ebp+8]` at +0x11 and a reload inside the first loop); with the arm deleted
   the parameter stays on the stack, its slot is reused by the loop counter as in the game and the score goes
   435 -> 394. The game still loads the parameter there (`mov edi,[ebp+8]` at 0xEB30F, a second memory read
   right after the switch's own), so the arm cannot simply go: not landed. The game never enregisters `cur`
   (two loads 0x61 bytes apart); what keeps it in memory is open (`rec = *(char **)&cur`: no change; the loop
   counter written as `cur` itself: 450).

Refactor: the two tally numbers at 0x004D4960 have ONE declaration now, include/game/twoplayerwins.h
(`TeamCrashTally().m_numbers[i]`, the nested view f42d found); the stand-alone `extern int g_fe_4D4960[2]`
(screens/twoplayermodeselect, C_vt_003AB500) and the raw `(char *)&g_game + 0x2D7C0` (C_vt_003AC12C, raceresults.cpp) are gone.
Every user compiles the same code as before (harness scores unchanged in the five TUs).

## f42g: loads ahead of a store group are locals; a guard around a loop moves its count; audit leads that were not causes (2026-11-28)

Batch report: docs/research/batches/f42g.md. Scratch: build/agent_f42g/ (mkvar.py turns "old text / replacement
blocks" into a tools/variants.py file; several regions with `|||`, file-scope lines with `@@top`).

1. **A run of "read, modify, store" statements where the game does all the loads first is a set of locals read
   before the first store.** SlamImpl 0x1989A0 (score/score.cpp), the attacker's group: the game loads +0x1174,
   `+0x1588 + pts`, +0x10DC and the flag, then stores +0x1174, +0x1588, +0x158C, +0x159C (0x198B91-0x198BCA).
   `x += 1; y += pts; z = w; f = flag;` keeps each load next to its store; `int given = x; float total = y + pts;
   float when = w;` followed by the four stores gives the game's order: 30 -> 8. The float copied as a value
   (`when`) still travels through a GPR. The same idea fails for a float that is read AGAIN later in the block
   without a call between (pM+0xC, stored to +0x4C8 and later to +0x5F0): the local is CSE'd with the later read,
   moves to XMM and costs 48 (a float local) or 38 (an int-bits local). storescan `moved` rows whose stores are
   all behind their loads are candidates.
2. **Adjacent fields written through one struct pointer keep their store order.** Same function, the victim's
   tally (pM+0x4C0 count, +0x4C4 total, +0x4C8 time, +0x4CC flag): four `RawAt<T>(pM, off)` stores let c2 sink
   the count store below the time store and hoist the next statement's byte test above it; a local
   `SSlamTally *tally = (SSlamTally *)(pM + 0x4C0)` with member stores keeps the source order: 39 -> 30. This is
   esc612 / esc613's sub-object pointer on a raw-offset record. It did NOT help on the attacker's group
   (non-adjacent fields, 38 vs 30): there the locals of rule 1 are the form.
3. **A `flag = true; if (n > 0) { loop; flag = acc; }` guard around a counted loop is a second test of the
   count, and it moves the count's register.** CMusicPlayerImpl::Func_154A70 0x154A70 (audio/musicplayer.cpp):
   the game has `mov ecx,[n]; test ecx,ecx; jle; mov eax,<array>; loop: .. dec ecx; jne` (count ECX, pointer
   EAX). With the draft's guard the count took EAX and the pointer ECX (the 1-byte shorter `mov eax,[abs]` then
   shifts every later jump: 46 operand rows). A plain `for (i = 0; i < n; i++) all = all && x[i]; shutdown =
   all;` with `all` initialised true gives the game's registers: 74 -> 28. When a decompiler shows a guard plus
   a loop over the same count and the accumulator's start value already equals the guarded default, drop the
   guard.
4. **A product the game finishes behind a call, with only its scalar stored in front of it, is a pure `__m128`
   temporary.** CFlowTimer::Update 0x15D340: the game stores CVec4::Length's result straight into operator*'s
   `float t = s` slot before the Neg call and does shufps / mulps after it. `float len = Length(d)` + `pull *
   len` copies len slot -> t slot after the call; `__m128 pl = (pull * Length(d)).v;` before the call
   reproduces the game's store and the sunk multiply (the pure expression is forward-substituted to its use,
   the address-taken scalar store stays). Not landed: every sum form around the temporary pulls dt's load up
   to the call return (39-130 vs the 37 base). The mechanism is the reusable part.
5. **Audit rows that were not causes** (each tested with a build):
   - ptrescape ESCAPES-OURS where the game callee is NATIVE (non-/GL) code: AudioSetI3DL2Listener 0x20A200 is
     XDK code the game's compiler could not see into, so the opaque stand-in that keeps the pointer is the
     faithful one (0x13EF40). The verdict only means something for /GL callees.
   - ptrescape on a nested stand-in (Query 0x1AF980 inside the QueryB 0x19D360 stand-in keeping `a`): reading
     through the pointer instead moved no row of 0x155FD0.
   - rocallee READONLY-WRITES on CVec4::Length 0x13C10 in camera/blendcamera: esc541's deliberate sink store
     (it keeps the call ahead of an opaque call); on CAudioStream::IsLoading 0x1CED70 the stand-in was simply
     an old opaque form: replaced by the 0x12-byte leaf body, neutral for 0x154A70.
   - ptrescape on NormaliseLook 0x40AE0 in physics/partdamage: the real 0xAB-byte `extern inline` body in the stand-in
     file is neutral for 0x12FA40 (kept, it is the faithful callee).
   - diffiv MISSING on 0x194A80 (`mov ecx,0x739C80; sub ecx,esi`): a struct view at `&g_raceState - 0x504`
     with the racers at +0x528 compiles to the same code as `g_raceState.racers[i]` (the constant folds into
     the symbol's displacement); f42d's nested member worked because its symbol was another one. What is left
     to try is a real object at 0x739C80 for the whole TU.
6. **SpawnDebrisPiece 0x12FA40's last parameter is a bool in the game** (`mov al,[ebp+0x30]; test al,al`);
   `if (!(char)one2)` in the body alone scores 37 -> 35 in the harness. Not landed: the type has to change in
   all 10 declarations (5 TUs) together. Relink caveat found on the way: recompiling src/physics/partdamage.cpp
   into the build/ltcgfull_f42 snapshot loses 0x12F9B0 even with the body unchanged from HEAD (relinks f42g_r1
   with the byte test, f42g_r2 without: the same single loss), so a relink that replaces this TU cannot judge a
   change to it until the next full ltcgfull run; the cause (a header changed since the snapshot?) is open.

## f42i: per-arm loads, per-arm tail calls, int flag arguments, CVec2 globals (2026-11-28)

Front-end near misses, harness scores 31-150 (docs/research/batches/f42i.md). Two MATCHes and one large drop,
each from reading where the game LOADS a value, not from allocation levers.

1. **A value the game loads inside each arm is not a local.** Func_720B0 0x720B0 (frontend/screens/
   screens/carselect.cpp, 106 -> MATCH). The game picks the cursor entry's flag with `mov edx,[0x556334]` (the
   lobby's m_pos) inside BOTH arms of the entriesB / entriesA test (0x72209, 0x7221B): EntryFlag 0xBEAE0
   expanded with the member as its argument, the argument substituted into each arm. Our `int sel = m_pos;`
   above the test gave one load in front of the `jne` (a single `!>` row), held ECX across both arms, moved
   the 64-bit m_id pair from ECX:EDI to EDX:EBX and left `flags` (five `or`s) on the stack with a 0x14 frame
   for the game's 0xc. esc506 and two earlier passes read that as an allocation problem ("flags spilled") and
   tried declaration orders; the cause was eleven instructions further down. `m_entriesX[w.m_pos].flag` in
   each arm, or a TU-local forceinline copy of EntryFlag called with the member: both MATCH. Signature to look
   for: the game has MORE absolute-address loads than ours, the extra ones being repeats.
2. **Arms that enter another arm's tail at different points each end in their own copy of the tail.**
   C_vt_003AC0D0::Slot0 0x83270 (83 -> 29 with this). The select arm ends `[557A68] = 1; [55927F] = 0; test
   al,al` (AL = the sound's started flag, loaded early in the arm); Button12's mode-0 arm jumps to the first
   of those stores (0x83343), its other arm to the test (0x83354), the back arm to the second store. With
   `PlayFeBackSound()` once after Button12's if / else the flag load belongs to the joined block and stays
   below the stores, and the arms merge at IL level into bigger tails than the game's. With the call in each
   mode arm every arm is one block, the scheduler lifts the loads to its top and the cross-jump then merges
   exactly the game's tails. Explicit `float timer = ..; bool started = ..;` locals at the arm tops do
   nothing (82-83): the call placement is the lever, not the load order.
3. **`xor r,r; test b,b; sete rl; push r` is an int argument computed as an int.** Same function, 28 ->
   MATCH. include/frontend/voptionsselect.h has `SetItem(int, int, float)` and a forceinline bool overload
   that forwards `(int)on`; `SetItem(m_cursor, !padSwitch[slot], k)` picks the overload and compiles to
   `sete dl; movzx edx,dl; push edx` with the push ahead of the scale load. `(int)!padSwitch[slot]` (or `x ?
   0 : 1`, `(int)(x == 0)`, an int local) calls the int function directly: the game's `xor ebx,ebx; test
   dl,dl; sete bl; .. push ebx`. The early push had also crossed the vtable / context registers of the
   OnMessage call two calls later, which three source forms of that call could not fix. `(char)` on
   CPad::Button12's int result gives the game's `test al,al` (the header should say bool: merge item).
4. **Adjacent float globals copied by two dword moves are one CVec2; a .data float re-loaded in a loop is a
   struct member.** C_vt_003AB520::Select 0xEAA10 (103 -> 55). The panel size's else arm is `mov eax,
   [0x571BD0]; mov ecx,[0x571BD4]` + two stores, the if arm `movss xmm0,[0x571BD0]`: `size = g_fe_571BD0`
   and `size.x = g_fe_571BD0.x` on one CVec2 (two float externs: one float load hoisted above the branch).
   The unselected bar width 0x4084B0 is followed by 40.0 at +4: declared `CVec2 g_fe_4084B0` and read as
   `.x` it stays a load inside the row loop as in the game; as a plain float ours hoisted it into XMM6 and
   the 120.0 literal the game hoists stayed a memory operand. Left there: the game keeps FeDrawListBar's
   address in ESI for the `s->draw` store (ours stores the immediate), which spills `index` around the body.
5. **Lead scan.** `python build/agent_f42i/loadscan.py <tu-substr>` (scratch, ~20 s, no compile) compares,
   per NONMATCHING function of the last harness builds, the absolute-address loads (LOADS = the game has
   more, or more repeated ones: rule 1 and rule 4 candidates), setcc + movzx pairs (BOOLARG = ours has more:
   rule 3) and call counts (CALLS: rule 2). Front end on 2026-11-28: 16 rows in the 20-200 band; 0xEAA10 and
   0x79590 (the known dead g_profile spill) were both real. Worth promoting to tools/ with the game address
   of each extra load.
6. **Negative results.** headdu 0x776D0's `mov ebx,1` is not f42d's assignment-value argument (19 variants,
   57): chained assignments, a Poll argument, the sound's loop flag, helper parameters and a switch on
   m_chosen all leave the constant immediate. 0xE7A70: an int-width copy of a stack parameter always folds
   away; the copy-free form has the game's entry but another home choice for value / text / gained (118), so
   the `short` copy stays (41). 0xD29C0: the unrolled fill loop is needed (explicit statements 134-141), no
   loop form gives the game's ascending loads. 0x87600: one ECX / EDX exchange, nine forms, no change.

## f42j: a hoisted local must be read through the pointer its stores go through (2026-11-28)

Batch report: docs/research/batches/f42j.md.

1. **Access path of a "read first" local.** SlamImpl 0x1989A0 (score/score.cpp) was left by f42g at one
   moved row: the game loads the victim's race time (`mov ecx,[esi+0xC]`, pM + 0xC) right after the tally
   count and before the `addss` of the total, ours right before its store. The tally (+0x4C0 count, total,
   time, flag) is written through an `SSlamTally *tally = (SSlamTally *)(pM + 0x4C0)` (f42g's fix for the
   sinking stores). Harness results, same function, one statement changed:
   - `tally->when = RawAt<float>(pM, 0xC);` in place: 8 (the load sits at its store).
   - `float t = RawAt<float>(pM, 0xC);` ahead of the stores, `tally->when = t;`: 56. The local is read
     through the `char *` and crosses stores through the struct pointer; VC does not forward the copy past
     them, so `t` is a real float variable: `movss xmm1,[esi+0xC]` .. `movss [esi+0x4C8],xmm1`, and the
     0.0 `xorps xmm1,xmm1` of the later block moves down.
   - the same as an `int` local (bit copy): 46 (GPR, but the count / time loads swap and the `addss`
     takes the spilled pts as its memory operand).
   - `float t = RawAt<float>(tally, 0xC - 0x4C0);` (the same address, through the tally pointer): MATCH.
     Base and stores share one pointer, the copy is forwarded into its store (a GPR `mov` pair) and only
     the load keeps its early place. With a `float total` local before or after it: MATCH as well.
   - one view struct over all of pM (time and tally members): 28.
   None of the forms is a CSE with the later `+0x5F0 = pM+0xC` read (f42g's guess): every build reloads
   it. Rule: when f42g's "locals read first" form sends a float through XMM, check which pointer the local
   is read through and which the crossed stores use; make them the same.
2. **A global through a named local, per site.** Func_25CC0 0x25CC0 (gamemodes/crashmode): the game reads
   `g_session` into one register and the mode (+0x1B8) into another at its three ScoreFlags() sites; ours
   reused ECX at two. `void *session = g_session;` at the second site only: 35 -> 31; at the third 37; at
   the first no change; all three or one shared variable 33. An inline accessor, a typed view member and
   a local for the mode are the same code as the in-place read.
3. **Negative results.** 0x154A70 (audio/musicplayer, 28): eight source forms of the flow-target id test (helper
   around the whole test, id by value, reference, pointer, 64-bit switch, re-read global, two-dword
   struct) give the same 13 rows; the pointer's EAX / ECX choice is decided outside the test. 0x135900
   (vehicleaudioai, 40): f42g's plain-loop rule does not apply to a zero-register tie (8 loop forms).
   0x18FFB0 (vehicle/carcontrols, 64): the tail-merged `return false` block stays at the last source site with
   check helpers, check + read helpers (127), inverted arms (147) or a goto to a label in the first arm.
   0x166C90 (race/crashcamera, 63): the game loads both key indices before the first point; index locals in a
   copy of the inline reach 59 only, not landed.

## f42l: store order is source order in the link; folded twins; an empty object passed by value (2026-11-28)

Batch report: docs/research/batches/f42l.md.

1. **A harness MATCH that misses the link by a store's position is a source-order problem.**
   C_vt_003AC0D0::Slot0 0x83270 matched in its harness since f42i but scored 26 in the whole-program link:
   in the select arm ours stored the timer (`movss [0x557A5C],xmm0`) right after its load, the game four
   rows later (behind the m_accepted and g_fe_557A6C stores and the hoisted sound-flag load); in the
   Button12 arm ours had `load; phase store; timer store; mov eax,[esi+0x58]; test`, the game
   `mov eax,[esi+0x58]; load; test eax,eax; mov al,[flag]; phase store; timer store; jne`. Cause: the
   harness's globals do not escape, so VC orders the stores as it likes there (w51j's "statement order
   inside an arm changes nothing"), and f42i's order matched by luck. In the link the stores go to escaped
   globals and stay in SOURCE order; only loads are hoisted (g_fe_557838 and g_sfx have their
   config/data_noescape.csv rows since esc14). Fix: the select arm's stores in the game's emitted order
   (m_accepted, g_fe_557A6C, timer, phase, g_fe_557A68, flag), and the Button12 arm's phase / timer stores
   written inside EACH mode arm (stores between a `test` and its `jcc`, behind the hoisted member load,
   were hoisted out of both arms). Relink f42l_a1 against f42l_null: +0x83270, 0 lost; harness unchanged
   (MATCH both ways). No escape row was needed: try `tools/relink.py --replace` with a reordered scratch
   copy and `dllcmp.py --game --mask` before an `escblame.py` relink (1 minute against 5.5).

2. **Twins folded by the game's linker, as a cause of an unmerged call.** `tools/fullwhy.py` reports
   C_vt_003AC130::OnMessage 0x6EEE0 and C_vt_003AC164::OnMessage 0x6E730 as `instructions agree but
   addresses map inconsistently: orig 0x6F0C0 -> new X and Y`: each calls two of our functions where the
   game has one address, the landed twins FlowState130_PromptResult2 and FlowState164_Mode4 (ltcgfull
   links without /OPT:ICF by default; `B3_LTCGFULL_ICF=1` folds them). The same shape explains
   C_vt_003AC1D4::OnMessage 0x6C410 (17 since esc254): ours tail-merged all three FlowStepD 0x6C720 calls,
   the game keeps ENTER's apart from the result 0 / result 3 pair, because ENTER's callee was another
   symbol at compile time (f38l's experiment). With FlowStepDEnter (FlowStepD's body written a second
   time) called from ENTER and `return` after result 0's call: harness 17 -> MATCH, FlowStepD still MATCH.
   Form: the body written twice. A `static __forceinline` body shared by two one-line wrappers gave the
   same harness MATCH but the link kept a third out-of-line copy of the body (map symbol FlowStepDBody)
   and moved a neighbour (0x6BC40 133 -> 113 in the harness, 93 in the link): not used.
   NOT landed in f42l: the three relinks with the twin (after FlowStepD, in front of it, last in the TU;
   f42l_a3, f42l_b_before, f42l_b_end against f42l_null2) each gain nothing new in the link (0x6C410
   17 -> 2) and flip CXNetLink::UpdateUsers 0x1B64E0 (cg1/online, lowprio: two independent loads swapped,
   the link-order flipper of esc73 / f41b), which the batch's "relink loses 0" rule forbids. The ready
   source is build/agent_f42l/flow_018_twin.cpp; twoplayer.cpp carries the note.
   Relink scoring caveat: replacing a TU whose function names also exist in another TU (FlowStepA / B / C in
   flow/awards and flow/twoplayer) reports them `lost` (tuscore `? (2 symbols)`: the replaced object's name no longer
   disambiguates); put the HEAD copy of that TU in the null relink and compare against it.

3. **A dead byte load in AL in front of a call = an empty object passed by value (lead).** Func_77DC0
   0x77DC0 has `mov al,[0x57BD1E]` (the only read of that byte in the XBE) between the SetHelp call and
   Func_D4700's pushes; a MATCH_VOLATILE read always lands in CL and renames the text chains (f9d). An
   empty class object passed by value does land there: `struct T {}; extern T g;` and
   `((X *)&w)->F(0x104, 3, g)` to a non-inlined callee emits `xor eax,eax; mov al,[g]; push eax` at the
   game's position. As a register parameter only the `mov al` would remain (0xD4700 never reads AL, and
   its other 173 callers load nothing: a default-constructed temporary needs no load). Not reproducible
   inside the caller: forceinline helpers taking the object by value, by reference + copy, or returning
   it, and dead local copies / assignments emit nothing; a forceinline wrapper around Func_D4700 with the
   extra parameter loses the realigned frame (161). Open: Func_D4700's signature.

4. **Negative: a return type is read from the callee, not from its callers' tests.** f42i proposed
   `bool CPad::Button12` (both callers `test al,al`). The body at 0x20DA2 / 0x20DAA is `mov eax,1` /
   `xor eax,eax`: an int result, and the function is a MATCH as written; the callers' `(char)` cast is
   their own truncation.

5. Link-only leads not worked: C_vt_003AC0D8::Slot0 0x74C60 (harness MATCH, link 85) keeps m_cursor
   `[edi+8]` in EBX across IsRegionAvailable 0x158920 where the game re-reads it: in our link the callee
   is seen as not writing memory (esc370's read-only shape; the callee is src/camera/regions.cpp),
   and one `mov [edi+0xc],ebx` store sits three rows late (rule 1's shape).
   UpdateOnlineScreen 0x8A730 (link 80) has a realigned frame in the link only.

## f42k: statement-position sweeps on mid-score functions; an indexed loop over a keys pointer (2026-11-28)

Batch report: docs/research/batches/f42k.md. Scratch: build/agent_f42k/ (sweep*.sh, *.py variant specs).

1. **tools/stmtsweep.py pays off above its old score cap.** Its only tree-wide run (2026-11-18, `--near
   --max-score 12`) found nothing; run per function on 23 gameplay near misses of score 32-176 it gave two
   large drops and one small one in about 3 minutes each, unattended (`--jobs 4 --time 480`):
   - DrawBoostFlames 0x4AE40 71 -> 29: `frame--` (a local decrement with no reader until after the block)
     moved from the end of a corner / uv store run to its start. The note had filed the difference as
     "loads spr->size.x before the corners[0].x store" and "uv constant schedule": a counter update's source
     position decides where the block's first loads go.
   - DrawBoostSprite 0x49E40 94 -> 51: four independent float stores into a local CVec2[2] in the order
     [1].x, [0].y, [0].x, [1].y, and the `c.w = a` restore in front of them. The lead was in the note
     ("ours computes corners[0] before the grow chain, the game after it"): the statement that uses the
     result of a long chain goes FIRST after the chain; a statement written first that needs only loads is
     scheduled above the chain.
   - InitBlurEffects 0x2EF90 45 -> 37: one of four `= 1.0f` global stores written two statements earlier;
     the emitted store order does not change (w8b's rule), the constant registers of the stores before it
     alternate as the game's.
   A second pass from the first pass's best gave at most 3 more points (0x49E40 54 -> 51), so one pass
   plus a hand-made permutation of the moved group is enough.
   Per function the sweep is a cheap first step for any NONMATCHING function whose diff is `!o` rows or
   constant-register rows inside one store run; `--list` prints the variant count first (useful range
   20-400).
2. **Judge a sweep result by the emitted order, not only the score.** CPlayerCar::Func_104E20 0x104E20
   scored 167 -> 150 with `car->m_1404 = 0.0f` moved after `car->m_1400 = cur->m_out`, but the game's tail
   stores are in the ORIGINAL source order (0x1404, 0x1400, 0x1414; the value through XMM0) and ours then
   emit 0x1400, 0x1414, 0x1404: the gain is a side effect elsewhere in the function, the statement order is
   wrong. Not landed. A move is kept when the stores it touches still come out in the game's order
   (0x2EF90) or come out in the game's order because of it (0x4AE40, 0x49E40).
   Moves of 1-3 points with no change in the rows they touch were left alone (0x110420 73 -> 70,
   0x1B24A0 82 -> 80, 0x15B320 82 -> 80, 0x121560 38 -> 37, 0x2F650 78 -> 76, 0x159750 55 -> 52).
3. **An indexed loop over a base pointer, third case (f42b's rule).** C_vt_003A93BC::V02 0x159750
   55 -> 36: `SReplayCamKey *keys = base + 0x994; for (int i = 0; (keys[i].flags & F) == F; i++)` for a
   `while (..) { ..; k++; }` walk. The signature in the game: the guard test reads through the BASE
   register (`mov ecx,[eax+0x9a4]`), the walk register is set up behind the guard with a bias that is not
   a member the source would point at (`lea edi,[eax+0x998]` = &keys[i].y, flags read at [edi+0x2c] before
   `add edi,0x20`). The array as a MEMBER of a view struct over the base (`kv->keys[i]`) is worse (45): the
   pointer local is the form. Left: ours adds 0x994 before the guard and biases to +0.
4. Negatives. 0x2F650's rule quads: the game multiplies a copy of sy by y (y stays live), ours y in
   place; 16 forms of the helper (operand order, `*=`, element order, y by reference, locals for the
   scale) give the same code, forms that scale on assignment are far worse. 0x49FD0 (w51j's XMM-parameter
   reference count): writing the y expression out a second time does not raise y's count (CSE first).
   0x4AE40's unit / y slot exchange does not follow declaration order, the small-arm statement order or a
   y read ahead of the replay test.
5. g_musicFlowTarget 0x4CFB24 was g_playerFlows[0].m_current under a second name (esc644's alias class);
   CMusicPlayerImpl::Func_154A70 0x154A70 reads the member now (28, the same code), the harness defines
   raw g_playerFlows storage.

## f43a: a MATCHing sibling's statement form for the same maths; splat constants above a loop guard (2026-11-28)

SmoothTangents 0x163A90 (camera/cameratuning.cpp) 179 -> MATCH. Nine earlier attempts had stopped at one
symptom: the game loads the 3.0 / 0.5 splat constants ABOVE the loop guard (`movss xmm0,[3.0]; movss
xmm2,[0.5]; mov ecx,1; dec eax; cmp eax,ecx; jle tail`), keeps them in registers on the skip path, reloads
them on the loop-exit edge and stores them into the tail's splat slot first thing; ours loaded them in the
preheader behind the `jle` and again late in the tail. No loop form (for / while / do-while behind an
explicit guard / for-break), no float local or helper parameter for the constants and no expression form
moved it (all the same 179).

1. **The lever is the form of the code BEHIND the loop.** The function's tail is the last key's one-sided
   estimate, the same maths as CKey::Tangent 0x163D60 and BuildTangents 0x163870's end keys, which MATCH
   with one statement form: `CVec4 d = Vec4Sub(p1, p0); d *= 3.0f; CVec4 q = d; CVec4 r; r = DivSplat(q,
   dt); float h = 0.5f; __m128 hv = _mm_load1_ps(&h); r = Vec4Sub(r, tan); r.v = _mm_mul_ps(r.v, hv);`
   (the last key through `int j = m_964 - 1`, stored through `k[m_964 - 1]`). Writing the tail that way
   (the loop untouched) moves both constant loads above the guard: 179 -> 119. The constant's use in the
   tail must be the tail's FIRST statement-level use of a register value (`d *= 3.0f` right after the
   subtract, the named `h` splat) for VC to hoist the load over the branch that both paths share; the
   expression form `Vec4Sub(..) * 3.0f` + `q * 0.5f` builds the temporaries late and the loads stay local.
2. **The same form through a forceinline helper in the loop.** The two loop estimates as
   `TanEst(p1, p0, dt, tan) * weight` with the helper body in that statement form: 119 -> 51 (tangent
   loads early in XMM7, the fourth splat in memory, as the game). The same statements written out twice in
   the loop body are worse (91: the weight multiply of `a` sinks behind `b`'s divide); by-value `__m128`
   parameters 152; the weight as a helper parameter 133; `a *= w` as its own statement 104; no `q` copy 109.
3. **A splat built before an unrelated store, the add inside the divide.** The game builds the sum's splat
   (`movss [t],xmm2; movss xmm2,[edx]`), stores the previous tangent, steps the loop counter, and only
   then `shufps; addps b,a; divps`. `DivSplat(Vec4Add(b, a), sum)` adds first and splats behind it;
   `__m128 sv = _mm_load1_ps(&sum); k[i - 1].tan = prev; prev.v = _mm_div_ps(_mm_add_ps(b.v, a.v), sv);`
   is the game's order: 51 -> MATCH (a named `ab` in front of the divide 51, `sum = a; sum += b` 25-63).
4. **Working rule.** Before tuning a maths function's expressions, look for a MATCHing function in the same
   TU (or its out-of-line twin) that computes the same thing, and write every occurrence in that function's
   statement form; `tools/lookalike.py` does not find these (SmoothTangents has no look-alike: the shape
   differs, only the maths is shared). The note's own sentence "like an inlined helper's arguments" was
   the lead.
5. Negatives of the batch. Draw2DTextOutlineA 0x1C2210: its game listing is HudDrawFontText 0x1C5330's
   row for row (lookalike 0.992), but 0x1C5330's MATCHing source scores 85 here against the old draft's 53
   (seven forms): an identical game listing does not make the twin's source transfer when the callee
   differs (Draw2DTexturedStrip for Draw2DRects). TexProjection 0x1C8870 (121, 14 forms): `/ -2.0f` is
   folded to `* -0.5f` before CSE, so it does not give the game's twice-read memory operand.
   CVehicleSoundBank::Set 0x149730: all twelve orders / groupings of a three-factor float product emit one
   of two load orders, neither the game's. DrawFeCellTextXformA 0x1C3DB0: a local for the EDI register
   argument that overlaps the pivot pointer's live range does not move the pivot to EBX (107 for 102).
   Statement sweeps (tools/stmtsweep.py) of 0x1A6680, 0x1645A0, 0x3FEE0, 0x105340, 0x132950: nothing
   better; 0x1C8F70 111 -> 106 and 0x122270 148 -> 142 (not landed, position effects).

## f43b: an arm that knows a flag has no test in the source; sums through a reference local; a 16-byte char buffer and the frame (2026-11-28)

Front-end near misses (docs/research/batches/f43b.md). Evidence: harness builds of the named functions.

1. **A pick written out per arm, the known arm without its tests.** C_vt_003AB5A0::SetPromptTexts 0xCBE40
   saves the overlay widget's parameters when it is open (`cmp byte [0x550CBA],bl`) or zeroes its three
   saved fields, then re-opens the overlay by row count (`Func_D4700(0x104, 3)` / `(4, 0)` / `(0, 0)`),
   releasing it first when it is open. The game's open arm stores the three values, re-reads the flag
   (`cmp eax,1; mov al,[0x550CBA]; jle`) and tests it in each row arm; its closed arm (0xCC03F) is
   `cmp eax,1`, the three zero stores, `jg 0xCC005; push ebx; je 0xCC026`: no flag test, jumps into the
   open arm's call tails behind their Release blocks. With one shared pick after the if / else, ours joins
   the arms and re-tests the flag on both paths (88). The pick copied into both arms WITH the tests is 145:
   VC does not thread the closed arm's tests away, the three stores sit between the flag test and them.
   A `bool open` local read once is 110-116 (the open arm's re-read is lost). Written the way the game's
   code reads, the closed arm calls Func_D4700 directly per row count: 31 (160 instructions = the game's).
   Signature: one arm of a flag test has the following selection with fewer tests than its sibling and
   jumps into the sibling's tails. Not f42i's "own copy of the tail call" (there the copies are equal).
2. **A sum through a reference local.** C_vt_003ABEF4::Slot0 0x7CF30 adds g_timeStep to the screen's timer
   in states 6 and 7; the game loads the global first (`movss xmm0,[g_timeStep]; addss xmm0,[esi+0x20]`).
   The function reads the timer through `float &timer = *(float *)((char *)this + 0x20)` everywhere;
   through the reference ours loads the member first for `timer = g_timeStep + timer`, `timer += ..`, a
   float local of the member, a `float *` local and a dt local (91). The same sum written on the member
   expression (`*(float *)((char *)this + 0x20) = g_timeStep + *(float *)(..)`, or its `+=`) loads the
   global first (79). tools/sumorder.py's lever list gains: "not through a reference local".
3. **char[16] and the frame.** C_vt_003ABF1C::Start 0x8C920 expands a region helper twice, each with a
   name buffer for CgsIDToString (13 bytes written). Frame by buffer size, one build each: [8] 0x18,
   [12] 0x18, [13] 0x18, [16] 0x20, [20] 0x20; with 0x20 the loop counter and the region local sit one
   slot higher and 4 bytes are dead on each side of the buffer. The game's frame is 0x18. `char name[13]`
   keeps the 2026-11-24 overrun fix and scores 85 (16: 101, 8: 89). It is not a general rule: Func_78DD0
   0x78DD0 (0x30 for 0x28) and DrawFeIconBox 0xED280 (0xD4 for 0xC4) do not move with [13].
   `python build/agent_f43b/buf16.py` lists the 16-byte-or-larger char locals of NONMATCHING functions.
4. **Label blocks.** VC lays a block that is reached only by gotos at the site of its last goto, whatever
   the branch sense: FeFindRowSprite 0xE5B90's `fail40:` sits in front of `a = res[0x94]` for both
   `else goto fail40;` and `if (!recA) goto fail40;`, while the game has it behind the function's kind
   return. Replacing `return RowText(0x9CC)` copies by `goto notext` lowers the score (165 -> 140) by
   removing return copies the game HAS (457 instructions for 473): check the instruction count before
   keeping a tail rewrite. FormatGoalText 0x81BB0: the game splits a shared goto block (head in case 19,
   tail behind case 22's jump); a forceinline helper at one, two or three of the sites is worse (112-130).
5. Negatives. Func_CCC90 0xCCC90's zero register (EDI in the game) does not follow the tail's form: with
   the saved count read in the re-open arm (the game's rows, 159 -> 154) the zero stays in EBX. BoardShow
   0x8BD20: the order of the member copies does not pick which two template fields the row loop hoists
   (eight orders, 82-89). Start 0x8C920's third loop: the list count is re-read at the loop top in the
   game and carried in ECX in ours for every loop spelling. Statement sweeps of 0xBC4F0, 0xC4690, 0xDAED0,
   0xEB5E0: nothing; 0x769F0 100 -> 94 and 0x89330 130 -> 127 (build/stmtsweep/<va>/best.cpp, not landed:
   store order not checked against the game).

## f43c: a walk whose variable is the outer object (the reassigned pointer parameter), not the member it reads (2026-11-28)

Batch report: docs/research/batches/f43c.md. One landed case, AILanePoint 0x175390 (ai/aiplanner, 108 -> 73).

1. **Reloads of `p->member` with no store between = `p` itself is the loop variable.** The game's listing
   reads `lane->m_track` three separate times at entry (`mov edx,[ecx+4]` in each side arm, again in front
   of the loop), reloads `g_roadSegs[id].m_track` right behind the inlined ClearAhead loop
   (`mov ecx,[edx+0x60ea30]`, the track sat in EBX during it) and once more in each arm
   (`mov edx,[edx+0x60ea30]; mov ecx,[edx+8]`). The old draft walked a `CRoadTrack *t` local
   (`t = g_roadSegs[id].m_track` at the end of the body): one load, kept in a register, 108. Earlier
   escalations read the reloads as aliasing (pt / link as memory: esc506, volatile pointers 128). The
   form that gives all of them is the SEGMENT as the walk variable, the `lane` parameter reassigned in
   the body and every use written `lane->m_track->..`:

       for (;;) {
           unsigned char id = lane->m_track->m_nodes[node].m_seg[link];
           unsigned short next = lane->m_track->m_nodes[node].m_next[link];
           if (id == 0xFF) break;
           if (!ClearAheadInline(g_roadSegs[id].m_track, next, 1)) break;
           lane = &g_roadSegs[id];
           if (side == 1) pt = lane->m_track->m_points[next].m_a; else pt = ..m_b;
           node = next;
       }

   c2 does not CSE `lane->m_track` across the assignment to `lane` (even though the new value's member
   was loaded a few instructions earlier under another spelling), and a load inside the loop is not merged
   with the two in the entry arms. Position matters: the assignment before the ClearAhead call 118, after
   the arms (arms through `g_roadSegs[id]`) 127, in each arm 88, a separate `CRoadSeg *s` local 118. A
   `nodes` pointer variable (set before the loop and at the end of the body or in each arm) lets the entry
   loads be hoisted into one (95-98); without the `lane` assignment 151.
2. **Still open there (73):** the game's loop is unrotated, its latch (link reload, pt store, nodes load of
   the new segment) duplicated into both side arms, each ending in a `jmp` to the head BEHIND the head's
   own nodes load; ours rotates (head test duplicated at the bottom). 26 forms give the same 73 or worse:
   continue / do-while(true) / while(true), the link read duplicated in front and at the latch
   (`while (id != 0xFF && Clear(..))`), `||` or nested exits, declaration orders, CONV_EXPOSE / CONV_STACK
   on pt; esc164's `do {..} while (id != 0xFF)` and esc169's done flag are unrotated with a `jmp` per arm
   but turn the walk pointer into `&lane->m_track` and `next` into a dword (107); the walk through a
   forceinline copy of the MATCHing CRoadSeg::StepLink 0x175020 (the same step as a function: f43a's
   lever) 109-129, with a null test and a `lea` the game does not have; both exits as returns inside the
   loop 114.
3. **Negative, the lever is per function.** AILaneLength 0x1742F0 (same TU, the same walk twice, same
   reload signature in the game): a segment walker in while or for(;;) form 189-216 against 178.
   Func_18E3E0 0x18E3E0 (vehicle/vehiclemodel; the game repeats the m_seg / m_track / m_node reads behind a
   switch): a store through a pointer between the reads (the factor written through `float *out` of a
   forceinline helper, or `*tp = ..` in the arms) does not stop the CSE: same code, 153.
4. **Pool note.** Of the 95 gameplay near misses of scores 30-250 not in an f42 / f43a table,
   `tools/lookalike.py --floor 0.6` finds a MATCHing look-alike for four, all with the twin's form already
   in their notes; 12 statement sweeps (tools/stmtsweep.py) found no move (most have under five movable
   statements). What moved a score was a note's "the game reloads X" line read as "X's owner is the
   variable".

## f43d: a dead register copy before `lea r,[copy-1]` is a second read of the member; record bases and a walked id pointer (2026-11-28)

Batch report: docs/research/batches/f43d.md. Front-end near misses; two new harness MATCHes.

1. **`mov esi,eax` .. `lea eax,[esi-1]` where ours has `dec eax` = the value was read twice in the source.**
   C_vt_003AC06C::Slot0 0x871D0 (43) and C_vt_003ABEFC::Slot0 0x787C0 (67) inline CMusicPlayer::SetMode with
   a constant mode. The game: `mov eax,[m_mode]; cmp eax,edi; mov byte [restarted],0; mov esi,eax` .. stores ..
   `je end; lea eax,[esi-1]; cmp eax,4; ja ..; jmp [eax*4+table]`. Our SetMode read the member once into `old`
   (`dec eax`, no copy). The copy is common-subexpression elimination of TWO plain reads: `int old = m_mode;`
   and the no-change test `if (m_mode == mode) return;` (the out-of-line copy 0x154110 shows the second read as
   `cmp eax,[esi+0x5F8]`). The first read's register feeds the compare; `old` is a variable of its own and gets a
   copy. Declaration order decides where the copy sits: `old` after `bool restarted = false` gives the game's
   order (with `old` first: 6, two rows swapped). The earlier attempt (f9d) re-read the member through its
   MATCH_VOLATILE type: two loads, worse. Form: `CMusicPlayer::SetModeReread` (include/audio/musicplayer.h), the
   shared body with a constant switch; the later `m_mode != 3` / `m_mode == 4` tests stay volatile reads.
   0x871D0 43 -> MATCH, 0x787C0 67 -> 19. `build/agent_f43d/modescan.py` lists every inlined copy in the game by
   form: 23 `dec eax` sites, 2 `lea` sites (these two), so no other caller wants it.
   General reading: a register copy that looks dead, followed by arithmetic on the copy (`lea r,[copy+k]`), is a
   second variable holding a value the compiler proved equal to a first read; write the second read.
2. **A sibling that just matched carries the rest.** 0x787C0's last 19 rows were the three camera vectors:
   the sibling 0x871D0 has `CVec2 size(g, 352.0f); CVec2 pivot(0.0f, 0.0f); CVec2 anchor(0.0f, 64.0f);`
   (game slots anchor +0x18, size +0x20, pivot +0x28; locals are laid out in reverse declaration order). The
   draft's `__declspec(align(16)) CFeRect` + CVec2f offset had been chosen for its `and esp,-16` side effect and
   put the offset below the rect. With the sibling's locals the frame was `and esp,-8`; the deleted 16-byte
   object in a call-free forceinline helper (CONV_ALIGN16_OBJ, esc311 / esc424) gives the game's frame -> MATCH.
   A type picked for a frame side effect (align(16) struct) hides the slot order: use the plain locals and get
   the alignment from the documented lever.
3. **Record loop bases, applied (Func_89330 0x89330, 130 -> 119).** f42h's rules, found on 0x88CF0, hold for its
   sibling: (a) the record's m_10 / m_14 and m_18 / m_1c copied as CVec2 pairs move the induction base from
   rec + 0x14 to the game's rec + 0x18; (b) the step record's base is its LAST stored member in the source
   (`step->c = (int)row` written last: `mov [ecx],edx`, a at -8, b at -4) while the store is still emitted
   first; (c) an id table read at the top and stepped by a pointer whose increment is the LAST statement of the
   body gives the game's `mov edx,[slot]; add edx,4; mov [slot],edx` spread through the body's tail; `*id++` in
   the index expression gives `add dword [slot],4`, an indexed `ids[i - 1]` a register walker.
4. **Negative.** f43b's stmtsweep lead for 0x769F0 (94) moves a store out of the game's order (+0x24 emitted
   behind +0x84; the game stores it after item04): rejected, as f42k's condition requires. Its lead for 0x89330
   (127) is superseded by rule 3. f42j's named session local does not give C_vt_003ABEEC::Activate 0x85F70 its
   straight ECX load (71 / 73): the session is not read again there.

## f43f: stores at the head of both arms behind a compare; a format-argument record; a counter declared first (2026-11-28)

Batch report: docs/research/batches/f43f.md; the link side is in final-link.md "f43f".

1. **Stores between a compare and its jump = the head of both arms.** C_vt_003AC06C::Slot0 0x871D0 and
   C_vt_003ABEFC::Slot0 0x787C0 end their close arm with `cmp [ebx+4],esi; xorps; four global stores; jne`. Written
   as four stores in front of `if (step == 3)` the harness matched by lifting the member load (link score 8: the
   compare behind the stores). Written at the head of each arm, VC hoists the common run above the `jne` and
   leaves the compare in front, in the harness and the link alike. The hoisted run's order is not the source
   order: phase, flag in the arms emits flag, phase (6); flag, phase emits the game's phase, flag (MATCH).
2. **A pushed pointer reloaded from the slot under an address-taken int = one record.** CMovieScreen::Play
   0x782F0 case 5: `mov [esp+0x28],eax` (the format text) .. `mov eax,[esp+0x28]; push eax; push esi;
   lea eax,[esp+0x34]` (&v at +0x2C) `; call 0x589E0`. FormatInt takes a va_list-style pointer in EAX (its cdecl
   wrapper FormatCountText 0x817D0 passes `&dst + 1`), so the text and the value are the argument block of one
   formatted print: a local `struct { const UTF16 *text; int value; } fmt` with `int &v = fmt.value` for the
   other cases. 81 -> 48: frame `sub esp,0x24` and all slots as the game. Not solved: the game stores the text
   straight from EAX and reloads it behind the two length loops; ours keeps it in EDX and pushes the register
   (named loads first, a union array, the value through `int *`: all 48).
3. **Counter slot stored before an earlier local's stores.** C_vt_003AB5C8::LayoutMeters 0xD2D50: `mov
   [ebp-0x14],edi` (i = 0) in front of the pivot's two stores = `int i = 0;` declared above `CVec2 pivot`
   (70 -> 63). Its rest getter stays: all nine game arms leave b in EDX and c in ECX and share
   `sub eax,edx; sub eax,ecx`; a whole-cell copy (289) and a three-value getter (r = d - a, b, c: 228) both
   re-register the whole function.

## f43h: one int character variable for two lookups; a spill in the wrong parameter slot; stores to locals that kill memory values (2026-11-28)

Batch report: docs/research/batches/f43h.md. Pair: BuildFeTextRects 0xF6B40 (render/textsprites) and its twin
FeTextRectsB 0x1C4FA0 (render2d/sprites).

1. **One character variable.** 0xF6B40's loop reads the next character with `movzx edi,word [edi]`, tests
   `di` and hands EDI to the inlined FeFindGlyphInt. With `if (!*text) return n; .. Find(g_font,
   *text)` ours loads `di`, tests it and zero-extends behind the test. The source is one int variable used at
   both lookups: `int ch = *text;` in front of the first Find and `ch = *text; if (!(unsigned short)ch)` in the
   loop (163 -> 156). Declared inside the loop instead (`int ch = *text;` at the read) the loop rows also agree
   but two commutative float operands of the body flip (`movaps xmm6,xmm0; mulss xmm6,[ecx+8]`, `uvSize.x +
   uv.x`): 168. The game's body has uv.x + uvSize.x for x and uvSize.y + uv.y for y from one `g->uv +
   g->uvSize`, so that order is not a source matter either.
2. **A spill in the wrong parameter slot.** The game parks the text in spr's home [ebp+8] (spr itself lives in
   EBX from the entry) and never writes tail's home; ours parked it in tail's [ebp+0xc] although tail is pinned
   with CONV_STACK (the pin is dead code, so the slot is free for a spill once tail is in a register).
   CONV_EXPOSE(tail) (an `if (0) __asm lea`) makes the slot tail's own: 156 -> 154. The twin gets worse with the
   same change (149 -> 156: frame 0x4C, n parked in spr's slot), so it is not landed there.
3. **Open: the reloads.** In 0xF6B40 the game reloads g_font between the two texSize dword copies (0xF6B7D,
   0xF6B92) and tail from [ebp+0xc] at 0xF6BBD and 0xF6BDA. The twin 0x1C4FA0 has the font as a local
   (`ctx->font`) in EDI and does NOT reload it between the copies, but re-reads ctx from [ebp+0xc] behind the
   scale stores. So the reloads follow the stores to the CVec2 locals (ts, product, scale, pos): after each
   group everything that lives in memory and could be hit by an indirect store (an address-taken parameter, a
   global) is read again; values that cannot be (spr, a local font) stay in registers. Tried without effect:
   a member-wise user copy through a derived CVec2 constructor (the floats are forwarded, 185), field-wise
   stores and the constructor-argument form (w49ad, 248 / 236). A volatile view of tail gives its rows alone
   (199). The source form that makes VC treat stores to these locals as indirect is not found.
4. **Negative, CMovieScreen::Play 0x782F0.** FormatInt 0x589E0's two-value sites (0x57496, 0x575E5) keep only
   the value in a slot and push the text from the text bank, so they do not show the text slot's form. Reading
   the text back through the argument pointer (`((const UTF16 **)ap)[-1]`) compiles to the same code as the
   member read (48).

## f43g: a really exposed variable stored in a loop kills the indirect loads (CONV_EXPOSE for a CONV_STACK pin) (2026-11-28)

Batch report: docs/research/batches/f43g.md.

1. **The signature.** A game loop that re-reads `p->member` through a parameter (`mov edx,[esp+0x1c]; mov
   eax,[edx+4]`) at several places, with no visible store through a pointer between the reads, while ONE
   explicit pre-loop local of the same chain stays hoisted in a slot (and is reloaded on a split latch, `jbe
   exit; mov edx,[esp+0x14]; jmp head`), and a parameter or local that is updated in the loop lives in its
   home slot (`mov [esp+0x28],eax` for `--count`, `sub [esp+0x24],ecx` for `node -= n`). Ours hoists the
   member load into a second slot and uses it everywhere.
2. **The cause.** For c2 a store to an address-exposed variable is a store that may hit anything an indirect
   load reads, so `seg->m_track` is not available on the back edge and is re-read at each use inside the loop.
   `CONV_STACK(x)` does not expose x for the optimiser: its `const void *pin = &x` is dead and is removed before
   the alias information is built (it only pins the convention). `CONV_EXPOSE(x)` (`if (0) { __asm lea eax, x
   }`) does. RoadLinkReaches 0x178630 (ai/aiplanner): `CONV_EXPOSE(count)` for `CONV_STACK(count)` 120 -> 72, every
   re-read, both slots and the latch as the game; nothing else in the source changed for that step.
3. **It replaces the walker-variable workaround where both apply.** f43c's reassigned-walker form (one `s0`
   for both walks, set from seg in front of the loop) moved 0x178630 from 120 to 102 / 89 and still hoisted the
   track; with count exposed it adds nothing (73) and was dropped. Try the exposure first when the function has
   pinned parameters that are stored in the loop.
4. **Which variable.** Per function, one at a time: count 72, node as well 82, target as well 65 -> 65 (same
   code), no pins at all 74 with the wrong convention (seg arrives in EAX, `ret 0xc`). The asm reference cannot
   name a parameter called `seg`, `offset`, `ptr`, `type`, `size`, .. (C2400).
5. **A second use: a parameter the game never enregisters.** FxBurst1834E0 0x1834E0 (corona): the note's open
   point was "ours homes `start` in ESI where the game homes `pos`". `CONV_EXPOSE(start)` keeps start in its
   slot ([ebp+0x10] reloaded at each use, as the game), pos gets ESI: 279 -> 229.
6. **Check the game's register use before keeping a sweep hit.** A sweep of every CONV_STACK pin of the
   gameplay TUs' NONMATCHING functions with loops (61 functions, 189 variants, build/agent_f43g/exposesweep.py)
   and of every unpinned parameter of this batch's pool (40 functions, 83 variants, paramsweep.py) found, besides
   the two above, SpawnDebrisPiece 0x12FA40 35 -> 28 (`one`) and NearestParts 0x128A20 70 -> 61 (`nearA`). Both
   are rejected: the game keeps that parameter in a register (`mov edi,[ebp+0x20]` .. `cmp edi,2`; nearA in
   ESI), so the lower score is the allocator moving other rows, not the cause. 102 of the 189 pin variants and
   54 of the 83 parameter variants are worse, 71 / 24 the same.
7. **Negative.** AILanePoint 0x175390 keeps next (a word store at [esp+0x14]), pt and link in memory homes in
   the game, but exposing them in any combination is 73-77 (73 before), node 137, and f43c's form stays the
   best one there.
8. **Lead for f43h's open point** (0xF6B40 / 0x1C4FA0: the game re-reads an address-taken parameter and a
   global behind every group of stores to CVec2 locals): the same mechanism from the other side. If those
   CVec2 locals are really exposed (`CONV_EXPOSE(ts)`, .., not only passed to inlined operators), their stores
   kill the parameter's and the global's values. Not tried here (frontend TU of another batch).

## f43i: the exposure sweep over the front end and fx; exposed CVec2 locals (2026-11-28)

Scripts: build/agent_f43i/exposesweep.py (f43g's, filter `frontend|fx`, not frontend/online, not the three
off-limits TUs: 22 NONMATCHING functions with loops, 50 pins), paramsweep.py (79 functions, 138 unpinned
parameters), mkvar.py (inserts `CONV_EXPOSE(var);` after an anchor line, any local). Logs expose_A/B.log,
param_0..2.log. Scores.tsv is stale for many rows: a hit counts only against the function's current score
(tools/tuscore.py).

1. **Hits kept** (each checked in the game's code, harness 0 lost):
   - FeFindRowSource 0xE4E10 (widgets/postevent) 4 -> MATCH: `CONV_EXPOSE(flag)` as the first statement
     (`mode` or `found` give the identical result). f18a / f38e tried ~120 variants without it; the dead
     `lea` of a stack parameter is the missing piece (the track pointer takes EBX).
   - LayoutPrompt 0xCC080 173 -> 151: `CONV_EXPOSE(style)` for the dead CONV_STACK pin (the game reloads
     [ebp+0x20] at 0xCC113 and 0xCC13C).
   - Setup 0xE9DA0 217 -> 205 (`useHeap`, read once from [ebp+0x1C] at 0xE9E78), FeListScroll 0xEAC60 435 ->
     396 (`cur`: the game parks spills in its slot [ebp+8]: stores at 0xEAE67, 0xEAF7E, 0xEB07A, 0xEB1CD).
2. **An exposed CVec2 local** (f43h's open point, via f43g's lever): `CONV_EXPOSE(pos)` after `CVec2 pos =
   spr->pos;` in BuildFeTextRects 0xF6B40 154 -> 149 (the game keeps pos in [ebp-0x10], copied by dwords).
   Exposing ts 168, scale 158, ts+scale+pos 163, off / tl / ext in the loop 154, n 167, x 245, y 166, w 157,
   kern 229, corner 240, pos+y+n 177 (all with pos exposed: 149 is the best). The twin 0x1C4FA0 (FeTextRectsB,
   149): ts 167, scale 181, ts+scale 183, n 150, w 170, x 189, y 167, x+y 198: no gain. So the reloads of the
   address-taken parameter and g_font are still not explained: exposing the locals moves the frame (0x4C vs the
   game's 0x44) but not the re-reads.
3. **Not kept** (no game evidence, or too small): 0x8C670 BoardIconStrip `origin` 73 -> 71; 0x782F0 was a stale
   score (48 is the current one; exposing a / b gives 48 / 53); 0xCBE40 stays 31 (every pin the same).
4. Every other variant of the two sweeps (about 170) is the same or worse; the front end has fewer loop
   functions with pins than gameplay, and the other CONV_STACK pins there are neutral or harmful.

## f43j: the exposure sweep over LOCALS; an assigned matrix whose first row is copied onto itself (2026-11-28)

Batch report: docs/research/batches/f43j.md. Scripts: build/agent_f43j/localsweep.py (one variant per simple
local declaration of a NONMATCHING function, `CONV_EXPOSE(name);` after the declaration line; `--min / --max`
score window, `--run k/M` slices by TU), hits.py (rows below the base score), selfcopy.py (game scan below).

1. **Locals, not only pins and parameters.** f43g / f43i exposed CONV_STACK pins and stack parameters. The same
   one-line variant on every scalar / pointer / CVec local of the 116 non-lowprio functions scoring 30-80 (1,053
   variants, about 50 minutes in four slices): 13 functions have a variant below their base, 3 were kept after
   checking the game's slot use, the rest are small (2-7 points) or have no memory home in the game.
   - Func_BCBA0 0xBCBA0 (carousel entries) 52 -> 28: `CONV_EXPOSE(id)`. The game keeps the vehicle id in
     [esp+0x3c] (store at 0xBCCA3, reloaded for SetupVehicleIcon's EBX) because EBX / ESI / EDI hold w, idx and
     the entry pointer; ours kept id in a callee-saved register, which exchanged ESI / EDI through the whole loop.
     The note had read the diff as "ESI/EDI swapped" for two escalations: a swap of two callee-saved homes can be
     a THIRD value that the game keeps in memory.
   - TradingPaintImpl 0x1987A0 55 -> 37: `CONV_EXPOSE(points)` (stored at 0x1987F9, reloaded at 0x198811); the
     frame becomes the game's `sub esp,8` and `kind` gets its `mov [slot],4 / 3` stores without being exposed
     itself (kind alone 38, both 42). In the game points is a spill (not stored back after the bonus add): the
     exposure is the nearest source form, not the cause, which is rb loaded early into ECX.
   - CTrafficAxle::Follow 0x19DFD0 67 -> 53: `CONV_EXPOSE(along)` on the result of an out-of-line Dot call: the
     later `pos - tgt` and the `*target` load no longer rise above the call (esc629's open point: an `extern
     inline` Dot copy did not stop the hoist) and the frame is the game's 0x48.
   - C_vt_003AB4B8::CreateEntry 0xC2FC0 88 -> 45 (second pass, scores 81-150, stopped after 39 functions / 425
     variants): `CONV_EXPOSE(height)`; the game stores height to [esp+0x40] in the entry block (0xC2FE6) and
     reloads it into XMM6 at the SetupTextBox call. The frame (0x38 for the game's 0x48) had been read as a
     slot-packing question since esc678 / f11b; it was one float kept in a register.
   - Not kept: DrawBoostSprite 0x49E40 `grow` 51 -> 35 (the game never stores grow), NearestParts 0x128A20 `rb`
     70 -> 53 (f43g's function; not checked against the game: a lead), carstats 0xC0230 `ext` 71 -> 62 (the frame
     grows to the game's 0xF8 but the game's extra 16-byte slot is not ext's), HandleCrashedPair 0x113890 `objA`
     40 -> 37, 0x76FD0 `i` 76 -> 69, 0x1073E0 `v` 72 -> 67, 0x15F0A0 `r2` 63 -> 58, 0x5A010 `nx` 64 -> 60.
   - A compile failure looks like "1 built in 0s" with unchanged scores in progress.py: the TU must include
     core/conv.h (world_010 did not).
2. **`T v; v = f();` with only the first row read: the row is copied onto the return slot.** CModelFx1::Update
   0x17CBB0 35 -> 29: the game has `call ToMatrix; movaps xmm0,[eax]; movaps [esp+0x110],xmm0` where 0x110 is
   the slot whose address was pushed as the return slot. `CMatrix m; m = qp->ToMatrix(); const CVec4 &right =
   m.row[0];` builds it: the assignment (CMatrix::operator=, four row copies through the returned pointer) keeps
   the copy of the row that is read later and drops the other three as dead stores, and the compiler uses m
   itself as the call's return slot. `CMatrix m = f();` (initialised) reads the slot without a copy; a CVec4 copy
   of the row (`right.v = m.row[0].v`), the temporary's row, a by-value helper or a const reference to the
   temporary's row all give the row its own 16-byte slot (52-101). The signature is exact: a copy through EAX
   onto the pushed return slot. build/agent_f43j/selfcopy.py lists the game's `call; movaps xmm0,[eax]; movaps
   [esp+X],xmm0` sites (122); with the slot arithmetic checked by hand only 0x17CBB0 has this form among the
   NONMATCHING functions (0x121202 in 0x120F30 is `v = -v` through CVec4::operator- 0x11570, another shape).
3. **Register argument set-up order = right to left over the declaration** (R9 / esc99 again): Func_BDD90
   0xBDD90 (out=EAX, w=ECX, index=EDX) is set up EDX, EAX, ECX at both sites of 0xBCBA0, so the declaration is
   (w, out, index), not (out, w, index): 0xBCBA0 28 -> 16, 0xBDD90 itself unchanged (38, same convention). The
   same reading does NOT hold for SetupIcon 0xF9240 at 0xBCE6E (`mov eax,esi` before `mov ecx,edi`): its other
   site (0xD659C) already agrees with the current declaration, so that pair is a scheduling tie (argorder.py
   --callee 0xF9240).

## f43k / f43l: local exposure over the 81-300 bands; how to decide a hit (2026-11-28)

Batch reports: docs/research/batches/f43k.md, f43l.md. Scripts: build/agent_f43j/localsweep.py (`--skip-logs`
skips functions already in the local2 / b3 logs), build/agent_f43l/chk0.sh + chk.sh (tuscore save / progress /
cmp for one TU).

1. **Kept hits** (the game stores the variable to its own slot and reloads it): f43k 0x146FA0 `k`, 0x1C3DB0
   `scaled`, 0x1C2D90 `last`, 0x178B80 `n`, 0x2AF10 `changed` (CONV_EXPOSE; CONV_EXPOSE_BYTE did not reproduce the
   byte slot), 0x2A180 `numPlayers`, 0x3FEE0 `face`, 0x759F0 `score`; f43l 0x1B1F90 `aboveStep` (CVec4 copied
   dword-wise to its slot, reloaded by movaps), 0x1A3470 `path` (stored once at entry, own slot, register copy
   stays in EBX), 0x1A28B0 `key`, 0x182920 `q`, 0x18EA50 `p` (CVec4 dword copy, reloaded by movaps).
2. **Reject a hit** when (a) the function has no frame there (0xCCC90), (b) the slot is a temp pool reused for
   several values by different statements (0x146530 [esp+0x14]: store / fld / fstp of four values; 0x50F60
   CVec2 temps; 0x1C23E0), (c) the exposed variable only parks in another variable's slot (0x116E30 `q` for `k`),
   (d) the game never stores the value (0x128A20 `rb`, 0x49E40 `grow`). The score drop alone is not evidence: a
   score gain without a game-side store / reload pair is only a coincidence of slot numbers.

## ea1: the EA online SDK is non-/GL code

**Rule.** EA's DirtySock-family online SDK (.text 0x210710-0x2276E9, 433 functions) was compiled **without /GL**:
plain `cl /O2 /Ob1 /G6` (frame pointers omitted, no /GS, /Gy COMDATs, 16-byte function alignment with int3 fill).
Its TUs live in `src/eaonline/`; `tools/srcsets.py` makes tools/harness.py compile them without /GL (their drivers
stay /GL) and keeps them out of the whole-program links. Every function is plain cdecl, also `static`-looking
internal helpers: no register parameters anywhere in the region.

**Evidence** (scratch case build/agent_ea1/p1/tagfield.cpp, 8 functions; then the src TUs):
- with the game flags (`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`) 0 / 8 match: LTCG gives the internal helper 0x2135F0
  (14 callers in the same module) register parameters (`mov edi, ecx; mov esi, edx`) where the game reads all three
  from the stack;
- the same flags without /GL: 8 / 8 first time; `/O2 /Ob1 /G6 /Gy` alone is enough (/GF and /arch:SSE make no
  difference to integer code);
- `/G7` (0 / 8) and `/Oy-` (0 / 8) break them; `/O1` 0 / 8;
- without /Ob1 (that is /Ob2) the harness inlines the small functions into the driver: no evidence either way from
  the harness, but in the game a 14-byte helper (0x21C180) is called from 10 sites in its own module, so the SDK did
  not auto-inline: /Ob1 (or /Ob0) fits;
- the placement agrees: all LTCG code precedes all non-LTCG input in .text (ltcg-data-layout.md), and the EA block
  sits between xonlines and xvoice, with its .data at 0x3C5DA0-0x3C5EB0 and .bss 0x41CD30-0x41D15C interleaved with
  the libraries (text-regions.md "Link-order picture"). text-regions.md's table still says "LTCG"; its correction
  note under the table was right.

**C or C++.** Nothing in the bytes tells them apart for this code (no `this`, no EH, no decorated names survive in
an XBE). DirtySock is a C library, and the game's callers bind to undecorated cdecl names (include/cg1/netconn.h's
`extern "C"` block). The src files are therefore written as C (no C++ features) inside `extern "C" { }` in `.cpp`
files, so that the ~50 tools that glob `src/**/*.cpp` see them; `#ifdef __cplusplus` guards make the
include/eaonline/ headers valid C too. A real `.c` build was not tried in ea1.

**Matching notes from the pilot** (17 / 18 MATCH: src/eaonline/{tagfield,lobbylist,xluserxbox}.cpp):
- plain /O2 shrink-wraps: a local initialised before an early `return` (`int iSign = 1;` above the NULL check of
  TagFieldGetNumber 0x213DA0) is pushed and set before the branch; set it after the check;
- `if (p) return *p; return 0;` and `if (!p) return 0; return *p;` differ (0x21C180: the second reuses the zero in
  EAX and loses the `xor eax, eax` tail);
- signedness shows in the branch kinds: `(unsigned char)*p > 0` is `jbe/ja`, `*p > '\0'` is `jle/jg` (TagFieldDelete
  0x213580); a scan that stops at the NUL of a string known to be non-empty (`for (p = s; *p; ++p); --p;`) is the
  game's `mov bl,[ecx+1]; inc ecx; test bl,bl` loop, `while (p[1]) ++p;` is not (TagFieldFind 0x2134B0);
- open: TagFieldFind (score 2) keeps the two movzx table indices of `aUpper[*a] != aUpper[*b]` in edx/ebx swapped.

## ea3e: static helpers in non-/GL code get register conventions

**Rule.** VC 13.10 (`cl /O2`, no /GL) gives a `static` function whose address is never taken a custom register
convention of its own inside one TU: any parameter can arrive in a register (EAX, ECX, EDX, EBX, ESI, EDI all seen), the
rest on the stack, caller pops. This is plain per-TU code generation, not LTCG. So the register-parameter helpers of
EA's online SDK (ea2a "Finding 1") do NOT mean the SDK used /GL; ea1's "every function plain cdecl" holds only for
external functions. ea1's /GL failure was the other half: under /GL even *external* helpers (0x2135F0) get registers,
the game's keep the stack.

**Evidence.**
- Minimal case build/agent_ea3e/t1.c, `cl /O2 /Ob1 /G6` without /GL: `static int Grow(ListT *)` called from two
  exported functions takes the list in ESI; `static int Split(const char *, int, int *)` takes EDX / EDI / ESI; the
  exported callers stay cdecl.
- Making the helper `static` in its src TU, the body unchanged, moved its callers at once: XlUserFn_210710 0x210710
  64 -> 45, XlUserUpdate 0x2107B0 68 -> 48, XlUserFn_210A80 0x210A80 25 -> 8 (the callers then matched with ordinary
  source fixes). Final: 0x210710, 0x2107B0, 0x210A80, 0x214CD0, 0x2151D0, 0x21BEC0 MATCH (ea3e; tuscore --cmp on all
  seven EA TUs: 6 gained, 0 lost).
- (b) ruled out: every register helper's callers sit in its own module once the split is right (0x214CD0's only
  caller 0x2151D0; 0x210710's 0x2107B0 / 0x210A80; 0x21BEC0's 0x21BFF0 / 0x21C0C0; 0x213000 / 0x213050 / 0x213230 are
  called from tagfield only); none of them is called from game code or another module (not checked for all 433).
- (c) ruled out: the bodies are ordinary compiler output (they match from C).

**Consequences for EA (and any non-/GL library TU).**
- A helper the game calls with registers is `static`, defined in the same TU as all its callers, and needs at least one
  caller in the TU or it is dropped (the harness cannot target an unreferenced static). It cannot be declared in a
  shared header or called from the driver.
- A register helper whose caller lies in another provisional module means the split is wrong: 0x214CD0-0x214FC0
  (NetConnXnetStart + six helpers using the NetConn ref's +0x7A4 / +0x7A5 flags, ESI / EAX register params) are
  netconnxbox, not dirtynetxbox.
- Parameter ORDER still matters although the registers do not follow it: arguments are evaluated right to left.
  NetConnStartup 0x2151D0 (score 18) matched only with the helper declared `(pRef, bNoSecure)`: the flag (last
  parameter, ECX) is computed first, from `strstr`, then pRef is pushed, so the pops of DirtyNetInit, strstr and the
  helper merge into one `add esp, 0x10`. With `(bNoSecure, pRef)` pRef is pushed before strstr's arguments and each
  call pops at once; a local for the flag gives the merged pop but computes it in EAX.
- Which register a parameter gets follows the helper's body (its own register allocation), not the callers.

**Matching notes from the same run.**
- `if (a == K) x = 1; else if (b) x = 1;` and `if (a == K || b) x = 1;` differ in the later register use of a
  constant (XlUserUpdate: the game's EDI holds the flag, then 2, then 3; with `||` ours adds EBP for 2).
- Two else-arms that end with the same stores are hoisted above the branch by plain /O2 (`pRef->iPending = 0;
  pRef->bFlag = 0;` in both): the game's duplicated tails come from one nested `else { if (r == 0) .. else ..; tail }`
  (0x210710); the opposite in 0x210A80, where `else if (r == 0) { iError = 3; .. } else { iError = 3; .. }` matched and a
  hoisted `iError = 3;` before `if (r == 0)` let the compiler return the known zero in EAX.
- A clamp `if (n < 1) n = 1;` followed by `if (n < 2) n = 2;` shows as the threaded `cmp a,1; jl set2` (LobbyListGrow
  0x21BEC0); a free-list loop over `pBlock[i]` keeps the node pointer and the cursor in two registers (`mov ecx, eax`),
  a pointer loop does not; `p->field += k; use(p->field)` keeps the sum in a register where `t = p->field + k;
  p->field = t` folds into an lea.

**Tools.** tools/permuter.py, variants.py and stmtsweep.py build their scratch copies under build/, which lost the
`/src/eaonline/` path tools/srcsets.py keys on, so they compiled EA TUs with /GL (a copy of tagfield.cpp: 0 / 9 at zero
score with /GL, 6 / 9 without). Fixed: the permuter picks the flags from its source path; variants.py and stmtsweep.py
pass the new `harness.py --nogl-tu` (compile the first case without /GL). A 240-s permuter run matched XlUserUpdate
0x2107B0 (48 -> 0) in 1 s; NetConnStartup 0x2151D0 stayed at 18 for 240 s (the cause was the parameter order above,
which the permuter does not mutate).

## ea8e: a whole non-/GL module at once; array-of-struct loops index the element directly

**Result.** src/eaonline/lobbyapi.cpp went from 6 to 27 / 30 MATCH in one pass by writing ALL of the module's
functions together, the twelve register-convention statics and their callers (tuscore --cmp: 21 gained, 0 lost;
LobbyApiUpdate 0x217360, 2199 instructions, score 10). Of the 24 new functions, 17 matched on the first build. The
statics got the game's conventions with no help once every caller was in the TU: api in EBX (0x215A30, 0x215AC0,
0x215BB0, 0x215C60), EDI = the event (0x215C20), ESI (0x215CD0, 0x216000's record), EAX (0x215EF0), EDX + ECX + EAX
(0x215F10), ECX + EDX (0x216DB0), and EBX as a non-api pointer argument (0x215B20: the address, or (char *)-1).
The first build, with 0x215B20's condition as a `?:`, also changed 0x215CD0 (its only caller) from MATCH to 99: a
static's body sets its convention, and that convention moves its callers (ea3e).

**Rules.**
- In a loop over an array of structs, write `p->aOpp[i].field` for each access. VC then strength-reduces to a pointer at
  the first member whose ADDRESS the body passes (0x216810: EBX = &aOpp[i].aName, iId at [ebx-4]). Through a local
  `pOpp = &p->aOpp[i]` it picks another member as the base (EBX = &aOpp[i].uAddr, 45 regalloc rows, score 88), and
  changing one loop to direct indexing moved the other loop's base too (score 19 -> 0 once both loops index directly).
- Unlinking a node: `pNext = *pp; *pp = pReq; pReq->pNext = pNext;` gives the game's store order (`mov eax,[ecx];
  mov [ecx],esi; mov [esi+0x58],eax`, 0x215A30). `pReq->pNext = *pp; *pp = pReq;` stores pNext first (score 9).
- A two-way test with a shared success block (0x215B20): `if (a != K) { if (test1) continue; } else if (test2)
  continue;` keeps the game's layout (test1 inline, test2 out of line). A `?:` condition reorders the blocks (45).
- Allocation failure: `p = alloc(); if (p != 0) { ..; return x; } return -1;` puts the fail block at the end
  (0x216D50). An early `if (p == 0) return -1;` puts it inline.
- Stores of two arguments to adjacent fields follow the source order even when both are scheduled together
  (0x216E10: `+0x1290 = a2; +0x1294 = a3` in that order. The reverse loads the two argument slots crossed: `!s` rows).
- memset(p, 0, 0x1C) of a malloc'd row gives the game's `xor ecx,ecx; mov edx,ebp` + seven stores (LobbyApiUpdate
  '+usm'), as ea2b found for 20 bytes. Seven explicit zero stores do not.
- Inline copies are written as such. LobbyApiUpdate's four kind-4 dispatch loops ('uset', 'stat', 'budd', '$') and
  its 30-s ping start are open-coded copies of LobbyApiDispatch 0x215C20 / LobbyApiPingStart 0x215EF0 (no kind-range
  test, `Event.iKind` reloaded each iteration because &Event escapes), while seven other sites call the statics.
  With /Ob1 nothing is inlined that is not marked inline, so write the loop out at those sites.

**Open (two cases of one shape).** An indexed address `[edi+ecx]` / `lea esi,[edi+eax]` (pointer register printed
first) comes out as `[ecx+edi]` / `[eax+edi]` in ours with the same registers: LobbyApiUpdate's '+rom' strcpy
(`sub edi,ecx; mov dl,[ecx]; mov [edi+ecx],dl`) and protoaries 0x221320's memcpy source (score 1). Neither
`p + i`, `i + p`, `&p[i]` nor another destination expression changed it. In LobbyApiUpdatePing 0x215CD0 the same strcpy
shape matches (`[edx+eax]`); its destination is `pUser + 0x18`, its source a local array.
(ea10e: the protoaries lea is solved, see the next section; the strcpy row is still open.)

## ea10e: a non-/GL static's parameter order picks its registers; base/index order; flat && chains

Batch ea10e (2026-11-28), src/eaonline: cryptrsa 3 -> 12 / 16, protoaries 11 / 11, eaonline/protoping 8 / 10, tagfield
12 / 18; `tools/tuscore.py --cmp` per TU: 12 gained, 0 lost. Scratch: build/ea10e/ (var.py + the v_*.py variant lists).

**Rule 1: the parameter ORDER of a `static` decides which register each parameter gets (and which one stays on the
stack), not only the callers' evaluation order.** ea3e said the registers "follow the helper's body"; they follow the
body AND the declaration order, so a helper with the right body can still have two parameters in each other's
registers. Evidence:
- Sha1Extract 0x226B40: `(len, out, ctx)` gave out / ctx swapped (EBP / EDI, score 2; 5800 permuter variants had not
  moved it); `(ctx, out, len)` MATCH. Its caller's `mov eax,[len]; mov edi,[out]; push ctx` is right-to-left evaluation
  of that order.
- Sha1Block 0x226B90 `(ctx, block)`: the callers compute the block address before `push ctx` (EaSha1Update 0x226DB0
  6 -> MATCH with nothing else changed).
- BnFromBytes 0x227160 `(out, digits, bytes, src)` 23 -> MATCH; EaRsaModExp 0x2271F0 `(expLen, out, mod, base, modLen,
  exp)` and with it EaRsaPublic 0x2276C0 6 -> MATCH; TagFieldGmTime 0x213050 `(pTm, uTime)`: TagFieldGetDate 0x214710
  8 -> MATCH (the time is computed before `&tm` is pushed).
- All 24 orders of BnAdd 0x226F40 / BnSub 0x226F90 (build/ea10e/v_bn2.py, v_bs.py): with the count declared before
  `pOut` the COUNT is the stack parameter, with `pOut` first `pOut` is (the game's); BnSub matches in exactly three
  orders, (a,o,n,b), (o,n,a,b), (o,a,n,b).
- Recipe: read the order off a game call site. Arguments are evaluated right to left, so the LAST set-up instruction
  before the call (push or register load) belongs to the FIRST parameter. Pushes are reliable; loads of two registers
  from memory can be scheduled either way, so with one push only, sweep the orders (24 builds, 40 s with var.py).

**Rule 2: base/index order of a two-register address follows what the operands ARE, not how the sum is written.**
ProtoAriesBufReserve 0x221320: `memcpy(pBuf, pBuf + iOff, n)` with the local pBuf gives `lea esi,[eax+edi]`;
`memcpy(pAries->pBuf, pAries->pBuf + iOff, n)` (the member read again, CSE'd into the same EDI) gives the game's
`lea esi,[edi+eax]` (1 -> MATCH). `p + i`, `i + p`, `&p[i]`, casts and declaration order change nothing. The same
shows in EaSha1Final 0x226E70: `[eax+esi+0x1c]` right after `pCtx->uCount` was read for something else, `[esi+eax+0x1c]`
for a fresh read. LobbyApiUpdate's strcpy row (`[edi+ecx]`) has no member to re-read and stays open after 35 variants.

**Rule 3: a flat `&&` chain where a nested `if` lets /O2 hoist a shared first push.** LobbyApiUpdate 0x217360 '+rnk':
`if (h == 0) { if (v > 0) Add(list, p); else Free(p); } else if (v > 0) ..` hoists `push p` above the inner branch
(both arms start with it). The game's layout is `if (h == 0 && v > 0) .. else if (h != 0 && v > 0) .. else if
(h != 0 && v < 1) .. else Free(p);` (10 -> 1). The tell was the redundant `v < 1` test after `v > 0` had failed.

**Smaller rules.**
- `static __inline` under /Ob1 can be inlined at one site and called at another: BnModMul 0x226FE0 inlines
  `BnAdd(cur, n, cur, cur)` and calls `BnAdd(cur, n, cur, pB)` inside the `if` (175 -> MATCH; the out-of-line copy
  still matches). ea7b's "__inline loses the out-of-line copy" came from the old body.
- `*--p` keeps the game's `movzx r,[p-2]; sub p,2`; `p[-1]; p--` is strength-reduced to a `lea r,[p-2]` copy (BnAdd).
- An accumulator cleared AFTER the pointer set-up (`pA += n; pB += n; pOut += n; uAcc = 0;`) lets `2 * n` use EAX first.
- A second counter the game computes as `N - 1 - i` is written that way: BnModMul's word index is
  `(iDigits * 16 - iBit - 1) / 16`; the start value appears unsimplified in the game (`sub eax,ecx; dec eax`).
- `m[i] & (unsigned short)(1 << k)` gives `test word ptr [m],di`; without the cast `movzx` + `test r,r`.
- Tail walk of a singly linked list: `for (pp = &head; *pp != 0; pp = &(*pp)->pNext) {}` then `*pp = node` (ProtoPingAdd
  0x226500 6 -> MATCH); the same walk as `while` scores 33, a cursor / tail pair swaps EAX / ECX.
- A parameter used as `*pOut++` in a loop stays in its stack slot (reload + store every iteration); the game's copy in
  a register is a local (`pDst = pOut;` EaRsaModExp 0x2271F0).
- `i = n - len; a[0] = 0; a[1] = 2; a[i - 1] = 0; memcpy(&a[i], ..)` (an index, EaRsaPad 0x227600 16 -> MATCH) against
  a `pDst = &a[n - len]` pointer.
- A byte constant set BEFORE `p->a += p->b` gives `add [mem],reg`; set after it the add is split into load / add /
  late store (EaSha1Final 57 -> 24 with rule 1).

## ea11e: non-/GL modules inline their own getters; dead stores are inlined locals

**Result.** src/eaonline/buddyapi.cpp 48/57 -> 66/76 MATCH (tuscore --cmp: 18 gained, 0 lost; buddyclient 38/45
unchanged). The 19 unwritten functions were written in one pass (ea8e); 5 matched on the first build, the rest
through the rules below.

**Rule 1: a stored-but-never-read stack slot is an inlined function's local.** Several buddyapi functions compute
a bit (`mov esi,ecx; shr esi,2; and esi,1; mov [esp+8],esi; pop esi; jne`) and store it into a stack slot (often a
dead parameter slot) that nothing reads. Plain /O2 removes such a store for an ordinary local, a parameter, a
one-member struct or a one-element array (build/agent_ea11e/ig.cpp V1-V9, V6, V7: 50-67). It survives when the
value is the result of an inlined `static __inline` function that assigns it on two paths: the exported getter
BuddyRosterIsPending 0x211390's body `if (p != 0) { return (p->pRec->uFlags >> 2) & 1; } return 0;` inlined into
BuddyRosterIsInGame 0x211C80 gives the exact store (V10 18, V20 0). The same holds for a helper with a local set
in a branch: `int r = 1; if (total >= limit) { r = (BuddyApiJettisonOldMsg(p) == 0); } return r;` inlined into 0x212C60 gives
its `neg/sbb/inc; mov [esp+0x14],eax` (47 -> 34 with a two-return helper, 0 with the local). /Ob1 vs /Ob2 makes no
difference to the TU (76 identical scores), so the SDK marked these helpers inline (or used macros that expand to
the same IL); the exported getters at 0x211340..0x2113D0 are separate copies. In src: TU-local `static __inline`
helpers above their first caller, each documented as the inline copy of its exported twin.
- BuddyRosterIsInGame 0x211C80 52 -> 0: `int iIn = 1; unsigned f = p->pRec->uFlags; if (((Blocked(f) || Invited(f)) ? 1 : 0)
  | ((Pending(p) || Busy(f)) ? 1 : 0)) iIn = 0;` (the declaration order matters: uFlags first gives 3 regalloc rows),
  and the same inline helper in BuddyApiRemoveFirstTemp 0x212320 (59 -> 0 with rule 3) and BuddyApiDropOldest 0x212450.
- BuddyRosterJoinGame 0x211CD0 24 -> 0: `if (Pending(pEntry) == 0 || ..)`.

**Rule 2: inlined lookups fix early-return block order.** A `||` chain of pointer tests ending in a shared
`return -8` puts the return at the end of the function; the game's has it inline after the last test (BuddyApiLookup
0x211E70, 31 since ea4a). The game inlined BuddyApiFindEx 0x211920's body (`pEntry = 0; if (roster) { r = Find();
if (r) pEntry = r->pEntry; } if (pEntry == 0) return 0; return pEntry->pRec;`): written as a `static __inline` copy and
called, 0x211E70 31 -> 0, BuddyApiRespond 0x211EF0 21 -> 0 (its `pFindCb` / `pFindUser` stores came first: they are the
copy's), BuddyApiSendAction 0x211FC0 60 -> 0 (inline BuddyApiFind 0x211580 + the inline pending test). Tell-tale:
the function's first statements are a known API function's body. An inline `return p != 0 && p->iState == 2;`
moved BuddyApiRequest 0x211960's `return -4` inline (80 -> 6; the last 6 were tMsg's store order).

**Rule 3: zeroed before the first test.** ea1's "a local initialised before an early return is set before the
branch" for loop counters: the game's `xor ebx,ebx` / `xor esi,esi` before `if (p->pRoster)` is `int iIndex = 0;` at
the declaration + `for (; iIndex < n; iIndex++)` (BuddyApiCountFlag 0x211AD0 44 -> 0, BuddyApiRosterCb 0x211880 27 -> 0,
BuddyApiRemoveFirstTemp 0x212320 16 -> 0); `iIndex = 0;` just before the count call when the game zeroes it after the push
(0x211150 61 -> 53).

**Smaller rules.**
- A flag assigned in every case of a switch and tested after it (`int bSkip = 1; switch (t) { case 'send': ..
  bSkip = (p->iUnkB4 == 0); break; case 'addu': .. bSkip = 0; break; } if (!bSkip) {..}`) gives the game's `xor eax,eax;
  test edx,edx; sete al; test eax,eax; jne` and the shared tail the other cases jump into (BuddyApiAddCb 0x210F50 65 -> 0).
- `memset(pEntry, 0, 0x14)` of a fresh allocation gives the game's five dword stores from one zero register
  (BuddyApiMakeEntry 0x211020 67 -> 0; field-by-field zeroing gave half-word stores); ea2b / ea8e found the same for 20
  and 28 bytes.
- A struct with an 8-byte member makes every function with a local of that type align its frame (`and esp,-8`):
  BuddyRecT (0x108 bytes, copied by value) has one (0x211960, 0x211DA0, 0x2125F0 align; offset +0xE8 is a guess).
- `if (pClient == 0) { pFree(p); p = 0; } else { ... } return p;` after an early `if (p == 0) return 0;` gives the
  game's `xor esi,esi; mov eax,esi` fail tail (BuddyApiInit 0x212E60 21 -> 0).
- Two adjacent stores of the API's callback pair follow the source order (BuddyApiBlock 0x211DA0 4 -> 0).

**Open.** 0x211090 45 (the equal-flags case should jump to the shared MakeEntry tail), 0x211150 53 (two *pTime tails),
0x212450 116 (six locals set before the roster test, the count tested once), 0x2125F0 130 and 0x212B00 151 (first
drafts), 0x211500 16 / 0x2114B0 2 (pure register ties).

## ea14e: non-/GL helpers called in one function and expanded in others; statics change the caller's convention

src/eaonline/buddyclient.cpp 50 / 59 -> 57 / 72 (docs/research/batches/ea14e.md). Evidence from the buddy client
(non-/GL `/O2 /Ob1`):

- **One helper, called and expanded.** The game calls BuddyNameStrip 0x21CAB0 (ESI = name) and BuddyClientSetState
  0x21D230 (EAX = client, EDX = state) out of line from BuddyClientUpdate 0x21F630 (0x21FDAF; 0x21F714, 0x21F80F,
  0x21F957, 0x21F9A5, 0x21FAEA) but has the same code expanded in 0x21D2F0, 0x21D550, 0x21E6E0, BuddyClientConnect
  0x21EBD0 and the connect-timer branch of 0x21F630. A single `static __inline` helper is inlined at every site of
  ours (the out-of-line copy is not even emitted: "symbol not found"); a plain `static` one at none. Write the
  plain `static` helper for the called sites and a `static __inline` *copy* (`BuddyNameStripInline`,
  `BuddyClientSetStateInline`) for the expanded ones: 0x21F630 1040 -> 544 (and the frame 0xF0 -> 0xC0), 0x21EBD0
  and 0x21D2F0 then MATCH, the two helpers MATCH with their register conventions. BuddyLangFind 0x21C930 (EBX =
  codes, EDI = count; key, out, size on the stack) is the exception that proves the order rule: declared
  `static __inline` with the register parameters LAST it stayed out of line at its two sites and MATCHED.
- **A static handler loses the cdecl convention.** BuddyClientOnPresence 0x21D550 / BuddyClientOnRoster 0x21E6E0
  take (client, event by value) on the stack in the game; written `static` (one caller) the client moved to a
  register and every `[ebp+N]` read shifted by 4 (`mov edi, [ebp+0x1c]` for the game's `[ebp+0x20]`). Without
  `static`: 0x21D550 108 -> MATCH. Keep a static only where the game's own convention is a register one.
- **`test reg, mask` + `ja` / `jbe`** is `(x & mask) > 0` on an unsigned value, not `!= 0` (which gives `je`/`jne`):
  0x21D2F0's `(pRec->uFlags & 0x80000) > 0 || (pRec->uFlags & 0x40000) > 0`, 0x21EFA0's `(uFlags & 0x80204) > 0`.
- **A shared epilogue** (`je` to the common `pop`s instead of a second `mov eax, ..; pop; ret`): nest the rest of
  the function under `if (pNode != 0) { .. }` instead of an early `return` after the insert (0x21D2F0 44 -> 0); an
  early-return chain that the game places last (`je +far` to `mov eax, -3; ret` at the end) is `goto fail` with
  `fail: return -3;` after the last `return 0;` (0x21EFA0 54 -> 0).
- **Three adjacent member stores of arguments come out rotated:** source a; b; c gave the stores b, c, a
  (0x21EBD0: write pEventUser, pEvent, iPort to get the game's +0x8E4, +0x18, +0x8E0; 10 -> 0).
- **`p = (s[0] == '*') ? s + 1 : s`** (both `lea`s, then `mov esi, ebx` on the plain path) is the ternary, not
  `p = s; if (*p == '*') p++;` (0x21F630 544 -> 410).
- **8-byte alignment without an 8-byte member:** `__declspec(align(8))` on a struct passed by value fails (C2719);
  an anonymous union of the last pointer with an `__int64` keeps the offsets and the `and esp,-8` of the callers
  (BuddyRecT; buddyapi 66 / 76 unchanged).

**Open.** 0x21F630 ~398 (the game loads the packet kind into EAX once and reuses it across the `if` chain until a
call; ours compares memory each time; it hoists 1 into EBP where ours hoists -1 and 'auth'), 0x21CCF0 227 (register
homes; one of three BuddyLangFind sites expanded in the game), 0x21E8C0 180 (one pointer to `&pEvents[i].iUnk14` and
a down-counter), 0x21F3A0 97 (iResult in a stack slot, zero in EBX), 0x21CB70 78, 0x21E6E0 56 (a zero result kept in
ESI).

## ea17e: a message-type if chain laid out backwards is a switch with the default first; case bodies equal to the default

src/eaonline/buddyapi.cpp, buddyclient.cpp (non-/GL `/O2 /Ob1`; docs/research/batches/ea17e.md).

- **Bodies follow source order, and a leading default falls through.** BuddyApiConnectCb 0x212B00 tests the type
  'auth' (`je` far), then 'conn' (`je`), and falls into the unknown-type sprintf, then lays out the conn switch and
  last the auth switch. `if (t == 'auth') A else if (t == 'conn') B else C` puts A first. `switch (t) { default: C;
  break; case 'conn': B; break; case 'auth': A; break; }` gives the game's compares and layout, and the inner
  switches' bodies in the game's order (conn 1, 3, 2/4, 6; auth 'auth', 0, 'netw', 'user', the error codes, default):
  151 -> 36. Read the body order straight off the game's addresses and write the cases in that order.
- **A case that only repeats the default body still gets a compare in the game's tree.** The game compares
  'miss' / 'bsod' / 'msrc' and sends them to the same block as the default (`cmp 'bsod'; jg dflt; je dflt`). With
  the case labels on the default (`case 'miss': .. default:`), VC drops those compares. A separate body
  (`case 'miss': case 'bsod': case 'msrc': x = 6; break; default: x = 6; break;`) brings back 'miss' and 'msrc' (68 ->
  36), but ours still drops 'bsod', the top of the lower half of the tree. Ours merges the identical bodies before
  it builds the tree; the game merges them only after. RankQueryListDone 0x219F10 (48) has the same pattern: 'ulst'
  is a case with the default's -7 body, and ours both drops it and cross-jumps the -7 / `goto notify` blocks. Open:
  which source form keeps two identical case bodies apart until the tree is built.
- **A member passed to a call, read into a local first** (`void *pList = pEntry->pMsgs; LobbyListGet(pList, i)`) fixed
  the eax/ecx tie of the later `push [node+0x14]` in BuddyRosterFreeMsg 0x2114B0 (2 -> MATCH; the permuter found it
  in 4 s with introduce_temp). The inlined BuddyEntryDropMsg in the same function already reads the list that way.
- **Cross-module prototypes for non-/GL cdecl callees** may list trailing parameters the body never reads.
  BuddyClientRespondGame 0x220460, BuddyClientGameInvite 0x21F290 and BuddyClientJoinGame 0x21F320 read 3 / 2 / 2
  arguments, but BuddyApi passes 7 / 6 / 5. They are declared in include/eaonline/buddyclient.h with every argument
  the callers push. The callee's code doesn't change (cdecl, caller pops), and neither TU loses a match.

## ea16e: non-/GL cursors are local copies; a shared name copy is an inline function; a test in a flag local

Batch ea16e (2026-11-28, docs/research/batches/ea16e.md), src/eaonline: tagfield 14 / 27 -> 21 / 28, eaonline/protoping
8 / 10 -> 10 / 10, dirtynetxbox 5 / 10 -> 6 / 10; tuscore --cmp per TU: 10 gained, 0 lost. Plain `/O2 /Ob1` evidence:

- **A stepped pointer is a local copy of the parameter, unless the game's code says otherwise.** When the game
  keeps the cursor in a callee-saved register and re-reads the byte at the loop head (`cmp byte [esi],0` at the
  bottom, `mov al,[esi]` again at the top), the source stepped `p = param` rather than the parameter itself.
  TagFieldSetMulti 0x213D40 19 -> MATCH (`const char *pField = pFields;`, found by the permuter's param_to_local);
  TagFieldDecode7 0x213230 58 -> MATCH (`pIn = pSrc`; without it all six parameter orders scored 58-60, with it all
  six match). The reverse also happens: TagFieldGetHex 0x2141D0 57 -> 42 by stepping `pData` itself instead of a
  `const unsigned char *` copy. Try both forms before sweeping registers.
- **A name copy repeated in several setters is an inlined function, not a macro.** TagFieldSetNumber / SetFlags /
  SetDate / SetString 0x213630 / 0x2136E0 / 0x213C50 / 0x213970 copy "NAME=" with the copy loop in ECX and the caller's
  cursor a fresh `mov esi, ecx` copy after it. A macro that steps the caller's own cursor puts the loop in the
  cursor's register (25-180). `static __inline char *TagFieldPutName(char *pOut, ..) { ..; return pOut; }` with
  `pOut = TagFieldPutName(aField, ..)` matched all four (SetDate's "sprintf argument order" note was this too), while
  SetToken / SetHex / SetCrypt keep matching with the macro: those were already MATCH, so leave them alone.
- **A two-word compare laid out "else arm last" is a flag local.** ProtoPingStepUser 0x2265E0: the game's `cmp; jne
  lookup; cmp; je same; lookup ..; jmp; same: ..` came from `int bSame = (a == x) && (b == y); if (!bSame) {lookup}
  else {same}` (28 -> MATCH); `||`, `&&` with swapped arms, nested ifs and gotos all gave 28.
- **Byte swaps through a byte array.** SocketHtonl 0x214BF0 (`xor ecx,ecx; mov ch,al; movzx edx,ah` and a reload of
  the argument for the top byte) is `*(unsigned int *)aByte = x; return (((aByte[0] << 8 | aByte[1]) << 8 ..`, the
  mirror of the matched SocketNtohl 0x214C20; every shift / mask expression of x scored 25-31.
- **Loop variables: initialise and step in the game's order.** TagFieldFind 0x2134B0 (ea1's score 2): `for (pTag =
  pLast, pRec = pData - 1; ..; --pTag, --pRec)` with `aUpper[*pRec] != aUpper[*pTag]` MATCH; either change alone
  stays at 2 / 4.
- **Fresh-allocation zeroing through a pointer copy is memset** (`xor ecx,ecx; mov edx,eax; mov [edx],ecx;
  mov [edx+4],ecx`), also for 8 bytes: ProtoPingCreate 0x2267E0 15 -> MATCH (ea8e / ea11e found 20 / 28 bytes).
- **Read a parameter order off the body when the callers are unwritten.** EaRandomBytes 0x222EB0 was declared
  (iLen, pState, pData); its body calls Init(arg3, ..) and Apply(arg3, arg1, arg2) and tests arg1, and the caller
  0x2247CC pushes (buffer, n, state): the real order is (pData, iLen, pState) (31 -> 29; header + driver fixed).

**Open.** SslRecBuild 0x223070 (229): the game passes pSsl in EAX and pData / iLen on the stack, ours puts all three
in registers. A scratch caller with three 0x224400-style sites (buffer copy, then the call) did not change it, so the
missing caller 0x224400 (0x6C0 bytes, unwritten) is not shown to be the cause; what limits VC's register count for a
static is still unknown. Pure register homes: SslOidFind 0x2234B0 (18), NetMd5Digest 0x21C440 (11),
SocketLookupPoll 0x214910 (10). (ea19e answered the SslRecBuild question: see the next section.)

## ea19e: a non-/GL static's register parameters follow its own body; an escaping message buffer reloads fields

Batch ea19e (2026-11-28, docs/research/batches/ea19e.md), src/eaonline/protossl.cpp (plain `/O2 /Ob1`): SslUpdate
0x224400 written (0x6C0 bytes, scored 7), SslSend 0x224AC0 77 -> 1, SslRecBuild 0x223070 229 -> 162; tuscore --cmp 0 lost.

- **Which parameters of a static arrive in registers is decided by the static's own code, not by its callers.** VC
  gives a register to a parameter whose value its allocator would have put in a register at entry anyway; a
  parameter that it reads from the stack slot (or whose first use is a callee-saved register pushed later) stays on
  the stack. SslRecBuild (pSsl, pData, iLen): with two early `return -1;`s (or `goto fail`, or nested ifs followed by
  `return -1;`) ours passed pSsl in ECX and pData in EDX (its body copied EDX into ESI for the memcpy); written as
  `if (iLen < 1 || iLen > 0x3E80) { iResult = -1; } else { ..; iResult = 0; } return iResult;` the body loads pData
  straight into ESI and ours takes pData / iLen on the stack as the game does (229 -> 162; `int iResult = -1;` with
  `iResult = 0;` in the block also gives the stack params, 176, but adds an `or ecx,-1` the game lacks). Writing the
  missing caller 0x224400 changed nothing about the convention (ea16e's scratch-caller result agrees). So when a
  static's convention differs, fix the static's body first: which value its entry block keeps where.
  Still open: pSsl arrives in EAX in the game and in ECX in ours, because ours keeps iLen's entry copy in EAX (the game
  uses ECX for it, the memcpy count, and reloads iLen from its slot after the copy).
- **A store into an address-taken local array reloads `p->field` only if the array escapes.** The game's CLIENT-HELLO /
  CLIENT-MASTER-KEY builders in 0x224400 re-read `pRec->iIdLen` / `pRec->Cert.iModLen` after every byte store into the
  message buffer (`sar eax,8` from one load, `mov cl,byte [ebx+..]` from another, the `rep movs` count from a third);
  a plain `unsigned char aMsg[0x400]` (only passed to the static SslRecBuild, whose body VC knows) let VC CSE the
  field (144). Putting the buffer and the RSA state, whose address goes to the extern EaRsaSetKey / EaRsaPad /
  EaRsaPublic, in one struct local (`struct { unsigned char aMsg[0x400]; EaRsaT Rsa; } Work;`, the game's frame has
  them adjacent: aMsg L+0x64, Rsa L+0x464) makes the stores alias and gives the game's reloads (144 -> 97). A pointer
  copy `pMsg = aMsg` does not (VC propagates it).
- **A call result that becomes the return value goes through the result local.** SslSend: `iResult =
  SslRecBuild(..); if (iResult >= 0) iResult = iLen;` keeps the result in EAX and hoists pRec into EBP as in the game
  (77 -> 1); `if (SslRecBuild(..) >= 0) iResult = iLen;` put iResult in EBX and sank the pRec load.
- **Memset + byte stores order.** The CLIENT-HELLO header is `memset(aMsg, 0, 10)`, the explicit byte stores, then
  the 3-byte cipher `memcpy`; with the memcpy before the stores the cipher's last byte came out ahead of the zero
  stores (74 -> 69).
- **Stack slots of spilled scalars.** Three header lengths read off the SERVER-HELLO (cipher L+0, connection id L+4,
  certificate L+8 in the game) came out cert L+4 / conn L+8 in ours with any declaration or statement order (w6a: a
  count or last-use difference in the source, not found).

## ea20e: one stepped variable plus a copy; unsigned indices; masked int sums; a member stored through a pointer

Batch ea20e (2026-11-29, docs/research/batches/ea20e.md), src/eaonline (plain `/O2 /Ob1`): 8 new MATCH, 0 lost
(tuscore --cmp per TU): protossl 10 -> 13 / 16, cryptrsa 12 -> 14 / 16, cryptarc4 3 -> 4 / 5, eaonline/hashtable 16 -> 18 / 20.

- **A register that holds one value and later another is one variable stepped in place, with a copy taken
  before.** SslRecBuild 0x223070 (162): the game sets the header size 4 / 0x14 in EBX, saves `pRec + EBX` for the
  MAC, copies EBX to a slot before `add ebx, eax` (the end offset). `iHdr = 4/0x14; memcpy(aOut + iHdr ..); iEnd =
  iHdr + iLen;` keeps iHdr in a slot from the start and its convention takes pSsl in ECX; `iEnd = 4; if (..) iEnd =
  0x14; iHdr = iEnd; memcpy(aOut + iHdr ..); iEnd += iLen;` gives the game's EBX, the saved pointer and pSsl in EAX
  (162 -> 18; ea19e's remaining convention difference was this body, not the callers). `iHdr = iEnd` *after* the
  memcpy gives EAX too but no saved pointer (118). The last 18: `iBody = iEnd - 4;` before the second cipher test
  (the game's `lea eax,[ebx-4]` ahead of the test, the length register then ESI) and used for both header bytes
  -> MATCH; SslSend 0x224AC0 matched with it (1 -> 0), SslUpdate 0x224400 7 -> 4.
- **`jb` loop tests and `xor edx,edx; div` for `i % n` mean an unsigned index.** EaArc4Init 0x226970 38 -> MATCH
  with `unsigned int i` (iKeyLen stays int: the mixed `%` is unsigned).
- **`add eax, ecx; and eax, 0xff` is the int sum masked.** EaArc4Apply 0x226AD0 `aState[(ucA + ucB) & 0xFF]` 67 ->
  MATCH (the `(unsigned char)` cast gave other registers and a byte add); PingManagerFindRecordLRU 0x222340 `(ucClock -
  ucStamp) & 0xFF` with the bound in a local (`mov ebp,[ecx+4]` before the zeroing) 47 -> 3, then `unsigned int i =
  0;` at the declaration (the counter zeroed first: the common brief's rule) -> MATCH.
- **A loop that reloads `p->field` every pass, where the rest of the function caches it, stores through a pointer to
  a member.** EaTablePop 0x221F20 (33; ea16e's permuter matched only with a dead `pTable++; pTable--;`): `int *pPop =
  &pTable->iPop; do { *pPop = (*pPop + 1) % n; } while (pTable->apBucket[*pPop] == 0);` -> MATCH; the store through
  pPop may alias apBucket, so VC reloads it. A `static __inline` skip helper changed nothing (33).
- **A global accumulated in a loop is written `g += x` in the loop.** EaRandomBytes 0x222EB0 29 -> MATCH: VC keeps
  `g_aEaSeed[3]` in ECX across the loop either way, but a `uSum` local moved the lazy ESI / EDI pushes (the game
  pushes ESI only inside the `if (pData)` block).
- **A byte local stored after every write is address-taken; one slot can be two roles.** CryptArc4Text 0x2229C0 (71):
  the game's `mov [esp+0x12], bl` after each assignment of the character is the same byte the first keystream call
  writes, so the source draws the test-stream byte into the character itself (`CryptArc4Apply(&g_Arc4Random, &ucChar,
  1); ucChar = (ucChar & 0x3F) + 0x20;`); it also returns int 0 (`xor eax,eax` before the pops; header fixed).
  71 -> 63; the seed arm laid out right after the stream arm (ours: at the end of the function) came from `if
  ((ucChar = *pSeed++) == 0) pSeed = 0;` (63 -> MATCH; a separate assignment, `if (pSeed != 0)` first, for loops and
  split tests all stayed 54-63).

**Open.** SslUpdate 0x224400 4 (iCertLen / iConnIdLen slots; iResult for either, `&pData[i]`, stepping pData:
unchanged); SslRecParse 0x223240 41: a `static __inline` two-return header-size helper (`if (p[0] > 0x7F) return 2;
return 3;`) is the only form that gives the game's `mov cl,0x7f; cmp cl,al; sbb; add 3` (ternaries, `3 - (c >
0x7F)`, `+ (c > 0x7F) + 2`, an int local, `& 0x80` all branch), but it scores 51 (the sbb result lands in EAX with
a `xor eax,eax` ahead of the byte load; game EDX); `iLen -= sizeof(aDigest)` / `16u` do not give the game's `add
ebp,-0x10`; a 300-s permuter run reached 36 only with a dead `iRdEnd++; iRdEnd--;` (not landed). SslOidFind 0x2234B0 18
(index / pointer forms all 18). NetMd5Digest 0x21C440 11: the loop cursor as the parameter itself with a saved copy
gets the game's entry (`mov esi,[param]; mov ebp,esi`) but VC then coalesces pCur with it (29). TagFieldSetAddress
0x213770: chained `uAddr >>= 8` gives the game's shifts but spills B2 (84 vs 73); an inline digit helper 132-141.
TagFieldGetHex 0x2141D0 42: the count loop's exits share a different `pop edi; ret` tail (iCount / single-exit forms
no change). EaSha1Final 0x226E70 24: 240-s permuter, no gain.

## ea22e: XDK byte-array structs; the found arm first; out-parameter getters; break where the game skips the loop test

Batch ea22e (2026-11-29, docs/research/batches/ea22e.md), src/eaonline (plain `/O2 /Ob1`): 2 new MATCH, 0 lost
(tuscore --cmp per TU); NetMd5Digest 11 -> 9, TagFieldGetString 123 -> 88, TagFieldGetListItem 154 -> 150.

- **Declare XDK structs with the XDK's member types: an 8-byte struct of bytes copies differently from one of two
  ints.** SocketLookupPoll 0x214910 (10) copies an XNKID: the game loads both words, stores the first straight to
  `[esi+0x8c]`, forms `lea edi,[esi+0x8c]` and stores the second through `[edi+4]` (the pointer passed to the next
  call). With `XnKidT { unsigned int auWord[2]; }` every form (struct assignment, word copies, the pointer taken
  between them) folded both stores to `[esi+disp]`; the XDK's `XNKID { BYTE ab[8]; }` with a struct assignment
  `pLookup->xnKidOut = pLookup->xnKid;` gives the game's code (MATCH; `memcpy(&out, &in, 8)` with the int struct also
  matches, build/ea22e/slp_vars.txt). VC copies an aggregate of bytes through the destination address; it
  propagates the address of an int pair.
- **When a search loop's normal exit is jump-threaded into the not-found arm, write the found arm first.**
  PingManagerPingAddress 0x222710 (94; ea20e suspected an inlined find helper): `iFound = -1; for (..) if (match) { iFound = i;
  break; }` then `if (iFound == -1) { add } else { found }` put the found block at the end. The game's break goes to
  `cmp eax,-1; je add` placed with the found block, after the add arm's head: `if (iFound != -1) { found } else
  { add }` MATCH (an inline find helper returning -1 matches only with the same swap; without it 94).
- **A getter with an out parameter that returns the advanced pointer** (`p = QuoteSkip(p, &cQuote)` with
  `if (*p == '"') { *pQuote = *p; ++p; } else { *pQuote = 0; } return p;`) instead of `cQuote = QuoteChar(&p)`
  (char result, `++*pp`): TagFieldGetString 0x214040 123 -> 88 (the count loop's iCount moves to EAX as in the game),
  GetListItem 0x213EC0 154 -> 150. Still open: the game keeps cQuote in memory (the dead pData slot [esp+0x10],
  stored on both getter paths and reloaded into BL) in the copy loop; none of nine getter forms gave that slot.
- **A test whose zero arm jumps past the loop's own test is a `break`.** NetMd5Digest 0x21C440: the game's `je` on
  `uStart == 0` / `uEnd == 0` goes straight to the loop exit; `if (uStart != 0 && uEnd != 0) { .. }` before
  `while (pNext != 0)` jumps to the loop test instead. `if (uStart == 0) break; if (uEnd == 0) break;` 11 -> 9.
- **A const table defined in the TU folds a top-tested loop's first test.** SslOidFind 0x2234B0: with the OID table
  `static const` in the TU, `for (i = 0; tbl[i].iId != 0; i++)` compiles to the game's do-while shape (18, as the
  do-while); with the table extern the same loop is 36. A diagnostic only: the register homes (18) did not move.

**Open.** SslUpdate 0x224400 4 (frame slots of iCertLen / iConnIdLen: block scope, mixed scopes, the field as the
memcpy count, a pCipher local, a 300-s permuter run: all 4). NetMd5Digest 9 (pText / pNext ESI-EBP swap; permuter
300 s: 9). SocketLookupNew 0x2147A0 45 (`__int64` / XNKID / `= {0}` zero keys 45-52). EaNetPoll 0x21C750 43 (an
inline try-lock helper, a lock pointer, `++` forms: all 43).

## ea23e: forceinline helpers with calls, void returns, a reused address-taken result, forwarder argument roles

Batch ea23e (2026-11-29, docs/research/batches/ea23e.md), src/eaonline (plain `/O2 /Ob1`): 5 new MATCH, 0 lost
(tuscore --cmp per TU): rankquery 11 -> 15 / 18, xluserxbox 11 -> 12 / 13; ProtoAriesUpdate 0x221630 417 -> 17.

- **`static __inline` is not enough for a helper that calls malloc / free.** ProtoAriesNewRecv (free the old
  receive buffer, malloc 13 bytes, write a 12-byte header) stayed out of line at all three of ProtoAriesUpdate's
  sites under /Ob1 (ours 374 instructions, the game 441, and a `mov esi,ebp; call` where the game has the stores):
  `static __forceinline` -> 417 to 86, and the bl=0xFF / esi=4 / edi=2 registers the old note blamed appeared by
  themselves. Compare the instruction counts first: a large deficit plus a call to a TU-local helper is this.
- **Exits that never set EAX mean `void`.** Every ProtoAriesUpdate exit is `pop; ret` after SslDestroy / a store;
  `int` with `return 0;` put `xor eax,eax` on each.
- **A call result written to a stack slot that is never read is an address-taken variable reused.** The game
  stores the SslSend / SslRecv results to [esp+0x24], the slot it passed to SslAccept as the address length: one
  `int iResult` for both (`iResult = 0x10; pNew = SslAccept(.., &Sock, &iResult);`); the SslConnect result the game
  does not store was tested directly (`if (SslConnect(..) < 0)`). `a = b = f()` stores b first (the game's
  iRecvGot +0x78 before iRecvTotal +0x74: `iRecvTotal = iRecvGot = EaSecFn226430(..)`).
- **Argument roles come from the push order, not from a forwarder's MATCH.** SslControl 0x224C50 matched with
  (pSsl, iSelect, int iValue, void *pValue) because it only forwards them; the game's callers push `0x10` first and
  the pointer second, and BuddySockControl 0x220DF0 memsets its argument 3 by argument 4, so the real prototype is
  (pSsl, iSelect, void *pBuf, int iLen). With that order (checked with casts) ProtoAriesUpdate MATCHes: a merge
  item for protossl.h / protossl.cpp.
- **A selector switch whose compare tree falls straight into the default is written default first.**
  RankQueryGetSize 0x21AD80 (`cmp -0x62; je; cmp -0x5c; je; sete`-tail for -91 / -7): `switch (iSel) {
  default: return -7; case -91: return 0; case -92: ..; case -98: .. }` -> MATCH (15); an if chain, a result
  variable and a ternary tail scored 30-48. The same layout in RankQueryGetField 0x21ACA0 (99) did not move: its
  difference is iField kept in EDI across the call.
- **A static called out of line at one site and expanded at another needs a `static __inline` copy (ea14e) even
  when the expansion is written out by hand**: RankQuerySet 0x21A460's written-out double loop put the hash in ESI
  and pSlot in a scratch register; `uHash = RankHashStrInline(uHash, apNames[i]);` (a copy of RankHashStr 0x21A280)
  gives the game's EDX sum and EDI pSlot: 53 -> MATCH. Declaring the sum at its declaration (`= 0`) instead: 12.
- **Every use through the pointer local.** RankQueryCreate 0x21A500: `pSlots = pQuery->aSlot; pQuery->pSlots =
  pSlots; memset(pSlots, ..); pSlots[i].f = ..` keeps the base in EBX (44 -> MATCH); the local for the memset alone
  with the loop on `pQuery->aSlot[i]` scored 43.
- **Read the immediates before a form search.** RankQueryStatus 0x21A6E0 ("block layout", 12) returned 0 where the
  game returns -6 (`mov eax,0xfffffffa`); XlUserGetName 0x210D80 (29) copied the gamertag from +0x39 where the
  game reads +0x35 (length byte at +0x34). Both behaviour bugs; XlUserGetName also needed `int iResult = 0;` set on
  both arms of an else-if (the game's `xor esi,esi` before the call).

**Open.** XlUserFn_210BB0 0x210BB0 7: the game reloads `pRef->uTag` in the tag-table loop after testing it once;
casts, a one-case switch, a volatile table, inline helpers and a 300-s permuter run all keep it in EDX (7).
ProtoHttpCreate 0x219020 9 and RankQueryMatch 0x21A3C0 20: pure EBX/EBP swaps (pBuf/pSsl, pSlot/apNames).
LobbyTrackerOnView 0x21B860 51: all 120 orders of the switch arms give 51 or worse.

## ea24e: a result variable with two values stays in a register; a stack slot read in "three uses" is three parameters

Batch ea24e (2026-11-29, docs/research/batches/ea24e.md), src/eaonline (plain `/O2 /Ob1`): buddyapi 70 -> 73 / 76,
buddyclient 61 -> 63 / 73; 5 new MATCH, 0 lost (tuscore --cmp per TU).

- **A zero (or -1) that the game keeps in a callee-saved register from the top and returns with `mov eax, esi` is a
  result variable with a second assignment, not a constant.** BuddyClientOnRoster 0x21E6E0 (56; ea14e: "a zero result
  kept in ESI"): the game's end is `test eax,eax; mov eax,-2; je; mov eax,esi`. `if (AddRec(..) == 0) return -2; return
  iResult;` folds iResult to 0 (`neg; sbb; and; add`); `if (AddRec(..) == 0) iResult = -2; return iResult;` makes it a
  two-valued variable, so VC keeps the 0 in ESI from the top (`xor esi,esi` before the first call) -> 21; the early
  'D' exit then had to join the same return (an if/else arm instead of `return iResult;`, which VC still folded at that
  use) -> MATCH. VC constant-folds per use: a `return iResult` that only the initial value reaches is a constant even
  when iResult is assigned elsewhere. Where the game's two values come from separate returns (BuddyApiDropOldest
  0x212450: -1 in ESI on the early exits, 0 in EBX on the main exit) this form joins them into one register (65) and
  stays open.
- **A parameter the game "re-reads from its stack slot" at each use may be a different parameter each time.**
  BuddyApiPresence 0x2116E0 (26; ea17e: "re-reads iPresence at each of its three uses"): the offsets were arg3 (the
  `!= -1` test and SetPresence) and arg5 (SendIdle's delay); the source had passed arg5 to all three. The game callers
  pass (ref, state, m_presence, user, 0). Behaviour bug, 26 -> MATCH. Recompute `[esp+N]` per push depth before
  calling a reload a register-allocation difference.
- **A function the callers read EAX from returns a value, even when its name says "clear".** BuddyRosterClearFlags
  0x2117A0 (12; ea18e's permuter MATCH used a dead `pRec++; pRec--;`): the game keeps `and eax,0x4428C08` before the
  test because the masked value is returned (callers 0x9565E, 0xBB496, 0x1BE5A5 read it; the SDK header name is
  BuddyRosterGetFlags). With `return uFlags;` and `pEntry->pRec->uFlags` at both uses (the memory `and`) -> MATCH.
- **An error arm the game places after the main tail is the else of the success test.** BuddyApiApply 0x211090 (45):
  `if (iResult == 0) { ..; } else { pApi->iUnk10 = iResult; return 0; }` puts the error store after the MakeEntry tail
  and shares the `return 0` epilogue with the other exit -> MATCH. BuddyLookupCreate 0x221050 (13): the failed-start
  cleanup as the then-arm of `if (XnetFn(..) != 0)` with `return pLookup;` last; that return then shares the parse's
  success tail, and the parse failure keeps its own tail with its stores after the pops -> MATCH.
- **`static __inline` helpers with calls can stay out of line under /Ob1 in a large caller** (ea23e's rule, again):
  BuddyApiDropOldest's inlined BuddyRosterFreeMsg copy is `static __forceinline` (a plain `__inline` gave 101
  instructions with a call); with the block layout (one `if (roster && count > 0)` block, the early exit after it,
  `if (pBest != 0) { return free; } return -1;`) 116 -> 58.

**Open.** BuddyApiDropOldest 0x212450 58 (the two result registers; a 240-s permuter run reached 31 only with a
volatile local and dead statements). BuddyApiConnectCb 0x212B00 36 ('bsod' compare; permuter 29 only with an unused
stack local). BuddyClientRespondGame 0x220460 64: the game loads -3 into EAX before the switch range test and returns
it from case 2's null exit; `goto done` with `iResult = -3` in the default (both defs -3) is still folded. RecvChat
0x21CB70 78: the no-'@' USER call is laid out after the tail and cross-jumps into the RSRC call; swapping the arms puts
it first (worse).

## wave h: digest of the 2026-12-22/23 near-miss wave (3,574 -> 3,818 harness matches)

About 100 batches on functions that already had a draft and earlier attempts. Each batch's evidence and further rules
are in `docs/research/batches/h<N><x>.md`, cited below as [h1c]; most rules rest on one to three functions, so test them.

**Where to look first**
- Compare the harness score with the newest whole-program link (`dllcmp.py`). Better in the link = a wrong driver or
  stand-in, not the source: put the real callee bodies in the driver [h6w, h8a, h16d]. A lower harness score that is
  worse in the link is not an improvement [h13b, h18w].
- Stand-ins: CONV_STACK / CONV_EXPOSE on a pointer parameter, or storing it, makes the caller's locals escape (wrong
  slots, unfolded `subps x,[m]`) [h3d, h3b]. A leaf stand-in that calls opaque code breaks a caller's caller [h14c].
  One that ignores its pointer arguments hides pushes and flatters the score [h5h]. Undefined driver globals share one
  address, so a finished function scores 2-4: give each its storage (`foldaudit.py`) [h14w, h18v].
- **Parameter order of the callee** was the best single lever: argument loads or pushes an instruction off at a call, or
  a scratch-register rotation that starts at it. Arguments are evaluated right to left; register parameters can stand
  anywhere in the list [h1h, h1k, h5h, h15a, h15w]. Prove it in a scratch copy, then `tools/reorderargs.py`. Already
  corrected, do not reorder again: SetupFontText, SetupIcon, FeFitText, AddParticle, DrawModelAtLod, SphereBoxClass,
  Func_111750, FeWrapLine, WStrNCat, FindGoalSlot, GetTrackInfo, GetLayoutPointAt, ApplyForceCapped, DrawGradientQuads.
- An argument the callee ignores still leaves a trace (a compare with no branch, a counter nobody reads) [h15w, h12a].

**Locals and stack slots**
- No named pointer into an array across calls: write the member path in full at each use [h1c, h13v]. The reverse, one
  named pointer to the first of several neighbouring members, for a run of stores [h10w, h14w, h18w].
- A slot the game writes in several arms is one function-scope vector; a frame N * 16 bytes too small is one vector doing
  several jobs [h9p, h10v, h11v, h19c]. Two inline copies that share slots take the caller's locals by reference
  [h16v, h18b].
- Values changed in place (`pos = a; pos += b;`, `axis.x *= inv`) instead of a second local [h5h, h18d]; declare then
  assign differs from initialise [h1b, h14b]. Adjacent pairs are one CVec2 / {lo, hi} struct [h8b, h14d, h15b].
- A CgsID name buffer is `char[13]` [h15d]. CVec2 / CVec4 local ARRAYS go through the constructor iterator 0x11000 in
  the link only: use a struct of members [h14c, h15d].

**Control flow**
- VC merges equal tails after counting uses, so write a shared store or whole call in EVERY arm [h2l, h4l, h15d, h18v].
- Try the other arm of an if / else first; name a two-term condition as a bool and test it negated [h13v, h18w].
- Sort switch cases by the address of the jump-table arms [h11w]; an unpaired jump can cause hundreds of moved rows [h12w].
- Two neighbouring empty cases leave `sub eax,2; je; dec eax` [h19c]. Registers pushed only after some early returns =
  the rest is an inlined helper [h18a].

**Inlines and sums**
- A search with its own returns, a repeated set-up or a repeated range test is one `static __forceinline` helper
  [h10w, h15v]; expand a member's whole body, not only the arm taken [h17d]. A `static inline` without a game copy can be
  expanded in the harness and CALLED in the link [h11a].
- Long sums of globals loaded one by one = `n += Get(..)` per value through a getter with a switch [h19c]; float
  products one factor per statement [h1a, h16b].
- A callee working through a pointer or reference to one of its OWN locals does not change itself, but makes its
  callers reload memory [h10a, h5f].

**Climbers.** A seeded hill-climber over hand-written alternatives beat single variants on functions with many
independent choices [h2f, h5b, h11w]; read every winner before using it, since some parts are only "scores better".

**Bugs a match can hide.** 0x7CF30 matched with two statements in the wrong order, and 0x5CA10's 0.51 for 0.48 was
invisible to constset because both values occur in the function [h18d]: compare a comiss / subss pair that shares one
register by hand, and run argroles, switchcheck, constset and fieldcheck on every landing.

## s1x: how C2.Dll orders stack slots (2026-12-25)

Read from C2.Dll 13.10.3077 (base 0x10700000) with a debugger on our own compiles; tool `tools/slotorder.py` (trace, model,
what-if), test `tools/test_slotorder.py`. Model and compiler agree, order and offsets, on 20 functions with 4 to 106 slots
(all ESP frames; the EBP order is read from the code, not tested). Corrects "w6a: stack slot order" rules 1, 2, 4 and 5.

1. The frame layout driver is 0x107855AF. It counts, lists, builds conflicts, shares slots, sorts, and gives offsets.
2. **Count** (0x10785D05, 0x10788642): the final tuples in code order, +1 for each operand that names the object (load, store,
   address). Loops do not weight. This runs BEFORE equal tails are merged, so a call written in two arms counts twice though
   the final code has one. A memory-form `__asm` block counts 2 for every address-taken object still in scope at it.
3. **List** (head 0x108A78A4): size ascending, then count descending; of equal counts the object that REACHED the count first.
4. **Sharing** (0x10791426): each object goes into the last slot without a conflict and at least half its size, else a new one.
   The slot's count is the SUM of its members (w6a rule 4 said the maximum).
5. **Sort** (0x107AE0C4, comparator 0x107AE9C2), only when the slots total more than 0x80 bytes: by count * 1000 / size (integer),
   high first. A Kernighan & Ritchie quicksort with a middle pivot, not stable: one slot more or fewer permutes all slots of
   equal density (this is m27p-2). A frame of 0x80 bytes or less keeps the list order.
6. **Offsets** (0x10790E34): in an ESP frame the first slot gets the lowest address.

Use: `python tools/slotorder.py 0x<va> --refs`, then `--what "a+1,merge b c,.."` until the order is the game's, then look for source
with those counts. Cases: 0x12B390 70 -> MATCH (a two-vector struct had to be two objects), 0x54700 13 -> 0 (a call in two arms),
0x2C640 4 -> 0 (another grouping of six vectors into structs).

s2x: the asm block's 2 references count only for objects whose address ESCAPES, so a harness stand-in that pins a pointer parameter (CONV_STACK)
changes its caller's slot order (one case, 0x115130 159 -> 109, the link's score). The model also held for one EBP frame (0x10FCE0).

## t2x: register choice, and when a constant gets a register (2026-12-25)

Read from C2.Dll 13.10.3077 (base 0x10700000). `tools/regorder.py 0x<va> [--cls xmm|gpr]` prints the webs in colouring order and checks
the model of points 4 to 6 against the compiler; it agrees on the five functions tried (0x21790, 0x15F10, 0x33130, 0x1CC910, 0xF59B0).

1. **Webs.** One web = one value with its definitions and uses. 0x1077E132 makes ONE web per distinct constant and function; for an address
   the key is the symbol instance. Constant webs span basic blocks, so a block border does not split them (this corrects m29r's inference).
2. **Saving** (0x10782473): per block 2^depth * (use costs - definition costs). Ordinary web: use 2, definition 2. Constant web: 1 for a store
   to a global, [reg+disp] or [reg+index], 0 for a store to a plain [reg], a move to a register or a compare; definition 1. Saving <= 0: no
   register. So ONE store of a constant stays an immediate and TWO share a register. (0x10789715: a free wished register can still take it.)
3. **Undo** (0x10785300): a register that holds only constants with a total saving of at most 2 is given back.
4. **Key** (w16a's order, exactly): sum over blocks of weight * N * raw saving there, minus weight * N for a block the web only passes through;
   N = webs REFERENCED in the block (t3x's correction, read off three traces; a web that only passes through is not counted).
5. **Order** (0x10782B26, 0x1078482F): key descending; tie: first definition earlier in the code; then higher web number.
6. **Register** (0x107833F2): lowest cost among the free ones, ties EAX ECX EDX ESI EDI EBX EBP / XMM0..XMM7. Cost = wishes of uncoloured
   neighbours for it, + 100 * saving of a neighbour that can only take it, - own wishes.

**R1.** `this` of an INLINED MEMBER FUNCTION is another symbol instance, so another constant, than a plain `&g_obj`. Two address immediates in the
game where ours keeps one register: write one of the stores as an inline member (`void MakeDefault() { g_defaultDevice = this; }`). 0x15F10 34 -> 0
(also in the link), 0x21790 11 -> 0 (harness; 6 in the link). Casts, references, pointer parameters, static getters, volatile and equal arms all
give one web. Spilling (0x10722CBB) was not studied.

**R2 (m32x).** One constant web per TYPE and value: the same byte 0xFF stored as `char = -1` and as `unsigned char = 0xFF` gives two webs. A constant web
that can only take one register makes that register cost 100 * its saving for all its neighbours, so the NUMBER of stores behind one constant decides
which of two free registers the loop variables get. Signature: the same two registers exchanged in a run of equal blocks, right in the others.
0x1EFE0 10 -> 0, 0x1F450 51 -> 0: SRecordRow::date is unsigned.

**R3 (t3x).** Equal arms on a constant's store raise that constant's key (each arm is a block with N = 1 and saving 2; they are merged after register
allocation, so no code is left): 0x1CC910 17 -> 0. **R4.** Which callee is the inline copy (COMDAT, clobbers all) shows in front of a call: only EDX
stores one step too early = the game knew the callee keeps EDX, so it is a plain function; a constant held in an XMM register over the whole function
in ours but read from memory in the game = some callee it crosses is the inline copy. 0x1AF980 15 -> 0, 0x1AFC90 10 -> 0 (SlabClip plain, RecipExtent
`extern inline`; either change alone scores 60 / 52).

## m31w: the literal pool (2026-12-25)

In the whole-program link the common float literals were read by earlier functions already. In a harness the function under test is their first
reader, so their symbols are numbered inside it, which moves reload order and operand order. `harness/common/litpool.h` (include it once in the
driver) reads about 78 common literals beforehand and gives the link's result. 0x54D90 by number of named constants: link 8 (fewer than 10),
3 (10, 11), 0 (12 to 18); harness 9 with 13; harness + pool 3 (11, 12), 0 (13). 0xEDDC0 44 -> 9 with the pool, none of the counts moved it without.
No effect on 0xE84E0, 0x73CE0, 0xCA8F0, 0xCE2B0, 0xE7A70 and most other open functions.

## t1x: operand order (2026-12-25)

Read from the running C2.Dll 13.10.3077 (base 0x10700000). Tool: `tools/symscan.py 0x<va> [--at start]` (test `tools/test_symscan.py`).

1. 0x1075CC68 walks an expression tree, gives every operand a 32-bit key and sorts the operands of adds and products (opcodes 0x278, 0x27A, 0x27D to
   0x27F, 0x289, 0x28A) with a stable merge sort (0x1076A2F3, comparison 0x1076A394): LARGER key first.
2. Key (0x1075D388) = height of the subtree << 24 | size << 16 | 16-bit hash (0x1075D54E). A plain variable is 0x0001hhhh, a constant 0x0000hhhh (last).
3. Hash of a variable = symbol number N times 32 for a named local, times 64 for a compiler temporary, mod 65536. Two temporaries: the larger N mod 1024
   is first; two named locals: the larger N mod 2048. A load through a temporary: its hash + 8.
4. The address builder 0x1077302C takes the add's first operand as BASE, the second as INDEX; three operands: (first + second) + third.
5. Numbers come in chunks of 32 (0x107603DB) and start at 0 in every function. Named locals, inlined parameters and expression temporaries come first,
   the optimiser's temporaries (pointers read again, loop offsets, folded loads) in new chunks behind them. So 1 to 31 more symbols may change nothing.

So `[ecx+esi]` against `[esi+ecx]` is decided by the NUMBER of symbols in front, not by how the statement is written, and it does not depend on the
rest of the file or the link. Case 0x12C860: dead locals in front of the loop -> score: 0 -> 10, 100 -> 2, 192 to 320 -> 0, 384 -> 9.
`include/core/deadlocals.h` (DEAD_LOCALS_64) is a FITTED stand-in for that number: it shows that the original had about 750 more symbols there, not
what they were. Prefer real inline helpers. Not sorted this way: mulps from an intrinsic (0x12A210). Register choice is another matter ("t2x").
A LOAD through a named pointer hashes as (number of the pointer * 0x2000 + 8) mod 65536: only the number mod 8 counts, so one named local more or fewer
in front changes it (t4x, 0x17FB10).

## t4x: the instruction scheduler and the scratch registers (2026-12-25)

Read from C2.Dll 13.10.3077 (base 0x10700000). Tools `tools/schedorder.py` (order agrees with the compiler in 330 of 330 regions of 9 functions; its
recomputed priorities differ in 21 of 3,395 instructions, unexplained) and `tools/scratchorder.py` (226 of 226 choices in 7 functions).

**Scheduler** (0x1078734C .. 0x107B550A): ONE list scheduler, behind register allocation and frame layout.
1. A region ends at a label, jump, call, return, `__asm` block, or after 81 instructions (0x107B4E2F).
2. priority = height + number of successors, + 32 if the instruction reads memory, + 8192 if it feeds the compare in front of the region's jump.
   height = 1 + the largest (height + latency) of the instructions that depend on it. Highest first; equal: source order. Up to 3 per cycle, one per unit.
3. Dependencies: registers, and memory that may alias. A load through an unknown pointer is a predecessor of every later store to an object whose address
   was taken: + 1 each. So a pinned (CONV_STACK) pointer parameter lifts its loads (0x17FB10 6 -> 0).
4. A call counts as a definition of every register the compiler believes it changes: a plain callee's real clobbers, all of EAX, ECX, EDX for an inline
   copy. So the CALLEE's declaration decides the order in front of the call (m34x, 0x149DB0 6 -> 0 with `extern inline` on NormaliseFast).
5. Two stores through one base are free of each other only as named MEMBERS or constant elements of one object. Casts with offsets, a variable index in a
   helper, or a reference local make them possible aliases, and the earlier store rises (m34x, 0x1AF280 6 -> 0, 0x13FE10 37 -> 0).
6. Pushes and `add esp` are weak edges: they can be crossed, the [esp+n] of what moved over them is corrected afterwards.

**Scratch registers** (0x10775782, picker 0x10775ACC). A value with ONE use inside its block is a temporary, not a web ("t2x" does not cover it). A pass over
the finished code, before the scheduler, gives each the first free register from the ring pointer on (EAX, ECX, EDX, round and round; registers in use are
skipped), and the pointer then stands behind it. It starts at EAX in each function and nothing resets it. So a turned EAX / ECX / EDX group is caused by one
temporary (mod 3) too many or too few IN FRONT of it: make a value a temporary (a store in each arm instead of a joined local, `x != 0` instead of `a && b`)
or a web. Loads that only feed a compare do not count. 0x11ECF0 2 -> 0 in 3 builds after 143 blind forms.

**Loop pointers** (0x1079A796, the strength reducer): several `mov [slot],start` in front of a loop stand in the order in which the loop pass makes the
pointers; `ref.member[i]` comes later than `global.member[i]` (0x149B30 6 -> 0 with a reference inside the loop).

**Other levers found the same day** (one or two functions each): equal exit blocks written out several times are joined only AFTER register choice, so each
copy's temporaries take their own step of the ring (t5x, 0x1C1060 15 -> 0: returns written out instead of a shared `goto` label). A variable gets its symbol
number at its FIRST APPEARANCE, even in a dead read: `{ float z = s.x; }` in front turns a crossed operand order (m35x, 0xEDDC0 9 -> 0, 0xB53F0 11 -> 0).
`d = a > b ? x : x` behind a block keeps a and b live and adds one use to each, without code (m35x, 0xE7A70 20 -> 0). Of two operand trees of equal cost
(`s0->m_track->m_nodes + n`) the variable met first in the source is computed LAST: give the pointer its first value in front of the index and the index
product comes first (m37x, 0x178630 14 -> 0). A pointer read once into a local is a web, read in place it takes a step of the ring (m37x, 0x2A720 21 -> 0).

## m40x: computing a register-role leftover (2026-12-25)

Three functions whose only differing rows were register roles (0x10FCE0 89, 0x488A0 62, 0x1B2F90 16) were brought to 0 from the allocator's keys ("t2x"):
1. `python tools/regorder.py 0x<va> --cls xmm|gpr --blocks` gives each web's value, key, N and saving per block.
2. The game's registers for the same values give the order in which it coloured them (first free register, lowest first). Note which pairs must turn.
3. Raise a value with `c ? E : E` around an existing expression E, where c compares the two values that need more uses. The compare is deleted after register
   choice and the arms are merged. One level adds 2 * N(block of the compare) and costs N(arm) for each arm the value only passes through; if that cancels,
   nest a second level with the compare turned round. Loop blocks count by their weight (0x1B2F90 needed three levels).
4. The place matters: a value compared before a scratch computation is loaded in front of it and cannot share its register (0x488A0: 15 or 0).
5. The cause can stand far from the row (m38x, 0x73CE0 25 -> 2): a pair exchanged at the top of the function followed from a web in its tail. Read the list from
   round 1 and find the first web whose register is wrong.
6. A conditional jump in both arms survives until register allocation (m38x, 0xE84E0 45 -> 0: `if (x) { if (t) continue; } else { if (t) continue; }`), one
   identical simple statement does not. Equal arms behind a call can make a constant again in each arm: its saving falls to 0 and its neighbours change register.
Folded, so without effect: plain copies in the arms, one constant in both arms, a compare with 0. Limit: E must be plain arithmetic on values already in
registers; around a memory read, a call or a jump other things change (0x1A3470, 0x1084E0, 0x13FA60: 30 builds without a gain).

## t6x: reload order and the destination of mulps (2026-12-25)

Read from the running C2.Dll; each rule on ONE function. Tool `tools/reloadorder.py 0x<va>` (checked on 0xD6D20 only).
1. Reload order. Every live range has a number: constants first (one per value and size), then variables by SYMBOL NUMBER (named locals, locals of inlined
   helpers, the optimiser's temporaries). A value that gets no register gives its number back to a list, last in first out (push 0x10784D3B, pop
   0x1077C10F). Spilled variables are split in ascending order and pop those numbers. Reloads put at one spot are inserted in ascending number, and the
   scheduler keeps that order on equal priority. So two reloads of one batch stand in REVERSE symbol order, unless a border between two groups of freed
   numbers lies between them. What moves it: the variable's symbol number and the number of dropped constants. No match from it yet (0xD6D20).
2. mulps destination (0x12A210 2 -> 0). A NAMED product is a web merged with its first operand. A product written inside the larger expression
   (`_mm_add_ps(a.v, _mm_mul_ps(b.v, _mm_load1_ps(&t)))`) is a single-use temporary and stays in the row's register. The block then has one XMM web fewer,
   which can exchange constants far away; a plain copy (`CVec4 out = end;`) brings it back.
3. A spilled value read, changed and written back in one row (`add [slot],k` split in three) takes its register from a ring of its own (0x10785179): EAX,
   ECX, EDX, ESI, EDI, EBX, from EAX in EVERY BLOCK, walked from the block's end. So the register tells the row's place from the end (0x4FCA0, no match yet).

## m42x: a callee's parameter order decides the caller's registers (2026-12-25)

Arguments are set up from right to left over the callee's DECLARATION, also when LTCG passes them in fixed registers. An argument that is set up later keeps its
value alive longer, and a value alive while another argument register is written cannot use that register. 0xBCBA0 calls 0xF9320 SetupVehicleIcon(size EDI, id EBX):
declared (.., id, size, flag) the caller writes EDI = &size while id is still alive, so id can only take ESI and the loop's `idx` goes to EDI, 34 register rows; declared
(.., size, id, flag) all 34 turn (14 -> 6) and the callee itself still matches. `python tools/regorder.py 0x<va> --costs` shows it as a neighbour that can take one register only.
The same rule orders pushes: 0xDDCF0's last two rows were the order of `layer` and `parent`, solved by calling the folded twin of CFeTexDict::Alloc 0x1C6850 that takes them
the other way round (CTexDictNodes::AllocNode, already in hudscore.cpp).

## m50x: pointer steps, reload order, stack alignment and pushes from C2.Dll (2026-12-25)

Addresses in C2.Dll, base 0x10700000. Evidence per rule in batches/m50x.md.
1. **Order of the pointer steps at the end of a round** (0x4FCA0 7 -> 0, plain C++): the strength reducer walks the uses of the loop variable backwards and puts each new pointer's step
   in front of those it has. The pointer whose last use of `a[k]` is last in the body steps last. An argument `uv[k]` in the final call counts. The number of named locals must stay the
   same, or later temporaries shift and turn products.
2. **One temporary more without code** (0xD8530 1 -> 0): read back a field that was just stored.
3. **Two spilled reloads side by side** (0xD6D20 2 -> 0, plain C++): the variable numbered later is read first. A loop bound owned by the outer function, with a dead store in front of the
   counter's first use and passed by reference to the inlined search, is numbered before the counter.
4. **Loads at the end of a block with cmp / jcc** (0x9BF20 2 -> 0; corrects "t6x", which holds at a block's start): values first placed there stand in front of the cmp, higher symbol number
   first; reloads of split values go between cmp and jcc in ascending live-range number (0x1078A9FE) and are then lifted over the cmp from the jump upwards (0x107B20B5), so
   their order turns round.
5. **Stack alignment**: see ltcg-conventions.md "R7b" (weights 0 to 7, providers, aligned entries).
6. **Where a callee-saved push stands** (0x107758F4, 0x107952EF): all at the entry if the frame has an alignment, a setjmp-like call or SEH; otherwise each push sinks to the entry anchor
   (register touched in the first block), the first block that uses it, or the end of a loop's preheader. build/agent_m50x/sh.py lists it per function of a link.

## m46x: 0x18F060, every instruction right (2026-12-25)

368 -> 98 (75 builds): all 723 instructions are the game's; left are three stack slots in another order and one pointer three rows late.
1. **A repeated expression is not a named local.** `vp.y -= cw * window.x * k; float bar = cw * window.x * k;` gives a temporary for the first product and a small second web for the
   variable, coloured late. In 0x4B4D0 the same step is worse.
2. `float x2 = x * 2.0f;` as the first statement of its block with x only in memory becomes x87; the same product written in the call's argument list stays in SSE.
3. **The same store in both arms** is lifted above the branch and stands between compare and jump; it counts twice for the slot order and lowers the key of the pointer tested there.
4. **A real callee body with CONV_STACK on a pointer parameter** makes the object of every caller escape (0x18F060: 414 with, 104 without). A local copy of the pointer met earlier
   keeps the callee's operand order without the pin (`const CVec2 *org = origin;`, Draw2DFlatRects 0x1C75C0).
5. A load through a global pointer whose own address is taken stays behind an earlier `rep movsd` or a store into an address-taken local.
6. (Corrected in "m52x" 1.) A 4-byte value that shares a slot with 8- and 16-byte objects may be a plain local.
7. (Settled in "m52x" 3.) Which of two webs with EQUAL keys is coloured first.

## n4x: a named copy of a pointer parameter is a write for the callers (2026-12-26)

0x115130 21, 0x105BD0 51, 0x1084E0 56 -> MATCH, all plain C++, also in a relink. Evidence and the state of 0x11D460 in batches/n4x.md.
1. **A named copy of a pointer parameter makes VC take the pointer as handed on.** Every call of that function, and of every function that passes its own parameter on to it, then counts as a
   write of the object: the callers' values of it die at the call. 0x1084E0: 0x107E90 had `const CBoxView *view = (const CBoxView *)box;`; reading through the parameter took the caller from 56 to 26,
   and to 0 with the plain source. **The callee's own code and MATCH do not change, so nothing there shows it.** Measured, 31 forms in one build:
   - values die: `T *v = p;` (any type), `T &v = *p;`, `&p->row[2]` or `const CVec4 &r = p->row[2];` in a local, a walking or conditional pointer, an inline helper or member that holds such a copy,
     and even a DEAD copy;
   - values live: `p->x`, `((const U *)p)->x`, `p->row[i].x` in a loop, the parameter given to an inline helper without a copy of its own, copies of OTHER parameters, writes through another pointer,
     a store to a global, inline asm in the callee.
   `Raw *r = (Raw *)this;` views in matched functions are therefore not free. build/agent_n4x/paramcopy.py lists the callees that hold such copies.
2. An inline getter that returns `const T &` is the plain form of "equal arms on the pointer": the owner gets the callee-saved register and the row address is computed once (0x115130 21 -> 6).
3. Two loops with the same operand-order problem: compare the distance of their load temporaries mod 4 first, then move both together with one edit in front (17 of 43 plain forms score 0).
4. **A result record filled by a call and tested behind a join is used IN PLACE** (`if (out.x)`, `out.z = true`). Sign: right behind the call the members are loaded in REVERSED member order, and the
   arm that does not call sets only registers. Together with `||` and a direct store: 0x105BD0 0; one of the three missing 34-145.
5. 0x11D460 in the link: only a call of an UNKNOWN function inside 0x1AED30 gives the game's order (33 callee and 45 caller forms). The static's address must not be taken anywhere in the file.

## n2x: rows that only the harness shows (2026-12-26)

0xF31E0 DrawGlobe 110 -> MATCH, also in a relink. Evidence in batches/n2x.md.
1. **Score a near miss in the newest whole-program link before working on it** (dllcmp.py, fullscore.py): 0xF31E0 had 110 in the harness and 16 in the link; two of its four spots came from the driver.
2. **A stand-in much shorter than the game's callee can leave a constant in a register behind the call**: the real BindShadowTexture body alone took 100 to 0.
3. One variable for values whose uses do not overlap changes operand order, because it is numbered where it first appears (0xF33F2).
4. One more value named in a block raises the key of the variables used there.
5. Before a round of the colouring only values with fewer than two references are given up; a value whose saving is 0 or less goes to the end of the list and is given up when it is taken again
   (C2.Dll 0x10782978, 0x107896F0).
6. A many-forms link with a member function rewritten as a free one is not a test of its forms (0xB0AC0: control 167 against 32).

## n3x: named constants as symbol numbers, components of globals, the real D3D library (2026-12-26)

0xD4C80 12, 0x32020 40, 0xF9CE0 167 -> MATCH, all plain C++, also in a relink. Evidence and dead ends in batches/n3x.md.
1. A pointer the game reloads from its slot at every site can be a plain local whose web is split. Test the plain local first, then a read-again helper (0xD4C80 12 -> 6).
2. Float compare of two sums: a sum through a pointer that is live already comes before one through a pointer loaded in the same block, whichever side it is written on; both of one kind: the
   left operand first. No symbol number counts there.
3. **One more reference to the slot of an x87 result, without code: a DOUBLE factor 1.0** in the expression, `(float)(cosf(angle) * 1.0)` (`fstp;fld;fstp` becomes `fst;fstp`). A float factor does nothing.
4. **`[a + j]` against `[j + a]`**: the counter is an optimiser temporary (key N * 40h mod 10000h), a is named (M * 20h). Which is first hangs on HOW MANY values the function has in front of the
   loop. Natural lever: NAMED constants (plain locals, not const): all folded, but each name and each arithmetic step takes a number. Test with dead locals first whether the number is the cause.
5. A function with an inlined D3DVertexBuffer_Lock needs the REAL d3d8ltcg.lib in its harness, with `// HARNESS-LINK: xgraphicsltcg.lib d3d8ltcg.lib ..` in THIS order, the address of each library
   function that RenderWare calls in the driver, and no D3D stand-in left in the TU.
6. `movaps r2,r1` of a value that goes straight into a CVec2's y = an inlined `Set(x, y)`.
7. **The components of a GLOBAL struct are symbols of their own.** x sums with the local first and y sums with the global first = the components straddle a chunk of 32 numbers. Only other fields
   of the same global named by the function move the place: loop against written out, Set against member writes, in OTHER parts of the function (277 -> 103).
8. Equal products of a global CVec4 are merged; through a `const CVec4 &` they are not. The destination that is alive over the others is written first, although its mulps stands behind them.

## m65x: pointers read in place, two-memory compares (2026-12-25)

0x171E30 60 -> MATCH (plain C++), 0x175B10 42 -> MATCH (one compiler barrier). Evidence in batches/m65x.md.
1. **A pointer read IN PLACE through its owner in every helper and block (`r->m_car->x`, no local) is loaded once per block**; the redundant loads are deleted only AFTER register choice, so they
   are invisible in the finished code and still count twice: each is one more use of the owner (0x171E30: racer EAX, car ECX), and an unnamed one with one use takes a step of the scratch ring.
   Sign: owner in EAX, member in ECX, a scratch rotation one step off without a missing instruction. `r->m_car->IsInDrift()` is a named pointer: no ring step. 130 -> 15 by one helper's form.
2. The same form makes the arms behind the test load the pointer afresh, without volatile, pin or reference local.
3. A value set in BOTH arms is stored behind the join; changed in one arm only it is stored in that arm and the jump skips the store. A score of 1 with an empty masked diff is a jump target.
4. `mov r,[m1]; cmp r,r2` (unfolded) = both sides read in place, `a->x != b->y`, and the right one read again behind it. A local in front of the compare folds to `cmp [m1],r2` (20 -> 6).
5. Reference locals for two fields hide that both arms of a branch begin with the same load; read as members in the compare: 42 -> 20.
6. `x = v; p = m_ptr; y = p->a;` against `p = m_ptr; x = v; ..`: equal priority, source order decides.

## m62x: named element pointers, x87 chains between SSE, where a common value gets its number (2026-12-25)

0x58F80 249 -> MATCH, 0x34130 29 -> MATCH, both plain C++. Evidence in batches/m62x.md.
1. **A named pointer to an array element (`UTF16 *buf = w->m_text[slot];`) carries the whole address calculation in its own web** and is coloured early. Written out at each use the compiler makes a
   common value with ONE definition and a low key, and the other values get the game's homes by themselves (249 -> 56). Sign: `lea edi,[ecx+ebx]` and `mov eax,edi` at each use.
2. N in the register key counts the values REFERENCED in the block: work out which value must come first and which block could hold one value more (a parameter of an inlined forwarder: 36 -> 0).
3. An x87 chain between SSE statements says where its pieces stand AND their types. A load through a pointer never crosses a store into an escaping local: read the statement borders off the code.
   The distance shows the type (float or double). Test it in the model first (build/agent_m62x/x87.py), then look for the source (29 -> 9).
4. A pointer temporary born in the common-subexpression pass gets its number at its FIRST use in the function: only subexpressions in front of that use shift it (9 -> 0). A one-expression
   interpolation helper `(b - a) * t + a` has one temporary less than the same text written out.

## m67x: loop pointers of two-dimensional arrays, the slot model run backwards (2026-12-25)

0xF31E0 DrawGlobe 1287 -> 110, plain C++. Evidence in batches/m67x.md.
1. **Real two-dimensional arrays and const references to their elements give the game's loop pointers** (1287 -> 1004); a flat index or a pointer never does. `cmp esi,-1; jg` is the compiler's own
   exit test of `for (r = 0; r < 33; r++)` when the body uses `(32 - r)`: do not write the count-down loop by hand.
2. A constant zero takes the register of a variable that is set to 0 LATER; the place of `int count = 0;` decides.
3. `x * 180 * k` stays unfolded when it is two statements. `a = a * 0.75f + 0.25f` in place multiplies the register; a new variable loads the constant first.
4. **Run the slot model backwards**: which of OUR objects share a slot in the GAME? An unnamed temporary passed to an inlined asm helper has 4 references, a named one 8; loops with one slot for
   their index share ONE variable (956 -> 120 in one step; build/agent_m67x/objmap.py). Two CMatrix with equal counts: the one declared first gets the lower slot.
5. Keeping a constant in a register: definition -1, store into plain memory +1, store into a global that is itself a register candidate 0 (+1 back when that candidate is given up); kept above 0.

## m59x: copied common tails, one variable with two meanings, slot sort undone (2026-12-25)

0x8BFF0 30 -> MATCH, 0xD4C80 19 -> 12, 0x32020 80 -> 40 (32 in a relink), all plain C++. Evidence in batches/m59x.md.
1. **A short common tail written once behind an if/else is COPIED into both arms.** Signs: two arms end in the same instructions, not merged, in the same statement order; a spilled pointer is
   reloaded once behind a call and stays in its register to the join. Written out in each arm the pointer is loaded twice and the scratch registers turn (0x8BFF0 30 -> 7).
2. The order of two pointer steps at a loop's end names the array the last statement touches (7 -> 0; rule 285).
3. A local with ONE use in its block is forwarded to the use; with TWO uses at that time, even if one vanishes later with a folded branch, it stays a statement (0xD50A5).
   A null test AFTER a dereference of the same pointer is folded and leaves no block; before it, on a pointer read again in another block, it is not.
4. Block prices at the strength reducer's limit of 100 per loop: equal-arm ternary on a value +3, equal-arm if/else statement into an existing join +2, equal-arm ternary as a condition +6,
   an inlined bool helper as an `if` condition 2.
5. Register keys: a block's share = weight x N x raw (N = values referenced there, raw = 2 per use + 2 per definition), minus weight x N where the value only passes. Equal keys: larger
   position first. TEST / CMP on an integer is deleted when equal arms merge, a COMISS stays.
6. Frames above 0x80 bytes are quicksorted by count * 1000 / size. For a given count vector that is ONE permutation: undo it for the game's slot order and keep the count vectors whose
   list fits the code order.
7. **A variable set in both arms and spilled gets a store in EACH arm, merged behind the join.** So "a single store behind the join" is the PLAIN form; no `k2 = k * one` copies.
8. **One variable with two meanings** (0x32020 71 -> 40): `subss xmm0,xmm3` early and `movaps xmm2,xmm0` later, into the register of a value that has just died, is a variable that is UPDATED
   (`vRange -= vLo`) behind the last use of the other value. Proof by operand order: products sort by the number of first appearance, highest first.
9. A named value worked out one store too early conflicts with the value that store uses and pushes a chain of others one register up. In the trace: a `cost xmmN:+1` on a value that should
   take XMMN; look for the neighbour with that wish.
10. cosf / sinf written out at each use give a temporary stored and loaded again inside the inner loop; a NAMED cosine is kept in a register over it.
11. The reload order at a loop's back edge follows the numbers of the split webs, not the source; the link can have the game's order when the harness does not. Judge such rows on a relink.

## m61x: registers that flip with every edit, by-value products, opaque callees (2026-12-25)

0x11C7C0 71 -> MATCH (plain C++, also in a relink); 0x11D460 stays 0 alone and 6 in the link, cause known. Evidence in batches/m61x.md.
1. **A loop whose registers flip with every edit BEHIND it hangs on a few operand orders decided by a symbol number modulo 4.** Do not judge forms by the total score: list the decisions
   (tools/opsort.py), build each form with four number pads (0, +1, +2, -1) and take the pad away at the end by natural wording. Shifts measured: expanded helper in a later loop -1; walking
   pointer or unnamed address +1; two scalars without a name +2; a second definition of a named local +2; a named divisor +1; a variable instead of its copy -1; dead locals 0.
2. A load through a NAMED pointer (member access) keeps its operand order whatever the numbers are; `*(T *)(c + off)` makes an address temporary with one of four keys and does not.
3. **Registers "named values first, the product last" = the product is a TEMPORARY**: a by-value `__m128 ScaleRow(__m128 v, float s)`, not `CVec4 operator*`.
4. `mulps a,s; movaps b,a; movaps a,[row]; mulps a,s; addps a,b` = a sum of two by-value products.
5. Two scalars alive at once = both given to one constructor, `CVec2 push(dv.x * k, dv.y * k)`. A float used once is replaced by its expression.
6. Two `lea` in front of a loop: a walking pointer or an unnamed index address is set up first, a named `base + i * N` second.
7. The PS2 build's inline signatures tell which matched member functions a big function expands (0x11C7C0 expands GetPointVelocity 0x1066A0).
8. More than about 100 numbered copies in one build change the inlining. Stay below 90.
9. **0 alone and wrong in the link: exchange the opaque stand-ins of the callees for the REAL bodies one by one** in a scratch build. When the harness shows the link's score, the guilty
   callee is known and forms cost seconds (0x11D460: CgsIDToTrimmedString 0x1AED30).
10. An opaque stand-in kills even a `static float` that nothing writes; a callee whose body the compiler knows does not. So a harness MATCH can rest on an unknown call the link lacks.
11. A swapped pair of reloads far from its cause: compare the instruction list at the start of the register pass (C2.Dll 0x10782473) in harness and link. A freed live-range number is
    reused last in, first out, so one global dropped a round earlier renames all later pieces.

## m60x: value numbers from bool helpers, re-reads that belong to the call site (2026-12-25)

0x16C4B0 30 -> MATCH (plain C++), 0x176AF0 6 -> MATCH; both also in a relink. Evidence in batches/m60x.md.
1. **A load's operand class can be counted from the number of new expressions in front of it.** An inlined bool helper with control flow adds exactly one number and no code; three of them
   ("the racer is turning") put all four operand orders of 0x16C4B0 right (30 -> 11).
2. Values used behind a join: address local first, member copy second, the call last (11 -> 2). An address used only at a join is folded away unless it is a pointer assigned in both arms.
3. Reload order of spilled floats follows symbol numbers; a local in a small getter moves them (2 -> 0 with the averages read back from the members).
4. **A re-read behind a direct call can belong to the call site.** ClearAhead 0x173C60 is a plain reader ("m54x" 6 is settled): that takes 0x176AF0 to 0. 0x176290 and 0x175B10 re-read
   their fields behind it through a compiler barrier in a wrapper (`_ReadWriteBarrier()`, match-only, no code; the original's reason is not known).
5. A callee's summary has three states; "writes only known symbols" (68h) counts as a writer for the optimiser and the scheduler too.

## m54x: volatile in a matching callee, reads through the helper's own parameter (2026-12-25)

0x178E10 34 -> MATCH, plain C++, also in a relink; evidence in batches/m54x.md.
1. **A volatile read in a callee's body makes the callee a memory writer for its callers.** 0x174BE0 matched with three volatile reads; without them its caller 0x178E10 keeps the racer in
   one web over the calls, finds no callee-saved register and reads the field again at each use, as the game does. So a near miss can come from a function that is finished.
2. **"Read again each time" without volatile**: an expanded helper reads the field through its own parameter. The compiler shares a load only through the same base symbol
   (0x174BE0: helper on the segment 0, the same helper with a local for the track 48, both look-ups in the body 62). For a test and two arms: a pinned local in the arms, the member in the
   test (0x171E30: 98 without volatile).
3. Register keys can be counted in advance: per block N x (2 per use and definition), - N where the value only passes; N = values used or defined in the block (regorder --blocks).
4. `CVec4 h = p->m_vel;` keeps the row's address out of the web pass; `const CVec4 &r = p->m_vel;` makes it the block's highest key. A pinned copy that starts where the value ends adds
   nothing to N; a pinned local that holds a load adds one.
5. An argument the callee never reads is dropped, but counts in the caller: 0x176290 needs one equal arm instead of five with the PS2 signature's fifth parameter of 0x173CB0.
6. ClearAhead 0x173C60 stores nothing, yet all six of 0x176290's sites need it counted as a writer; only 0x176AF0 speaks against it (open).

## m56x: functions that match alone and differ in the whole-program link (2026-12-25)

Relink 4,207 -> 4,211, 0 lost: 0xD8530 158, 0x90FC0 64, 0x1E5C0 8, 0x5E8C0 8 -> 0. Evidence in batches/m56x.md.
1. **A callee can count as a possible writer of any memory although it writes only a local.** LTCG keeps a summary per function (symbol + C3h, C2.Dll 0x10765FEC; bit 08h = no store into
   unknown memory). A store or call effect through a POINTER VARIABLE that names a local buffer (`char buf[16]; char *name = buf; CgsIDToString(id, name);`) clears the bit without changing
   the function's own code; `char name[16];` used directly keeps it. Callers of a function without the bit reload their fields after the call. An opaque harness stand-in hides it.
   Closes the question g4, g19, g22, f40a and f42m left open (0x157940, CourseOf).
2. The second way to lose the bit: a scalar global of its own, read in a loop with a call inside (0x157ED0, 0x157F90).
3. A name without a definition in the link has the address 0x10000000 and counts as a global nobody else reaches (0x5E8C0: g_raceOver).
4. **Scheduler priority + 1 for a store**: write a LATER store of the block through a pointer of its own (`CVec4 *to = &bar->colour; to->v = colour->v;`); every earlier store gets one more
   successor. A lever for a gap of exactly one (tools/schedorder.py).
5. **The harness must have the link's ESCAPE state**: a function that is 0 alone and wrong in the link: escape the globals it reads twice, one by one, in the driver; the harness then gives
   the link's numbers in 4 seconds (0x90FC0: g_barHeight).
6. A pair of loads hoisted out of a loop is a tie of symbol numbers by construction (0x5F4A0, 0x5FD30: about 110 forms): do not look for a source form; choose the link's symbol pad.

## m55x: the 100-block limit, arrays against named objects, values without a variable (2026-12-25)

0xCF2E0 156 -> MATCH, 0xCE2B0 134 -> MATCH, 0xD4C80 85 -> 19, all plain C++. Evidence in batches/m55x.md.
1. **A loop of more than 100 basic blocks is not strength-reduced.** C2.Dll 0x1079A52A counts last block - first block + 1 of each loop (inner loops and inlined code included) against
   [0x108A91C4] = 100 and skips the reducer (0x1079A5BF) above it: no stepped pointer, no second counter. 0xD4C80's plain loop had 111, so every batch had written the loop values by hand.
   `return 0;` in an inlined helper is a jump-only block of its own at every expansion; the test in the loop with `continue` gave 99 and all of the game's values.
   Sign: the game has loop values a plain loop does not give, or ours has some the game lacks. tools/loopblocks.py lists blocks per loop.
2. **A load from an element of a global array waits for every earlier store through a pointer** (the name decays to an address); a load from a named object, or a member of a named struct, does
   not (0xCF2E0, toy with six kinds of object). A store through `this` in front of such loads in ours and behind them in the game: the "array" is a struct with named members.
3. **Two registers exchanged can mean that a variable does not exist** (0xCE2B0 134 -> 53): `row * 15 + col` written out at every use; the compiler makes the common value and does not
   replace it by its parts. Sign: the game sets "the index" in every arm but builds an address with a constant in it from the parts again. Compare the keys block by block.
4. **Comparison with a named constant object** becomes a number only after the common subexpressions are made; comparison with a literal folds everything behind it (53 against 593-732).
5. **Stores through a fresh cast each (`Raw<T>(offset)`)** all wait for each other; stores to members of one struct pointer have no edges (0xCE2B0 53 -> 4).
6. A comment on a function's signature line makes progress.py and ltcgfull.py miss the function.

## m52x: equal keys, slot sharing, load operands (2026-12-25)

0x18F060 98 -> MATCH (plain C++), 0x48C00 256 -> 85. Addresses in C2.Dll; evidence in batches/m52x.md.
1. **Slots**: 4-byte objects are placed first; one that conflicts with every 4-byte slot made so far gets its own, in front of all 8-byte slots, and larger objects without a conflict join
   it later. Two 2-reference values in one slot in front of a 3-reference value are ONE variable.
2. **Symbol numbers in a sum**: `float halfW = 0.0f, halfBar = 0.0f;` in the head gives them earlier numbers than the values set later; the stores are dead.
3. **Webs with equal keys** (list insertion 0x10782B26; position counted in 0x1077FA9C, each block from its end to its start): inside a block the earlier definition goes first, across
   blocks the web defined in the later block, constants by the higher web number, a piece of a split web keeps the position. tools/regorder.py does this.
4. **Operand order of a sum with loads** (0x1076C720): hash of a load = (high ^ low half of the displacement) + 8 + (hash of the base pointer << 8); temporary N has N*64, a named symbol
   N*32, so only N mod 4 (temporary) or N mod 8 (named) of the POINTER counts. The larger 16-bit value stands first. A copy through `const T &` makes fewer pointer temporaries.
5. **Float temporaries take the first free XMM register**, without a ring: the register shows which values lived there, in the order before scheduling.
6. A chain `a*b*c + d*e` keeps its web's high key only as one expression. `x += step` belongs to the `for` header when the rows round the back edge differ.
7. **Unused locals as a probe**: 24 in the head took 0x48C00 from 85 to 16, so the original has at least 15 more named symbols there. Not kept in src.

## m48x: four near misses that many batches had left (2026-12-25)

Each rule rests on one function (3 also on toys).
1. **A ring step that leaves no code** (0x13FA60 2 -> 0): a statement in both arms whose value is a scratch temporary, joined only after the EAX / ECX / EDX rotation. A plain
   `x->flags |= k` in both arms is joined before; read and written through volatile it is joined late.
2. **A value that must want EDX** (0x26C20 7 -> 0): pass it as the unused EDX argument of a `__fastcall` virtual call. Match-only; plain call for other compilers.
3. **`mov edx,eax; mov [m],edx` in front of a reload of the same field** (0x25CC0 18 -> 0, plain C++) = two loads that VC did not share. It shares them as soon as the loop holds a
   store through the same object expression. Reads through a pointer made from the index again (`T *z = &pool[i]`) stay separate.
4. **The order of pointer steps at the end of a row** (0xB1EA0 14 -> 0, plain C++): in a loop whose body is an if chain on the loop variable, index the arrays with the variable in
   every arm (`texts[row][col]`). The constant goes in later: same offsets, other order of the strength-reduced pointers. Constant columns and row pointers always reversed one.
5. (WRONG, corrected by "n4x" 3) The order of 0x115130's two fmul DOES follow the pool pointer's number: the eight shifts tried here moved optimiser temporaries only by multiples of 32.

## m45x: the operand key of a load (2026-12-25)

Completes "t1x". In a commutative sum with a load in it the load's key is ((hash of its address operand) << 8) + displacement + 8, mod 65536 (0x1076C720 in C2.Dll), and the
larger key stands first.
- Address in a compiler temporary t#N: (N mod 4) * 4000h + 8, so 8, 4008h, 8008h or C008h. Address through a named pointer v#N: (N mod 8) * 2000h + 8 + displacement.
- An offset temporary in the same sum: (N * 40h) mod 10000h, which wraps every 400h temporaries.
- 0xCA8F0 16 -> 0: two sums `dt + p->y` needed N = 0 mod 4 at both places. One conditional with equal arms on an operand gives one temporary more, a local for the pointer that
  is passed to an inlined `const &` helper two fewer. Trace N for every sum in question (tools: symscan.py, build/agent_m45x/sortsp.py), then pick changes that suit all.
- If the wanted order needs a wrap, whole groups of temporaries are missing: look for a helper that the original expands (0xEFF90: 106 to 323 temporaries short, inferred).

## m41x: chunks of symbol numbers, and merged locals (2026-12-25)

1. Symbol numbers ("t1x") are given out in chunks of 32; at the end of a chunk the numbers jump (7DF -> 9C0). Two values numbered one after the other normally sort the
   same way everywhere, but the pair that the border separates sorts the other way round. In 0x19D400 SampleLight that is ONE of nine elements of an unrolled
   loop `a.c[i] += c.c[i]`. Each more named value in front moves the border by one; ten real names (a helper's index parameter in six calls, four locals) put it where the
   game has it: 26 -> 0 in plain C++, also in the link. The number is exact, with period 32.
2. 0x115130 CarMgrCall, 109 -> 21: searching the slot model for changed reference counts alone never gave the game's frame. MERGING objects did: one `d` and one `rv` at
   function level, passed by reference to the helper that is expanded twice and used by the cars' loop. Merging only one of the two gives a wrong frame.

## k2x: why a load pair follows the number of symbols in front of the file (2026-12-25)

Read from the running C2.Dll (base 0x10700000), in the harness and inside the whole-program link. Tools: `tools/symbucket.py`, `tools/linktrace.py`
(runs schedorder / reloadorder / regorder / scratchorder on a function inside a finished ltcgfull or relink folder, 25 to 80 s).

1. A function's distinct constants (integers, object addresses, float literals) sit in 64 chains (0x10882050). Chain (0x1077E10B): an integer's value & 63;
   an address or a literal: its symbol's PROGRAM-WIDE number & 63. That number falls by one for each symbol the linker reads before it.
2. Constants that save nothing are dropped by walking the chains 0 to 63 (0x1077FF3B; inside a chain the newest first) and their live-range numbers go on
   a free list, last in first out. The variables then take numbers from it in symbol order, and fresh rising ones when it is empty. Loads and reloads
   placed at one spot stand in the order of these numbers ("t6x"). So 64 more symbols in front change nothing, and 1 to 63 turn the address chains
   against the integers' chains. This model gives the padscan row of 0x5F4A0, 0x5FD30, 0x2AEA0 (harness) and 0xBA6A0 at 64 of 64 pads each.
3. Two variables numbered beside each other are exchanged at many pads. Safe: one of them numbered so late that the free list is empty by then. A named
   local is numbered early, the optimiser's temporaries late. 0x66C40: the bound `n` written in the loop condition instead of a local, right at
   58 of 64 pads instead of 41 in the harness; in the link 0 with 0 and 4 pad symbols, still 2 with 27. Better odds, not independence.
4. The number of address constants from ONE object also counts: they share a chain. Rules objects written as g_game members move 0x5FD30 from 34 to
   58 good pads and 0x5F4A0 from 23 to 2 (scratch copies only).
5. Not every pair that differs in the link is such a tie. 0x2AEA0 was one in the harness only; in the link the scheduler had one dependency fewer on the
   first load: (a) a global that nothing in the program stores into is taken out of the memory order: g_snapshotInHeader / g_snapshotInData are members of
   g_game (game/snapshotin.h); (b) a callee whose writes are all known does not order loads of other objects; a `volatile` store in it does
   (CLock::TryAcquire's lock word). Both are needed: 2 -> 0. `python tools/linktrace.py DIR schedorder 0x<va> --all --edges` shows the missing edge.

## k3x: compile order in the link, and what the scheduler and the slot pass say about the source (2026-12-25)

Harness matches that differed in the whole-program link (1 to 3; relink of ltcgfull_i23: 4192 -> 4195, 0 lost) and one near miss (4 to 6, 0x1A20F0 22 -> MATCH).

1. LTCG compiles functions layer by layer (call depth, bottom up), inside a layer in descending link order, and the register allocator's set of usable
   registers (0x108A7B40, class 0; read with a debugger in C2.Dll) is NOT reset between functions. After an aligned function with an EBX frame
   (`mov ebx,esp; and esp,-10h`: LightVolumeDrawInstancesLit 0x3AAD0) the next one starts its first round without EBX. That was 0x38200's link score of 57. 7 of about
   7000 traced functions leave EBX out. The public `D3DDevice_SetVertexShaderConstant(reg, p, n)` is an inline wrapper and adds one layer of call depth
   over the raw `..Constant4(0x70, p)`: with it in meshinstances.cpp another function precedes 0x38200. `tools/allocstate.py 0x<va> --drop ebx` scores a function in that state.
2. An inline-copy callee (`extern inline`, COMDAT) is opaque and counts as a possible writer of globals. If only the link keeps a global in a register over
   a loop, look for the callee on the call chain that is an inline copy in the game (0x1A6070: TestEdgeBit 0x1A4150, found by 17 single trials).
3. An address comment on an `extern` in a header makes ltcgfull's stand-in export, so escape, the global (0x13E980: rows in config/data_noescape.csv).
4. Scheduler (schedorder.py --edges): after a call that returns 16 bits, a store of the full EAX waits 6 cycles (partial register), a store of AX does not. In 0x1A20F0 the game
   stores EAX at once, so the virtual at +0x18 returns 32 bits.
5. A load through an unknown pointer waits for the stores into a local array only if the array's address escapes. A stand-in that stores the pointer, or pins it with
   CONV_STACK or CONV_STACK_ASM, makes it escape. The stand-in of 0x1A6B40 now has the shape of the game's first loops, which gives its convention without a pin.
6. The slot pass counts references before equal tails are merged. Two equal arms with one store fold too early to count; three (`if (a) x = p; else if (b) x = p;
   else x = p;`) or a nested pair count one more and leave no code. `slotorder.py --what "5+1"` said beforehand that one reference was missing.

## m43x: the function compiled before, joined pops, and a called function in the middle of a big one (2026-12-25)

From 0x118410 (238 -> 23; 0 in harness and link with a caller-pop `CVec4::Dot`, landed) and 0x123FD0 (475 -> 23; 0 since "m43y"). C2.Dll addresses for its base 0x10700000.

1. **The register set left over** ("k3x" 1), what it does and what to do. Every value copies the class's set when it is made (0x1077C18F); the set is rebuilt for
   the function itself only after that (0x10780718, 0x10770A9A). So only the FIRST round works with the predecessor's set: a value that would take EBX is split
   there and all later registers follow. 0x118410 had equal values and keys in both states and scored 114 or 238. In link i23 six of 6,784 functions
   start without EBX (XGBytesPerPixelFromFormat, GenerateContacts, ApplyForceCapped 0x1206D0, SetupPairFromBody, 0x118410, 0x125E20).
   - Inside one depth the order is last object to first and, in a file, end to start (0x1070CFDF). So **functions must stand in the file in the game's address
     order**. AddContactTriangle 0x11AC30 (aligned) stood in front of 0x119F40 and was compiled right before 0x118410 (228 in the link); at its address
     the function before is 0x1203A0 and the link gives 0 (relink m43x_a: 4192 -> 4193, 0 lost).
   - The harness and the link have different predecessors, so a harness MATCH can fail in the link and the reverse. Before working on register roles in which EBX is
     missing or free: `python tools/allocstate.py 0x<va>`, and `--link DIR NAME` for the predecessor in a link.
2. **When `add esp` after cdecl calls is joined** (0x10776480): a pending pop waits and is added to the next. The wait ends at a label, branch or block border, inline
   asm, any other instruction that defines ESP, a cdecl call whose own pop differs from the bytes pushed since, a sum above 0x3F and, in ALIGNMENT MODE, at a call
   while the pending amount is not a multiple of 8.
3. **Alignment mode** is decided by the callees (walk 0x1070CD82): a callee with an 8-aligned object counts, and a `double` local is one, a `long double` local is
   not (both have 8 bytes). PackQuat's `double t` alone made 0x118410 pop after every call; `long double t` keeps PackQuat at 0. Leads: 0x214B0, 0x73CE0, 0x4E450.
4. **A callee-pop call ends the wait even if it pops nothing** (thiscall member, stdcall). The game carries a pop over two calls of Dot 0x13C60 (0x118B87, 0x118B98),
   so its Dot is caller-pop: a free function or a `__cdecl` member.
5. **References that leave no code** decide slots (`slotorder.py --what`): two arms that call one inline helper have two sets of locals (106 for 153); nested ifs
   whose two else arms store the same value count two (64 for 106); a parameter of an inlined function is stored and read again, and the read is folded away.
6. **An arm that stands behind a later jump, without a loop,** = the compiler followed a flag it knows in that arm. Set the flag in each arm and write one
   `if (flag) .. else ..`, no goto (0x118986: 33 for 64; also 0x6DE50, 0x12D640, 0xA0BF0, 0x80730, 0x1C3750). With a loop it is an exit of an inlined search.
7. **Two rows of a matrix loaded before either is stored** = the source copies the whole matrix to a local (`CMatrix m; m = q.ToMatrix();`) and reads the rows from
   it; the copy disappears (0x118A54: 23 for 33).
8. **A block in a big function that repeats a smaller function = that function, expanded.** 0x123FD0 contains SpawnDebrisPiece 0x12FA40 with constants for four
   parameters. Written out by hand: 475, with all slots shifted and a pointer without its register; the same statements as a `__forceinline` function with all
   parameters: 189. Look for it by the constants (ids, rare floats) that occur in another function: `grep` the literal in src/ first.
9. **Order of the stores in front of an expanded call** = order of evaluation. Arguments go right to left; a value stored too early for that is a local in a statement
   of its own (`id = ..;` before the call: 82 for 189).
10. **A stand-in two levels down counts.** The stand-in of 0x129770 did not write EDX as the real one does, so 0x12E450 took `this` in EDX instead of ESI and 0x123FD0
    had one more instruction and two wrong loop pads (31 for 82). The conv lines show the callee, not the callee's callee: check with xmmclobber.py --gp.

## m47x: webs and temporaries, and pins that show only in the link (2026-12-25)

Evidence: 0x130C80 22 -> 0, 0x16EC70 26 -> 0, 0x1A20F0 14 in the link -> 0; relink m47x_1 on build/ltcgfull_i23. Lead only: 0xF59B0.

1. **Only webs count in a key** (`regorder.py --cls xmm --blocks --costs`). A vector or float loaded for a single use is a temporary: it gets its register after all
   webs and is not counted in N. If a tie or a small difference between two keys is wrong, change N instead of the two values. A copy that is used through an equal
   choice (`CVec4 t; t = *p; use(c ? t : t)`) is a web, leaves no code and raises N by one; a plain copy stays a temporary. 0x130C80: 22 -> 0. An equal choice
   belongs in src/ only for a MATCH.
2. **Two factors, seen in 0xF59B0:** webs with a home in memory (constants, spilled locals) have key (raw + 2) * N1, all others raw * N2 (19 and 15 in the source's
   form, 20 and 16 with one web more). Another web therefore moves the two kinds by different amounts, and that decides 1.0 (8 * N1) against a product (10 * N2).
   A volatile read turns a web of the first kind into the second and lowers N1 - N2 by one. At equal keys the web defined first in the function wins.
3. **A product that must be coloured last** is a temporary: write it inside the sum with raw intrinsics and a float copy of the factor
   (`float t = k; row.v = _mm_add_ps(pos.v, _mm_mul_ps(vel.v, _mm_load1_ps(&t)))`). operator* returns a named object, so its product is a web even inside Vec4Add.
   0x16EC70: 26 -> 2.
4. **Which of two equal loads comes first:** a local with one use has its load moved to that use; a local with two uses is loaded where it is declared. Name the
   pointer the game loads first and use it at both places (0x16EC70: 2 -> 0).
5. **Test every CONV_STACK again when the caller matches in the harness but not in the link.** Three pins on `racers` in 0x1A9170, 0x1A9360 and 0x1A9600 let the
   array of 0x1A20F0 escape in the link; removing one changed nothing (17), removing all three gave 3 in the sublink and 0 in the relink. None was needed.
6. **A relink on an old snapshot after a shared header changed** can link two copies of a function and report it as lost: with m43x's `__cdecl` CVec4::Dot, m47x_1 has
   both forms of 0x13C60. Score each copy with dllcmp.py by its full decorated name (both 0 here).

## m53x: what "it wants 500 symbols more" means (2026-12-25)

Question: why do 0x5CA10, 0x131F60 and 0x16C4B0 get better with hundreds of dead locals? Answer: there is no common cause and mostly no missing symbol. A few operand
orders hang on symbol numbers, and dead locals are a coarse way to turn them. Tool: `tools/opsort.py` (test `tools/test_opsort.py`). Read from C2.Dll 13.10.3077
(base 0x10700000) in harness links; not repeated inside a whole-program link.

1. **Numbers start at 0 in every function.** The set-up 0x10775F9A clears the counter at 0x107765BC. 60 classes / inlines / externs / statics more in front, 40 functions
   more, `/Z7`, `/GX`, `/GR`: same numbers, same score (0x131F60). So no header or TU content is the lever, only the function and what it expands.
2. **No constant is missing either.** 200h more for every function of 509 TUs (first chunk request repeated in the debugger): 243 MATCHes lost, 0 gained, 7 open functions better,
   12 worse.
3. **What turns is mostly LOAD against NAMED COMPONENT** (keys: "t1x", "m45x"). A load through a temporary has one of four keys, 0008 / 4008 / 8008 / C008, by the pointer's number
   mod 4; a component (`r.x` of an expanded operator) has N * 20h. Dead locals lift all components over the loads; the original just had the pointer in another class.
   Moving only the optimiser's temporaries by 40h .. 340h leaves 0x5CA10 at 60 (65 at one shift), because multiples of 32 keep the class.
4. **Proof before search:** `opsort.py TU SYM` lists the decisions that hang on numbers, `--force LINE:OP:N` turns chosen ones inside the compiler and scores. 0x5CA10: 60 -> 0 with two;
   0x16C4B0: 30 -> 15 with one; 0x131F60: 42 -> 18 with three. A 0 says: stop changing statements, only these numbers are left.
5. **Solve, do not guess.** From the list read for each site which key must win; that gives a class (mod 4 or 8) for each pointer and a range for the components. At 0x5CA10
   `start = axis.y * c[0].y;` for the copy and `start *= c[0].y` lowers the pointers' numbers by one mod 4: two become right (c[0].y, c[0].x), three wrong (116).
6. **What adds numbers** (whole TUs rebuilt with changed headers, against the unchanged build): CVec2's operators through the constructor or Set +60h at 0x5CA10 with the same code there
   (operator* costs 0x5AC20 its MATCH), copy constructors +20h but 0x5DFD0 or 14 functions of effectsmanager.cpp lost, an `int` local in the two channel accessors of 0x16C4B0 +20h. Reference accessors for casts,
   byte offset helpers, loop forms, declaration order, constants written as `/ 255.0f * 8.0f` (folded before numbering): nothing. No helper form was found that helps an open
   function and keeps all MATCHes.
7. **Two windows that overlap prove little.** The good shifts of 0x5CA10 (220h-280h) and 0x131F60 (1A0h-260h) overlap, but two unrelated windows of that width in 400h do so
   about one time in four. Compare the decisions, not the counts.
8. The match-only `* one` of 0x5AC20 is not about the count: without it 79 at 16 shifts and with every other operator form.

## m43y: equal beginnings, hidden references, and symbol numbers from dead first values (2026-12-25)

From 0x123FD0 (23 -> 0), 0x11D460 (592 -> 0 in the harness, 6 in the link) and 0x11C7C0 (599 -> 71), all in src/vehicle/playercarphysics.cpp. The order of attack that
worked three times: first the open shapes, then the stack slots (`slotorder.py`), then the register webs (`regorder.py`), last the operand orders that hang on symbol numbers.
Do not steer by the score alone: a change behind a loop can turn the registers of the whole loop (0x11C7C0 577 -> 774), so compare block by block with the registers masked.

Stack slots
1. **Equal beginnings of two arms are joined after the slots are counted**, as equal tails are. `if (w & 1) { sc.x = ..; sc.y = ..; sc.z = -..; } else { sc.x = ..; ..}`: x and
   y count twice and leave no code (0x123FD0, 22 slot rows). Two stores in front of a branch whose arms go on with the same object = perhaps both arms write the whole object.
   The same for tails: `sumLat += fl` at the end of EACH arm (0x11D460 592 -> 579). Arms that hold an inlined by-value float parameter are not joined.
2. **Scope decides the count of an address-taken object**: every memory-form `__asm` block in its scope counts 2 (s1x). 0x11D460's `rot` and 0x11C7C0's `p` are declared at
   function scope, and `v` of 0x11C7C0 in a block that ends before the loop (its slot 0x20 holds nothing but `p`, 9 visible references, in front of a slot with 64).
   A slot with few visible references in front of a full one = such an object.
3. **The size decides who gets a slot first** (the list is sorted by size): a 13-byte `char name[13]` stands in front of all 16-byte vectors (0x11D460 200 -> 159).
4. A compare without a jump (`comiss sl, 0`, 0x11EAC4) = both arms of an `if` hold the same code. An inlined FUNCTION called in both arms gives other registers than the same
   code written out twice (19 rows).

Symbol numbers (operand order of products and sums; keys in t6x, m40x, m41x)
5. **A dead first value gives a variable its number and no code.** The first operand of a product is the one with the larger number. So read the wanted order off the game's
   products, write it as a chain (0x11C7C0: s < rx < co < rz, front.x < ss, cs < front.y; frl, frn, ff, g below s), and set each variable to 0 at that place: the forces before
   the loop (577 -> 435), `float rx = 0.0f; front.x = 0.0f;` between `s = trig.x` and `co = trig.y` (250 -> 103). `float g = 0.0f;` as the first statement of 0x11D460 is the same.
6. A variable with one definition and one use in a block is replaced by its expression before the operands are sorted. Two uses, two definitions or another block keep it.
7. A load through a pointer has a key of four values (its pointer's number mod 4). Such a load inside a chain of three factors decides more than its own row: in 0x11C7C0
   `frn * [+0xAB0] * h * 0.04` flipped the loop's registers with every edit elsewhere. **A product of its own takes the load out of the chain** (`grab = frn * radius;
   spin = spin - grab * h * 0.04f;`): the loop then stays the same whatever stands behind it. A load through a named reference has the reference's own number (0x11D460).
8. Four places of 0x11D460 were solved by residues: each small edit shifts the numbers behind it (a new named variable +1, a named value fewer -1, `probes[i]` for the named
   pointer +2, a loop indexed from the car +2). Note the shift of each edit at each place, then add up a set that is right everywhere, instead of searching.

Values and registers
9. **One division, two products**: for `a * g / m` and `b * g / m` VC makes 1 / m once but `(1 / m) * g` twice (0x11CCF2, 0x11CCF9); `inv * g * a` in the source shares it.
10. `x / y` negated: `d /= y; d = 0.0f - d;` keeps the division, `0.0f - x / y` becomes `x * (-1 / y)` and loses the last bit (0x11D1C5-0x11D1CC; difftest found it).
11. `g *= i < 2 ? pull : pull;` (match-only): an equal choice keeps the value a web of its own (0x11E0FC, 48 rows). `float lonF = slon * g;` for `slon *= g` turns the order of two
    reloads (0x11E215). `pt = up * h; at = pos; pt = at + pt;`: the order of evaluation of a two-step sum lets the force keep XMM1 (0x11E570).
12. A square in place (`movaps a,b; mulss a,a`) = the value stands in a CVec4 member and is read by value twice (0x124C3B, 0x1792F0, 0x117520).
13. The first row of a matrix copy through [ebx+disp] and the others through a register = the first row stored by itself, then the reference (0x11DD04).
14. In the link, a global that is a small object of its own is a register candidate and takes a live-range number, so reloads behind a call change places (0x11DBB4: 0x5A3759 is a
    member of g_netSession in the game). `reloadorder.py --hist` (harness) against `linktrace.py DIR reloadorder .. --hist` shows it.

Open in 0x11C7C0 (71; head, four-step loop and all slots are equal, 609 of 609 instructions): (a) `row2 * dz` is copied to XMM2 before `row0 * dx` is formed in XMM1; (b) w is loaded
(0x11D139) before `inertia * dt` (0x11D14F), which then takes XMM1, w XMM2 and row 1 XMM4; (c) the halves of the cross product at 0x11D11E: b first, ours a first; (d) the
velocity +0xB0 is loaded at 0x11D290, in front of the wheel's cross product. In (b) and (d) the right operand is evaluated first, as for parameters passed by value.

## m58x: choose the form by its forced score, and pins that hold loads back (2026-12-25)

Ten open functions sorted with a scan of all operand order decisions (`python tools/opsort.py TU SYM --scan --va 0x..`). Three went home: 0x1A7910 (39 -> 0), 0x131F60
(42 -> 0) and 0x1C8510 (11 -> 0), harness MATCHes that also match in the whole-program link. Sort result (score, decisions, best forced score): 0xEFF90 5, 21, 3; 0x1C340 23, 58,
14; no decision helps in 0xF59B0 (31), 0x1C8510 (11), 0x1BB6B0 (31), 0x195DD0 (147, 66 of 116 tried); 0x105BD0 (51) and 0xB0AC0 (32) have none. There something else is missing.

Reads of globals (0x1C8510 Set2DScissor)
0a. **`mov r2,r1` right in front of `cmp x,r2; cmovcc r1,x` = the source reads the same global a second time there** (`bottom = vp.Height; .. if (y1 <= vp.Height) bottom = y1;`).
   The second read is joined with the first one but stays a value of its own. A named copy, a reference, a helper's parameter or a cast never gave it (about 150 builds).
0b. **An asm label counts as a write to every global.** Behind `BLOCK_BORDER` (and any `__asm`) a second read of a global is a new load (`cmp ebp,[..]`), so the copy of 0a cannot
   appear in a form that has one. Same for the joined reads of members through a pointer.
0c. Values on the stack while callee-saved registers are free = there are more values than the source seems to have: here the viewport read again in every test, clamp and sum.
   The form at 11 had made the game's three slots with a memset zero, three escapes, a volatile read, equal arms and a border. All of it is gone in the MATCH, which is
   plain C++. **When a form needs several such tricks and one row stays open, go back to the plain form and vary which reads are named and which are repeated**
   (9 forms: 92 with one read per value, 26-28 with the reads repeated in the tests, 0 with `bottom, right, left, top` as the order of the edges).

Operand orders
1. **The form with the best score need not be the nearest one.** Scan several PLAIN forms (`--obj FORM.obj`) and take the one with the best FORCED score. 0x1A7910 stood at 39
   and no turn helped; a plain form with `g_frameTime` read at each use scored 109, and ONE turn gave 0.
2. A global has the key N * 20h with N from 20h on. A named value among the first 32 stands behind it in a product, from the 33rd name on (chunk C0h) in front. Ten or more
   names in front of `k` turned `k * g_frameTime` (9 names: 109; 10, 11, 14, 18, 24: 0).
3. What a new name costs the pointers behind it: loaded value or call result +1; `slow` and `push` together +2; `0.0f - f` -1; array index, helper argument, `f - 1.0f`,
   `speed + g`, `x * 2.0f` 0. Where loads compete with named components the sum must be 0 mod 4.

Memory order
4. **`CONV_STACK(p)` on a pointer parameter takes the parameter's address, so every load through `p` may alias a local that escapes**, and it stays behind that local's stores
   (0x131F60: `mov edx,[ebx+14h]` stood behind the four stores of `m = r`). Without the pin the load moves up as in the game. 117 files in src/ use the macro.
5. A function with more than 800h symbol numbers keeps its declared convention without a pin (0x131F60: 780h gives a register argument, 820h both on the stack). So an all-stack
   function with one caller had many symbols in the original.
6. Stores through `((T *)this)->m` do not alias the other members of `this`; through a named copy of the pointer they may (0x1A7910: axle 0 through `this`, axle 1 through its name).
7. A value read into a named local in front of the stores is defined before the splat and takes XMM0; written in place behind the splat it gets XMM1 (0x1A7910).

Frames
8. **A frame that differs by a tie in the slot order: compute it for every natural way of sharing the helpers' vectors, instead of looking for one more reference.** In 0x131F60 the
   scratch point and the direction are variables of the caller that all expansions share; of 19,200 ways exactly one gave the game's frame (29 s, no build). One more reference
   on a hoisted splat fitted too and was a false lead.
9. Equal arms on an arithmetic product are merged before slots are counted; only a call in two arms counts twice (0x131F60).

Leads
- 0xF59B0 (31): with the scale passed by reference (`Scale(CVec2 &v, const float &s) { v.x *= s; v.y *= s; }`, `Scale(size, where->z)`) `where->z` is read twice as in the game; the form
  scores 69, and 15 with ONE turn (x's product: z in front of size.x, y's stays). The 15 left are the two register pairs of strips 1 and 2 (t8x's and m47x's key ties).
- 0xB0AC0 (32): the count has key 31, the names pointer 28; the game colours the pointer first. One more value REFERENCED in the block of the list store (N 3 -> 4: 39 against 40)
  or two fewer in the call's block turns it. Equal arms on constants, variables and the store are folded before the count, on strncpy they leave their test (102-209).
- 0x1C340 (23): every plain `g = 0` in front of the first test gives 170; a volatile guard read 43 with the game's whole first loop.

## m57x: a loop body as an inlined function, and distances between pointer numbers (2026-12-25)

0x48C00 (85 -> 0, plain C++) and what is known about 0x5CA10 (60) and 0x5B670 (239). Table, forms and numbers: docs/research/batches/m57x.md.

1. **One variable for every random draw.** `ra = (RandReal() - 0.5f) * range; rb = ..`: the x87 steps of the first value may move behind the second draw, a helper's own local does
   not stop that. `f = RandReal(); ra = (f - 0.5f) * range; f = RandReal(); rb = ..` does: the second draw ASSIGNS the variable the first value was made from (0x48C00 rows 142/144).
2. **Reload order across a jump.** Two reloads exchanged at a loop's end whose live-range numbers are neighbours: numbers follow the symbol numbers, freed ones come back last in, first
   out. The value that lives over the jump must then be numbered BEHIND the pointer of the first inlined operator, so it is a local of an INLINED FUNCTION: make the loop body a
   `static __forceinline` function (0x48C00 485/486, `BoostFlameEdgeRow`).
3. "Better with 24 unused locals" was TWO missing names there (m53x's warning confirmed): 0, 1 and one shared name 191, 2, 3, 11, 15, 16 names 0, 5 and 13 names 19, 18 names 2.
4. **Loop pointers: compare distances, not numbers.** The strength reducer makes one item per address, in a fixed order; an item takes 1 number plus 2 or 3 per use, the item of a struct
   copy 6 (read from traces of 0x5CA10, not from the compiler's code). The mod-4 distances between the pointers therefore say how many uses (3 each) or copies (6 each) lie between them, whatever stands in front of the loop. In 0x5CA10 the
   distances c0.y > uv1.x > c2.y > c0.x are (1, 2, 3) with the points used directly, (3, 2, 3) with one dot product in place, (0, 0, 0) through a reference to c[2] or a
   DotProduct(const CVec2 &, const CVec2 &) helper; the game needs (2, 2, 2). A uniform shift is free: `float dt = t1 - t0` in the first cut -1, in the second or third +1.
5. **Read a constant's bits before writing it.** 2.0833335f, 33.333332f and 2.0408163f are the reciprocals of the f32 values 0.48f, 0.51f - 0.48f and 1.0f - 0.51f (1 / 0.48 is
   2.0833333, 1 / 0.03f is 33.333336), 2.5600002f and 0.390625f come from 1.6f * 1.6f: the original divides by differences of named stops. The compiler folds that first: same code.
6. A file's `static const float` values stand together in .rdata in source order, also those the code reads from the literal pool (0.48f: object 0x389DCC, read at 0x3B19E4): 0x389D90 .. 0x389DE8 looks like hud/stylisedtext2d's list (0.4, 0.5,
   -0.2, 0.036, 0.1, 0.5, 0.5, 0.625, 0.8, 1.0, -0.175, -0.175, 0, 0, 0.5, 0.48, 0.51, 1.6, 1.5, 0.5, 0.25, -0.5, 2.0). Useful for names and for the data layout.
7. (Lead, not a match yet.) Several loads of one member, the LAST component's first, may be the arguments of ONE call, evaluated from right to left: a value used twice is read when its
   argument is evaluated, a value used once at its use (0x5B670, 0x5BB08: t for ang.w is read in front of uv's stores, then again for x, y, z; as arguments ours reads it once, 274).

## m63x: the callee's shape decides the caller's registers (member, by-value result), and operand keys of references (2026-12-25)

0xF59B0 (31 -> 0), 0xBCBA0 (6 -> 0) and 0x1A3470 (52 -> 0), all plain C++, seven pins gone; 0xBDD90 stays 0 without its equal arms. Batch report: docs/research/batches/m63x.md.

1. **A free function whose second parameter is an object is a member.** The register arguments of a call are set up from the last parameter to the first, `this` last. A value that is
   copied into a register AFTER another argument register has been written cannot live in that other register. RunLink 0x1A6070 as `RunLink(link, node, ..)`: node goes to EDI first, link
   to EBX last, so the caller's `point` (the link) can take only EBX; it then makes EBX cost 100 * its saving for all its neighbours (t2x's rule 5), `point * 4` takes EDI and node, which
   is dead behind the call and should sit in EDI, is pushed to EBX: 52 rows in the caller, and 12 batches of forms for the loop changed nothing. As `node->RunLink(link, ..)` link is set
   up first, node can take only EDI, and the whole loop is the game's. The callee was a MATCH in both forms: a callee's score does not check its parameter order. Sign inside the
   callee: `[link + node + disp]` for a byte array member needs the member form too (free (node, link) gives `[node + link]`, 4 rows; esc565's FlushLink is the same case). Tool:
   `python tools/regorder.py 0xVA --cls gpr --costs` names the neighbour that makes a register dear ("neighbour 20 saving 8 can take ebx").
2. **`x = hi` in the else arm, not in front of the `if`.** `int end; if (next) end = Min(..); else end = hi;` reads hi in both arms: hi's reload covers the head of the loop and stands on
   both ways in (in front of the entry test and in the latch). `int end = hi; if (next) ..` reads it once in the head: saving 0, and a PIECE of a split value has no exception for a
   wished register (0x107896CC tests the flag), so it is dropped and the compare reads memory. The right form scored WORSE (73 against 52) until rule 1's cause was gone (m58x's rule).
3. **A function that returns its `out` pointer is a function that returns the struct.** `CVec2 *F(w, CVec2 *out, i)` and `CVec2 S::F(i)` have the same code and the same registers (this ECX,
   hidden pointer EAX, i EDX), but the caller's `lea eax,[slot]` belongs to the call in the second form: it has no second successor, so `push 0` in front of the colour's lea falls into place
   (0xBCBA0, open since m42x). The call must stand INSIDE the outer call's argument list (`&(const CVec2 &)w->F(i)`); named, or through an inlined wrapper, it is evaluated in front of
   the pushes (46). The outer call itself goes into a `static __forceinline` helper without aligned objects, else i is passed on the stack (28).
4. **Two arms that differ in one load: write the whole expression in both.** `if (state == 3 || state == 4) y = (float)(index - m_prevPos) * step + baseY; else y = (float)(index - m_pos) * step
   + baseY;` replaces a position local plus equal arms plus `* one` in 0xBDD90: the compiler joins the arms behind the load, but the counts are those of two expressions.
5. **Operand keys of loads** (greater key loaded first, the smaller one becomes the memory operand; products are flattened first): a direct variable v#n: n << 5; a load through a compiler
   temporary t#n: (n mod 4) << 14 | 8; a load through a NAMED pointer or reference that is used twice or more: (n mod 8) << 13 | 8; constants 0. So two like statements with different operand
   orders (0xF59B0: x reads `where->z` first, y reads `size.y` first) = one inline helper per statement that takes the shared value by `const float &` and reads it twice: each expansion's
   reference has its own number. A reference read once, or one reference for both, becomes a common temporary: same order for both (about 25 forms, 69 rows).
6. **A value written again in the next strip** (`float left2 = -size.x;`, a common subexpression, no code) is a value of its own for the colouring; one shared variable keeps the first
   strip's register (0xF59B0: 15 rows).
7. **A pointer parameter that lives in EBX needs no CONV_STACK when the caller is aligned**: LTCG passes it on the stack by itself (`mov ebx,[ebp+8]`: 0xF59B0, 0xBCBA0). Each pin adds a symbol and
   shifts every number behind it, so "right home without the pin" is a test of the form.
8. 0xF2010 (6) is still open: eight plain loop styles that are not unrolled give the same 65 instructions, `push esi` behind both `xor`s; `for` / `while` with a constant bound are always unrolled.

## m64x: by-value setters, and the order in which a global's components get their numbers (2026-12-25)

0xFA840 (88 -> 0, plain C++, also in a whole-program relink) after about 110 forms of earlier rounds that only moved the same stores around. 0x5B670 and 0x5CA10 stay open. Batch report:
docs/research/batches/m64x.md.

1. **`q.Set(x, y)` is not `q.x = x; q.y = y`.** A component that is stored and read again (`q[4].y = q[0].y; .. q[4].y - q[0].y`) is a value of the memory place: one definition by a move (2), the
   subtraction (4), the store of its result (2); the store into `q[4].y` itself does not count: saving 8. The by-value parameter of an inline setter is a variable of its own and its store
   counts: 10. In 0xFA840 that lifts q[4].y over q[1].y (key 170 against 136), and because Set evaluates y in front of x the equal keys then come in the game's order. Sign in the game: a
   copy `movaps r2,r1; movss [q.y],r2` whose register comes BEFORE that of a value loaded later, y handled in front of x.
2. **A global's components get their symbol numbers in the order in which the code names them.** `g_2dCorners[i]` or `((CVec4 *)g_2dCorners)[i]` written directly takes a number among the
   function's first names; through a pointer or reference local (`CVec4 *cols = ..; cols[0] = c2;`) only when the optimiser folds the pointer, behind all others. Six colours written directly moved
   q[0].y from component 3Ch to 1AEh, and with it the operand order of one sum (named component against global component: the greater number * 20h first). So "pointer local or array expression" is a
   real difference in the 2D code, far away from the statement that shows it.
3. **Order of work that found it (13 builds).** (a) `tools/schedorder.py`: the rows are exchanged only because two values share a register, so it is a colouring question. (b) `tools/regorder.py --cls
   xmm` on three or four plain forms: compare the ORDER of the values with the game's registers (XMM1, 2, 3 .. in the order they are given out), not the score: the right form scored 118, the old one 88.
   (c) `tools/opsort.py --scan --obj` on that form: one turned sum gave 17. (d) The numbers of its two operands say what has to be named earlier or later.
4. **What counts for a key** (traces of 0x5B670, tools/regorder.py's rule 3 made exact): N of a block is the number of values REFERENCED in it; values that only live through do not count. A definition by a
   load tuple adds nothing, a definition by a move into a named variable adds 2: `static float Ease(float t) { return t * 2.0f - t * t; }` gives t a saving of 8 in every spelling of the body (14 toy forms), and
   by reference t is read twice. The game's 0x5B670 has a t with one load, three uses and a saving of 6: its source form is still unknown.
5. VC 7.1 always factors `a * 0.5f + b * 0.5f` to `(a + b) * 0.5f`; the four products stay only if each is stored first (`c.x *= 0.5f; ..`). It never distributes `t * (2 - t)`, and `r.x *= 1.0f / s`
   becomes a division.
6. 0x5CA10: the plain dot products (`MaxF(c[0].x * axis.x + c[0].y * axis.y, 0.0f)`) score 61 with the same pointer classes as the 60 form, and the tail's copies through a by-reference, pointer or
   index helper have the same item (6 numbers). So with everything one lower in front of the loop (`float dt = t1 - t0` in the first cut) exactly this is missing: one number more between the pointers
   of uv[0].y and uv[1].x, one fewer between c[2].y and c[0].x.

## n1x: product temporaries all or nothing, and dead assembler in a callee as a memory write (2026-12-26)

0x156AB0 (`CSkinData::Skin`) 45 -> MATCH in one build, plain C++. 0x16D420 (`AIAddSweptBox`) 259 -> 12, and 0 once three walks in `src/ai/aiplanner.cpp` lose their dead assembler (merge item of batch n1x).

1. **By-value product temporaries (m61x) are all or nothing over the like sums of a function.** 0x156AB0 adds `row * w` to four rows inside a loop and `row * rest` to the same four behind it. With
   `static __forceinline __m128 ScaleRow(__m128 v, float s)` for `CVec4 operator*(float)`, old row first in every sum: both places 0, the loop only 167, behind the loop only 109, neither 109. About 5,000
   earlier forms kept `operator*` or changed one place at a time. `tools/regorder.py` on the 109 form says why: the rows' pieces that leave the loop (key 312) are coloured before the splats behind it (304), so
   row 2 takes XMM1, which the game keeps for a splat. The turned order (240 against 232) was predicted from the counts before the build; the finished form was scored, not traced.
2. **Trace the form whose operands are the game's, not the form with the best score.** The 45 form had two of the four sums turned round, which hid the colouring; the 109 form had the game's operand order
   everywhere and one wrong register choice (row 2); the other turned registers followed from it.
3. **Dead assembler in a MATCHING callee (`CONV_EXPOSE`, `LOOP_UNROTATED`) makes it a memory writer for LTCG**, as a volatile access does (m54x). 0x1742F0 with its node exposed in the walk has the summary
   byte 60h, without 6Ah (reader). In its caller 0x16D420 every earlier load through a pointer then has an edge to the call and a higher priority, and two loads at 0x16E173..0x16E181 change places. Sign: two
   independent loads in the wrong order in front of a direct call whose callee scores 0 but holds dead assembler. A 0 in the callee's own harness does not show it.
4. **A top-tested walk whose test holds an inner loop is `while (helper(id, node))`** with an inlined bool helper that holds that loop: VC leaves it unrotated without a pin (0x1742F0 twice, 0x175390, 0x175190,
   three walks of 0x16D420). The node walk at the start of 0x16D420, whose test is a plain flag, still needs `LOOP_UNROTATED` (248-308 without).
5. **Loops on the bound itself.** `for (; lo <= hi; lo++)` written out in both arms (240 -> 163): a helper's parameter or a second index is a second value, coloured later, and lo / hi take each other's register.
6. **One variable for the like term of two sums.** `A = acc + t0 - m; ..; B = acc + t0 - m;` with t0 assigned again, not t0 and t1: both sums get the game's operand order (163 -> 39).
7. **Count the vectors from the frame.** The game's slot order gives reference counts (15, 10, 7, 7, 6): five vectors at function scope for both halves, the forward vectors local to the inlined lane helpers
   (259 -> 218).
8. A `_ReadWriteBarrier` heading both arms of an `if` is joined above the compare and holds the `comiss` back at the jump (8 rows); one volatile first read gives the same reloads without it. MATCH-only form.
9. `cond ? a : b` with a condition already decided at that point makes no code, but the pointer becomes a coloured value and no longer takes a step of the scratch ring (0x16D744..0x16D764, 15 rows).
   MATCH-only form; a dozen natural forms of that walk score 15-163.
10. A reference local (`T *const &r = p;`) counts one symbol number: 0x16D420 without it 113.

## n6x: the home of a float literal, and which of two spilled variables a compare keeps in memory (2026-12-26)

0xEFF90 5 -> 1 (harness, plain C++; no whole-program link was run).

1. **The home of a float literal.** C2 keeps a list of values that already have a memory home (lookup 0x10710127; 0x10710224 makes a `__real@..`). When it folds the load of a NAMED const float
   (0x107CDE3A..0x107CDE8D) and the value has no home yet, it registers the named object (0x108114E0), and every later use of the value reads that object. Sign: literals read from outside the pool
   0x3B1684..0x3B2354 (68.0 at 0x398DE0, 0.9 at 0x3A69C0, 320.0 at 0x396EB0, 2.5 at 0x3A2D50). The literal then has the named object's early symbol, which moves constant loads. Lever: ONE file-level
   `static const float` for the value, used at every place in the file. In 0xEFF90 one or two more such names change nothing, three or more score 9-14.
2. **A list element read again** (`((T *)w->m_lists[2][i])->size.x`) instead of through the named pointer moves the numbers of all later address temporaries: size.x +2Ch, pos.y +1Ch, a helper parameter
   `T *const &s` +9. A sum `base + offset` turns when the base's t#N crosses a multiple of 4. Two SIB rows of 0xEFF90.
3. **Parts of a global are symbols of their own.** Colours indexed from one object made extra g symbols and another chunk order; read as named objects the constants are reloaded in the game's order.
4. **A compare of two variables that both live in memory.** The one whose range is dropped to memory first becomes the memory operand, the other is loaded into a scratch register
   (traced in 0xEFF90 only, `build/agent_n6x/tw.py`; the last row there, `mov edx,[keep]; cmp [i],edx`, is not reached: about 100 forms leave keep first).
5. An object that is undefined in the harness link does not escape: g_feColourHighlight, undefined in the driver, was loaded once instead of after every store (73 against 1).

## n5x: a vector's components get early numbers when the function names them itself, late ones through inlined functions (2026-12-26)

0x4B4D0 (`DrawBoostGlow`, src/render/hudboostbar.cpp) 153 -> 0 in the harness, plain C++, 30 many-forms links. The steps in the order they were found, with the score that each left.

1. **Who names a component decides its number, and the number the operand order.** The operands of a sum or product go by key, larger first ("m53x", "m64x"): a component v#N has N * 20h, a load through a
   pointer v#N (N mod 8) * 2000h + 8. A component of a local vector that the function's own text names (`pip.x`) is numbered in the first pass, with the locals (#12b in 0x4B4D0). A component that only inlined
   functions or operators touch (`AddX(pip, step)`, `ScaleBy(pip, scale)`, `*cp = p + pip`) is numbered when those are expanded, behind everything else (#216 and up). `pip.x + spr->pos.x` loads
   spr first in the first case and pip.x first in the second. ONE direct `pip.x` anywhere in the function is enough for the early number, so all uses have to go through functions together
   (50 -> 41, and all 549 instructions stood). Sign: an `opsort.py --scan` in which a component wants a number 200h or more higher = the source has a setter, an accessor or an operator there.
2. **Two products that look like one.** `B * 0.5f` is shared, but products of it stay apart when each pair is scaled in place behind its own constructor (`CVec2 pip(A * 0.5f + 12.0f, B * 0.5f); ScaleBy(pip,
   scale); CVec2 h(A * 0.5f, B * 0.5f); h.x *= scale.x; ..`): the game's two `halfH * scale.y`. A vector for the half costs two more values in that block, and with N = 17 for 15 the key of a value of
   weight 8 passes another one's 128 (153 -> 89 -> 50).
3. **Two statements for an operand order that will not turn.** `col.w = spr->colour.w; col.w *= msg->m_24;` loads the sprite's alpha first; as one product (two loads through temporaries, equal keys) no
   order of the factors does.
4. **Reloads behind a loop follow the numbers of the values.** A pointer used on both sides of a loop keeps its early number; looked up again behind the loop (`const CVec2 *last = &g_2dCorners[2 * n - 1];` in
   front of the `if`) it is a new value with a later number, and `mov ecx,[last]` / `mov edi,[spr]` change places (6 -> 0).
5. One symbol more or less still turns the first product of the function (its pointer temporary is #198, 0 mod 8): `CVec2 at; at = pip + spr->pos;` 0, `CVec2 at = pip + spr->pos;` 11. The many-forms link and
   the function in its own place agreed here only with the same declarations.

## p1x: the EA SDK's last function; native objects compared byte by byte (2026-12-26)

0x213280 TagFieldSetRaw 212 -> MATCH, plain C (no /GL): src/eaonline is 433 / 433. Evidence in batches/p1x.md.
1. **Block order decides whether two equal tails are joined.** C2 joins them late, after register allocation (C2.Dll 0x1075C99B), and only where that costs no extra jump. When the game keeps two equal tails
   apart with another arm between them, write the search as ONE `for (;;)` with its ends in source order, each left by `break`: 94; `while (*p) {..}` with the end of the record behind the loop: joined, 386.
2. **A datum that one file reads and nobody writes is a file-level `static`.** Of a public one a pass (0x1077C08E) makes one early load in front of several uses: 94 -> 0. Neither change is enough alone.
3. EA's objects are native code and can be compared without address masking: build/agent_p1x/rawcmp.py checks every byte outside the relocation fields, where each relocation points (one symbol = one game
   address) and the data. It sees a wrong constant such as 0x100000, which looks like an address to the harness. Whole folder: 450 functions, 0 code bytes differ.
4. The buddy functions' names were guesses that say something else ("Block" sends a friend request, "Invite" removes a friend); the game's own texts settle the meanings (table in batches/p1x.md M5).

## o3x: an aligned entry whose aligned caller left no code; constant flag arguments keep a loop rolled (2026-12-26)

0xF2010 InitFeGlyphUvs 6 -> MATCH, also in a relink. Evidence in batches/o3x.md; tools in build/agent_o3x/.
1. **A callee-saved push at the entry although the register is used only in a loop**, in a function without `and esp` whose first block touches no callee-saved register, = an ALIGNED ENTRY (R7b in
   ltcg-conventions.md) whose 8-aligned local left no code. If its only caller has a plain frame, a second, aligned caller is needed. The alignment pass runs on the call graph AS WRITTEN, before inlining,
   so a call that VC drops counts: `static __forceinline void F(bool b) { if (b) Callee(); }` called with false. The dead local alone: harness 0, whole-program link 49.
   This is a **matching device**: the mechanism is proven for our link; that the original had a second reference is an inference.
2. Keep the callee's weight at 2 (no CVec2 parameter helpers inside it), else, by alignpass.py's model, its real callers become aligned entries as well and start to pad.
3. A plain `for` over a small constant count stays rolled when the inlined body tests a constant flags argument (`if (f & 1) ..`, `f & 1 ? a : b`): 447 -> 63 instructions. `if (f)` and `if (f == 0) .. else ..` do not.

## o2x: a pin in a matched callee keeps its caller open (2026-12-26)

0x1AB820 GatherWalls 183 -> MATCH, plain C++, also in a relink. Evidence in batches/o2x.md; build/agent_o2x/o2.py scores many forms of a MEMBER function in one harness link.
1. **A CONV_STACK on a POINTER parameter of a matched callee makes that argument's objects escape in every caller.** Look for one before trying source orders when, in the caller, stores to locals stand on the
   wrong side of a load through a pointer, or address-taken locals have wrong slots or registers. Drop the pin in a scratch copy and score callee and caller together: 0x1AB650 matches without it, and 0x1AB820 went
   62 -> 24 by that alone. **Refutations measured with such a pin in place do not hold without it** ("b - a first" had been refuted with 208 and is part of the match).
2. Two expansions of one inline helper whose vector locals land in EXCHANGED slots in the second expansion: the locals belong to the caller, one set for both (24 -> 16).
3. The order of the scratch registers in `p->track->nodes[i]` tells the type of i: with an int the track pointer is loaded first, then i * 5; with an unsigned short i * 5 is formed first (183 -> 154).
4. Compare operands exchanged between two expansions of the same test: the test was written twice, not once in the helper (150 -> 62, together with a separate look-up in the loop's arm).
5. opsort.py --scan and scratchorder.py see nothing for a function with an UNNAMED LOCAL STRUCT (its constructor's name contains the function's and is compiled first): name the struct in the scratch copy.

## n14x: struct or two vectors, symbol numbers solved without a link, and the address chains (2026-12-26)

0x5B670 PromptDrawB 222 -> MATCH, plain C++, also in a relink. Evidence in batches/n14x.md; tools in build/agent_n14x/.
1. **Whether two like vectors are one struct or two objects can be read from the slot order**: slots are sorted by references * 1000 / size, and an asm block with a memory operand counts 2 for EACH
   address-escaped object in scope, so two vectors get a higher density than the struct of both. Run the slot model with structs split and joined before building any form (7 of 30 slots -> 30 of 30).
2. `const float &t; float r = t; r *= 2.0f; r -= t * t;` : the copy costs the allocator nothing, which lowers t's key (768 -> 576). `t * 2 - t * t` by reference loads t twice.
3. A vector of quotients that the game builds in place and keeps in memory: start values in the constructor, then one lane after the other.
4. **Symbol numbers can be solved without a link**: measure the shift of each neutral change once per operand order (compile only); the shifts add up; compute the combinations that satisfy every order,
   check a few, link once (13 orders, 35 -> 4 at the first link).
5. Two constants reloaded side by side at a loop entry in the wrong order: "n15x" 1, found independently; the NUMBER of file-scope names counts, and the compile-only build shows it.
6. **The address chains.** Immediate constants and addresses of globals get provisional live ranges in a table of 64 chains: a constant in (value & 3Fh), a global's address in (its index among the program's symbols
   & 3Fh). Those without a register give their numbers back in chain order, and the function's first variables take them. So one global symbol more or less ANYWHERE can exchange a pair of loads
   (0x5C380: 22 of 64 indices of g_2dScratch are right). A place in a global stands in the chain of the GLOBAL: names that are places in one object in the game must not be objects of their own
   (0x5F4A0, 0x5F0A0, 0x5FD30: the set-ups and rules objects in g_game). build/agent_n14x/hz.py prints the table.
7. `[esi+4]` against `[ebx+0Ch]` for the same field tells a reference parameter (operator *=) from direct access through the object's pointer.

## n15x: named constants fill the globals' chunk; look at the third value (2026-12-26)

0x11D460 6 -> 0 in the whole-program link, 0xB0AC0 32 -> MATCH (harness and link), plain C++. 0xF2010 (6) open. Evidence in batches/n15x.md; it answers the open question about 0x11D460 in m61x, n4x, n10x.
1. **A pair of reloads "constant against local" exchanged only in the link: count the globals and constants the function names.** Reloads at one place stand in ascending order of live-range numbers, and the
   split pieces take freed numbers, the highest first, in the order of the SYMBOL numbers. Symbol numbers come in chunks of 32 (m41x); the globals a function names and its first literals share 20h..3Fh, every
   later literal is numbered behind all locals. A constant with file scope (`static const float k..`, `extern const`, class static) takes a number in the chunk, a local `const` or a literal does not. In
   0x11D460 enough names push 0.0f out of the chunk, as in the game: 14 or 15 names turn the pair, 17 or more give 0. Test: 14 dead reads of extern globals in front of the first literal.
   So the original very probably had a list of named tuning constants there.
2. VC gives up a live range with fewer than two uses and no saving at the start of a register round and frees its number, which the next split piece takes. An opaque stand-in that makes a static reload can so
   turn a pair elsewhere and hide a real difference (0x11D460 was 0 in the harness for that reason).
3. **Two values in each other's registers: look at the THIRD value coloured before them.** In 0xB0AC0 that is `this`: three request arms that each test their own result and write the same tail raise its key
   above count's; the equal tails are merged after the registers are given out and leave no code. `i = 0` stands in front of `count = 0`.
4. An inlined `switch` with equal arms leaves no code but adds blocks and lowers the key of values that pass through; an `if` with equal arms leaves its test.
5. 0xF2010: n10x's class `G` forms save two registers, so they are no lead; vanishing inner loops, `__assume`, barriers and late-folded guards keep our order.

## n13x: the shape of the flow graph decides which operand stays in memory; one data object (2026-12-26)

0xEFF90 1 -> MATCH, 0x1C340 23 -> MATCH, plain C++, both also in a relink. Evidence in batches/n13x.md.
1. **`cmp [a],reg(b)` against `cmp reg(a),[b]` with both variables spilled**: an operand with a reload in front of it in the SAME block keeps a register piece; one without, and dead behind the compare,
   becomes a memory operand at once, and the other one is loaded. So the left operand must have no reload in the compare's own block. In 0xEFF90 the early `return` of an inlined helper in front of the
   compare put the reload there; as a nested `if`, together with `i != keep`, 0. 330 spellings of the compare itself could not do it. Try both forms of every early return in the inlined helpers.
2. N in the key of a value = the values REFERENCED in the block, constants included (regorder.py's text says "alive in the block").
3. **A function that fills a table and counts in it** (0x1C340): flags, arrays and counts are places in one data object (161 as four globals); no helpers; the arrays cleared by plain `for` loops, which
   give memset's code with other symbol numbers; nested `if`s instead of `continue`.
4. **When a writer names a global as a place in a bigger object, every function that reads that global before and after a call into the writer must name it the same way.** Else LTCG keeps the old value over the
   call: 0x61FC0 lost its match in the relink and would show the wrong number. No harness shows it.
5. 0x44CFC8..0x44D240 (0x278 bytes, `gCalculatedData` in the PS2 map) is one object in the game; about 24 of its parts are still globals of their own (list in batches/n13x.md).

## n8x: a large gap solved from the game's stack order, without a link (2026-12-26)

0x4A740 BoostFlameDrawA 329 -> MATCH, plain C++, also in a relink. 0xB0AC0 (32) open. Evidence in batches/n8x.md.
1. **Method.** Run the game's stack order backwards (frame slot order = reference count, "w6a") into a list of objects; write the function from that list; check slots, operand orders and register keys
   in a stand-alone compile with the trace hooks of tools/c2dbg.py (build/agent_n8x/pc.py: one function in its own file; pc2.py: inside its source file). 1 s and a few MB per form, no `/GL`, no
   link. 0x4A740 went to 8 at its first link and to 0 at the second. Not covered: prologue push order, argument passing, anything that depends on the callers.
2. Where a constant is stored decides which vector is spilled: constants written right behind each corner stay alive beside the vectors, constants written after all corners do not.
3. If the game takes a component first although the other factor is named earlier in the function, that component is read only through an inlined function (SinOf / CosOf, 0x4AC44).
4. One local variable or reference more or less moves the number of every later reference parameter; the order of its loads depends on that number mod 8 (0x4A812, 0x4A839).
5. A one-case `switch` on a call's result gives `dec eax; jne`; `cmp eax,1; jne` is an `if` (0xB0C41). A struct filled in place and handed to an inlined function adds values to the block.
6. 0xB0AC0: loop index and board index are ordinary values (kept in memory they turn the registers but score 83 to 129). Open lead: `count` is still alive when 0xB0C35 sets EDI, so it cannot have it.

## n10x: where the save of a callee-saved register stands (2026-12-26)

No match (0xEFF90 1, 0x1C340 23, 0xF2010 6, 0x11D460 6 in the link). Evidence, traces and refuted forms in batches/n10x.md. Extends m50x F.
1. **C2's shrink-wrapping pass (0x107952EF, image base 0x10700000) gives every save to a BLOCK**: the first block that names the register while its predecessors do not. In front of a loop it makes a
   new EMPTY landing block, so a register used only inside the loop is saved there, behind everything of the block before the loop. A save in block 1 goes right behind `sub esp`.
2. The game has such a save earlier (0xF2010 `xor; push esi; xor`) = its save fell into block 1. That needs an instruction in block 1 that names a callee-saved register and leaves no code, a loop with
   more than one entry (no landing block), or an aligned / EBP frame. Another order of statements cannot do it. The construct for 0xF2010 is not found.
3. An unused or dead parameter leaves no trace in the callee, not even the place of a push (12 forms).
4. Copies of one function at different places in one file are a free test of the symbol pad: do it before blaming the symbol count (0xEFF90, 0x1C340, 0x11D460: the pad plays no part in any of them).
5. 0xEFF90: with everything else in place VC leaves the SECOND operand of `!=` in memory, the game the first; about 330 spellings. The matched functions with the game's form are 0xD0D80 (+0x4E3),
   0xCC440 (+0x60F) and 0x8BFF0.

## n9x: symbol numbers as inequalities, accessors as numbers, and an address fold that follows from the registers (2026-12-26)

0x195DD0 (`DetectNormalNearMiss`, src/score/score.cpp) 147 -> 0 in the harness, plain C++; 0x1BB6B0 and 0x5F0A0 unchanged, their causes narrowed down (3, 4).

1. **A vector function without calls can be solved without a link.** `build/agent_n9x/cc.py` compiles up to 96 forms of a function in namespaces with `cl /c` and no /GL, reads the code from the COFF file and
   scores it like the harness (control 148 against 147; the one extra row is the parameter's register). `ct.py`, `tr1.py` and `sc.py` run the traces of opsort.py, regorder.py / slotorder.py and
   scratchorder.py in the compiler itself, 1 to 2 s each. A load order of two equal-latency loads can still differ in the harness: 2 rows, settled there by declaring `hi` before `lo`.
2. **Solve for the numbers, then find the calls that give them.** The key of a product a * b of two components is N(a) + 2 N(b) + 1.5 (mod 2048, a the larger number), and in a sum the product with the larger key
   goes first. Every sum of the game is so one inequality (derived for 0x195DD0: cy + 2 B.x >= 2046.5, d.x <= 682 < w.x). A number of dead `float z = 0.0f;` in front (120 to 127 there, by form) shows how
   far the numbers must move; the shift then came from the class's own style: `X()` / `Y()` in every operator, in the dot product and in the transform, `GetLength()` through `GetSquaredLength()`, that through
   a dot product member, matrix rows and box corners through getters. Found by random combinations: in 176 wide ones the three nearest (16 to 20) all had the operators' accessors and the chained length; of 176
   more with those fixed, 13 were exact. No dead symbol is left. Which accessors the original had is not known: several sets match.
   Equal tails of arms are written out in each arm (the compiler joins them after the registers are given out; a hand-written `goto` gives every value of the arms another key), and one variable with the same role
   (`centre` of either car, `w` of the four edges) is one object: that alone gives the game's frame and slots.
3. **`mov r,[a+b+K]; test; lea p,[a+b]` is `lea p,[a+b]; mov r,[p+K]` after the registers are known.** The fold happens whenever r is neither a's nor b's register, so it is not a form of the source: a loop that
   lacks it has a scratch register of the ring (scratchorder.py) in the wrong place. 0x1BB6B0: the game's ring has moved one step (EAX) before the first loop, ours has not; about 1,900 forms (tests, rows, scopes,
   inlined report helpers; some repeated) do not make that step. A statement `p0 = (char *)m_game + a; if (*(int *)(p0 + 4)) ..` in front does, and gives the shapes of both loop heads. All of this in the plain compile only.
4. **A load that ought to be hoisted out of an inner loop and is not: a counter in that loop is a memory object.** 0x5F0A0: with the car compared first the slot car's low half moves in front of the loop into a
   stack slot; with `uses` exposed the plain compile keeps `cmp r,[request+slot*8+80h]` in the loop, increments `uses` in memory and gives `i` its home [esp+20h], all as in the game. Under /GL the same
   `CONV_EXPOSE(uses)` does not stop the hoisting (113 to 119 against 59; with colour, best, bestUses and i exposed too 78, 257 instructions as in the game). That a real escape would is a guess. Wrong, see "n12x": nothing is exposed there; the load is moved out and then split back into the loop.

## n7x: number and register decisions read from a plain compile, reciprocals in two steps, and who reads a named constant (2026-12-26)

Both functions are in src/hud/stylisedtext2d.cpp: 0x5B670 PromptDrawB 239 -> 222, 0x5CA10 DrawGradientQuads 60 unchanged. Tools and logs: build/agent_n7x/ (clib.py, hx.py, rk.py, dist.py, notes.md).

1. **C2's operand and register decisions can be traced in a compile without /GL, also for functions with calls.** CL.Exe without /GL runs the same C2.Dll in its own process, so opsort.py's and regorder.py's
   break points work there: no Link.Exe, about 60 MB, 0.1 s per form compiled and compared, 0.6 s per trace. 68 old forms of 0x5CA10 traced both ways: the loop pointers' numbers have the same classes mod 4 in 60;
   the other 8 had recorded another number of decisions. The convention is cdecl there, so the entry, the calls and the general registers differ in every form: mask them.
   It is a filter, not a score: of nine ways to write one statement of 0x5B670 six came out close to the linked order (136, 165, 168, 172, 173, 222 differing rows compile-only: 233, 271, 272, 268, 280, 378 linked),
   the other three did not (143, 158, 165: 415, 461, 472). Link every finalist (63 copies in one harness build took seconds).
2. **A value that the loop uses and the game still keeps in memory may be two values.** 0x5B670 computes `inv = (1 / size.x / scale, 1 / size.y)` in front of its vertex loop and reads both parts from memory in it. As one
   expression, or as `inv.x = 1.0f / size.x; inv.x /= scale;`, inv.x is one web (colouring key 255) and takes XMM5 from the loop's 1.5f (251). With both reciprocals made first, by a helper, a constructor or a setter
   (`CVec2 inv = RecipU(size); inv.x /= scale;`), the quotient is a web of its own (key 50 to 112): inv stays in memory and 2.0f, 1.5f and 1.0f get the game's XMM6, XMM5 and XMM7.
   Look at this when a constant of a loop sits in the wrong register and a vector computed in front of the loop is in a register in ours only.
3. **Scale a loop's vector by component where the game goes on with the products in registers.** `d.x *= inv.x; d.y *= inv.y;` 233, `d *= inv` through an operator with a reference parameter 269: the operator's products are stored
   and read again. In front of the loop the operator is right (`offB *= size`, `c *= size`: 233 against 267 and 367 with the products written out).
4. **A file-level `static const float` is read from memory by the first function compiled that uses its value; the later functions of the file take the literal.** (Compile-only test with copies of 0x5CA10.) So the game's
   0.51f of 0x5CA10 comes from the object 0x389DD0 but its 0.48f from the pool, although an object with 0.48 stands at 0x389DCC. In a build with many copies of a function only the first one reads the object:
   give each copy a value of its own. 2.5f at 0x3A2D50 is no such object: 34 functions of many files read it.
5. **How many symbol numbers the strength reducer spends per loop pointer** (0x5CA10): the pointer itself 1, a use as a memory operand 3, a use in a struct copy 2, an address definition 2; the pointers come in the order
   of the use lists. Only one set of classes mod 4 gives every operand order of the game there (it stands above the function). Three distances between neighbours depend on the source; two forms leave only one of them wrong:
   the tail's second copy through a reference (`const CVec2 &q = c[1]; pts[1] = q;`), and a dot product in two statements (`r = a.x * b.x; r += a.y * b.y;`) with tex[0] copied member by member.
   Both keep c[2].y to c[1].x at 5 or 6 numbers; 4 or 8 are wanted. The components must be 1Eh to 4Eh higher at the same time (one band's cut statements written out: 405h / 3D4h). About 1,600 forms, none exact.

## n12x: values split at a full point, loads hoisted and put back, struct against 64-bit results, and return paths that leave no code (2026-12-26)

0x5F0A0 SetupSingleRace 59 -> MATCH (src/game/eventrecords.cpp), 0x1BB6B0 CLobbyClient::QueryPlayers 31 -> MATCH (src/cg1/online/lobbyclient.cpp), both plain C++ with the old pins gone. Tools: build/agent_n12x/
(fail.py = which values are split and why, ratup.py = the tuples at the start of register allocation, sq.py = ring picks of two forms side by side, mh.py / hl.py = many forms in one harness link / forms in place).

1. **When the compiler splits a value (C2.Dll 13.10.3077, base 0x10700000).** Values are coloured by key, high first. After every register it hands out it walks that value's range: at each instruction it counts the values
   that have a register and live there plus the instruction's own operands that have none yet (test 0x10782DC0). When that equals the class's registers (7 general ones) the point is FULL, and 0x107A88A0 splits EVERY value
   without a register that lives across it, all at once: stored where it is written, a memory operand in the loop, loaded again at the loop's exit. That holds even if a register then stays free in the loop. Afterwards a new round
   starts with new keys. So what matters in an inner loop is which value is the LAST to be coloured before the full point, not how many registers are free. 0x5F0A0's search: request, count, cars pointer, colours pointer and the
   opponent's slot have registers, the compare of one word of the id needs two more = 7; colour, uses, i, picks, stage, best, bestUses and k are split together.
2. **A load the game does not move out of an inner loop may have been moved and put back.** A split value that was loaded from memory is read from its ORIGINAL address again when the address registers live in the loop
   (`cmp edx,[ebx+edi*8+80h]`), and from a stack slot otherwise. n9x's rule 4 (a counter must be a memory object) is wrong: nothing is exposed in the game. An exposed counter stops the hoisting of indexed loads
   both in the plain compile and under /GL (traced: 0x1079AE6F, refused at 0x1073DE17), it is just not what happened here. Look for the value that took the register of the address instead.
3. **A function that returns an id: struct of two words or 64-bit integer?** The caller sees the difference: an 8-byte struct result is TWO named values, a 64-bit integer one temporary. Every value named in a block counts in the
   keys of all values of that block, so with `SCarId PickEventCar(..)` the loop index had key 92 against the slot's 84 and took its register; with `CgsID PickEventCar(..)` about 60. That one return type, plus the search comparing
   whole ids (the car first, then the colour), is the whole match. PickEventCar itself (0x5EC40) is the same code either way. Check this whenever a caller stores an EDX:EAX result and its registers are off.
   The id read through an inlined `CgsID &RequestCar(request, slot)` instead of `((CgsID *)request->m_cars)[slot]`: 110.
4. **A ring step without an instruction = a return path of its own.** `if (!m_game) { GetRequestStatus(); return; }`: the call loads the vtable into the next register of the EAX / ECX / EDX ring where the block stands; after the registers
   are given out the block equals the function's last one (same register by luck of the count) and the two are joined, so all that is left is `test; je <last block>`. Sign: the ring is one step off behind a test that jumps to the
   function's common end, and that end holds a call or a load. A copy that got another register stays in the code (0x1BB82F, EDX against EAX). It was this step that n9x looked for in 1,900 forms of rows and tests.
5. **`break` and a test of the result against `goto found`.** The ring runs through the blocks in the compiler's order. With `goto found` the "not found: call; return" block comes after the found loop, with `game = 0` / `break` / `if (!game) { call; return; }`
   in front of it, although the finished code puts it in the same place in both. 0x1BB6B0 in the plain compile: 74 against 18; linked 0. With the entry in a second variable (`if (entry && ..) { game = entry; break; }`) 55.
6. **Open: a tie on the symbol pad.** The order of the two reloads behind 0x5F0A0's search (uses, colour) follows the number of symbols in front of the file modulo 64: 0 at pads 14 to 36 of tools/padscan.py, 2 at the others and in the
   whole-program link. Same file, same kind of tie as 0x5F4A0 (0 at pads 1 to 14, 26 to 36, 55, 56) and 0x5FD30 (0 to 10, 46 to 49, 55 to 63). Five other forms (declaration order, where `uses` is declared, a slot variable) keep it. 0x1BB6B0 is 0 at all pads tried.

## n11x: 0 in the harness and wrong in the link with no guilty object, a float value's home in another file, and slot counts that show code written in both arms (2026-12-26)

0x16D420 AIAddSweptBox: 0 in the harness, 141 in the whole-program link -> 0 in both (the link with one line in trafficaudio.cpp; relink n11x_a: gained 1, lost 0). 0x4A470 BoostFlameSide3 106 -> MATCH.
Evidence in batches/n11x.md, tools in build/agent_n11x/.
1. **Wrong only in the link and no object is guilty: the inliner's thresholds.** Exchanging stand-ins for real bodies led nowhere: the score followed the AMOUNT of code (ai/aiavoidance + ai/aiplanner alone 4, 141 from the 94th object
   on; 8,000 synthetic loop functions do it as well, 128,000 data symbols or 8,000 empty functions do not). The thresholds fall with the size of the program (esc27), and this driver had no `/d2` line. First test for such a
   function: one harness build with `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"`. If it shows the link's score, keep the line and repair the source against it.
2. **A call whose result nobody uses leaves its code only where it is expanded.** The game computes a length at 0x16DEEE..0x16DF26 and drops it. With `float len2 = right.Length(); (void)len2;` the call stays a call at the
   game's thresholds and is then deleted as unused: 13 instructions missing. `static __forceinline float LengthV(const CVec4 &a) { return a.Length(); }` keeps them (141 -> 0). `right.Length();` 143, dividing by it or
   multiplying with it 141.
3. **The order of two neighbouring reloads can hang on a literal in another file** (0x16D7EE, 2 in the link only). A float value has one home in the program, given by the first function compiled that needs it in memory:
   a named constant or a literal `__real@..`. SoundCurveSetDefaults in trafficaudio.cpp wrote 500.0f, the game reads the named 0x3A2808 there. The literal is one symbol more in front, 0.015258789's component moved from
   #3f to #40, its live-range number changed and the reloads changed places. fl.py lists the game's readers of a value with the address each one uses, homes.py the function that gives a value its home in a link.
4. **A slot order that the final code's references contradict shows code written in both arms** (0x4A470 106 -> MATCH, plain C++). References are counted before equal tails are joined (s1x rule 2). The game's 4-byte slots
   are uScale, fade, len, x0; uScale and fade have four references each in the final code, and fade reaches its fourth first, so the sort would put fade in front. uScale must have been counted at least five times: one of
   its uses stood in both arms. `u = (x - xs) * uScale` at the end of each arm gives the slots and, with them, all registers. Method: list the game's slots with their references, sort them by s1x's rules, and ask
   at each disagreement which reference is missing (build/agent_n11x/gs.py prints game and ours side by side).
5. **Do this before any search over statement orders.** 29,480 forms with that use behind the join never had the registers. Solving w16a's keys for the block counts gave a true condition on them, but my reading of it
   (two values that are memory objects) was wrong: moving one use into the arms changes counts and savings of several blocks at once. Compile-only searches stay useful for the last step: 120 head orders in 2 s found the
   one with no wrong row (cc11.py, shp.py, tr11.py, lst11.py; about 2,000 forms of a 150-instruction function in 13 s and 100 MB; n9x's method).

## o4x: one game object, one object of ours: the event request; ties on symbol numbers in a relink (2026-12-26)

n16x and o4x: src/game/eventrecords.cpp and 28 names in 0x463AF0..0x463C68. Whole-program relink on ltcgfull_i29: 4,252 of 4,257, 0 lost.
1. **The front end's request is one object** (CEventRequest, 0x178 bytes): Reset 0x5E6C0 clears it to the last byte through one pointer. 21 definitions of its parts stood in src/ (g_gameMode, g_tourSetup, g_tourTrack,
   g_tourEvent, g_tourPairs, g_fe_463B70, g_flowMessage, ..). The harness masks addresses, so nothing showed it, but in a real link the flow states wrote the track and event of an online race into one object and SetupOnlineRace
   0x5FD30 read another; SLobbyRaceBlock (gamelobby.cpp) wrote 0xC0 bytes behind a 4-byte global. Find such parts by the range of the function that clears or copies the whole object, add the object to the table in
   tools/membername.py, run it with `--obj <name> --apply`: 61 files, of 34 TUs only one function changed.
2. **A place in a global counts with the global's symbol number** ("n14x" 6), so names that are places in one object belong in one object: with the set-ups, rules objects and the owner of eventrecords.cpp in g_game,
   0x5F0A0 and 0x5FD30 keep their order in the link. 0x5F4A0 (2) also needs the distance between g_game and the file's own strings: 11 to 25 (or 28, 29, 47, 48) symbols more than now. Every helper function in a file in front counts two there, so
   this is settled last, when no file in front changes any more (build/agent_o4x/strsim.py computes the good distances from a trace of the link, tr.py makes the trace, 21 s).
3. **A sum's operand order that follows a symbol number: put the filler between the two numbers that must differ.** 0x73CE0: `table + layer * 16` in a loop and behind it; the key of a temporary is N * 40h, of a variable N * 20h, both mod
   10000h. Dead calls at the top of the function moved both numbers and had room for one count only by luck; behind the inlined set-up they move the loop's temporary alone (opsort.py per form shows both numbers).
4. **A relink is not a full run by itself.** relink.py exported data that a full run does not export (a global without an extern declaration: g_musicCueVolume 0x3EC95C, which turned 0x1544C0 and 0x154800 to 6) and kept /EXPORT lines of names that no object has any
   more, each a symbol of its own. Both fixed in relink.py. Stand-in objects of the snapshot whose names nobody uses any more still have to be dropped by hand (build/agent_o4x/rl.py). A lost match in a relink: look at link.rsp first.

## o5x: what the profile works out (0x44CFC8, 0x278 bytes) is one object; what changes when 30 globals become members (2026-12-26)

g_calculatedData (include/profile/calculateddata.h) replaces g_carUnlocked and about 30 globals behind it, in 44 files, for every compiler. Whole tree in the harness: 4,252 of 4,254. Relink with o4x's files on
ltcgfull_i29: 4,254 of 4,257, 0x5F4A0 gained, 0x186030 lost (rule 5).
1. **A global that only the harness's support file defines is not escaped.** config/harness_objects.csv puts its definitions in an object compiled without /GL. A function that must re-read a member after a store through a pointer
   then keeps the old value: 0xD2020 2, 0xE7640 2, 0xBE250 301. A definition in a /GL driver file with its address in the driver's escape array gives 0 for all three. In the game 0x1B5C0 takes the address, so the array says what
   is true there, and 18 rows of config/data_cppescape.csv for single parts of the block are not needed any more.
2. **Three loads of ONE symbol, hoisted above a switch, keep an order that names, offsets and declaration order do not move** (0xD2D50, 16 in about 40 forms, 0 with two symbols). The getter's parameter for the middle cell by value
   (`SRegionCount crash`) and the other two by reference gives the game's order; all three by value 294.
3. **A run of member stores written out lets float stores in front of it sink to the end** (0x1B3A0, 16). The same stores as one short loop per field (`for (i = 0; i < 4; i++) m_medals[i].byLevel[1] = 0;`) keep them in front: 0.
4. **Two names for one address were a sign of the missing object.** Profile_1BFD0 0x1BFD0 stores the same 20 flags twice, and with two globals for one address the first set had to be kept apart by an /alternatename (esc694).
   With one object and one name it matches in the harness and in the relink (probably because the object's address is taken, so the stores through the record pointer between the two sets keep the first one alive).
5. **A tie on the symbol pad can go away by moving one plain store.** 0x186030 is 0 at 56 of 64 pads and 6 at the others (tools/padscan.py), so relinks of other files lost it at random (m3s, m4x, m40x, m41x, m44x, m49x). `Q2.x = r; Q2.z = r; Q2.y = 0.0f;`
   instead of x, y, z is 0 at all 64 pads, with every other function of the file unchanged (build/agent_o5x/f/cor.py `qylast`; harness only, not in a relink, not applied). Try the store order of one vector with `padscan.py --spec`
   before calling a function a flipper.

## p3x: the front end's request 0x463C78 and the two profile copies are one object each; census of the parts that still stand alone (2026-12-26)

g_frontEndRequest (CFrontEndRequest, 0x3A0 bytes, include/frontend/frontendrequest.h) takes in 20 globals and a second view struct, g_profileCopyA / g_profileCopyB (0x44D240, 0x44D4B8) nine more. All members typed. Harness 0 lost;
relink on ltcgfull_i30: 0x5C380 and 0x5F4A0 turned, both ties on the symbol pad (6 at 42 and 2 at 62 of 64 pads in the harness), 0xF31E0 gained.
1. **Three signs give an object's extent, and the third is the best evidence of a bug.** (a) A clear or copy with a constant size (0x1B5C0 copies 0x9E dwords, then 0x58 dwords and a word). (b) One function reaches `[ptr + d]` through
   the object's address (ResetFrontEndRequest 0x61B20 to +0x39C, 0x61BF0 to +0x39D). (c) A global the game only ever READS by its own address: its writes all go through a pointer to a bigger object. If that global is a definition of its
   own in src/, its readers see 0 in a real link, and the harness still says MATCH. g_saveSpaceNeeded 0x44CB14 is written by CSaveJob::Setup 0x21C20 as `[this + 0x6C]`, g_font 0x4D6180 through g_graphicsManager.
2. **Census** (build/agent_p3x/census.py on a finished link: constants and `this` pointers followed through registers, stack arguments and four levels of calls; readonly.py for sign c): 187 pairs in 30 containers, the big ones
   g_statusTable 0x3F9CC0 (44 parts), g_graphicsManager 0x4D6170 (32), g_feFade 0x557880 (31), g_soundMgr 0x40B310 (13). The table is in build/reports/p3x.txt. No older tool gives it: aliasscan.py --class member-of-container
   compares names at ONE address, addrcheck.py compares each operand with our own declaration (so it agrees with the split), datadefs.py container_extents knows only the objects of the constructor segments.
3. **A tie between two locals: the number of bad pads is the distance between their FIRST USES.** 0x303D0 was 2 at 19 of 64 pads with the loop counter set just before `model`, and is 2 at 1 of 64 with `model` first (same two
   lines, exchanged). 0xF31E0: both counters numbered before the colour: 11 bad pads -> 6. Exchange the two first uses before looking for another form.
4. **An #include added to a shared header turns ties in files nobody touched** (eventrecords.cpp 0x5F0A0, 0x5F4A0, 0x5FD30 and 0xBA6A0 went 0 -> 2 / 6 in the harness while other batches edited headers). Compare padscan.py before
   and after, not the score alone.

## o1x: a vector that only inlined functions touch has late numbers; force the orders before hunting for numbers; give a global its own place in the address chains (2026-12-26)

0x5CA10 DrawGradientQuads 60 -> MATCH in plain C++, at the first harness build, and in the whole-program link (relink of ltcgfull_i29: 0x5B670, 0x5C380, 0x5CA10 gained, 0 lost). It answers "n7x" 5: all 28 operand orders at once.
About 650 traced spellings, none of them linked.

1. **Do not name the components of a local vector in the function's own text.** `axis.x *= inv` there gives axis.x and axis.y the numbers 0Ch and 0Fh; a component that only inlined functions touch (constructor, `operator /=`,
   `Dot(const CVec2 &, const CVec2 &)`) is numbered behind all of them, 293h and 459h. The game needs the late ones. With a component named in the text no shift of the other numbers can give all 28 orders: the pointers of uv[1].x and
   c[0].x must have the same class mod 4, and dot products written in place stand 53 numbers apart, dot products through a function 52. Sign in the game's code: a loop pointer's load stands first in a product with a component
   (`movss xmm, axis.y; mulss xmm, [c]`) in one dot product, and in every other sum of the function too.
2. **A reciprocal numbered between the two components is a local of the operator.** The game computes `inv * axis.x` but `axis.y * inv` (0x5CA59, 0x5CA60): number(x) < number(inv) < number(y). `operator /=(CVec2 &a, float s) { float inv =
   1.0f / s; a.x *= inv; a.y *= inv; }` gives that; a reciprocal named in the function costs 22 rows, `axis *= 1.0f / det` turns 12 orders.
3. **Force the orders first, then look for numbers.** Compile a form once more with its wrong decisions turned inside the compiler (the comparison of the keys of op 278 / 27Ah; build/agent_o1x/nt.py `--force`, no link). 0 rows left:
   the statements are right and only numbers are missing. Anything else: drop the form, no shift helps it. Then take each neutral change's shift (pointers mod 4, components) and ask which common shift makes a form right
   (build/agent_o1x/fam.py: "pointers +2 or +3, components +1Ch to +4Ch", or "never"). Shifts of changes in different parts of the function add up. Here one natural change had it: the cut points written out,
   `c[0] + (c[2] - c[0]) * f`, not through a helper (pointers +1, components +47h).
4. **The dot product has the y product first and is written in steps** (`float r = a.y * b.y; r += a.x * b.x;`): one expression, or x first, costs 4 or 5 rows even with the orders forced.
5. **Address chains ("n14x" 6, "k2x"): the number of a global comes from the FIRST object of the link that names it.** g_2dScratch gets it in render/eatrax.obj, the 59th object, so no name in stylisedtext2d.cpp moves 0x5C380's pair there. A
   link of the objects up to that one plus the function's own object gives the same number as the whole link (FFFF8E59h in both, 3 seconds instead of 70): build/agent_o1x/sl.py NAME [--snap=DIR] [--n=59] [--add=FILE.cpp].
   Chains of g_2dScratch: ltcgfull_i29 25 (wrong), ltcgfull_i30 63 (right, at the edge of 42..63: one name fewer in front of eatrax.obj turns it).
6. **A small object behind the first one can give ONE global any chain and leave every other where it is.** It names the global (`void *B3FirstNames() { return &g_2dScratch; }` with the real header) among pad names, 64 names in all, so
   every later symbol keeps its number mod 64. build/agent_o1x/firstnames_a.cpp + firstnames_b.cpp: g_2dScratch at 53 in i29 and in i30, whatever the files in between do; the relink with them gave 0x5C380 and lost nothing. That
   takes 0x5C380 out of the search for the common pad (`relink.py --pad`), which then only has to serve the others (0x5F4A0: 2 good pads of 64).
7. In a harness the same: `// HARNESS-ORDER: drv-first` and the global defined in the driver. Its number then hangs on the driver alone, and names can be added to the TU. A class named before it takes the numbers of all its members
   (CB3HUDManager 97), a static inline function takes two, a constant or global one; symbols are read from the end of the text to its start. The function's own text did not help (0x5C380: order of the first uses, references, a count
   declared first: 6 each).

## p7x: what a `const float` in a header becomes, and what keeps LTCG from folding it (2026-12-26)

Measured in small vc71 /GL + /LTCG links and against 13,156 start-up functions of the game; tables and evidence in [header-constants.md](header-constants.md).

1. **Literal**: one copy per file in .rdata if a header's start value, an inline function (called or not) or the file's own code reads it, else nothing.
   **Derived** (`= a - b`, `= a`, `= 1.0f / a`, `= (float)kn`): a start-up function and a .bss float in every file, read or not. An integer constant needs the cast: `= kn` and
   `1.0f / (float)0xffffffff` are folded by the front end, `= (float)kn` and `1.0f / (float)kuMax` are not (0x28D300, 0x28D0E0).
2. **Brackets keep divisions by constants apart**: `(w / t) / h` and `(1.0f / h) * (w / t)` give two `mulss`, `w / t / h` one with the product of the reciprocals. The game's W/16/64
   and H/16/32 have two.
3. **The barrier.** LTCG runs the start-up functions of the link in order and turns their results into data until one calls native code or `atexit`; every later one stays code. A visible
   constructor that only writes memory is no barrier, a destructor (= `atexit`) is one. So a harness or a link in which nothing stands in front folds all derived constants. Put an
   object with a constructor and a destructor first (`hdrconsts.py file` does) when a function has to read them from .bss.
4. **A const object with a constructor and literal arguments becomes data, barrier or not**, but takes two symbol numbers (three with a destructor), which moves the .bss order of what follows.

## p8x: split objects made one typed object, and what that does to the functions (2026-12-26)

Eight containers: g_saveJob 0x44CAA8, g_app 0x4A4B90, g_lobbyPlayInfo 0x49F550, g_tuningBank 0x478A50, the queued render-state tables 0x75DB80 / 0x75D4A0, g_graphicsManager 0x4D6170 (33 parts),
g_statusTable 0x3F9CC0 (52 names), g_feFade 0x557880 (31). `tools/objcensus.py LINKDIR` lists what is left: 63 pairs in 17 containers, most of them no part at all.

1. **How:** a class with typed members and a size check in the header that owns it, a map `old name -> container.member`, then `tools/partmember.py MAP [--apply]` (uses, externs, definitions, IN_OBJECT macros, includes, a harness
   definition where the driver had the part) and `--config` for the rows of config/. By hand: views of the same object under other types, macros of the old name, string literals (linker pragmas, tools/xemurun.py).
2. **Merging parts takes names out of a function, and that turns operand orders.** Six functions of g_feFade's 413 files and one of g_graphicsManager's 252 lost 5 to 135 rows (0x90FC0, 0xE8BC0, 0xEDDC0, 0xF1410, 0xF2570, 0xF9CE0).
   None is a tie of the symbols in front of the file: the score is the same at every pad of tools/padscan.py. It is the count inside the function. What put them right, tried in this order:
   - one part under a name of its own: `const CVec4 &panelA = g_feFade.m_panelA;` (0xF9CE0 135 -> 0), `const CVec2 &k = g_feFlagCellK2;` (0xF2570 24 -> 0);
   - a value read twice as a local: `float flash = d.m_C8;` (0xF1410 80 -> 0);
   - the container's member as a reference in EVERY helper that is expanded there: `CFeTexDict &dict = g_feFade.m_texDict;` in both allocation helpers gives 0, in one of them 5 or 6 (0x90FC0);
   - where a function already has a row of named constants, one to three of them as plain numbers (0xEDDC0 6 -> 5 names 29 -> 0; 0xE8BC0 11 -> 8 or 9 names 12 -> 0, 10 or 11 names 12).
3. **The definition must survive.** The tool's first version dropped the `data this file owns` line of a container that was in the map as its own part (`g_feFade g_feFade`; it keeps it now, with a test), and nothing in the
   harness sees that: the drivers define the object. In the relink g_feFade was then an unresolved symbol, and every function still matched because the address is masked. After such a merge compare the unresolved symbols of the link's link.log with the snapshot's,
   or look for one definition per container in src/.
4. A class with virtuals as the container (g_statusTable): the driver gives raw storage and `/alternatename:?g_statusTable@@3U..@@A=?g_statusTableStorage@@3PADA`, plus its address in an escape array. A container the harness
   support library defines (config/harness_objects.csv, not /GL) is not escaped: define it in the driver when the game takes its address (0x1AABD0 and g_tuningBank).
5. What was wrong in a real link before (all MATCH in the harness): the loaders read lock entries that C_vt_003AAE48::V00 never filled (g_lsTexLocks, g_slotStateA/B/C, g_btvSizeA/B), the tuning reset cleared a table nobody read,
   Setup 0x21C20 wrote the save sizes into g_saveJob while the menus read two zero globals, g_app's debug flag 0x4A52B2 could never be set.
## q1x: one address per float value: the first function compiled decides which (2026-12-26)

Thirteen small vc71 /GL + /LTCG links (build/agent_q1x/pool.py, pool2.py) and the game's 798 values; numbers in [header-constants.md](header-constants.md) "q1x".

1. LTCG gives every float value one address in the whole program. The first function it compiles that reads the value decides: by the name of a `const float`, it is that constant;
   as a literal, it is the pool (`__real@`). All other readers follow, with literals and with constants of other files alike. `extern const` makes no difference.
2. The order is that of the code generator: files from the last on the link line to the first, callees before callers. The callee's constant beats its caller's although the caller's
   file is later; the constant an inline function reads is that of the first file that defines the inline.
3. So a masked MATCH says nothing about it, and the address in the game says a lot: 0x384A80 (0.15, in app/padcombo's constants) has to be read by name in the first function that
   needs a 0.15, 0x3B168C (1.0) must be a literal there. `python tools/hdrlink.py measure DIR -v` lists the values our link reads from another place.
4. The pool's copy can stand in a library's section when the library's object has the same literal: 64, 0.53125 and -8 are at 0x35BF1C, 0x35BEE0 and 0x35BF14, inside D3D.

## q17x: wrong objects behind masked MATCHes, and forms that keep a function when an object is corrected (2026-12-26)

1. **"One object of ours, two addresses of the game's" is mostly not an error.** 13 of q12x's 16 rows are the end of a table (`cmp reg, table_end`), the table minus one element (one-based ids) or a biased pointer:
   the address belongs to the next object in memory, which is another one in our link. Test: the operand's distance to the start of the table it walks is the same in both (0x157680 g_vehicleIds + its size = 0x39DB90).
   Real were an array one element short (g_raceStats.counts[15], 0x1B58E), a literal for a variable (0x409880 in 0xFB900) and two crossed terms (0xD2020).
2. **"Two names of ours for one object" is an error whenever one of them is written and the other read.** The HUD's loader 0x4DD00 filled g_signTex and its neighbours, the boost bar drew g_boostTileTex: both MATCH.
   An exception in config/inobject_keep.txt grows old: 21 of 32 (a name in a file) cost nothing any more. Test them again after a round of header work: a scratch copy without the `#define OWN_x` line.
   A place in a bigger object whose method is then called by vtable: qualify the call, `g_xnetLink.CXNetLink::Disconnect()` (0x6ECC0 15 -> 0, 0x6ED80 19 -> 0).
3. **A struct in memory times a global:** by the object's own name VC loads the global first; through `const CVec2 &scaled = barSize;` it loads the field first
   (`movss xmm1,[x]; movaps xmm0,xmm1; mulss xmm0,[global]`), 0xFB900 14 -> 0. About 27 other forms did not do it.
4. **A helper that must not be emitted** (`#pragma inline_depth(1)` around a call in a function under `inline_depth(0)`): give it the caller's own pointer and read the field inside. With the field as the argument the
   temporary turns a register pair 100 rows later (0x18D0E0: 2 rows, in the harness too; `FixupModelData(v)` 0). The same rule as esc681's, here for a plain pointer.
5. **After a function has gone back to an old text,** progress.py answers from its cache and leaves the DLL of the last experiment on disk; tuscore.py then reports the experiment. Build with `--force` first.

## q19x: what decides where a constant is loaded: value, memory or another file's copy (2026-12-26)

20 functions matched in the harness and differed in the link ltcgfull_i36on, after the source files had got their own constants. Three causes, none of them barrier.h, plus four ties. Relinks of i36on:
q19_a (178 exports fewer) gives 12 of them back, q19_b (the same with four edited files) 16, 0 lost.

1. **To LTCG a float constant is a value or a place in memory.** As a value it is an operand like any other: folded into the next constant, loaded once, placed by the register allocator in the order of its home's symbol
   number ("n6x", "q1x"). As memory it is loaded where the statement stands. It is memory when the symbol is exported (`/EXPORT`), or when no /GL object defines it. A definition in any /GL file is a value in every file.
   Proof for the export: the constant exported in the harness (`build/agent_q19x/sexp.py`) gives the link's scores: g_k384148 + g_k384150 0x19900 8 and 0x19A10 62, g_k3A2808 0x16C4B0 8 and 0x16D200 8
   (0x146DD0 16, in the link 18).
2. **The exports were our tool's.** ltcgfull exported every object with a known address, except those behind a `// ==== data this file owns` line. When the constants moved to the top of the files, 178 more objects were exported
   (0x16C4B0 0x16D200 0x148C10 0x146DD0 0x14A710 0x1434E0 0x160840 0x89330 0xEDDC0 0x19900 0x19A10 0x105BD0). The program has no exports at all: a link without any data export loses 29 functions of 4,301
   (q19_c). The exports are now the rows of `config/data_export.csv`, by address: the objects those 29 read. A new or moved object is never exported; a row is a debt (its functions miss the code by which the game's object escapes).
3. **The harness hides constants the link shows.** `harness/<tu>.*.nogl.cpp` defines some without /GL, and harness.py's support.lib the rest. The link followed the first kind by the text of the file, so filesplit.py's wrappers
   (`#include "old.rdata.nogl.cpp"`) switched it off (0x15F5E0 86, 0x160080 51, 0x164200 42). With all constants visible in the harness 1 of 4,246 functions changes for the second kind (0x302A0, right in the link); for the first
   kind, in 35 files, those three and 8 more (0x1630D0 0x1631E0 0x85F70 0xC1BD0 0x179D0 0x5A010 0x164830 0x33740). The link now hides only constants whose harness line says `link-opaque`.
4. **A product by a constant that must stay a product is a value of its own.** `0.0f - a * k` becomes `a * -k`, `x * k * 2.0f` becomes `x * (2k)`, `p * 10 * 10` becomes `p * 100`; the game keeps both steps. A local or a helper that ends
   in the product stops it: `float mph = speed * k; score = mph * 2.0f + score;` (0x164200), `0.0f - ASinDeg(s)` (0x15F5E0, 0x160080), `h = p * 10; h = h * 10 + 20;` (0x5A010). A one-line inline function (`MpsToMph(x) * 2.0f`) does not.
   Then the next constant's load may move: `step = a / b; step *= g;` in two statements gave 0x160080 its last 18.
5. **A `__forceinline` helper is compiled as a function of its own, first of all.** If it reads a named constant, that constant becomes the address of the value for the whole program. ArmRacerTimers read krStartCountdown (4.5); the game's
   4.5 is a literal's (0x3B1AB4), and 0x26D30 loaded its two constants in the other order. The time as an argument (`ArmRacerTimers(krStartCountdown)`) moves the read into the callers, which come late: 16 -> 0.
6. **Not solved:** `if (best != FLT_MAX)` behind a branch that leaves best at FLT_MAX (0x1630D0, 0x1631E0): the game compares on both paths, with a visible constant VC skips the compare (16 forms, 39 / 44 at best). `link-opaque` stays there.
7. **The ties are open, and no common pad settles them.** 0x2AEA0 needs g_snapshot in chain 0-2 or 25-63 (it is in 7), 0x5C380 g_2dScratch in 42-63 (21): with 37 symbols more in front (q19_h) both match, as "k2x" predicts.
   0x5F4A0 and 0x5FD30 stay at 2 there, and 0x66C40, 0xB4B10 and 0xF31E0 turn the other way.

## q23x: what a load-order tie depends on, and how to settle all of them in one run (2026-12-26)

Settles q19x 7, on top of "k2x". The 12 ties of `config/ties.csv` in the links ltcgfull_i38on and i39on, read from the running compiler (`tools/tiepads.py`, which uses `tools/symbucket.py`).

1. **What is counted.** LTCG numbers every symbol of every object in the order of the link line (counter 0x108A95A8, from -2 downwards, code 0x107BC362 in C2.Dll 13.10.3077). Each object counts all it has once more: its
   sections, its functions and the static inline functions of the SDK headers (2 each), names that header inlines use (1), header constants (1, and 2 for the start-up function), strings (2). Usual blocks: D3D8.h 311,
   dsound.h 101, math.h 89, d3dx 20, xmmintrin.h 6. A file with N plain integers takes N + 2. An `/EXPORT` of data seems to count one more in the object that defines it: the export of g_fe_56FDE8 taken out turned 0xF31E0 alone,
   which is what the rule gives for one number less in background.obj (one less in front of everything would turn five others).
2. **From which point, per function.** An address or literal the function reads sits in chain (number & 63) of its symbol, an integer in (value & 63). A symbol has ONE number, mostly that of the first object that names it, and
   only what is added in front of THAT object moves it: g_game in core/loadqueue (3rd object), g_world and g_graphicsManager in app/carviewer, g_snapshot in gamemodes/onlinemode, g_2dScratch in render/eatrax, the strings in the
   file that has them. g_feFade, g_widgetMgr, g_screenMgr and g_soundMgr carry a later one (app/feloadtask), so read it, do not guess it. Integers never move. A function has as many separate counts as objects
   that first name its symbols: "the number of symbols in front of the file" is only right when all of them stand in front of the pad.
3. **What decides.** The dropped constants are gone through chain 0 to 63, their live-range numbers are pushed, the variables pop them in symbol order. Two loads, or two terms of a sum, of equal priority come out in the order of
   these numbers. So a tie is one or two conditions `number of piece a < number of piece b`. For 11 of the 12 functions `config/ties.csv` has the pair; each gives match or no match at all 64 pads of the harness and in nine
   links. Tested on links that were not used for learning: 8 and 40 symbols more in front of i38on 17 of 18 (0x66C40 had one of 130 pairs that fit its harness, the wrong one), i39on 11 of 11 (0x5F4A0, 0x5FD30 and
   0xBA6A0 differ, 0xB4B10, 0x1B64E0 and six others match), i39on with q24x's changed files 11 of 11. For 0x303D0 no pair gives its harness row (pads 15 to 22 are bad); it was right in every link.
4. **One pad is not enough, several at different places are.** On i39on 0x5F4A0 wants 5 or 6 symbols more in front of everything, 0x5FD30 36 to 54. A second pad moves only what is first named behind it.
   `python tools/tiepads.py auto SNAP --write` traces the link (90 s), computes a setting (seconds), proves it with one relink and a full score (70 s) and writes `config/ltcgfull_pad.txt`, which ltcgfull.py reads.
   i39on in the order of the game's files with `34@core/loadqueue,34@app/feloadtask`: 4,257 of 4,257, 0 lost, the first setting computed. With q24x's 31 changed files the rule asks for `34@core/loadqueue,37@app/feloadtask` instead, which
   held at the first try (4,257 of 4,257 again). The setting belongs to one state of the sources: run it again after every full link.
5. **The pads are a tool, not a fact about the game.** The 12 windows together hold about 12 bits, the counts in front of 14 objects are unknown. The same search on 60 programs whose ties were moved by random numbers of
   symbols found a setting every time (one pad in 6, two in 30, three in 24). What makes up the original's count (headers included for nothing, declarations nobody uses) leaves no trace in the image.
6. **Not every function that turns between two links is a tie.** 0xB9620 (28) took the result of a call into a local that the other cases of the switch do not have, and LTCG moved the file's own constants in front of the call;
   five audio functions (0x152ED0 0x153310 0x155900 0x155C00 0x16D00) hang on the walk order of a call cycle ("g9"), which the split of a file had turned. A tie that is wrong has the same small score in every link, and a pad
   turns it in the harness too (`tools/padscan.py`).
7. A new tie: a row in `config/ties.csv` (address, part of the decorated name, no rule). `tiepads.py learn 0xVA` makes the 64 harness links; without a rule the tool uses all pairs that explain them and every link traced so far.

## i56: a load that moves only in the whole-program link, found with links of 74 files (2026-12-28)

0x185360 FxRacerEffects matched in link i54own and in the harness, but links i55 and i56 had `movaps xmm4,[esp+0x90]` two instructions early (in front of `xorps xmm3,xmm3`).

1. **It is not a symbol-order tie:** the function matches at all 64 pads of the harness.
2. **A small link shows it.** effectsmanager.cpp with all of render/ and vehicle/ (74 objects) has the early load; with render/ or vehicle/ alone it has not. Such a link has other differences of its own (score 17 when
   right, 23 when wrong), so look for the one row, not for score 0. Compile and link take 6 s, so all 44 commits between the good and the bad link could be tried: 607a0ee6f brought it in, with its effectsmanager.cpp alone.
3. **The cause:** that commit removed the function's `char *f = (char *)fx;` and wrote `fx->m_frameTime` and `fx->scrapeMgr` for the two reads through `f`. With the function's old text the load is right. No single
   edit of the 66 in the file brings it back.
4. **The form:** a typed copy, `CB3EffectsManager *effects = fx;`, used for both reads. For only one of them the load stays wrong. Why the copy of a parameter matters here is not known; the harness matches either way.

So: raw-pointer copies of a parameter may be load-bearing in the whole-program link even when the harness does not show it. Keep the copy and give it the type.

## num6: an enum constant in place of a number is not always the same code (2026-12-29)

Thousands of numbers were replaced by enum constants of the same value without a change (`==`, `case`, arguments, assignments, enum + int). One place differs:
`AWARD_TOOK_2ND + (rank != 2)`, an enum constant plus a `bool`, broke ScorePositionAwards (0x197180); `0x7D + (rank != 2)` matches. Why is not known. The harness shows it,
so checking the file is enough: leave the number there and name it in the comment.

## tv3: the name of a local can change the code (2026-12-29)

In DrawBoostGlow the locals `cHi` and `cLo`, renamed to `leftColour` and `rightColour` and nothing else changed, exchanged their two places on the stack (score 4); with
the old names the function matches again. Hundreds of other locals were renamed that day without a change, so it is rare, and the harness showed it. After renaming locals
check the file, and count the round as proven only after a full link.

## pa2: a 16-bit global read with a 32-bit load (2026-12-30)

0xA5250 RefreshCounts reads g_minusSign (0x3F7B0C) once with `mov di, word ptr` and keeps it in DI. With `unsigned short minus = g_minusSign;` at the top the compiler
writes `mov edi, dword ptr` as soon as it sees the global's definition; for that reason g_minusSign had been hidden in a file without /GL. With `*out++ = g_minusSign;`
at both places the load is a 16-bit one and the function matches with a plain definition (harness/frontend/online/lobbylist.drv.cpp). So a load that is too wide may come from a
local copy the original does not have: try the direct read before hiding a global's definition.

## Core maths types: what the original's code shows (from the core pilot)

Kept from the removed `docs/research/pilot-core.md`, which `include/core/vec4.h` and `defs.h` still name, because `include/core/` rests on it.

1. **CVec4 is a union of `__m128` and four floats** (0x115C0, 0x116A0, 0x11570, 0x11610): `return *this;` copies four integers, a named local whose `__m128` was assigned (`CVec4 r; r.v = ..; return r;`) goes into the
   return slot as one `movaps`. Copying a local that inline asm or `_mm_store_ps` wrote goes through integers.
2. **CVec4's `operator=` and `operator*=` return by value** (0x116A0, 0x115C0), CMatrix's `operator=` a reference (0x11AF0).
3. **The matrix product is hand-written SSE asm** (0x116E0): strictly sequential `movss/shufps/mulps [mem]/addps` per row with xmm0 and xmm1 only; the compiler reorders intrinsics. `operator*=` (0x117E0) repeats the asm.
4. **Integer Min (0x114E0) and Max (0x11510) are MMX inline asm;** the `_mm_*` form gets an EBP frame and `movq` spills.
5. **`Sqrt` is inline asm** (from 0x11B10): `movss [x],xmm; sqrtss xmm0,[x]; movss [r],xmm0`. `Normalise` (0x11640) uses the `_mm_sqrt_ss` intrinsic, with its `movaps` round trip.
6. **Compute into locals, then store** (`CRGBA::Set` 0x11F10): four Min results in `int` locals, stored as bytes afterwards. Storing each at once mixes the stores with the calls.

