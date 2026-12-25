# Matching MSVC 7.1 LTCG code (`/GL` + `/LTCG`)

Practical notes on byte-matching code that was compiled with whole-program optimisation, learned on
Burnout 3. They should carry over to any XDK title built with VC 7.1 LTCG. Each claim cites a harness
case in `research/phase1/harness/` that demonstrates it.

<!-- docsplit:index-begin -->
## Section index

This doc is split by era (`tools/docsplit.py`, esc650) so that no file passes the merge gate's 1 MB limit. The oldest sections live in the part files listed below, unchanged; the newest follow this index, and **new sections are appended at the end of this file** as before. A citation `ltcg-matching.md "<name>"` names a section heading: search the table for it and open the listed file. Re-run `python tools/docsplit.py` after adding sections to refresh the table (it also archives the oldest sections into a new part once this file grows too big); `--check` verifies the split.

- [ltcg-matching-1.md](ltcg-matching-1.md): the early notes (before esc numbering), then esc2 to esc145, dated headings 2026-10-07 .. 2026-10-15; 150 sections, 436 KB
- [ltcg-matching-2.md](ltcg-matching-2.md): esc146 to esc399, dated headings 2026-11-02 .. 2026-11-04; 128 sections, 433 KB
- [ltcg-matching-3.md](ltcg-matching-3.md): esc400 to esc532, dated headings 2026-11-04 .. 2026-11-06; 132 sections, 431 KB
- this file: esc533 to esc698, dated headings 2026-11-06 .. 2026-12-26; 236 sections, 696 KB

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
| 204 | esc200: physics_002 (part effects): member reloads, source-before-destination copies, GetBox expansions | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 205 | fieldcheck.py (wrong fields and constants) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 206 | esc202: CB3PostEventComponent third round: an `__m128` copy as the entry pad, the bar set-up form, arm order | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 207 | esc201: cg1/audio/audioengine: loop shape (rolled loops, index in the body), a stand-in register, R9 order | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 208 | esc204: fieldcheck.py's top findings checked (15 functions): one wrong literal, the rest addressing forms | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 209 | esc208: fieldcheck IMM/FLOAT rows: constants are the high-yield class; rounded literals tree-wide | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 210 | esc203: race/race_001 (flow camera): stand-ins first, then .rdata const objects | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 211 | esc207: net/C_vt_003AC6E8 (net player): constant-register votes by value, a COMDAT clobber, ushort params | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 212 | esc205: render2d_006 (2D library): CSE copies are re-read expressions, two-temporary divides, a d3d stand-in local | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 213 | esc206: SetHelp 0xCA090 returns bool (esc204's merge item) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 214 | esc209: CFeCamera::Setup / SetupScaled re-declared tree-wide (esc205 merge items); sink stand-ins had the wrong convention | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 215 | esc212: floatlits findings applied (deg->rad object, rounded literals) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 216 | esc211: audio_014 (vehicle/ambient sound): missing pads, real callee bodies, and an EBX param lost to two CVec4 callers | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 217 | esc210: ai/ai_016 (AI road/lane code): re-read the table pointer at every use; a stack-arg order with register params last | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 218 | esc213: frontend/online C_vt_003ABF34 (lobby screen): block-scoped scratch structs, stores after a clamp | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 219 | esc215: audio/audio_015 (track audio): source-level call duplicates, the esc147 seed pointer, a dead annotation | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 220 | esc214: audio_014: FindSound's EBX id is three R11 edges, and inline_depth(2) helpers replace inline_depth(0) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 221 | esc217: world/trafficmodels (whole TU): unrolled inits, walking pointers, materialised table pointers | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 222 | esc216: render2d_005 (2D text/icon layout): walking pointers, temp-then-copy CVec2 locals, early reads | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 223 | esc218: vehicle/playercarrumble: stand-in conventions, then UpdatePlayerControls 803 -> 447 | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 224 | esc219: physics/corona (crash effects): stand-in `this` homes, register params after stack ones, an x87 fold | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 225 | esc220: the last unannotated starts; FeDrawListBar 0xF9850 (a select of two globals becomes cmov) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 226 | esc221: TriProject's entry tie (register param after the stack param), an SSE intrinsic compare | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 227 | esc222: carstats, C_vt_003AC150 (online flow step), gameobj: a byte-array clear loop | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 228 | esc223: environment, strikeout, score (no new MATCH; 0x197040 31 -> 27, a real stack-role bug in 0x197680) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 229 | esc225: vehicle C_vt_003B1108 and traffic C_vt_003B1188 (Mat3Mul is a COMDAT; 0x1084E0's register params) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 230 | esc226: esc223's merge items (+5 MATCH: RegisterNetworkSlam 0x197680 and the four SpawnFlare callers) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 231 | esc224: register params after the stack params, tree-wide (the order among them: EAX last) | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 232 | esc228: the mixconv untried rows: most are not declaration-order cases | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 233 | esc231: physics_002 round 2 and ai_014: a store through a second base pointer orders the stores around it | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 234 | esc232: a hidden CMatrix return slot in EBX = every caller goes through a `return f(..)` forceinline forwarder | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 235 | esc234: render2d_005: an earlier int copy of `p->y` flips the y half of a later `*p * *q` | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 236 | esc235: C_vt_003AB500 (row widget): a dead CVec2 for top-of-frame bools, R11 through the driver | [ltcg-matching-2.md](ltcg-matching-2.md) |
| 237 | esc237: render2d_006 (2D library) round 3: two store-order (alias) causes | [ltcg-matching-2.md](ltcg-matching-2.md) |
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
| 411 | esc533: two struct-returning calls in one full expression get two temporaries (2026-11-06) | this file |
| 412 | esc534: float products sharing factors, read-once loop bounds, block-scoped argument locals (2026-11-06) | this file |
| 413 | esc535: argument-list CVec2 temporaries, a late text local, per-item pointers (2026-11-06) | this file |
| 414 | esc537: ushort pass-through params, a member pair passed by value (2026-11-06) | this file |
| 415 | esc536: a corner pair as an array, one reused copy local, a row pointer for a table walk (2026-11-06) | this file |
| 416 | esc538: narrow table locals, a bool setter for `a \|\| b` stores, splat-store order, a message's live words (2026-11-06) | this file |
| 417 | esc539: naked /GL CRT stand-ins read as memory-clean, named CVec2 operands, a missing null test | this file |
| 418 | esc541: a memory-writing Length stand-in, reload-after-store by a second path, `x*k + k` folding, esc164 walks (2026-11-06) | this file |
| 419 | esc542: a default arm that keeps the case-0 test, colour scaling through a float[4], esc500 confirmed (2026-11-06) | this file |
| 420 | esc543: a reference accessor keeps a neighbour load below a store, `short` node values, a memory-opaque real callee (2026-11-06) | this file |
| 421 | esc544: a dead store kept by a second access path, a by-value __m128 sharing a return slot, esc542's dispatch scan (2026-11-06) | this file |
| 422 | esc545: a shared load cannot be sunk into one arm, a COMDAT TransformPoints, one ternary per switch case (2026-11-06) | this file |
| 423 | esc547: a pragma-scoped wrapper instead of a function-wide inline_depth(0) (2026-11-06) | this file |
| 424 | esc546: a local that reuses a dying param's register costs the register param (2026-11-06) | this file |
| 425 | esc548: lifting function-wide inline_depth(0) regions tree-wide (2026-11-06) | this file |
| 426 | esc549: a stack-only stand-in hides a register-param target; pointer walks with the counter first (2026-11-06) | this file |
| 427 | esc551: one header-inline copy that differs = a TU-local copy; retry real callee bodies after big fixes (2026-11-06) | this file |
| 428 | esc550: the remaining function-wide inline_depth(0) regions (2026-11-06) | this file |
| 429 | esc552: header CVec4 operators for scalar broadcasts; buffer sizes from the frame; param-relative stores (2026-11-06) | this file |
| 430 | esc553: two-dword argument pairs as one 8-byte local; re-read ternaries; variants.py fixes (2026-11-06) | this file |
| 431 | esc554: dead scan loops kept by identical arms; loads above global stores (2026-11-06) | this file |
| 432 | esc555: member pointers that take a callee-saved register; base-pointer field runs; work on the copy (2026-11-06) | this file |
| 433 | esc556: hoisted-constant register order; values read back through the reference; expanded out-of-line callees (2026-11-06) | this file |
| 434 | esc557: ushort:8 bitfields, inlined predicate switches, inline pops with an early return (2026-11-06) | this file |
| 435 | esc558: one pointer per array element; one struct local for consecutive values (2026-11-06) | this file |
| 436 | perm2: a redundant parenthesis around a cast operand changes the code (2026-11-06) | this file |
| 437 | esc559: a callee's pointer escape decides the caller's return-temp slot; `cmp [mem], reg` (2026-11-06) | this file |
| 438 | esc560: SIB/lea operand order follows the CFG before the optimiser folds it; caller-interleaved register args (2026-11-06) | this file |
| 439 | esc561: a stack argument's scratch register reveals where the register params are declared; offsets through a local reorder a commutative add (2026-11-07) | this file |
| 440 | esc562: `this` is not an ordinary pointer: member-call forms, an always-true `this` test, named members vs arrays (2026-11-07) | this file |
| 441 | esc563: the free-list push register tie is one class across 9 functions; skip it (2026-11-07) | this file |
| 442 | esc564: promoting a caller's member form to the shared header is safe; a +4 table view as a macro (2026-11-07) | this file |
| 443 | esc565: escape decisions go stale; a load pinned below a global store; a stack-`this` member (2026-11-07) | this file |
| 444 | esc566: a volatile self-store as the only exact form; spill homes follow the first param store (2026-11-07) | this file |
| 445 | esc567: escprune.py, a sweep of stale escape decisions (2026-11-07) | this file |
| 446 | esc569: a real body hidden behind a placeholder name; a punned member store through a pointer local (2026-11-07) | this file |
| 447 | esc571: shadowscan.py; punned stores through pointer locals, tree-wide (2026-11-07) | this file |
| 448 | esc573: one value at two uses, named at one; store groups through one struct pointer; escape conflicts (2026-11-07) | this file |
| 449 | esc574: by-value results: an [eax] read and a shared slot exclude each other; R11 counterexample (2026-11-07) | this file |
| 450 | esc576: a field copied into a local, and sums of globals that only the data check sees (2026-11-07) | this file |
| 451 | esc578: the data-operand scan (`datacheck.py --report`), sum operand order, the esc561 lever on Setup (2026-11-07) | this file |
| 452 | esc579: large near misses that stay (scheduler latency fill, register-priority splits) (2026-11-07) | this file |
| 453 | esc580: a cold default arm from merged ternaries; a value the game keeps in the push-ecx slot (2026-11-07) | this file |
| 454 | esc581: a neighbouring loop's compare moves a loop tail; escape status is per object, not per function (2026-11-07) | this file |
| 455 | esc582: dead base-class vtable stores shape folding and scheduling (2026-11-07) | this file |
| 456 | esc584: the esc582 sweep found no more vtable-store runs; a ternary argument for a 64-bit conditional replacement (2026-11-07) | this file |
| 457 | esc583: a repeated field block is one inline helper; commutative operand order follows the operand's path; a store kept above a global load = an escaped global (2026-11-07) | this file |
| 458 | esc585: a two-variable register swap goes with a copy-only local; esc561 on a three-arg member (2026-11-07) | this file |
| 459 | esc586: a scope that closes before the trailing call hoists loads; two-outcome pointer arguments; float-store hill-climb (2026-11-07) | this file |
| 460 | esc588: a callee expanded at some sites only; a hub callee's register `this`; exact-clobber stand-ins keep EAX busy (2026-11-07) | this file |
| 461 | esc589: a store into a local aggregate fences its later loads; the loop pointer follows the first constant store (2026-11-07) | this file |
| 462 | esc590: a sunk member store goes through a named slot; split aggregate stores (2026-11-07) | this file |
| 463 | esc592: commutative float operands with a register-held value; the esc590 slot form elsewhere (2026-11-07) | this file |
| 464 | esc594: sumorder.py; an inlined member body through its class pointer; a store through the other pointer (2026-11-07) | this file |
| 465 | esc596: memory-memory operand order of CVec2 component ops; a grid over temporaries; a value named before its test (2026-11-07) | this file |
| 466 | esc597: sumorder --mem leads again: two counters loaded before either store, `?:` vs if/else, a do-while loop (2026-11-07) | this file |
| 467 | esc599: global store order picks the value's register; the 360 literal reassociated behind pi/180 (2026-11-07) | this file |
| 468 | esc601: a stand-in that ignores `this`; the slot lever on a pointer member store; leaf stand-in argument mapping (2026-11-07) | this file |
| 469 | esc603: most `conventions differ` verdicts in esc601's scan were probe artefacts; a draft callee's convention costs its caller (2026-11-07) | this file |
| 470 | esc604: a single-site callee's register `this` depends on which values its body keeps in callee-saved registers (2026-11-07) | this file |
| 471 | esc605: an inline Init's arguments are evaluated before its body; a named object pointer before a by-value member call (2026-11-07) | this file |
| 472 | esc606: a stand-in that keeps `this` in EBP gets a stack `this`; read the stand-in's own disassembly (2026-11-07) | this file |
| 473 | esc607: member-pointer pins make thiscall; read-only params stay in callee-saved registers (2026-11-07) | this file |
| 474 | esc608: a pointer local taken before a by-value call hoists its lea; a cast copy of a register parameter moves loop homes (2026-11-07) | this file |
| 475 | esc609: a stand-in must keep its callee-saved `this` live to the end; inline asm in a stand-in body costs its register params (2026-11-07) | this file |
| 476 | esc610: a CVec2 member pair stored through a named CVec2 pointer (2026-11-07) | this file |
| 477 | esc612: the inlined CGt2dFrame::AddChild (0x1C1530) node set-up: sub-object pointers and the block advance (2026-11-07) | this file |
| 478 | esc613: esc612's lever on the remaining AddChild sites; sub-object pointers beyond CVec2 (2026-11-07) | this file |
| 479 | esc611: what one more permuter run does on the nearest misses (2026-11-07) | this file |
| 480 | esc615: one object constructed per path for one frame slot; constset.py finds a wrong literal (2026-11-07) | this file |
| 481 | esc616: the named-pointer lever on HUD u/v pairs and tail stores; a void declared function that returns true (2026-11-07) | this file |
| 482 | esc617: when VC7.1 shares a frame slot between scoped locals (loop bodies); frame-size leads (2026-11-07) | this file |
| 483 | esc618: a biased view reference is a second base pointer; a hoisted load before a bool test; mov al,1 again (2026-11-07) | this file |
| 484 | esc619: audit false positives on the gameplay near-miss pool; two negative results (2026-11-07) | this file |
| 485 | esc620: argument order under register conventions; out-pointer vs by-value return; return-temp slots (2026-11-07) | this file |
| 486 | esc623: switch layouts made by jump threading and by tail-merging calls written per arm (2026-11-07) | this file |
| 487 | esc624: a bump allocator advanced with `+=` on the global, not `g = t + n` (2026-11-07) | this file |
| 488 | esc625: esc624's bump-allocator rule applied tree-wide; when `lea` is the game's form (2026-11-07) | this file |
| 489 | esc622: the store-order levers in gameplay code: integer stores among float stores (2026-11-07) | this file |
| 490 | esc626: `storescan.py --mode intfloat`, esc622's int slot on its rows (2026-11-07) | this file |
| 491 | esc629: frame-slot sharing across types; three small-frame causes that are not slot sharing (2026-11-07) | this file |
| 492 | esc628: the rest of the intfloat rows; a local that swaps two loads' registers; param copies and SIB order (2026-11-07) | this file |
| 493 | esc630: behaviour-bug audit of the large gameplay functions; constset --tunables / --cmpimm (2026-11-08) | this file |
| 494 | esc631: push/pop placement follows dead inlining tuples that live until after scheduling (2026-11-08) | this file |
| 495 | esc632: behaviour audit of the small gameplay and offline front-end functions; constset --matches (2026-11-08) | this file |
| 496 | esc634: behaviour audit of codeargs / callset / deadscan / lo-confidence fieldcheck rows; uninitialised-local scan (2026-11-08) | this file |
| 497 | esc633: where the esc631 dead-tuple lever reaches, and where it does not (2026-11-08) | this file |
| 498 | esc635: tools/warnscan.py (compiler-warning behaviour scan); switch defaults that skip the shared tail (2026-11-08) | this file |
| 499 | esc637: lo/near-confidence fieldcheck FIELD/FIELDR/IMM rows are not a behaviour lead (2026-11-08) | this file |
| 500 | esc636: the dead-tuple lever moves a constant's materialisation too; colour slots in 0xBFCB0 (2026-11-08) | this file |
| 501 | esc638: where esc636's constant-load lever reaches; storescan --mode constload (2026-11-08) | this file |
| 502 | esc640: the ECX/EDX free-list push tie is VC's local-temp rotation; no source form reaches it (2026-11-08) | this file |
| 503 | esc642: which values advance VC7.1's scratch-register rotation (2026-11-08) | this file |
| 504 | esc643: an address the game computes BEFORE a call from a reloaded pointer param = the param is memory (2026-11-08) | this file |
| 505 | esc645: VC propagates `x == K` into the then-block; test through a `const int &` to keep x live (2026-11-08) | this file |
| 506 | esc646: drift sweep; a direct call of an aligned function turns its caller into a NEED callee (2026-11-08) | this file |
| 507 | esc649: an aligned frame in a not-AE function = the provider rule plus a dead CVec4 (2026-11-10) | this file |
| 508 | esc651: address-taken callbacks lose the NEED pad; a dead CVec4 doesn't realign an aligned-entry function (2026-11-11) | this file |
| 509 | esc653: a "body differences dominate" draft rewritten in the game's shape (0x18CBC0 676 -> 182) (2026-11-11) | this file |
| 510 | esc654: reading a struct layout off a member-wise copy; loop unrolling of small arrays (0x118E60 2003 -> 40) (2026-11-11) | this file |
| 511 | esc656: same-typed parameters swapped between header and definition are invisible to the harness (2026-11-14) | this file |
| 512 | esc657: a pointer local read twice, a double local, one result variable (2026-11-14) | this file |
| 513 | esc658: forward substitution of a call result; diamond results take EDI; one-block orders (2026-11-14) | this file |
| 514 | esc659: a register-pair "free function" that is really a member (2026-11-14) | this file |
| 515 | esc660: an aggregate copy is an unforwarded load (`cmp [mem], reg`); memcpy vs struct-assignment set-up order (2026-11-14) | this file |
| 516 | esc661: argument-order scans over pinned callees and the whole-program link; COMDAT callees keep EDI (2026-11-15) | this file |
| 517 | esc662: cmpform.py; register-register compares are 64-bit compares, not aggregate copies (2026-11-15) | this file |
| 518 | esc663: argument evaluation order as a declaration lead; wraps change a shared callee's other callees (2026-11-15) | this file |
| 519 | esc664: reading an unnamed by-value temporary twice; the test-then-copy tail (2026-11-15) | this file |
| 520 | esc666: a flag re-test that reuses the loop's load; a value moved out of its variable; struct locals above the temporaries (2026-11-15) | this file |
| 521 | esc665: the reset tail vs the select; where to cut an aligned context; survey, don't bisect (2026-11-15) | this file |
| 522 | esc667: an address-taken local frees its slot at the end of its scope; a destination overwritten by a nested sum that reads it (2026-11-15) | this file |
| 523 | esc668: the scope rule on inlined reference arguments; function-scope loop locals; swapped arguments shown as slot rows (2026-11-15) | this file |
| 524 | esc669: stack slots that follow identifiers (locals of inlined __asm helpers); a pointed-at value is its own local (2026-11-15) | this file |
| 525 | esc670: what triggers identifier-ordered stack slots; the names are solved, not searched (tools/namesearch.py) (2026-11-15) | this file |
| 526 | esc671: the constant-in-register compare; ten mid-score functions that hold; namesearch over the remaining __asm-helper callers (2026-11-15) | this file |
| 527 | Host note: CL.exe leaks kernel File handles on drive C: (2026-11-15) | this file |
| 528 | esc672: the register copy of a live pointer is a pair of re-reads (2026-11-16) | this file |
| 529 | esc673: an unfaithful stand-in is fixed with the real body, not a read-through sink (2026-11-16) | this file |
| 530 | esc674: vtable-only entry, exported entry alignment, and real callee pairs (2026-11-16) | this file |
| 531 | esc675: 2D batch-draw stand-ins, a wrong ALIGN_NEED two levels down, and the esc674 sweeps (2026-11-16) | this file |
| 532 | esc676: real 2D batch draws in 19 harnesses, copy propagation vs CSE (0x55400), and the ALIGN_NEED audit (2026-11-16) | this file |
| 533 | esc677: real BuildFrustumPlanes / SetupTextBox in the harness, crossed parameter roles (0x1AF280), and drivers without an inline threshold (2026-11-16) | this file |
| 534 | esc678: inline helpers the whole-program link calls (11 ltcgfull MATCHes), a repair that loses a MATCH for the right reason (0xE1AF0), and FULL-WORSE harnesses (2026-11-16) | this file |
| 535 | esc679: the remaining `3+` helper rows: 15 real, 26 name pairing / tail jumps / twins; tools/gap3.py (2026-11-16) | this file |
| 536 | esc680: TAIL rows = dead base-class virtuals; a callee's convention two levels down (CGearbox::Select); ButtonAPressed's wrapper (2026-11-16) | this file |
| 537 | esc681: final-link losers ranked by convention root (tools/convroots.py); four more dead base-class virtuals, a virtual-only view for vptr-less structs (2026-11-16) | this file |
| 538 | esc682: hubs scanned by call-graph layer (tools/hubscan.py): IntToWStr and WStrFormat closed; const tables from the XBE (tools/gentables.py) (2026-11-16) | this file |
| 539 | esc683: FindSound closed in one hubscan pass; the wrapper inside the forwarders (SfxPlayInline in the cue members); plain helpers only (2026-11-16) | this file |
| 540 | esc684: SetText's convention from the asm helper's form; CB5F0's EBX from its second caller; hubscan --try / --calls (2026-11-17) | this file |
| 541 | esc685: Func_10DD20 visible with the game's convention; forwarder wrappers; D3D CIL libraries in ltcgfull (2026-11-17) | this file |
| 542 | esc686: ltcgfull links the XDK CIL libraries by default; native references pin library conventions; LTCG's walk order and call cycles (2026-11-17) | this file |
| 543 | esc687: a linker alias pins a callee's declared convention; cuts below a must-stay-direct edge; judging a wrapper by its loser (2026-11-17) | this file |
| 544 | esc688: an unread aggregate parameter pins a plain convention; a static inline helper kept out of line only by the whole-program link (2026-11-17) | this file |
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
| 637 | o2x: a pin in a matched callee keeps its caller open (2026-12-26) | this file |
| 638 | n14x: struct or two vectors, symbol numbers solved without a link, and the address chains (2026-12-26) | this file |
| 639 | n15x: named constants fill the globals' chunk; look at the third value (2026-12-26) | this file |
| 640 | n13x: the shape of the flow graph decides which operand stays in memory; one data object (2026-12-26) | this file |
| 641 | n8x: a large gap solved from the game's stack order, without a link (2026-12-26) | this file |
| 642 | n10x: where the save of a callee-saved register stands (2026-12-26) | this file |
| 643 | n9x: symbol numbers as inequalities, accessors as numbers, and an address fold that follows from the registers (2026-12-26) | this file |
| 644 | n7x: number and register decisions read from a plain compile, reciprocals in two steps, and who reads a named constant (2026-12-26) | this file |
| 645 | n12x: values split at a full point, loads hoisted and put back, struct against 64-bit results, and return paths that leave no code (2026-12-26) | this file |
| 646 | n11x: 0 in the harness and wrong in the link with no guilty object, a float value's home in another file, and slot counts that show code written in both arms (2026-12-26) | this file |

<!-- docsplit:index-end -->

## esc533: two struct-returning calls in one full expression get two temporaries (2026-11-06)

Batch of ten near misses (scores 71-75). One moved: CPartFx::NearestParts 0x128A20 75 -> 70.

**Rule.** A game frame bigger than ours by exactly one by-value return temporary (CMatrix, 0x40), with
the second call's hidden return pointer at a new slot (`lea eax,[esp+0x70]; push eax` where the first
call used `[esp+0x30]`), means the two calls sit in ONE full expression: MSVC keeps every temporary of a
full expression alive until its end, so they cannot share a slot; separate statements reuse one slot.
Write them as a comma expression in the game's call order:
`pa = PartMatrix(*nearA).row[3], pb = PartMatrix(*nearB).row[3], dir.v = _mm_sub_ps(pa.v, pb.v);`.
Do not put both calls inside the arguments of one intrinsic call (`_mm_sub_ps((pa = ..).v, (pb = ..).v)`):
the arguments are evaluated right to left, so the nearB call came first (74, the call order wrong).
Binding the results to `const CVec4 &` / `const CMatrix &` also gives two slots, but the values are then read
from the temporaries after the second call where the game copies `pa` before it (88/85). Evidence:
0x128A20 frame `sub esp,0xa8` (ours had 0x68), second temporary at `[esp+0x70]` now agrees.

Also from 0x128A20: the loop's `a` lives on the stack and `b` in EBX in the game (`mov ebx,[esp+0x28]`
in the `d1 > d` arm). That only happened once the stores after the loop were in the game's order:
`*nearA = a;` before `*nearB = b;` (`mov [eax],cl; mov [esi],bl`). With nearB stored first, the roles
were swapped (the esc50 note had kept nearB first at 75). Declaring a/b before d1/d2: 74 -> 70.
Left: the game re-reads *nearB after the first call (`movsx ecx,byte [esi]`, nearB kept in ESI) where
ours forwards BL (PartMatrix is the real, matching body in both; rocallee SAME-W), and the loop's
scalar slots.

Near misses that did not move (notes updated where the old one was stale):
- C_vt_003ABEEC::Activate 0x85F70 (73): what is left is ONE instruction plus the jump offsets after it. The first
  `g_session && ActivateMode() && ActivateMode()->Slot38()` loads the mode into EAX and copies it to ECX;
  the game loads it straight into ECX (the third Slot38 site in the same function already matches).
  A `mode` local, empty-then/else, De Morgan, and an inline helper all give the same code. Testing the
  null through one access path and calling through another loads into ECX but adds `mov eax,ecx`
  for the vtable read (71). Good permuter candidate.
- CB3SatNavComponent::Rebuild 0xDD250 (74): only the second loop's entry guard is missing
  (`cmp word [ecx+0x252],bx; jbe` right after `mov word [ecx+0x252],0xc`): ours folds 12 > 0.
  Storing through `*(unsigned short *)m_252` or `*(short *)(this+0x252)` instead of Count() is still
  folded: VC forwards the stored constant by address, not by expression tree. Something between
  the store and the guard must block it in the game. The scheduler then still hoists the load above
  the 0x8E5/0x8E7/0x8DC stores.
- TrackPose 0x15D7C0 (74): the game's `*vel += acc` stores, then reloads *vel for `*pos += *vel * dt`
  (`movaps [eax],xmm1; movaps xmm1,[eax]`). `*pos += (*vel += acc) * dt` gives the reload, but as a
  four-dword copy of the returned CVec4 (88). A second access path `*(CVec4 *)(this+0x150)` changes the
  prologue (89). `acc = acc * dt` is the same as `acc *= dt` (74).
- StreamDebugCallbackLines 0x116520 (71): `V[n].y = a.y += 0.0254f` (the add at each store) is 101: the game's
  b.y/c.y adds are scheduled early from loads made right after the copies; keep the three adds first.
- AIBehaviour_SimilarProgress 0x16A3E0 (73): late t/o locals after the Abs (46 diff lines in variants)
  and `unsigned short idx` read first for the segment test (83 in tryfn) are worse. The game reloads both
  pointers after the asm Abs, keeping b in ESI.
- AmbientLoopStartSkid 0x142CD0 (75): moving CONV_EXPOSE (dead `if (0) __asm`) to the end, after the pos
  stores or before the arms gives the same code: the dead asm is not a scheduling barrier.
- Func_ED6C0 0xED6C0 (73), ResetEntityTable 0x110420 (73), HandleCrashedPair 0x113890 (74): no new
  lever. For 0x113890 the Func_1084E0 stand-in conv DIFF (c pushed, game ECX) is the known esc348 trade
  for 0x114730.

## esc534: float products sharing factors, read-once loop bounds, block-scoped argument locals (2026-11-06)

Near misses 73-78; 3 of 10 moved, no MATCH.

- **Reassociated float products.** Func_ECE60 0xECE60 (CB3TableComponent): the source
  `s->invSize.y = k * 19.0f * inv * sz.y; s->invSize.x = k * 38.0f * inv * sz.y;` built ONE
  `inv * k * sz.y` product and multiplied 19 and 38 into copies of it. The game (0xECFAD..0xED000) copies k
  (`movaps xmm7,xmm0`), multiplies 19.0 (0x3A5594) into xmm0 and 38.0 (hoisted into XMM6 before the loop,
  0x399654) into xmm7, and only then `* inv * sz.y`. `float ky = k * 19.0f; float kx = k * 38.0f;` as
  separate statements gives the game's chains: 77 -> 35. Dividing (`k * 19.0f / sz.x * sz.y`) is 23 diff
  lines, a `CVec2 scale(k*38, k*19)` like the sibling Func_ECB60 0xECB60 loop 38 lines, ky/kx including inv 39.
  The same function: the i == 0 arm's `CVec2 zero(0, 0)` built after the Alloc and the Raw store (the game
  stores it right before SetupPanelEx) 35 -> 19. Left: the two chains swap roles (the game keeps y in k's own
  register, stores it at once, hoists 38.0; ours hoists 19.0 and works x in place) and the &head/&sz slots of
  the i == 0 arm; kx-first, x statement first, `19.0f * k`, `k *= 38` and pos-before-head change nothing.
- **Read-once loop bound.** C_vt_003A98A0::V02 0x2B690: the game reads g_netSession.m_numPlayers into EDI
  before the Post loop (0x2B782) and compares against it after each `Post` call; `for (i < m_numPlayers)` reloads
  it after the call. `int n = g_netSession.m_numPlayers; for (i < n)`: 75 -> 58. The game also loads
  g_game.current into ESI before the V62() call and spills V62's result; `CLink *mode = g_game.current;` before
  the call is 206 (the whole switch loses its hoisted 0xF/0xB constants: register pressure decides it), and
  `GetLapCount() <= V62()` is 62 (VC then calls GetLapCount first). Func_FE4D0 (this=EAX in the game) and the
  src Func_2AD10 (EBX) come out stack-only in this harness; CONV_STACK(full) in the stand-in changes nothing.
- **Block-scoped argument local.** C_vt_003A94FC::V02 0x15F0A0: `{ CVec4 right; AILaneRight2(.., &right);
  Emit(.., &right); }` and `{ CVec4 p; ..; q = TransformPoint(Mat(), p); }` (q declared outside): 73 -> 68
  (esc401 had tried the first block alone without a change, before the q/TransformPoint retslot fix).
  Reading live before car (`live = ((CFollowCar *)g_slotCars[m_slot].car)->m_live;` first) is -2 diff lines
  alone but 83 with the blocks. Left: MinF's spilled a/b and car/live slot pairs are in swapped order.
- **Packing goes too far with blocks.** CreateEntry 0xC2FC0: the game packs white over the number slot and
  height with black (frame 0x48); `{number + format}` `{white, pivot, SetupTextBox}` blocks (or two
  forceinline helpers in a local struct: same code) pack more (frame 0x38, 143). Not kept.
- No change: BoostFlameFrame 0x488A0 (a named `CVec2 d = corners[3] - corners[2]` after k: identical code;
  before k, c2/c3 copies, k inlined: worse). RenderLoadingFrame 0x2F650: the game evaluates the rects
  argument (EAX, `lea eax,[esp+0x18]` at 0x2F919) before the colour (ECX); a lead is the parameter order of
  Draw2DFlatRects (include/cg1/fenode.h, 0x1C75C0), not tried (shared header).

## esc535: argument-list CVec2 temporaries, a late text local, per-item pointers (2026-11-06)

- **Argument-list temporaries.** CB3HUDLap::Update 0x51230 (hud_006): in both SetText calls the game pushes
  the constant stack arguments (124.0, 0xB, 1.0, kLabelHeight) first and only then stores the pos/pivot CVec2s
  (`movss [esp+0x58],xmm0` after `push edx`). Named locals (`CVec2 pivot(1.0f, 0.5f); CVec2 pos(..);`) are
  stored before the pushes. Constructing them inside the call, `SetText(TempVec2(CVec2(0.0f, 20.0f)), ..,
  TempVec2(CVec2(1.0f, 0.5f)), text)` with `static __forceinline const CVec2 *TempVec2(const CVec2 &v) { return
  &v; }` (portable spelling of the original's `&CVec2(..)`, which VC 7.1 accepts with C4238), gives the
  game's interleave: 88 -> 69. The raw `&CVec2(..)` form scores the same.
- **Escape + late text local.** With the temporaries the g_textBank load was hoisted to the top of the block
  (ours `mov edx,[g_textBank]` right after the alloc call; the game loads it after the m_sprites[ICON]
  store). The game takes &g_textBank (LoadTextBank 0x20930's `out`), so the store through `this` may alias
  it: `void *volatile harness_escape_textBank = &g_textBank;` in harness/hud/hud_006.drv.cpp (esc506).
  Alone that is worse (85: the temporaries' stores now precede the load); with the text read into a local
  after the second AllocSprite (`const unsigned short *text = g_textBank->strings[..];`) the LABEL call agrees
  exactly: 24. The BONUS call still differs (game stores m_sprites[BONUS] and loads the text after the
  four pushes; text inline, a `spr` local, the width as a local: no change).
- **Same lever, smaller.** C_vt_003AB580::Setup 0xCD350: temporaries alone 80 (no change), title text
  local + temporaries 74, title local with named pos/pivot 77. Its driver already escaped &g_textBank.
- **Per-item pointer.** Func_77DC0 0x77DC0 (screens_011): the game stores each CMenuItem's text before its
  enabled byte (`mov [eax+0x18],esi; mov [eax+0x1c],dl`); `v->items[i].text = ..; v->items[i].enabled = ..`
  stores the byte first. Filling through `CMenuItem *it = &v->items[i];` per item gives the game's store
  order: 79 -> 56. One `items` pointer from the top of the function is far worse (117). Left: the game's
  text chains use ESI. The same function ends `mov al,1` (0x780AF) before `pop ebx`: it returns bool true
  (esc531): 83 -> 79; the caller in C_vt_003AC12C ignores it (declaration and driver stand-in updated).
- **No change** (each about 6 forms): CPartEffects::Func_12FEE0 0x12FEE0 (only the 8-matrix loop differs:
  the game spills the `-0x520 - damage` index offset and loads the model pointer into EDI; char-arithmetic
  source, a source local, a dst pointer, one `int i` for all loops: 77 or worse); TradingPaintImpl 0x1987A0
  (address-taken arg, `x = x + v`, rb/points order, char kind: 81; the game has its own 8-byte frame for
  points/kind where ours reuses the dead `arg` slot, and loads rb right after the call).

## esc537: ushort pass-through params, a member pair passed by value (2026-11-06)

- **`xor edx,edx; mov dx,[..]; push edx` at a call site = an `unsigned short` stack param, also when the callee's
  body reads the param as a full dword.** UpdateRacerSection 0x1A3110 pushes CRoadNode::UpdateLinks's key that way
  (0x1A3110+0x144); ours (`int b`) used `movzx edx, word [..]`. The esc376 note had kept `int` because the game body
  of UpdateLinks 0x1A5880 reads b with a dword load. Under LTCG the callee may: b is only passed on (to StepLink
  0x1A5910, where its single use is a ushort lane sum). Making UpdateLinks's b alone `unsigned short` cost its MATCH
  (47: a movzx before the pass-through); making StepLink's b `unsigned short` too restored it (MATCH) and 0x1A3110
  went 94 -> 82, StepLink 210 -> 212. Rule: change the whole pass-through chain, then check the end of it.
  (Cf. the reverse case at 0x85880 and SetArrow 0xC8BF0: a full-dword push means `int`.)
- **A constant member store followed by reloads of that member and its neighbour for one call = the pair is passed
  by value.** CB3OnScreenKeyboardComponent::Func_CE080 0xCE080: each arm does `mov [esi+0x14],8; mov edx,[esi+0x14];
  (mov ecx,[esi+0x10]); push edx; push ecx; call Func_CF0D0`: no store forwarding, and type is re-read although ECX
  still holds it. Writing the calls as `ShowPage(this, true, m_page)` with `static __forceinline void
  ShowPage(CB3OnScreenKeyboardComponent *, bool, CFeIdPair page)` forwarding page.type/page.index (a struct copy after
  the store) 96 -> 83. Left: the game keeps the constant 1 in EAX from the top (AL for every call, the arm-3 store
  and `cmp [esi+0x14],eax`), ours uses immediates and `mov al,1` per call. Func_CE140's single trailing call: no
  change (80).
- Negative results: 0x111750 `obj` local for the game's EBP reuse 44 -> 108 (mgr leaves its register);
  0x1E8D0's CompareEntry as a non-inline template is not LTCG-inlined (209); 0x7F1E0's Func_D0860 stand-in never
  gives textId EDX (text local first: same; CONV_STACKs dropped: a/flag go to EAX/ECX, 104).

## esc536: a corner pair as an array, one reused copy local, a row pointer for a table walk (2026-11-06)

- **A loop count the game reloads at the loop end is read in the condition.** Func_162440 0x162440 (camera/
  cameratuning): the traffic loop ends `mov edi,[ebp+0xc]; movzx eax,byte [edi+0x649b30]; cmp ebx,eax; jl` and is
  entered after `test al,al; jbe`; an `unsigned char n = ..[slot]` local spilled the count as a dword (`movzx edx,al;
  mov [esp+0x68],edx; jle`). `for (int j = 0; j < g_trafficSystem.m_36350[slot]; j++)`: 83 -> 26 (the mirror of
  esc534's read-once bound: follow where the game reads it).
- **Two CVec4 locals whose slots come out swapped in every declaration order = one array.** The same function copies
  the car's box corners m_boxA/m_boxB to [esp+0x40]/[esp+0x50]; `CVec4 a, b;` gave 0x50/0x40 whatever the order
  (function scope, per loop, b first: esc46 and here). `CVec4 box[2]; box[0] = f->m_boxA; box[1] = f->m_boxB;` fixes
  all 24 stack-slot rows (26 -> 2): an array's elements are laid out in index order, separate locals by VC's own
  order. The last 2 (pos in EDX, game ECX) went by computing `d` before reading the body pointer -> MATCH.
- **Two struct copies the game makes into the SAME stack bytes = one local assigned twice.** FindListener 0x1CA270
  (cg1/audio/audioengine) copies listener A's CVec3f to [esp+4..0xc] and later listener B's to the same slots.
  `CVec3f d = a->pos; d.x -= px; ..; d = b->pos; d.x -= px; ..` (differences in place): 88 -> 74; two locals pa/pb or
  a by-value helper: 90. Then the sum statements' order counts (VC canonicalises a one-expression `x*x + y*y + z*z`
  to the same code in all 6 orders, 74 each): `da = d.y*d.y; da += d.x*d.x; da += d.z*d.z;` 12, the other five
  statement orders 61-75. Left: the first copy stores z before y and ECX/EDX swap in the second copy.
- **A table walk whose strength-reduced pointer sits at another element offset = a row pointer local.**
  BoostFlameSide0 0x496E0 (render/C_vt_003AB368) walks g_boostSideRows (6 floats a row) with `mov eax,0x3AB040`
  (&rows[0][2]) and reads [eax-8], [eax-4], [eax], +4, +8, +0xC; ours indexed `g_boostSideRows[k][n]` directly and
  LTCG based the pointer at &rows[k][1] ([eax-4] ..). `const float *row = g_boostSideRows[k];` then `row[n]` gives
  the game's base (90 -> 80, all six operand rows).
- Negative results: CB3HUDTakedowns::Refresh 0x5A010 (92): colour assigned / at function top / before lx (186),
  pos+pivot nested in their own block (112), a separate local or none for m_nextCount (92 / 153). Func_ECB60 0xECB60
  (80): esc534's named `k*19`/`k*38` locals (94-124: unlike its look-alike 0xECE60), `for` loops (108-111), the guard
  reading `e` (80). Slot0 0x81140: calling it through the driver's plain noinline CallSlot0 keeps ours realigning
  (91). Slot0 0x7CF30: the game orders `mov edx,3` / `push 0x550cb0` both ways at D4700 sites with constant args
  (0x7028C push first, 0x70929 mov first), so the cross-jump is scheduling; a `0x109ui64` literal changes nothing.

## esc538: narrow table locals, a bool setter for `a || b` stores, splat-store order, a message's live words (2026-11-06)

- **A local holding a byte-table value is the narrow type, not int.** Utf8ToUnicodeChecked 0x1B2CE0 (cg1/string/
  unicode) read `kTrailingBytesForUTF8[(UTF8)*src]` into an `int extraBytesToRead` (as its MATCHing sibling
  Utf8ToUnicode 0x1B2C60 does); the "register allocation" note (dst in EBP and passed on the stack, size in EAX,
  where the game has dst in EAX, srcEnd in EBP and size in its argument slot) was the type: `UTF8 extraBytesToRead`
  gives the game's homes, 99 -> MATCH. `unsigned short` (ConvertUTF.c's own type) gave 14, with a `movzx si,byte` +
  `movzx esi,si` load where the game has one `movzx esi,byte`. The emitted code reads the value the same way for
  every width (`movzx esi, byte [table]`), so only the allocation shows it: when a "regalloc only" note covers a
  function with a byte-table local, try the table's element type before anything else.
- **`flag = a || b` stored ONCE through AL = a forceinline setter taking the bool.** Slot0 0x87DE0 (frontend/screens/
  screens_026): the game evaluates `ready || m_48` with branches into `mov al,1` / `xor al,al` and one
  `mov [0x550d5c],al`; ours (plain assignment, also if/else arms per esc387) stored a constant per path, and that
  made the constant 0 worth a register: VC kept zero in EBX for the whole body (`cmp [m],bl`, `sub eax,ebx`,
  `mov [edi+4d],bl`), where the game has ECX zero only up to the SetHelp call and later `mov al,[m]; test al,al` /
  immediate 0. `static __forceinline void SetW0D80Flag(bool b) { RawAt<bool>(..) = b; }` called with the `||`
  materialises the value: 92 -> 28, every zero-register row gone at once. Before that, the driver's SetArrow 0xC8BF0
  stand-in (game this=EBX, ours ESI: conv DIFF) got EBX from two longer-lived locals across its clobber calls, as
  the SetHelp stand-in beside it (100 -> 92). A Release stand-in given a real store through `this` took ESI
  instead of the forwarder's ECX: keep forwarders that the game's conv agrees with.
- **One shared splat temporary (`sc = s, _mm_load1_ps(&sc)`) orders the stores; the comma macro inside another
  splat's argument stores the OUTER scalar first.** CamReseed 0x15B320 (camera/C_vt_003A93D0): the game stores t,
  dt, t, e, e to [esp+0xc]; `SPLAT_MUL(_mm_add_ps(vel, SPLAT_MUL(diff, t)), dt)` stored dt first. `dv = SPLAT_MUL(diff,
  t)` as its own statement and the m_1d0 update before np give the game's order: 98 -> 87. A forceinline SplatMul
  with its own float per call split the slots ([esp+8], 106).
- **Behaviour (0x2A720, gamemodes_013): a struct local's spilled words are its fields.** Func_2A720 stored the Send
  result and Key() at [esp+0x40]/[esp+0x44]; the 0x38-byte peer message lives at [esp+0x14], so they are msg.d[11]
  and msg.d[12] (the draft discarded both as `(void)`), as the sibling Func_6A480 0x6A480 writes them before Post.
  Copied to every player at +0xB88, so the old build sent players a message with two stale words. 98 -> 94, then
  `id == slot.id` (the game's `cmp esi,[ecx]`) 91.
- Negative results: DrawGlowPool 0x42BC0 (98): right/up declared in the other order (98, slots unchanged).
  NewestSaveSlot 0xD29C0 (104): the fill loop unrolled by hand in the game's load order (141: the arrays leave
  memory entirely; the loop keeps them in the frame). UpdateDoppler 0x1489B0 (109): the dead ClampF before the car
  and index reads (120). Func_2A720: the slot search before `other` (126), a named delta (91).

## esc539: naked /GL CRT stand-ins read as memory-clean, named CVec2 operands, a missing null test

Report build/reports/esc539.txt; scratch build/agent_esc539/.

- **A naked `__asm` stand-in compiled with /GL is memory-clean to LTCG's callers.** CB3HUDCrashStyle::Init
  0x4F020 calls CTexDict::Find 0x2DDF0 twice; the game reloads `g_hudTextures` (`mov esi,[0x4D1FE0]`) before the
  second call, ours kept ESI. Find's harness body is the game's (read-only loop) and calls `_stricmp`, whose stand-in
  in harness/hud/hud_standins.h is a naked asm block (esc496 XMM clobbers). The game's _stricmp 0x244C51 is CRT code
  outside LTCG, so every LTCG caller assumes it writes memory. With `#define HUD_STRICMP_NOGL` before the include
  and an opaque C body in hud_001.stricmp.nogl.cpp (as widgets_007.stricmp.nogl.cpp did for esc359), the reload
  appears. Score unchanged by itself (115: other rows moved), but needed for the body fix below. The guard leaves the
  other 25 includers of hud_standins.h unchanged; TUs whose game code reloads a global after Find/_stricmp can opt in.
- **An extra 16-byte local holding `(w, const)` = a named CVec2 the game reuses.** 0x4F020's bar placement stores
  width and 27.0 into [esp+0x28]/[esp+0x2C], computes `size * CVec2(0, 0.6)` with the y half folded to one constant
  (16.2 at 0x3B20B8) and copies the local into bar->size. `CVec2 size(width, 27.0f); ... bar->pos = CVec2(-30,-10)
  - size * CVec2(0.0f, 0.6f); bar->size = size;` instead of two `CVec2(width, 27.0f)` temporaries: 115 -> 22, frame
  0x24 as the game. Left: the game stores m_progress before the g_hudTextures load and reloads m_root after each
  sprite store (ours hoists both; a second Init call site with the other widget 0x3FEF88 changed nothing).
- **Behaviour: CB3VSelectComponent::Release 0xF1DB0 frees its bar sprite without a null test** (0xF1EE8: `mov
  eax,[ebp+0x5C]` straight into the inlined FeFree). Removing our `if (d.bar)` took 129 -> 78. The up-counting
  `cmp eax,9; jl` loop counter is still unsolved (for with p++, while, `&d.sprites[i]` per iteration, per-element
  references, `layer + 3` inline, counter declared first all give dec/jne).
- Negative results: DrawBoostSprite 0x49E40 (94): `LerpF(tuneA, 0.22f, g*k)`, the x components held in locals and
  stored after the uvs, CVec2-constructor corners, the grow expression inline: none moves corners[0] after the grow
  chain. BlendKeys 0x163440 (22): in-place `d -= a; d *= t; a += d` and a value `a` with Vec4Sub/Vec4Add are worse
  (30/29 rows vs 13). Func_18D790 (121): the `m_19bd != 0` flag as a forceinline helper's parameter (needs
  inline_depth(1) for that function: inlined, still setne into [esp+0x13]), ternary and if/else bool forms, and the
  key/flag/out/idx declaration order are all unchanged.

### esc540: loads above stores, three-operand asm max, shared switch tails by goto

1. **A game load placed ABOVE a store through another pointer is in that order in the source.** VC does not move
   a load above a store it cannot prove disjoint (no type-based aliasing), so when the game reads `[this+0x1d0]`
   (the velocity for a Length) before `mov [contacts],0`, the read comes first in the source: Func_11BC60 0x11BC60
   `float speed = v->m_vel.Length();` before `v->m_contacts->count = 0;`, then `q.w = speed + step` where it was:
   46 -> 26 (the whole-statement move `q.w = Length() + step` before the count store was worse, 75: q.w's store
   then also moves up).
2. **`movss xmm0,a; maxss xmm0,b; maxss xmm0,c` with no stored intermediate = ONE asm block over three operands**
   (math_001's MaxF3), not nested asm MaxF (that stores the inner result and reloads it): FxInit17EE00 0x17EE00
   (0x17EF83) `FxMaxF3(cx, cy, cz)` (the first argument is the operand loaded first), 129 -> 67 together with (3).
3. **Game `movss xmm4,[K]` hoisted far up + `comiss xmm4,x; jb else` where ours has `comiss x,[K]; ja`:** write
   the test as `x <= K` (the if-arm is the small one): 0x17EE00 135 -> 129 alone; `!(K < x)` and an `eps` local
   are not the same (135/136).
4. **Several switch cases that jump into another case's code** (game `jmp` from case 22 back into case 19's
   FindCarIndex call, one shared `mov eax,0x4ea` arm) = the cases set a function-scope local and `goto` a label in
   the first case: FormatGoalText 0x81BB0 136 -> 106 (cases 22/25 `id = CarAOf(..); if (id != 0) goto carText;`).
   VC 7.1 does not cross-jump these tails on its own (three written-out copies stayed). Left: ours lays the
   labelled block out after the switch where the game keeps it inside case 19.

Not moved (esc540): UpdateSlot 0x146FA0 121 (the game re-copies `[car+0xB0]` for the speed test; a different access
path `*(CVec4 *)((char *)car + 0xB0)` is still CSE'd; the dead `bool` byte at [esp+0x17] (`along > 0`, 0x14747F)
survives neither as an address-taken local nor as a struct member: VC drops both), RenderLobbyCube 0x3FEE0 122
(declaring every local up front in the game's slot order: same code), DrawFeCellTextXformA 0x1C3DB0 126 (no pivot
local 142, `at = *pos + *offset * pivot` 126, pivot before the early return 135, `at = *pos; at += off` 132).

## esc541: a memory-writing Length stand-in, reload-after-store by a second path, `x*k + k` folding, esc164 walks (2026-11-06)

1. **Call order kept before an opaque call = the earlier callee writes memory.** CFlowTimer::Update 0x15D340 calls
   CVec4::Length 0x13C10 (`call 0x13c10` at +0x113) before the asm-bodied operator- 0x11570 (+0x129); ours called
   Length after it whatever the statement order (`len` before or after `pull`, a separate `damp` statement): c2
   sank the call to its single use because the harness stand-in `inline __declspec(noinline) float
   Vec4LengthPlain(..) { return v.Length(); }` is memory-clean (its bytes equal the game's). One store to a sink
   global in the stand-in (`g_lenClobEsc541 = 0;`) keeps the call in source order: 104 -> 66. spillscan agrees
   (0x13C10: 9 of 46 callers spill around it, kept 0: clobber-all). A COMDAT (`inline noinline`) stand-in is not
   enough (esc517's lab: COMDAT calls do not make callers reload). Use when the game calls a header copy earlier
   than ours and an opaque call sits between.
2. **Reload right after a store = a second access path.** The same function stores `*vel += acc` (`movaps [edi],xmm1`)
   and reloads `movaps xmm1,[edi]` for `out->pos += *vel * dt`; ours forwarded the register. Writing the read as
   `*(CVec4 *)((char *)this + 0x150)` (vel is a local `CVec4 *vel = this + 0x150`) gives the reload: 66 -> 47.
   Without a store in between the second path is still CSE'd (esc540's UpdateSlot; here: CB3PlayerCar view
   0x18E3E0's `m_seg->m_track` after the switch, and CalcCatchupSpeed's racer->m_car tail both stayed CSE'd).
   Declaring `vel` after `len` moved its `lea edi,[ebx+0x150]` to the Neg push (47 -> 39); LeaveSubState 0x167C90's
   real body (race_003 MATCH) in the driver instead of a volatile/g_fp() shape gave the game's ESI/EDI set-up
   order (39 -> 37). The tail `(b - a) * s + a` with `a` loaded once into a register = `float from = a;` (121 -> 104).
3. **`x * K + K` with one literal K is folded by c2 to `(x + 1) * K`** (addss [1.0] then mulss [K]); the game's
   `mulss xmm2,xmm1; addss xmm2,xmm1` with K loaded once = the product as a named local, then `+ K` in a second
   statement (CalcCatchupSpeed 0x1734C0 0x17363B: `float boost = car->m_155c * 17.8816f; m_9dc = boost +
   17.8816f;`). `float k = 17.8816f; x*k + k` still folds. Same function: a per-case `car` local (`car = o->m_car`
   in cases 0 and 1, the tail reads `car`) gives the game's `sub esp,8` two-slot frame, and `(mode != 8) ?
   table[mode] : 2` the game's table-load-first arm order: 148 -> 139.
4. **esc164 do-while for a walk whose exit is a goto.** RoadLinkReaches 0x178630's link-0 walk (top test
   `cmp al,0xff; je` and a `jmp` back) = `do { if (id == 0xFF) break; if (!clear) break; s0 = ..; if (s0 ==
   target) goto step; ..advance.. } while (s0 != target);` (the bottom test is decided by the goto, so it folds to
   the jmp); with the outer loop as `if (count > 0) { nodes = ..; do { .. } while (--count > 0); }` (both tests
   jbe in the game): 125 -> 120. The outer form alone was 149 (esc408).

Harness: TriangleBoxTest 0x1B1050 (math_001 MATCH) now has its real body in harness/vehicle/C_vt_003B1108.tbt.cpp
(esc510 recipe): conv DIFF -> SAME for Func_1073E0 0x1073E0, score unchanged at 124 (its remaining rows are XMM
allocation in the hit arm and slot swaps).

Not moved (esc541): DrawBoostFlames 0x4AE40 71 (the BoostFlameSide2 call passes y in XMM5 in the game, m_500[4]
in XMM7 in ours: decided by Side2's own body, whose first statement already uses y), Select 0xEAA10 136 (the game
hoists 0x571B44/0x571AEC/120.0 into XMM3-5 after the count guard; ours hoists nothing in that loop, not even the
120.0 literal; locals before the loop 150, file-static globals 137), Func_EB5E0 0xEB5E0 98 (x read before the 1/w
store inside FeListTextAt: 187), 0x18E3E0 153 (char-offset re-read of seg/node after the switch: still CSE'd).

## esc542: a default arm that keeps the case-0 test, colour scaling through a float[4], esc500 confirmed (2026-11-06)

1. **Explicit case 0 sharing default's block (0xE7640 145 -> 112).** The game dispatches
   `sub ecx,0; je C0; dec ecx; je C1; dec ecx; jne C0` with case 2 laid out first, then case 1, then C0. Both
   `je` (mode 0) and the final `jne` (default) go to C0, but 0 is still tested, so at lowering `case 0` and
   `default` were separate arms whose code merged later (the "which labels survive" rule above: labels grouped
   with `default:` are dropped). Source: `switch (mode) { case 2: {..} break; case 1: {..} break; default:
   mode = 0; case 0: {..} }`: the dead store keeps default as its own arm, which falls into case 0. With
   `case 0: default:` (or `default: case 0:`) VC emits only `dec; je; dec; je` and lays case 0 out first
   (esc235's 184). PickRegionBase (C_vt_003AB4D0, inlined at 0xE1E0C, and GetLayoutPointAt 0x1587E0) has the same
   dispatch from `case 0: return 0; case 1: ..; case 2: ..; } return 0;`. Scan: build/agent_esc542/scan_sub0.py
   finds the shape in 7 NONMATCHING functions (0xE1CA0, 0xDF960 x5, 0xDA0B0 x2, 0xD8530, 0xDB4E0, online
   0x9D580/0xAA4D0): check each before writing `case 0: default:`.
2. **esc500 again (0xE7640 112 -> 104).** FindNextCar 0x158B10 (cls=EBX, cur=EDI, limit on the stack;
   the real camera_005 body is the stand-in) took cls on the stack because Func_E7640 holds the aligned frame
   (CONV_ALIGN16_OBJ) and called it directly; calling it through `inline int FindNextCarInl(..)` gives conv SAME.
3. **Scaled colour through a local array (Construct 0x17E8A0 161 -> 123).** The game loads a colour's four
   floats w, z, y, x (xmm1-4) and then multiplies and stores z, y, x, w. Four named scalar locals (`float w = c[3],
   z = c[2], ..`) in that order are re-scheduled by VC (loads w, y, x, z); `float t[4]; t[3] = c[3]; t[2] = c[2];
   t[1] = c[1]; t[0] = c[0];` then `d[2] = t[2]*255; d[1] = ..; d[0] = ..; d[3] = ..` keeps both orders.
   Same constants as locals before the loop or as a parameter: no change; a CVec4 copy: 557.
4. **Array member through its owner (123 -> 102).** `FxScale255(s.colB, s.def->colB)` with a `const float *c`
   parameter folded the loads into `[eax+0x30]..[eax+0x24]` but left a dead `add eax,0x24` (the pointer value)
   in each of the four unrolled blocks; a helper taking the `const SFxSparkDef *` and reading `def->colB[k]` has
   none. `const float (&)[4]` parameters do not help (123).
5. **Not moved:** 0x114730 (mask loop: goto, do-while, while, local or reference mask, unsigned i, comma
   condition: 159 or worse; the game hoists mask-lo into EBX and re-reads mask-hi), 0x1A6680 (game this=EDI,
   pos=EBX, k=ESI; ours ESI/EDI/EBX: declaration orders, return forms, links local, one `*pos` store per pick:
   168 or worse), 0xE84E0 (prog/u/ct scoping and a separate loop `d`: identical code; the game keeps prog in its
   own slot, ours parks it in dt's argument slot).

## esc543: a reference accessor keeps a neighbour load below a store, `short` node values, a memory-opaque real callee (2026-11-06)

Report build/reports/esc543.txt. 0x194EE0 129 -> 94, 0x1772A0 135 -> 122, 0 MATCH lost (ai_016 61/82, score 9 TUs).

- **`+=` through an inline reference accessor.** DetectAndScoreNearMiss 0x194EE0 adds the points to +0x4C and +0xB8:
  the game `mov edx,[esi+0x4c]; cvt..; add edx,eax; mov [esi+0x4c],edx; add [esi+0xb8],eax` (0x195126..0x195136), ours
  loaded +0xB8 next to +0x4C and stored both. `ProgressPointsA((CRaceProgress *)p) += n;` (include/score/combo.h:
  `inline int &ProgressPointsA(..)`, the form the matched takedown scorer uses at score.cpp:763) then `P_(int, 0xB8)
  += n;` gives the game's memory-form add: the store through the inlined reference is not related to the +0xB8 load
  by base+offset when the scheduler runs, so the load stays below it. 129 -> 94 (scores.tsv's 172 was stale). Did
  not help the same function's other order difference (+0x429 read after the +0x134 store in the game, right after
  the Max call in ours): level and flag through `inline signed char &` / `bool &` accessors, 94 both.
- **A `short` node gives the 16-bit load and one store.** AILaneStep 0x1772A0 steps *a/*c by ±total with a wrap:
  game `mov dx,[ebx]` before `test ax,ax` (back), `movzx edx,dx` only on the wrap path, `mov [ebx],dx` once at the join
  (no movzx after the wrap's Clamp/idiv result). `int na = (unsigned short)*a` (135) movzx-loads; `unsigned short`
  (139) also re-extends; `short` (local or a forceinline LaneStepNode's param, both 122) gives both. The game's
  `xor edx,edx` before each 16-bit load is still missing (the zero-extend idiom of a 16-bit value into a full
  register: see esc537 for its call-argument form); an int-returning helper (135) did not produce it.
- **A real callee the game treats as memory-opaque.** CPartFxEnd::Func_12CEF0 0x12CEF0 (168): the game loads m_model and
  `ent[n].b.y` (XMM2) before the second PartAnchor 0x128C30 call and keeps n in EBX; ours sinks the float load past the
  call (PartAnchor's real body writes only its return slot, so LTCG may), which keeps m_model live across the call in
  EBX and spills n (frame 0x84 vs 0x74). Probe: a `*(volatile int *)&s_probe = 1` at PartAnchor's end gives 168 -> 70
  (frame, n=EBX and the early loads all right). Not applied: PartAnchor MATCHes and the probe adds instructions. The
  game's reason is open: PartAnchor calls nothing; its `float t = s; _mm_load1_ps(&t)` splats are inline expansions
  (memlab case 3 in esc517 is the nearest lab shape). spillscan.py 0x128C30: 8 sites, kept 2, spilled 5 (not a
  clobber-all COMDAT). Next step for whoever takes it: a harness-only opaque copy of PartAnchor for this caller is not
  possible while the real body sits in the same TU; try the memlab with a CVec4-returning leaf with an address-taken
  float local.
- **Tried, no change:** 0x174740 (esc541's lead) e0..e3 written through a forceinline out-pointer pair helper: ushort
  217, unsigned 150 (the stores do not stop the m_track CSE); 0x163A90 the three Hermite estimates through one
  forceinline helper (179, the 3.0/0.5 constants still load after the loop guard); 0x2A180 `int none = -1, n3 = none..`
  before the loop (155, propagated); 0x38D10 a function-scope `CVec4 neg = -col; negCol = neg;` (174, identical: the
  shared slot is operator-'s own temporary).

## esc544: a dead store kept by a second access path, a by-value __m128 sharing a return slot, esc542's dispatch scan (2026-11-06)

1. **A store the C makes dead, kept by the game (Func_E1CA0 0xE1CA0 50 -> 28).** The game stores
   `m_28c += dt` (`movss [ebx+0x28c],xmm0` at 0xE1CCE) and then the fraction `m_28c -= (int)m_28c`; VC drops the
   first store as dead when both statements use the same lvalue expression (`*(float *)(this + 0x28C)`), also with
   both through one pointer local (esc412). It keeps it when the two statements use DIFFERENT access paths: the
   first through a pointer local (`float *blinkT = (float *)((char *)this + 0x28C); *blinkT = *(float *)((char
   *)this + 0x28C) + dt;`), the second through the raw field (`*(float *)((char *)this + 0x28C) -= (float)(int)
   *blinkT;`). The reverse assignment (raw first, pointer second) drops it again (62). Same family as esc505/518/531
   (VC's CSE and dead-store elimination compare expression trees, not addresses). Operand order: `*blinkT += dt`
   loads the field first (34); `field + dt` written explicitly gives the game's `movss dt; addss field` (28).
   Then scale declared before origin in both Init arms put the zero pairs in the game's slots (20).
2. **A by-value __m128 parameter of a forceinline helper shares a return slot (FxHit183EF0 0x183EF0 140 -> 129).**
   The game puts the first VelocityAt return temporary in vel2's slot (+0x60, and the copy of the second result
   onto itself). esc248's FxImpact (MATCH) form works here too: `__m128 vel2 = carB->VelocityAt(&p).v;` passed by
   value to a `static __forceinline` helper that holds the rest of the block (its uses `(CVec4 *)&vel2`); frame
   0x78 -> 0x68 = game. Variants: the helper param `const __m128 &` gives 140 back (no sharing), both velocities
   as unnamed by-value args 199, a `CVec4` by-value param does not compile (C2719, aligned formal), returning
   `d` by value instead of through a `CVec4 &d` out-param adds a 16-byte slot (211). A forward declaration of the
   forceinline helper above the caller is enough (the body follows the function). Still open: the second
   temporary at +0x20 instead of +0x60, vel1/d slots swapped in every declaration order.
3. **esc542's dispatch rule is already satisfied in all its scan hits.** 0xE1CA0, 0xDF960 (5 sites), 0xDA0B0,
   0xD8530, 0xDB4E0 expand PickRegionBase (`case 0: return 0; ... } return 0;`) or screenlayout.h's LayoutBase
   (`default: base = 0;` as its own arm): our builds already emit `sub r,0; je; dec; je; dec; jne` at every site
   (rows marked `!o` in the big functions are the same sequence moved). A wider scan (build/agent_esc544/
   scan_sub0b.py: `sub r,0` / `test r,r` / `cmp r,0` + `je X` + a `dec` chain ending in `jne/ja X`) finds no
   other NONMATCHING function: only those and the two online ones (0x9D580, 0xAA4D0).
4. **Store order in an unrolled record fill (Burst 0x186E70 113 -> 106).** The game stores the segment's velocity
   in index order (`seg[4]=v.x; seg[5]=v.y; seg[6]=v.z; seg[7]=v.y`, v.z loaded early into XMM2); the draft had
   seg[7] before seg[6]. VC keeps source store order here: write the stores in the game's order.
- **Tried, no change:** 0xE1CA0 list/count declaration order, m_count stored before m_0c (20); 0x186E70 `extra` as a
  named __m128 (106: the game's top slot 0xe0 for extra is not that); 0xCF820 `arrowScale * size` commuted, scaled
  and tint in `{ }` blocks with pts declared late (165, identical code).

## esc545: a shared load cannot be sunk into one arm, a COMDAT TransformPoints, one ternary per switch case (2026-11-06)

Report build/reports/esc545.txt; scratch build/agent_esc545/ (vscore.py: variants.py with `--score all` per variant and
any list of VAs, so a callee variant's effect on its callers shows). 0x12CEF0 168 -> 111, 0xC7CF0 151 -> 114, 0xF9410
161 -> 119, 0x87600 155 -> 55; 0 MATCH lost.

1. **esc543's "memory-opaque PartAnchor" is a caller shape.** PartAnchor 0x128C30 calls nothing (leaf, aligned frame,
   address-taken splat locals only), so no COMDAT / non-LTCG / asm callee can make it opaque, and the esc543 probe
   store is not the game's state: it costs EdgeAnchor 0x12D460 26 -> 40 (the game keeps m_model in EDI across
   PartAnchor there). In 0x12CEF0 the else arm's `float ey = m_model->ent[n].b.y;` before the call was sunk past the
   (memory-clean) call; written ONCE at the loop top and used by both arms (`PartAnchor(..).y - ey` / `ey -
   PartAnchor(..).y`) it cannot be sunk into a single arm: n stays in EBX, frame 0x74 = game, 168 -> 111. Per-arm
   locals (168) sink again. Left: the game's load sits inside the arm, ours above the arm test (the original's form
   is still open). Rule: before believing a callee is memory-opaque, check other callers of it in the game (a reload
   of a `this` field after the call there?) and try a load shared by both arms.
2. **TransformPoints 0x48090 is a COMDAT (`extern inline` in render_024.cpp).** FeArrowDraw 0xC7CF0 and
   DrawFeIconSprite 0xF9410 keep their 0.0 constant in XMM0 and re-xor it after the call (0xC7ED7, 0xF9612); ours kept
   it in XMM4 across the call (the real body uses XMM0-3 only, so LTCG let it live) and re-xored XMM4 after each
   Set2DTexture callee. As `extern inline __declspec(noinline)` (esc514: a COMDAT call is clobber-all for the
   callers) 0xC7CF0 151 -> 114, 0xF9410 161 -> 119, TransformPoints itself still MATCH, C_vt_003AB4D0's two callers
   (0xD7A10/0xD7B25 sites) unchanged. spillscan gave no signal (4 sites, kept 0, spilled 0): the evidence is a
   constant rematerialised right after the call where a register-transparent callee would let it live. A sign to
   check in xmmclobber-quiet functions: our zero/constant in XMM4+ re-created after unrelated calls.
3. **One `cond ? a : b` text pick per switch case (Func_87600 0x87600 155 -> 55).** Every case of the game loads
   g_textBank before the flag's `je` and stores text/enabled/highlight through an induction pointer at the LAST field
   (EDI+0xD); cases 1/2/4 then show the same store run in both arms (VC duplicates a short tail that ends in a jmp),
   case 8, which falls into the loop end, keeps one shared tail. Written as if/else arms with three field stores
   each, ours biased the pointer to +0xC and hoisted the constant 8 (switch bound, stride, case-2 store) into EBX;
   `SetMaskItem(&items[count], cond ? strings[a] : strings[b]); m_pad2c[count] = k;` with a forceinline setter gives
   the game's pointer and immediates. Left: count/scratch ECX/EDX swapped.
- **Tried, no change:** 0xC7CF0 six-float CMatrix2D ctor (115), direct init (118), m.t.x/y separately (135); 0x87600
  `bit & m_24`, do-while bit loop, unsigned count (55), unsigned short count (203).
- **Not reached / no lever:** 0x14A710 (8 pooled constants hoisted in the game; pure allocation), 0xD5AD0 (game
  re-shifts layer<<4 per free from a reloaded copy), 0x1B1370, 0x769F0.

## esc547: a pragma-scoped wrapper instead of a function-wide inline_depth(0) (2026-11-06)

Report build/reports/esc547.txt; scratch build/agent_esc547/.

- **The pragma blocks every inline, forceinline too.** CalculateNearEdgePosition 0x1778C0 sat under
  `#pragma inline_depth(0)` so the game's out-of-line CVec4::Normalise (0x11640) call came out; esc436 had to write
  out NearLaneCheck (the inlined RoadLaneCheck copy) and ClampF by hand, and the hand copy never got the game's
  register homes (176/170). Moving the pragma onto a one-line wrapper only:
  `#pragma inline_depth(0) static __forceinline void NormaliseOutOfLine(CVec4 &d) { d.Normalise(); } #pragma inline_depth()`
  and calling `NearLaneCheck(...)` again gave 170 -> 4 at once (together with the m_seg re-read below). The
  wrapper is inlined into the caller (which keeps the normal budget) while the call inside it stays out of line
  (the esc254/esc517/esc524 recipe, here used to LIFT a function-wide pragma). Check every other function under a
  function-wide `inline_depth(0)` whose notes say "written out: inline_depth(0) blocks __forceinline".
- **Spill order = declaration order.** The game spilled rnode before rseg before the RoadLaneCheck call; declaring
  `unsigned short rnode` above `CRoadSeg *rseg` swapped our two stores (4 -> 2).
- **Loop-head temp.** `CRoadTrack *track = rseg->m_track;` then `track->m_nodes[rnode]...` (instead of
  `rseg->m_track->m_nodes[...]` twice) moved the m_track temp from EDX to ECX: 2 -> MATCH.
- **A field the game re-reads after both arms of an if (MATCH_VOLATILE).** The game reads `this->m_seg` in each
  side arm (for the start point) and again after the join (`mov ecx,[ebp+8]; mov ebx,[ecx+0x1d4]`); ours keeps the
  arms' load. A plain read, an `int *` cast, a `CAILaneView **` access path in the arms, or a `this` cast: all
  CSE'd (55-57); `*(CRoadSeg *MATCH_VOLATILE *)&v->m_seg` is the only form found (kept, documented in the source).
  The sibling CalculateEdgePosition 0x177B90 shows the same re-read of +0x1D4 after stack-only stores, so the
  real cause is likely shared (not found).
- **SetPromptTexts 0xCBE40** (191 -> 181): `Raw<char>(0x94) = prompt` after the g_feTexDict.m_textureId load
  (game store order, 183), and `void *volatile g_escFont547 = &g_font;` in the driver: the game loads g_font after
  the +0x84 store (esc506). Other AB5A0 scores unchanged (0xCC080 242, 0xCC440 1723, 0xCCC90 159).
- **Tried, no change:** AILaneLength 0x1742F0 (178): compound `while (id != 0xFF && ClearAheadInline(..))`
  (identical code), a ClearAhead copy reading `g_roadSegs[id].m_track` per use with the node table read once
  (identical: c2 CSEs the re-reads; the game's in-loop `mov eax,[edx+0x60ea30]` reload is not a source access
  path). StepLaneSpan 0x1A3470 (170): `end` declared before the FindLink calls (231), the next point in a local (183).

## esc546: a local that reuses a dying param's register costs the register param (2026-11-06)

FxCarEffects 0x185360 (physics/corona): game `car` in EBX direct (callers 0x183A95/0x183AA6 load car into EBX and
push fx, flag), ours `push ebx; mov ebx,eax` (car in EAX). No aligned ancestor was involved (FxCar186030 under the
same caller keeps its EBX fx). Bisecting the body with `#ifdef` blocks (14 s per build with the TU's harness
command) put the cause in the rumble tail: `racer = car->racer` was read after the two dot products, car died at
that load, and the allocator reused car's register for racer (`mov ebx,[ebx+0x13f4]`, then
`mov ebx,[ebx+0x27d0]` for the pad). Any other write to the home register makes LTCG pass the param in a scratch
register (R3). Checks:
- a dummy `car->m_198 = 0` at the end of the function (car live to the end): conv SAME, racer in EAX;
- `SFxCarEffRacer *racer = car->racer;` as the FIRST statement of the block (the side/roll dots still use car after
  it): conv SAME without the dummy, racer and pad in EAX as in the game (0x185D65, 0x185E07); the scheduler still
  places the load after the dots, as the game does;
- the racer read just before MinF, the pad as a local or inline in both FxJolt calls, no racer local at all: still EAX.
Score 1496 -> 750 with the rewrite, caller 0x1839E0 160 -> 111 (its own conv DIFF was this param).
Rule: game EBX (or ESI/EDI) param direct, ours copied from EAX, no aligned ancestor: find the write to the home
register in our listing; if it is a local loaded through the dying param, read that field at the top of its block.

Other findings in the same function (1496 -> 662 in total, NONMATCHING):
- CVec4 copies from car fields as `CVec4 A; A = car->m_160;` (operator=, one movaps); `CVec4 A = car->m_160` copy-
  constructs with four integer moves.
- The skid block's off/P/upY locals in their own `{ }` scope: frame 0xd4 -> 0xb4 (game 0xa8; the game shares 0x40
  between off/upY/Q1/N/W and 0x60 between P/V0/V1).
- `V0.z = (rnd->Float() - 0.5f) * 20.0f;` before `s = MinF(1.0f, sv * 10.0f);` keeps the step on the x87 stack (the
  game's fmul after the MinF argument stores); a `vz` local spills it (750 -> 691).
- The dead side clamp: `side = ClampF(-side, -1.0f, 1.0f)` (the game's `xorps; subss`, as FxHitEffects 0x184590);
  the asm keeps it.
- SpawnSparksAlongLine 0x181A80 takes `bool a, bool b`: callers push the raw dwords (0x180CB6..0x180CBB a from a
  `mov al,1 / xor al,al` select, 0x185775 the flag byte): 0x185360 691 -> 662, 0x181A80 613 -> 585, FxWheelEffect
  0x1807C0 345 -> 368 (a register-allocation shift from its entry; kept for the right types).
- Not solved: the redundant `count = 0` store for t <= 700 (ternary: no change; `else count = 0`: 772), the smoke
  arm's generator steps (the game reloads [esi]/[esi+4] at every step), the JoltLarge `lea ecx,[eax*4+..]` pointer.

0x1C4FA0 FeTextRectsB (cg1/render2d_005) 152 -> 149: the first glyph lookup through a TU-local
`FeFindGlyphInt(const CFont *, int c)` with `g->code != (unsigned short)c` gives the game's `movzx eax,word ptr [eax]`
and `cmp word ptr [ecx+0x1c],ax`; comparing as int (`g->code != c`) gives `movzx ebx,word; cmp ebx,edx` (161).
The shared cg1/font.h CFont::Find (unsigned short) is unchanged.

## esc548: lifting function-wide inline_depth(0) regions tree-wide (2026-11-06)

Report build/reports/esc548.txt; scratch build/agent_esc548/ (regions.py lists every function-wide
`#pragma inline_depth(0)` region with the FUNCTIONs inside and their status; 23 regions hold a NONMATCHING function
outside the lowprio TUs).

- **Hand-written expansions back to the real header inlines.** IntersectSegmentTriangle 0x1B2230 (cg1/math_001) sat
  under inline_depth(0) because the game calls CVec4::Dot 0x13C60 out of line for its LAST product only; the other
  three dots and both crosses were SEG_DOT/SEG_CROSS macros. With `SegDotOutOfLine` (forwarding wrapper under the
  pragma) for the last product and `e1.Dot(p)`, `Vec4Cross(d, e2)`, `Vec4Sub(*v1, *v0)` for the rest: 34 -> 9 (the
  CVec4 temporaries give the game's pointer-load registers), then `e1` computed before `e2`: MATCH. A macro that copies
  an inline's body is not the same as the inline: the inline's by-value CVec4 temporaries change allocation.
- **Wrap only calls that would otherwise inline.** Func_129D00 0x129D00 (physics_002) out of the region: CMatrix
  operator* 0x116E0, SignedAngleAbout 0x10C3B0, Func_129640 and MarkPart 0x128830 all stay calls at the normal depth
  by themselves (size/budget), so they need no wrapper. A wrapper is not neutral for such a call: wrapping
  SignedAngleAbout moved its argument `lea` after the `push` (37 -> 43). Check first with a plain call at the normal
  depth; add a wrapper only for a call that then inlines (header inlines like Dot/Length/Normalise).
- **A float param passed as a dword: `*(void **)&param`, not a union copy.** 0x129D00's
  `union { float f; void *p; } bits; bits.f = duration;` took a stack slot (`movss [esp+0x10],xmm0`) that shifted the
  part index and clamp slots by 4; the game pushes the param's own slot (`mov edx,[ebp+0xc]; push edx`):
  `g_trackAudio.Func_14D8A0(pos, *(void **)&duration, false)` 37 -> 20.
- **Regions that must stay function-wide** (the wrapper form was worse, reverted):
  - AILaneLerp 0x178AD0 (ai_016): with Normalise/SegLength wrappers the two arms' `out` stores were no longer merged
    into the After set-up (11 -> 35); one store after the if/else gave 81 and moved its caller AISplineEval 0x1792F0
    9 -> 136. The pragma on a function changes more than the inlines inside it.
  - Func_12A8B0 0x12A8B0 (physics_002): Length wrapper + FindPartId/ClampF expanded 205 -> 222: ours then hoists the
    `g_frameTime * 100` step out of the angle loop (the game recomputes it per pass); a byte-offset angle loop
    re-reading m_pose 223.
- **Same code, kept for readability:** 0x169D70 (AbsInt from maths.h instead of a hand-asm copy, Dot wrapper: 10),
  Distance 0x175930 (rel.Dot(d) instead of the hand dot, Normalise/SegLength wrappers: 7).

## esc549: a stack-only stand-in hides a register-param target; pointer walks with the counter first (2026-11-06)

- **Func_2AD10 0x2AD10 210 -> MATCH.** The game passes `mode` in EBX (unsaved: the body never writes EBX); ours
  took it on the stack. Two causes, both needed:
  1. The body (esc546-style: whatever takes the param's register). The served-id scans were written with an
     index local `served[k]`, which LTCG folds into `[mode + k*4 + 0x24]` and keeps `mode` in the register the
     game uses for the scan pointer. Written as the game walks them, `int k = 0; int *s = served; for (; k < 8;
     k++, s++)` (counter set FIRST: the game's `xor ecx,ecx; mov eax,ebp`; with `for (int k = 0, ..)` after
     `s = served` the copy comes first), the store of a free slot through another access path
     (`((int *)(m + 0x24))[k] = p->id`: the game's `[ebx+eax*4+0x24]`, esc505), and `id` read before `served`
     is formed (id = EDI, served = EBP as in the game; the other order swaps them), mode became a register
     param (EDI first, EBX once the callee below was faithful).
  2. The callee stand-in CNetPlayer::SendSnapshotStep (0x1024C0, game snap=EAX, this=ESI, data on the stack,
     ret 4) was an opaque `g_fp()` body that LTCG gave `this` on the stack and snap in ECX: the call site
     pushed p, so p needed no callee-saved home and the whole allocation shifted (132 -> 94 for this
     function alone, the state machine V02 0x2B690 58 -> 39, 0x2A720 98 -> 91). Fix: the real body from
     src/net/C_vt_003AC6E8.cpp (MATCH there) with its two callees (PostSnapshotMsg 0x104370, CNetMsgBlob::Post
     0x1043B0) copied into the driver under TU-private names (esc510). standinaudit --conv did not flag it.
  Then: `done = true` before `g_snapshot.FillHeader()` (the game's byte store sits in the call set-up), the
  receive arm last (`if (!flag) { ..; return false; } ReceiveSnapshot(); return true;`: the game's arm jumps
  forward to the receive call), and the flag written once from a bool local (`ok = 4F8 ? cond : false` as an
  if/else into `ok`, then `m48 = ok`: both tails store AL). Worse: `m48 = a && b` (69: `mov eax,1`/`xor eax`),
  a forceinline bool setter (23, no change for the AL store).
- **CAudioGame 0x13EA20 210 -> 102.** A hand expansion of a header `__forceinline` member
  (CMusicPlayer::SetMode) works on `m_music.field` (every access `[ebp+0x34c8+off]`); the game expands the real
  inline with `this` = `lea esi,[ebp+0x34c8]`: call the header inline (`m_music.SetMode(5)`) — the first sign
  is a `lea reg,[this+member]` the game sets up once before a run of `[reg+off]` accesses (210 -> 172). VC folds
  `x * (1.0f/255.0f) * g` when g is a constant it just stored (`g = 0.0f`): ours dropped the 1/255 multiply;
  name `float vol = x * (1.0f/255.0f);` (esc534's reassociation). `char dir[N] = "lit"` zero-fills the array
  (`xor edx; mov [..],edx` per dword); the game's two dword loads/stores with no fill = `strcpy(dir, "lit")`
  (172 -> 124). Buffer sizes read off the game's slot offsets (name +0x14, dir +0x24, frame 0x88) -> 102.
  An int field the game zeroes with `xorps; movss` is a float write (`*(float *)&m_3d30 = 0.0f`).
- **FxHitEffects 0x184590 175 -> 172:** a struct-returning call's temporary shares a later CVec4's slot (the
  game's frame) when the call sits in its own `{ }` block and the later local is declared in a sibling block
  opened after it (frame 0x64 -> 0x54 = game). The outer local vs the block group's slot order stayed swapped
  (not declaration order; a named block temp `CVec4 t = call; vel1 = t;` 193).

## esc551: one header-inline copy that differs = a TU-local copy; retry real callee bodies after big fixes (2026-11-06)

- **Checking every expansion of a header inline before changing it.** CMusicPlayer::SetMode (include/audio/
  musicplayer.h) stores the global g_musicFlag_40FBAE, so every expanded copy shows up in a scan for that
  absolute address (build/agent_esc551/absref.py 0x40FBAE: 28 sites, about 22 SetMode copies). Every copy
  except 0x13EA20 compares the register copy of its one `old = m_mode` load and keeps the flags across the
  flag store (0x14A2E `cmp eax, ecx` ... `mov [0x40fbae], bl; je`; 0x67905 `cmp eax, edi`; 0x69C16, 0x848D9,
  ...). Only 0x13EA20 re-reads (`cmp [esi+0x5f8], edx` after the flag store). m_mode is MATCH_VOLATILE in all but
  two TUs, so a header `if (m_mode == mode)` would add the re-read to every other copy. So the header was
  left unchanged and 0x13EA20 calls a TU-local copy, `MusicSetModeReread` (src/audio/C_vt_003AD188.cpp):
  102 -> 37. The same copy also picks `fade` (a global read) BEFORE `int old = m_mode;`, because the game loads
  0x3EC934 above the volatile m_mode load (37 -> 23).
- **A stand-in that receives a buffer in the wrong register shifts the caller's allocation.** The p314
  stand-in for CgsIDToString 0x1AECC0 (game buf=EDI) got buf in ECX. The real valuedb_001 body, copied into
  harness/audio/C_vt_003AD188.cgsid.cpp with its two 64-bit helpers (crtstr.h clashes with p314's strncat),
  makes the caller keep `name` in EDI across the call as the game does (`lea edi,[esp+0x1c]` ... `mov ecx, edi`): 23 -> 10.
  esc357 had tried exactly this body and measured it neutral (211 each), because larger differences hid the
  gain then. Re-try real callee bodies once the score is down to tens.
- **Buffer sizes from slots, again:** game slots name +0x04, dir +0x14, path +0x48 in a 0x88 local area, so
  dir[0x34]/path[0x40], not esc549's dir[0x30]/path[0x44] (the frame is the same 0x88; only the path slot
  differs): 10 -> 8.
- **`a | b` of two globals:** with `g_raceState.f0c | g_raceState.f10` our build loaded f10 into EAX first.
  The game loads f0c first, so the operands are written `f10 | f0c`. harness.py reported this as "instructions
  agree but addresses map inconsistently" (0x73A190/0x73A194, each mapped to both of ours): 8 -> MATCH.
- Tried without effect (reverted): FxSpawnImpact 0x182920 (183): declaring lo/quarter/hi before u, and
  building the ranges in a `{ }` block, gave the same 183 (frame 0xd4 vs 0xe4; the slots follow the
  allocator, not scopes). CalculateCarPositionInMap 0x170260 (211): inverting the first test so the
  StepSeg(&n) arm comes first, plus `lane->Node(n)` in the comma, gave 211; a non-inline static accessor stays a
  call under LTCG (216), so the game's `mov ecx,esi` reload does not come from an LTCG-inlined out-of-line
  function. Func_10D490 (202): a forceinline helper that returns k still sinks k below the speed test.
  FeTextBoxRectsA 0x1C28E0 (195): `CVec2 s2 = *scale2; s2 * size` scored 242 and
  `CVec2 base(size * scale2->x, ..)` 253.

## esc550: the remaining function-wide inline_depth(0) regions (2026-11-06)

Report build/reports/esc550.txt; scratch build/agent_esc550/ (gen.py builds a tools/variants.py file from the
current function body plus literal replacements; vscore.py reads the per-variant scores from the .out files).

- **Try the bare lift before any wrapper.** Removing the pragma with no wrapper at all gave identical code for
  camera Start 0x159D60 (14), FlowShotSetup 0x159E80 (21) and Resume 0x15A030 (134), CModelSlot1 0x18D790 (121,
  Normalise wrapper only) and ShowBarEntry 0x57FA0 (274: LerpCall is noinline already): TransformPoint (asm body),
  Solve, Select, KeyUpdate, SnapToGround all stay calls at the normal depth. Wrapping TransformPoint and Solve anyway
  made FlowShotSetup 21 -> 30 (esc548's "a needless wrapper is not neutral", again). Solve 0x159C90 (MATCH, hand-asm
  Sin/Cos) keeps its own depth-0 region.
- **Wrap what does inline.** The maths.h Min/Max (0x114E0 / 0x11510) inline at the normal depth; through
  `static __forceinline int ScMin(int a, int b) { return Min(a, b); }` under the pragma: CAwardTracker::Credit
  0x1994D0 479 -> 428 (bare lift 479), C_vt_003A99A8::Func_25CC0 0x25CC0 42 -> 40. CB3AICar::Func_170B30 0x170B30:
  Normalise/Rotation/TransformPoint wrappers and its V4_* macros back to Vec4Sub/Vec4Cross/Dot/`+= v * s` 386 -> 380.
  GetFrame 0x19FFA0: GetX/GetZ/SplineBasis wrappers (244, same), then `CVec4 ed[8]` (no constructor iterator at the
  normal depth) and `dir.Normalise()` instead of the hand copy 239; maths.h Min/Max instead of the forced MMX copies 290.
- **TriProject 0x130700 MATCH** (78 -> 0, the 0x1B2230 recipe): Normalise wrapper (the game's only call, 0x130979),
  `Vec4Add(Vec4Add(*v0, *v1), *v2) * third`, `Vec4Sub(..).Dot(..)`, `Vec4Cross(..)` for the TRI_* macros (78 -> 65);
  one named `CVec4 cr` assigned three times for the edge crosses (65 -> 25: the game copies the cross result before
  the dot, `movaps xmm0,xmm1`); `CVec4 pc; pc = Vec4Sub(*p, c);` instead of `CVec4 pc = Vec4Sub(*p, c);` (25 -> 0: the
  copy-assignment form loads p above the 1/3 scale, as the game does; `CVec4 pt = *p` first was 50 lines worse).
- **A param reload fixes a register tie.** PlayEffect 0x12AD60: lifted (operator= wrapper only) 310 -> 330, then
  `m_b = *(CCarDamage **)(car + 0xCC4); if (!m_b) return;` and the 0x101B store through `m_b` (the game re-reads
  `[ebx+0x14]`) instead of a `damage` local: car arrives in EAX as in the game (was ECX), 310; kept at equal score for
  the convention and the frame (0x58, game 0x88, depth 0 gave 0x28).
- **Regions that stay function-wide** (reverted): SpawnDebrisPiece 0x12FA40 (the game calls ~11 helpers out of line
  there; all-wrapper lift 138 -> 186, with real ClampF 175), CEnvironment::LoadStep 0x1888F0 (FixupPointers /
  CEnvHeader operator= / operator- wrappers 86 -> 184: the game reads the negate result through EAX, ours from the
  slot, and the track-id tail re-schedules).
- tools/variants.py finds `// FUNCTION: 0x%08x` in lower case only (hud_012's `0x00057FA0` failed), and a line
  inserted between the annotation and the signature becomes the symbol name ("symbol not found"); put wrappers and
  pragmas above the annotation in src first.

## esc552: header CVec4 operators for scalar broadcasts; buffer sizes from the frame; param-relative stores (2026-11-06)

Ten near-misses re-scored (scores.tsv was stale: 0x1820D0 157, 0x1824C0 116, 0x40CF0 159, 0x161DE0 198). Four improved,
no MATCH this round, no MATCH lost.

- **`lea r,[slot]; movss xmm,[r]; shufps xmm,xmm,0` after a `fstp [slot]` or `movss [slot],x` is the header
  `CVec4::operator*(float)`** (`float t = s; r.v = _mm_mul_ps(v, _mm_load1_ps(&t))`), not `_mm_set1_ps(x)`, which loads
  straight from the value's home. FxSpawnGlass 0x1824C0: `p.v = _mm_add_ps(v.v, _mm_add_ps(hv.v, _mm_mul_ps(rest.v,
  _mm_set1_ps(rf2))))` -> `CVec4 p = Vec4Add(v, Vec4Add(hv, rest * rf2));` 116 -> 97. FxSpawnSteam 0x1820D0: `p = Vec4Add(za,
  dir * rf)`, then `p * r2.z` 157 -> 125. When the game copies the scalar to its own slot BEFORE a call and multiplies
  after it, put the call inside the same expression: `CVec4 q; q = Vec4Add(p * r2.z, RandPointInRange(rng, &rjit));`
  (125 -> 107; the frame then became the game's 0x114, the old note's "frame 0xd4 vs 0x114" was this). Still left: the
  game stores p before the call and multiplies after; ours multiplies first and spills the product.
- **Parenthesise a float product with a global and a local.** `(float)(unsigned)rng->Int() * g_breakerRandScale *
  spread + lo` built `fmul [spread]; fmul [scale]`; the game (and `((float)(unsigned)rng->Int() * g_breakerRandScale) *
  spread + lo`) does `fmul [scale]; fmul [spread]` (0x1824C0 97 -> 92). C says both are the same tree, but VC's
  reassociation stops at the explicit parentheses (the RULES line 225 rule, now with x87 products).
- **A frame bigger by a round size with one char buffer = the buffer's declared size.** KfsLoadStep 0x161DE0: frame
  0x50 (name[16] at +0, path at +0x10) = `char path[64]` (was 16): 198 -> 171, and ld=EBX, mode=ESI, 0=EDI came out as
  in the game with no other change. Left: ours keeps buf in EBP for the whole function and spills rec into buf's own
  param slot; the game holds rec in EBP in case 2 only and reloads buf at each use. Tried without effect: no buf pin,
  CONV_STACK_ASM(buf), CKfsDir struct (201), break + rec reference after the loop (170), hdr/CFile locals (172).
- **Store through the param expression, not a pointer local, when the game addresses from the param.**
  SetCubeFaceView 0x40CF0: `CMatrix *view = probe + 0x40; memcpy(view, ..); view->row[k].w = ..` -> `memcpy((char *)probe
  + 0x40, ..); ((CMatrix *)((char *)probe + 0x40))->row[k].w = ..`: the game's `lea edi,[ebx+0x40]` for rep movsd and
  `[ebx+0x4c]` stores; the local cost a register and moved probe from EBX to ESI (54 -> 27). Before that, rows stored
  into m inside each case (`m.row[2] = v;`, the game's per-case `movaps [m.row2]`, cases tail-merged) instead of
  esc425's r0/r1/r2 locals: 159 -> 54 (esc425 measured the opposite in an older context: re-measure old "tried" lists
  after the context changes). `world->row[3] = p; m.row[3] = p;` in that order 27 -> 25.
- **Not moved:** ShowLobbyCar 0x6DE50: pinning OpenCarShow's address (the faithful all-stack call, ten pushes) is
  still 217 -> 229 (zero gets EBX from the entry); the conv DIFF "IsGameOwner 0x29B20" is convverdict pairing our
  IsGameOwner with the game's GetHostId (0x29B20 is GetHostId: `m_30dd9 ? m_80 : lobby->vfunc78()`).

## esc553: two-dword argument pairs as one 8-byte local; re-read ternaries; variants.py fixes (2026-11-06)

Report build/reports/esc553.txt; scratch build/agent_esc553/.

- **Two ints passed as consecutive call arguments and filled together (from a `__int64` return or two adjacent
  fields) = one `struct { int a, b; }` local.** StepLink 0x1A5910: `key0/key1` (GetTypeInfo 0x1A5F40's
  `unsigned __int64`, or a spawn entry's keyA/keyB) and `key2/key3` (zeroed at entry, then a second entry's keys),
  all passed to SpawnOnLink 0x1A2B20. As four ints, MSVC put key0/key1 into dead incoming-argument slots
  (+0x24/+0x30) and key2/key3 in swapped order; the game has each pair in its own adjacent 8 bytes. As two pair
  structs (`*(unsigned __int64 *)&key = GetTypeInfo();`) every stack-slot row went away: 153 -> 138 -> 124. The same
  change in RunLink 0x1A6070 put its key slots at the game's +0x40/+0x48 (246 -> 216), and then esc43's "lo/hi as
  one if/else moves pos to the stack" no longer held (198, StepLinks 0x1A5FE0 still MATCH): re-test old "tried"
  items after a layout change.
- **Ternary with the field read twice.** `cmp dword [eax+ebp*4],0xff; jne; xor eax,eax; jmp; mov ecx,[edi+0x40];
  mov eax,[ecx]; mov eax,[eax+ebp*4]` = `(m_links->path[link] == 0xFF) ? 0 : &g_trafficPaths[m_links->path[link]]`,
  not an `index` local (StepLink 212 -> 196).
- **A store-then-load pair the game keeps in order where ours loads first = an escaped global (esc506), also for
  a store to a global followed by a load through another pointer.** PrepareView 0x1891F0 stores g_2dBoundTexture
  (0x75DB70) then reads the texture's palette byte (+0x69) at 0x18927C; ours read the byte first. `void *volatile
  g_escBoundTex = &g_2dBoundTexture;` in harness/world/environment.drv.cpp: 244 -> 236.
- **A bool the game materialises (`setne al; test al,al; jne`) inside a function = an inlined bool-returning helper**
  (StepLink: TestEdgeBit 0x1A4150's body as a `static inline bool`, with the ring pop reading `*slot` after the head
  update and the count test through `m_ring[link]` (a second access path: the game reloads count): 196 -> 153).
- **Not moved:** 0x4A470 (c placement x4, all equal), 0x32930 (inv through `_mm_load1_ps(&inv)` 305, a/b/c as one
  aggregate 374, `CVec4 c, b, a` 372), 0x122830 (wheel-loop pointer forms x4 equal), 0x116A10 and 0x125490 read
  only.
- **tools/variants.py:** finds the annotation case-insensitively (`0x00057FA0`), hoists leading preprocessor lines of a
  block above the annotation (a `#pragma` between the annotation and the signature had become the symbol), takes a
  block with its own `// FUNCTION: <va>` line as written (wrappers above it), and prints the tryfn score next to the
  line count. A block still replaces everything up to the next annotation, so include any globals/includes that sit
  between the function and the next annotation.

## esc554: dead scan loops kept by identical arms; loads above global stores (2026-11-06)

- **A dead loop in the game is code VC could not delete, not junk to skip.** CVehicleAudioMgr::Func_13EF40 0x13EF40
  runs `mov eax,0x73b3be; or bl,[eax]; add eax,0x27e0; dec ecx; jne` over the session players (0x13F098), then
  overwrites EBX (`lea ebx,[edi+0x1150]` for CTrackAudio::Update). 0x73B3BE = g_raceState (0x73A184) + 0x123A =
  racerPool[k] + 0x11EE: the first `any |= pool[i].m_11ee` scan of UpdateStreamGroupMask 0x13F610 (same base, same
  count-down shape at 0x13F64F). Written as a plain `unsigned char any = 0; for (..) any |= ..;` with no use, VC
  deletes it (score unchanged at 223). It survives when the result chooses between two identical arms,
  `if (any) UpdateStreamGroupMask(audio); else UpdateStreamGroupMask(audio);`: the branch is merged after DCE, so the
  loop stays (172 -> 152 together with the next item). Where the original's use was is not known (a debug call
  compiled out, or arms that only became identical after inlining); the if/else is the form that reproduces it.
- **Declare the scan's accumulator just before the `if (n > 0)` that encloses the loop.** Inside the block, ours
  emitted `xor al,al; cmp edx,ebx; jle` a second time (the loop's own guard); declared before the `if`, the guard
  folds into the `players > 0` test like the game's (152 -> 147). Declared at the top of the function, `any` took
  EBX but the zero constant stopped living in EBX (`test`/immediates everywhere: 164).
- Same function: `gain = (float)vol * (1/255) * scale` -> named `vol` product first (esc534: VC moves the constant
  to the end), the +-300 step as if/else, and `MATCH_VOLATILE` on inSession/diff/ad: the game keeps all three in
  stack slots (`mov [esp+0x10],eax; mov eax,[esp+0x10]` before the `cdq` abs; `cmp byte [esp+0xf],bl`) while EBP is
  unused, the store/reload shape of a volatile. Without it 208 (with the dead loop), with it 172. Left: the game
  ORs into the EBX zero register (ours AL), the -1000 initialiser in EAX (ours EBP), frame 0x3C vs 0x38.
- **Field loads the game places above a run of global stores are locals read first** (esc540 again).
  SCrashPropTable::Draw 0x1ACE00 loads rec+0x68, rec+0x64 and computes SetType's pointer
  (`index->8 + rec->5C * 0x28`) before storing g_lightVolume's vertexBuffer/rangeMode/nearSq/farSq; ours wrote the
  loads inside the store expressions, so they came after the first store. `float farR = ..; float nearR = ..;
  int *type = ..;` first: 223 -> 192. Left: the game squares in place (`mulss xmm0,xmm0`) where ours copies first
  (`movaps xmm2,xmm1; mulss xmm2,xmm1`; `x *= x` gives the same), and index in EBX vs ours reloaded from a slot.
- **Not moved:** CheckCrashingTraffic 0x16EC70 (223: `d` declared before `rel`, a racer-car local read first, m2
  declared with m1: all identical, so the rel/d slots 0x50/0x60 do not follow declaration order); CheckNoGoZones
  0x16F6C0 (213: a `static __forceinline` wrap helper taking `node` by reference for the second pass, to force the
  game's m_track re-read: identical); CCamRig::Prepare 0x15A970 (213; `CMatrix look` at function scope moved the
  CamLookAt temp to 0x40 instead of the game's 0xC0: 220); CSfxPlayer::Init 0x13FE10 (261: `*(vol[i] = p) = v`
  chained 376, plain field stores with SFX_F arguments 364); Func_EBE20 0xEBE20 (224, register choice only, stand-ins
  already real bodies); ShowLobbyCar 0x6DE50 not touched (its driver has another session's uncommitted edit, and
  the OpenCarShow conv DIFF needs a driver change).

## esc555: member pointers that take a callee-saved register; base-pointer field runs; work on the copy (2026-11-06)

Three near-misses moved by reading WHICH pointer the game keeps in a register, not by reordering statements.

- **A `lea reg,[obj+off]` the game computes mid-function and keeps in a callee-saved register = a named pointer
  local declared there.** DrawFeCameraSprite 0x1C59A0 (render2d_006): the game does `lea ebx,[esi+0x10]` (spr's
  colour) after the second `origin` store and passes EBX to Draw2DRects at the end; ours wrote
  `(const C2DColour *)&spr->colour` in the call, so EBX held spr and the other homes shifted (ctx=ESI, spr=EBX,
  vp=EDI vs the game's ctx=EDI, spr=ESI, vp spilled). `const C2DColour *col = (const C2DColour *)&spr->colour;`
  declared after the second origin (or after mn/corners: the same) gave the game's three homes, 253 -> 193,
  regalloc rows 29 -> 2. Declared at the top of the block it costs 286: the pointer's live range decides which
  value is spilled. Look for this when the game has one more callee-saved register in use than a plain reading
  of the body needs, and that register is set by a `lea` from another one.
- **`[edi+0x1c]`, `[edi+0x24]`, `[edi+0x34]` for the fields of an embedded struct = the outer pointer in the
  register, the member chosen at every access.** SFxFireSys::Spawn 0x189D50 (world_001): `CStreakList *list =
  &streak->lists[1]` folded the 0x1C into the base (`[edi+8]` etc.); `CStreak *streak` and
  `streak->lists[1].next` everywhere gave the game's displacements (269 -> 261).
- **The game storing a vector result back into the call-result's own slot = the source overwrote that local.**
  Same function: `p = q1 + pos` in a new local vs the game's `addps` stored to q1's slot [0x30] (then read for
  seg->pos): `q1.v = _mm_add_ps(q1.v, pos->v)` 261 -> 214. esc439 had tried exactly this and measured 288; it pays
  only after the list fix. Re-test notes' "tried" items after any layout change (esc553 said the same). Then
  `seg->alpha` first among the segment stores (the game's x87 alpha chain starts before the SSE inner/outer
  stores; 214 -> 179) and `dirScale` declared and stored before `hiD` (the game's first store is dirScale.y; 176).
- **A record built by copying another's fields with int moves and then multiplying from the COPY's memory = the
  source copies first and works on the copy.** BoardIconStrip 0x8C670 (screens_030): the game moves spr.pos/size
  into out with `mov eax,[spr]; mov [out],eax` and then `mulss xmm1,[out.pos.x]`; ours computed from spr directly.
  `out.pos = spr.pos; out.size = spr.size; out.colour = spr.colour; out.pos = tint->pos + tint->size * out.pos;
  out.size = tint->size * out.size; lit = out.colour * tint->colour` plus `at = CVec2(x, y)` assigned from a
  constructed temporary (the game's [0x80] -> [0xa8] round trip) and `*scale * pivot`: 275 -> 193.

Not moved (each <= 3 builds): 0x1C4A60 rows/cols load order, a grid pointer local, split declarations (all
266-267: the game's rows=EDI is a register choice); 0x183140 is still the convention DIFF (game tbl=EAX copied to
ESI, ours ECX/EDX) recorded by esc224/esc432; 0x160B90, 0x1A7910, 0x136610, 0xDDCF0 not attempted.

## esc556: hoisted-constant register order; values read back through the reference; expanded out-of-line callees (2026-11-06)

1. **Hoisted float constants get XMM registers in the order their computations appear in the source** (after
   the compare constant). AIFindBestChannel 0x16F000 (ai_014): the game holds xmm3=1.0, xmm4=0.2, xmm5=8/255,
   xmm6=1/128 across the unrolled loop; ours had xmm4=1/128, xmm5=0.2, xmm6=8/255 with `a = i/128` written first.
   Writing `w = sum*0.2f; w *= 8/255.0f;` before `a = i*(1/128.0f)` and then b: 226 -> 1 (the frame, the
   statement interleave and the final product order all fell into place). The same hoisting order explained the
   esc451 "scheduler hoists b" note. Left: one commutative `lea ebp,[ecx+eax]` vs `[eax+ecx]` in the second
   unrolled copy (a = i/128.0f, i outside the loop, an end local: all 1). Rule: when the game's loop-invariant
   constants sit in a different XMM order from ours, reorder the statements that use them to the game's order.
2. **A `float t` local copied into a field and then used makes VC pick the other operand as the destination**:
   CFeObject::Func_636D0 0x636D0 (loadscreen) game `addss xmm0,[timer]` (dt in XMM0) and `mulss xmm0,[g]`; ours
   with `float t = dt + timer; timer = t; .. alpha = t * g` loaded the global into XMM1 and multiplied XMM0 into
   it. Reading and writing the field through the reference (`timer = dt + timer; if (timer >= k) ..; alpha =
   timer * g;`) gave the game's code (155 -> 44). Swapping the operands in the source (`timer + dt`, `g * t`)
   changed nothing: VC normalises commutative operands. Same function, also landed: a constant read once
   per case (`float hold = g_fe_557838;`, the game compares both times against one XMM), `done = false` inside
   the `if (paused)` block (the game's `xor cl,cl` after the test), `if (t <= 0) alpha = 0; else ..` (the game's
   fall-through arm is the zero store), and the `!flag` arm first where both arms repeat a block (the game tests
   `jne else`), CVec2 scale copy instead of CONV_ALIGN_NEED (the EBP frame came back by itself). 304 -> 44.
   Left: the game loads dt at the very top into XMM0 and gives it its own slot (frame 0x10); dt read anywhere
   before the scale store gives the frame but puts dt in XMM1 (118-128).
3. **A game callee that is expanded inline in one caller but out of line elsewhere (and no harness setting
   inlines it): a TU-local `static __forceinline` copy** (the esc551 form). CB3VSelectComponent::Setup 0xF0EA0
   expands CGt2dFrame::AddChild 0x1C1530 (free-list pop at 0xF0F65); esc363's real body in the driver stayed a call
   (297) and `-inlT56` does not inline it either (and cost 0xF1DB0 78 -> 335). The local copy: 291 -> 173; its
   inner shape from the game's code: a `CFeBlockList *k = &f->kids` pointer (`lea edx,[eax+0x40]`) and
   `if (!block) block = 0; else {..}` for the explicit `xor eax,eax; jmp` (158). The caller's own stores that
   repeat the inline's (root pos/size/colour) are kept by the game: write them through the member read back
   (`CGt2dFrame *r = (CGt2dFrame *)d.root;`), through `root` VC drops one set (128); `((T *)d.root)->` per
   store reloads the member each time (154). Layer locals in the game's computation order (l2, l3, then
   textLayer = the `inc eax`): 110.
4. Not moved: IsCarEarned 0x1CBC0 (profile_001), the game's one `bool earned` in AL with `if (c) return true;
   break;` arms and `earned = true; for .. { earned = false; break; }` loops: written exactly that way it is 310
   (was 283) and LTCG passes `record` in EDI directly (game ECX copied to EDI), costing UpdateUnlockedCars 0x1CE70
   and ApplyProfile 0x1BE60 their MATCH, as match_m7 found. The game reuses EDI in case 6 (`mov edi,[0x44D1D0]`),
   ours too, so esc546's "reuse the home register" is not the missing piece. 0x130C80 (physics_002, 206): the
   q/q2/r/s probe vectors sit at other slots (game q 0x30, q2 0x20, r 0x40, s 0x50; ours 0x40/0x30/0x20/0x50)
   and the divss is late in the game: not tried further.

## esc557: ushort:8 bitfields, inlined predicate switches, inline pops with an early return (2026-11-06)

1. **`unsigned short x : 8`.** UpdateEngine 0x136610 reads the wheel's surface kind (+0xB0 of a 0xC0 wheel
   record) as `xor edx,edx; mov dl,[eax+0xb0]; and edx,0xff`, and again for the switch as
   `movzx eax,byte [eax+0xb0]; and eax,0xff`. Measured in the harness (tryfn variants): plain `unsigned char`,
   `x & 0xFF`, `unsigned char x : 8`, `char x : 8`, an inline `int F(unsigned char)` helper: all a bare movzx (259);
   `unsigned int x : 8`: a dword load + and (242); `unsigned short x : 8`: both game forms exactly (222), and the
   neighbouring 0xB3 flag then also reads as `mov dl,[..]; test dl,dl` like the game. AccumulateVoiceJitter
   0x149150 (audio_014, MATCH) already declares the same byte `unsigned short type : 8`. A linear scan of .text
   for the xor/mov r8/and 0xff triple finds only 0x11A8F0 (+0xC), 0x125BF0 (+0x190, MATCH), 0x136610 and 0x149150:
   the form is rare, so it is a strong signal where it appears (build/agent_esc557/bfscan.py).
2. **Inlined predicate switch.** 0x136610's jump table 0x136C2C has two targets: [0] 0x1368FC (the zero arm, cases
   1, 2, 3, 6, 8, 12, 13, 17 via byte map 0x136C34) and [1] 0x136831 = +0x221, the default arm laid out right
   after the `jmp [tbl]`. Ours put the zero arm first whatever the case order in the switch (default first: no
   change). `static __forceinline bool EngineSurfaceNoSlip(int k) { switch (k) { case ..: return true; } return
   false; }` with `if (!EngineSurfaceNoSlip(kind)) { slip } else { zero }` gives the game's layout: 213 -> 192
   (`if (Pred) zero else slip`: 213).
3. **Clamp into a new local.** `if (d < lo) d = lo; else if (d > hi) d = hi; m = d + cur;` jumps around a store
   (`jbe`); the game's `comiss; ja join; ...; ja join; movaps xmm0,xmm1; join: addss xmm0,cur` is
   `float c; if (d < lo) c = lo; else if (d > hi) c = hi; else c = d; m = c + cur;` (222 -> 213).
4. **Free-list pop as an inline with an early return.** Func_DDCF0 0xDDCF0 expanded CFeTexDict::Alloc's pop by
   hand with `if (block) { .. }`; the game has `xor eax,eax; jmp` for the empty heap, a zero register in EDI
   (`cmp eax,edi`) and two link tails. A TU-local copy of render2d_006's FeMoveBlock (esc69's form) behind the
   AllocInline wrapper: 279 -> 92; what is left is frame slots and the [edx+ecx+4] SIB order that 0x1C6850 also
   has.
5. **Name the scaled size, declare products where the game computes them.** DrawFeCaptionText 0x1C23E0: `CVec2
   size = ctx->scale * spr->size; CVec2 outline = size * style->outline; ..black, col, a2..; CVec2 shadow = size *
   style->shadow;` 288 -> 211 (shadow before a2: 327; shadow as a copy of size multiplied after a2: 224). Its
   B twin 0x1C5500 with shadow then outline after the black zeros: 111 -> 104 (outline after a2 there: 235: the
   two twins differ in order, read each one's product loads).
6. **A global read first.** 0x18AB50 loads g_fxEpoch (0x60DF78) at +0x48, before any range store, and keeps it
   in XMM2 until loD.w; ours read it where used (after t.lifeSpan). `float epoch = g_fxEpoch;` as the first
   statement: 225 -> 213.
7. Not moved: FxBurst182CB0 0x182CB0 (228): declaration order of a/b/c/d/quarter (together, d first, quarter
   first, all at the top) changes nothing; the slots come from use order. FxDoVehicleGlass 0x181130 (261):
   FxGlassSpray183140 still takes ecx/edx where the game has tbl=EAX, kind=ECX.

## esc558: one pointer per array element; one struct local for consecutive values (2026-11-06)

1. **Two typed views of one array = two induction pointers.** CAudioGame1A90::Func_145F60 0x145F60 (audio_014)
   read the retire scan's carId/racer through `raw[s]` (`raw = (const SAmbientSlotRaw *)r->slots`, a local set at
   the top) and called `r->slots[s].Retire()`. VC strength-reduced the two expressions into two pointers (EBX and a
   stack slot reloaded into EDI before the call); the game walks one (EDI: `[edi+0x110]`, `[edi+0x12c]`, then
   `call 0x147ce0` with EDI unchanged). One `CAmbientSlot *slot = &r->slots[s];` per iteration, cast for the raw
   reads (`const SAmbientSlotRaw *rs = (const SAmbientSlotRaw *)slot;`): 291 -> 144, and `this` went from EDI to the
   game's EDX (reloaded from the arg slot after calls) without any convention change: the old note's "this homed
   in EDI" was this second pointer taking a callee-saved register. Defining `raw` after the early-out: 142.
   Counter-check: routing FindAmbientSlot's array argument through `r->slots` too (no `raw`) made it 272, so only
   the loop whose two views must coincide changes.
2. **A game slot that holds two consecutive struct results = one local assigned twice.** Func_130C80 0x130C80
   (physics_002): the game copies ProbeEdgePoint's V into [esp+0x30..0x3c], then W into the same bytes (V.z read
   just before W.z is stored), and later q goes there too. VC tracks a struct local's dwords separately, so V and W
   can share a slot only when they are one variable: `CVec4 P; P = ProbeEdgePoint(V..); float z0 = (P.z*0.5f -
   b.z)*inv; P = ProbeEdgePoint(W..); float z1 = ..` 206 -> 175. Reading V.z into a float and computing z0 after
   W instead: 216; the divss placement (still early in ours) is open.
3. Not moved: BuildHull128180 0x128180 (281): the game's dead `add eax,base` after each triangle group survives;
   `__forceinline` helpers that take the triangle pointer by reference fold them all the same (295). Cast
   0x1AFC90 / Query 0x1AF980: SlabClip with `const float &` params is not turned back into value params by LTCG
   (the callee then reads through pointers, its MATCH is lost; 348/373), so the game's int-move copies of
   to/lo/hi before each SlabClip call are not reference temporaries.

## perm2: a redundant parenthesis around a cast operand changes the code (2026-11-06)

decomp-permuter's randomizer (`tools/permuter.py --gen mix`, docs/research/permuter.md "perm2") matched
AIFindBestChannel 0x16F000 (ai/ai_014, score 1) on its second variant. After the tidy pass, the match differed from
src only in parentheses and spaces. Each candidate was then built on its own with the permuter's adapter
(build/agent_perm2/v16f_*.cpp, verify.py):

| `float b = ...` in the loop | score |
|---|---|
| `(float)((i - lo) * 2) / (float)(hi - lo);` (src) | 1 |
| `((float)((i - lo) * 2)) / (float)(hi - lo);` | **0** |
| `(float)((i - lo) * 2) / ((float)(hi - lo));` | 1 |
| `((float)((i - lo) * 2)) / ((float)(hi - lo));` | **0** |
| src with `(float) sum` instead of `(float)sum` (whitespace only) | 1 |

So VC 7.1 does not always ignore redundant parentheses: around the *dividend* cast they change the generated code.
Whitespace does not. RULES.md already had the case of a multiply chain (`(x * g_scale) * local`, esc552). This is
the same for a cast operand of a division. The harness diff of the score-1 build was not recorded. When a near miss is down to one or two instructions around an int-to-float
division, try the extra parentheses before anything structural.

## esc559: a callee's pointer escape decides the caller's return-temp slot; `cmp [mem], reg` (2026-11-06)

1. **Return-value temp slots follow which locals the CALLEE lets escape.** CCarView::Func_1270D0 0x1270D0
   (physics_001) calls TransformPoint 0x13CA0 and TransformDirection 0x31330 out of line (`pos = TP(..); d = TD(..);`)
   and passes `&pos, &d` to SpawnDebrisPiece 0x12FA40. The game puts both return temps in d's slot ([A-0x20], the
   second copy is a self-copy) and copies the first into pos ([A-0x10]); ours put the first temp in pos's slot (one
   `!s` lea, score 1 since esc250, ~60 source variants by six sessions: declaration orders, direct init, `.v` copies,
   pointer locals, named temps, wrapper inlines, argument temps; all 1 or worse). The cause was the driver's stand-in
   for 0x12FA40, which read both `*pos` and `*dir`. The game's 0x12FA40 reads dir with `movaps [dir]` (0x12FA99) but
   passes pos to TransformPoint (0x12FC62), whose inline asm names `p`, so under LTCG pos escapes and d does not. An
   escaped local may not share a slot with a temporary written before its own first definition, so the first return
   temp moves to d's slot. Stand-in changed to `g_piecePos = pos; g_pieceVec[1] = *dir;` (store the pointer, read
   dir): 1 -> MATCH, 0x127180 stays MATCH, no source change. Reading both before the opaque call instead of after: 1
   (no change); esc52 had already seen the opposite extreme (both escaped through CONV_STACK: frame 0x4C, no
   sharing at all). Rule: when the only residue is which slot a by-value return temp uses, check what the game's
   callee does with each pointer argument (stored or handed to asm / an out-of-line asm helper = escape; only read
   = no escape) and make the stand-in do the same per argument.
2. **`cmp dword ptr [mem], reg` right after `mov reg, [other]` = the register operand is a named value used again
   later.** VC loads the LEFT operand of an int compare of two memory values (`a != b` -> `mov r,[a]; cmp r,[b]`),
   whatever casts (signed/unsigned, `(int)`, `(unsigned)(int)`), parentheses, temporaries or bool helpers surround
   them: SaveGame Validate 0x18510, 30 variants this round on top of ~50 earlier. A scan of MATCH functions for the
   memory-first form (build/agent_esc559/cmpscan.py, 11 hits) finds it only where the loaded value has a later use:
   0x1539B0 `if (m_4c0 != (int)m_4e8) BuildOrder(m_4e8);` (also inlined at 0x153730), 0x19CB40
   `int b = m_wantB; if (m_loadedB == b) { .. b % m_numB ..}`, and stack reloads of spilled locals (0x5FFD0,
   0x13F610, 0x9A8D0). 0x18510's loaded timestamp has no later use in the game, so its source shape is still unknown
   (stall, score 1).

## esc560: SIB/lea operand order follows the CFG before the optimiser folds it; caller-interleaved register args (2026-11-06)

Finishers round on four score 1-2 near misses (report docs/research/batches/esc560.txt). Three of the five functions
were one base/index (or lea operand) order apart from the game and had resisted 25-80 address-form variants each.

1. **A base/index order that no address form moves follows the CFG shape of NEARBY code, as written, before the
   optimiser folds it.** Two MATCHes from `tools/permuter.py --gen mix` (the decomp-permuter mutator), both code-neutral:
   - ResetRacerSlot 0x115FC0 (vehicle_006): the second loop's `[ecx+eax+0x4b2]` (counter as base) comes out when
     the FIRST loop's test is a bool value: `bool hit = a && b && c; if (hit)` or `if ((a && b && c) != 0)`. The plain
     `if (a && b && c)` gives `[eax+ecx]`; a `while` alone changes nothing. ~25 address forms of the state read
     itself (esc46_sib's list and more) never moved it. Same family as esc46_sib's "the branch around the loop
     decides", now with the branch BEFORE the loop.
   - CPartFx::Func_1298B0 0x1298B0 (physics_002): both blocks' `lea ecx,[model + off + 0x7B0]` (the `this` of the
     out-of-line CMatrix::operator*) need an always-true test on the multiply result's address after block 1's copy:
     `if (j >= 0 && &r)`, `if (&r) X else X` or `if (!&r) return;` all MATCH. Code-free forms that do NOT add an edge
     the front end keeps stay at 2: `(void)&r;`, `if (true)`, `if (&d)` (d a reference to a computed address),
     `&r ? 1 : 1`, an empty `if (&r) {}`. One change in block 1 fixes block 2's lea as well.
   The same family of levers (bool-valued tests, `&local` always-true guards in 8 placements) left 0x2AEA0 (score 1)
   and 0x13FA60 (score 2) unchanged, so it is a cheap test, not a guarantee. Order to try on a 1-2 instruction SIB
   tie: (a) `!= 0` / bool-local forms of the conditions before the address, (b) the permuter with `--gen mix`
   (both MATCHes came from its dp mutator within 3-20 minutes), (c) an always-true `&local` test right after the
   statement that holds the address, kept with a `// matching:` comment.
2. **A caller that sets one register argument BETWEEN another's load and its add (`mov esi,[eax+0x40]; lea ebx,
   [edi+0x28]; add esi,0x1060`) evaluates the interleaved one FIRST: it is a LATER parameter.** Arguments are
   evaluated right to left, and the scheduler then hoists the other argument's load above it. SCarPartFx::Func_1318F0
   0x1318F0: PartProbeExtents declared `(mesh, probe, out)` instead of `(out, probe, mesh)` gives the game's
   load / lea / add (6 -> MATCH); the callee 0x131780 keeps its registers (probe=EDI, out=EBX, mesh=ESI) and its
   MATCH. esc323 had filed this as an unreachable "ready tie" after 7 argument forms (locals, overlays, helpers).
   This refines esc454 ("the register the game's caller loads FIRST is the LAST parameter"): count the instruction
   that COMPLETES each argument, not the first load, since a load can be scheduled above a later argument.
3. Stalls (details in the source notes): ReceiveSnapshot 0x2AEA0: our lea's LEFT operand is always the
   second-loaded value whichever way the access paths order the loads (score 1 vs 5); the game's is the first-loaded.
   C_vt_003AD188::Reset 0x13FA60: the replay arm's listener temp is ECX in ours, EDX in the game (the arm falls
   through into the join, which uses ECX); the stand-in 0x17310 in the MATCHing gameobj.cpp form changed nothing.

## esc561: a stack argument's scratch register reveals where the register params are declared; offsets through a local reorder a commutative add (2026-11-07)

Finishers round (report docs/research/batches/esc561.txt): 5 MATCHes out of 7, all near misses of 2-8 regalloc or
operand rows that had resisted 15-40 variants each.

1. **A stack argument's address temporary that takes the "wrong" scratch register is a register-parameter
   declaration-order problem.** Arguments are evaluated right to left over the DECLARED list, register params
   included; a register param declared to the right of a stack param is evaluated (into its fixed register) BEFORE
   that stack param, so the stack param's temporary cannot use that register. The scheduler later sinks the
   register load down to the call, so the game's code shows only the side effect: a temporary that skips a free
   register. The callee's own code and convention stay the same (all four callee bodies kept their MATCH).
   - CB3TableComponent::Func_ECB60 0xECB60 (a=EAX, b=ECX, this and five params on the stack): the game's callers
     form `lea eax,d; push; lea edx,c; push; lea ecx,b`, ours `lea ecx,c`. Declared `(int a, void *c, void *b,
     void *d, ...)` (b after c; the mangled name is unchanged since both are `void *`): PollCountdown 0x8AB50 8 -> 0
     and ResetDetail 0x8B180 2 -> 0; PollPrompts 0x8A940 / PollPromptsReady 0x8AA40 (which already had EDX by the
     scratch rotation) stay MATCH. 0x8AB50's 8 rows were three call set-ups with every scratch pick rotated by
     one (EAX->ECX->EDX order): the first wrong pick shifts all later ones, so one declaration fixed all three.
     All 13 call sites + 9 stand-ins + the widgets_007 definition swapped with `tools/swapargs.py Func_ECB60 --arity 7
     --swap 1 2`; 10 TUs re-run: no MATCH lost, the other callers' scores unchanged (0xAF380 28, 0xECB60 80,
     0x8BD20 86).
   - CFeSpriteDef::SetupCaptionText 0x1C1C50 / SetupCaptionTextB 0x1C4F40 (text=EAX, colour=ECX): case 3 of
     FeDrawCellText 0x1C4750 / FeDrawCellTextA 0x1C4850 forms all three stack addresses in EAX in the game, ours took
     ECX for the first. Colour declared after anchor/pivot (`.., text, anchor, pivot, colour, font, extra)`, the
     order SetupStyledText already had): both 2 -> 0, the two callees stay MATCH. `swapargs.py --arity 9 --order
     0 1 2 3 5 6 4 7 8` (put --order last: its nargs='+' swallows the paths otherwise).
   How to read it: list each register param's position. If a stack argument's temporary avoids register R that is a
   later register argument of the same call, move R's param to the right of that stack param. esc560's rule 2 is the
   same mechanism seen from the load order side.
   Probe that showed the scratch rotation (build/agent_esc561/gen8ab50.py `p_load1`): one added global load before
   the block in 0x8AB50 shifted all three call set-ups to the game's registers at once, while 16 forms inside the
   block (pointer locals in four orders, a self alias, int/char arithmetic, offsets through locals) changed nothing.
2. **A commutative add whose operand order no source order moves: pass one field's offset through an int local.**
   C_vt_003AB590::Slot0 0xED960: `Raw<int>(0x1C) + Raw<int>(0x18)` is loaded as edi=[+0x18], edx=[+0x1c] whatever
   the source order, mixed int/unsigned types, `*(int *)((char *)this + k)` forms (about 40 variants since esc36). With
   `int indexField = 0x18; .. Raw<int>(0x1C) + Raw<int>(indexField)` the game's edi=[+0x1c], edx=[+0x18] comes
   out (2 -> MATCH; found by `permuter.py --gen mix`'s dp generator in 44 s). The local is folded after the operands
   are put in canonical order, so the two loads no longer look alike when they are ordered. Hoisting the local to
   the top of the function (used by the compare and the store as well) costs 15. The same trick did NOT move
   CFeTexDict::Alloc 0x1C6850's SIB pair (stride, shift, block offset, index zero and the m_layers field offset each
   through a local: all 2), so it reaches a plain add's operands, not the base/index of an address.
3. Stalls: 0x1C6850 (SIB order; also esc560's always-true `&list` tests and 600 s of the permuter, all 2);
   DrawFeColouredQuad 0x1C7EC0 (score 2: `add esi,0x10` before `add edx,0x18`; five increment placements 10-328).

## esc562: `this` is not an ordinary pointer: member-call forms, an always-true `this` test, named members vs arrays (2026-11-07)

Four near misses matched by changing how an object pointer enters the code, not the arithmetic
(build/agent_esc562/, report docs/research/batches/esc562.txt).
1. **A free function that is really a member: RacerAhead 0x1942F0 (4 -> MATCH).** `bool RacerAhead(x, y)` (x=EDI,
   y=ESI) gave everything but the tie-break block: the game loads both racer pointers (`mov ecx,[edi+0xc8]; mov
   eax,[esi+0xc8]`) before the slot byte, ours loads x's pointer and byte first. 13 free-function forms (swapped
   compares, casts, bool locals, `&x &&`, forceinline (b, a) helpers, an inline (y, x) body, parameter copies) stayed
   4-5. The same body as `bool CRaceProgress::RacerAhead(CRaceProgress *y)` with x = `this` matches, with the same
   registers and convention (the driver calls `a->RacerAhead(b)`). esc268 had seen the block come out right when
   the parameters were declared (y, x), at the cost of swapped homes: the member form gives the scheduling of the
   swapped order with the right homes.
2. **A callee called as a member keeps the caller from reusing its argument register: 0x160080 (4 -> MATCH).**
   `Orthonormalise(&a); GetQuatOf(q, a);`: Orthonormalise 0xFF270 takes the matrix in ESI and never writes it, so
   VC passed `mov eax,esi` to GetQuat, where the game re-does `lea eax,[esp+0x20]`. Calling the same function as a
   CMatrix member, `a.Orthonormalise()` (this = ESI), makes VC re-lea the address for the next call. The other game
   callers of 0xFF270 fit: 0x15CDC2 and 0x16003A re-lea the matrix after the call too. `GetQuat` as a member of the
   quaternion (the old lead) gave the order but still `mov eax,esi`.
3. **An always-true `this` test, esc560's lever on the object: 0x119C00 (1 -> MATCH).** The loop's
   `lea eax,[ecx+edx+0x4b2]` (counter as base) was swapped under `if (m_1580->flag)`; esc46_sib found the game's
   order under a test on a direct field of `this`. `if (m_1580->flag && this)` (never false in a member function;
   VC drops the test) gives it. `&ps`, `&sub`, `&state`, `&i` guards, `!= 0`, bool locals, early return: all 1.
4. **Named members anchor a pointer IV differently from an array: ApplyContacts 0x1643B0 (4 -> MATCH).** The
   contact walk read `c->e[0]` / `c->e[1]` (`SFxEnt *e[2]`); our loop pointer stayed on &e[1] (ecx = c+4: `[ecx-4]`
   e[0], `[ecx+4]` active, `[ecx-8]` stamp) in every read order, the game's on &e[0]. With the record seen from its
   real start (0x731FC0: stamp, e0, e1, active; a `g_fxContactTable` symbol, not a cast of g_fxContacts - 4, which
   scored 54) and the two pointers as named members `e0`/`e1` read in source order (a = e0 first, inner test e0
   first), it matches; the same order through `e[2]` scores 14-19.
Rule: when a pointer's register, reload or scheduling resists source reordering, try the other spelling of the
object: free function <-> member (this = the pointer), a free callee <-> a member callee taking the pointer as `this`,
an always-true `&& this` after a test through another object, named members instead of a small array. Each changed
nothing else in its TU (progress per TU: no MATCH lost).
Stalls: SubmitEventResult 0x1EDB0 (4; racer pointer EDX vs the game's ECX; a SEventRecords member form, 900 s
permuter: 4); StartRace 0x17450 (6; first loop's `add edx,8` / `add eax,0x27e0` order; `reset && this`, `&& this` in
the loop, `&racers`/`&data` guards, bool loop test, 900 s permuter: 6); GetQuat 0x11B10 (6) not attempted.

## esc563: the free-list push register tie is one class across 9 functions; skip it (2026-11-07)

The inlined block free (`unlink block from list->used; block->next = list->heap->freeList; ..; list->heap->freeList
= block`) loads `list->heap` twice. A scan of every such push in the game .text (201 sites, script
build/agent_esc563/scan.py: `mov r1,[list]; mov r2,[r1+0x10]; cmp r2,..`) shows one invariant: **the first heap load
always takes the register of the else arm's `block->next` temp** (`mov r,[eax]; mov [list+4],r`), 201 of 201.
Our compiler reproduces that only when the list sits in a scratch register (list=EDX: 40 MATCH sites) or when the
else temp is EDX anyway (list=ESI, else=EDX: 18 MATCH sites). With the list in a callee-saved register and the
else temp in ECX, ours always picks EDX for the heap (then ECX for the second load); the game ECX then EDX. All 10
such game sites are in NONMATCHING functions, each scoring exactly the 4 regalloc rows of this push when nothing else
differs: 0xB5AE0, 0xBF860 (2 sites), 0xC3620, 0xC5670, 0xD9860, 0xE99A0, 0xEA640, 0xF0910, 0xF1DB0. No MATCH in the
tree has this shape.
Tried on 0xC3620 (all 4 unless noted), on top of the 20+ forms in the notes of 0xC3620/0xEA640/0xB5AE0: the real
FeFreeRootSprite 0x1C1610 body defined `inline` in the driver and inlined cross-module by LTCG (list-first 24,
block-first 4); esc560's bool-valued tests (prev, next, fl) and always-true `&list` tests; one shared `void *` for the
else arm's next and the heap (VC splits the webs); the unlink as a CFeBlockList member (this = list: 4) and as a
CFeBlock member (this = block, list argument evaluated first: 24, list moves to ECX); 600 s `permuter.py --gen mix`.
Treat these 4 rows as a skip class (like esc317's dead spill): do not spend a session on a function whose only
remaining rows are this push. A function whose other rows are fixed reaches score 4 at best.

## esc564: promoting a caller's member form to the shared header is safe; a +4 table view as a macro (2026-11-07)

Consolidation of esc562's three TU-local views (report docs/research/batches/esc564.txt, scratch build/agent_esc564/).

- **0xFF270 `CMatrix::Orthonormalise()`** (core/matrix.h; definition src/net/C_vt_003AC6E8.cpp and
  harness/net/orthonormalise_real.h). Every caller (net x3, camera/cameratuning x2, camera/C_vt_003A93D0,
  camera/players, ai/C_vt_003B1204, traffic/C_vt_003B1188, vehicle/C_vt_003B1108, vehicle/playercarrumble) and all
  seven stand-ins switched from the free `Orthonormalise(CMatrix *)`: 12 TUs scored before/after with
  `harness.py --score all`, every MATCH kept, one NONMATCHING gain (players 0x15C130 891 -> 889, the 0x160666 call
  site that re-leas the matrix after the call), nothing worse. The callers that keep the pointer in ESI across the
  call in the game (0x109A27) or reload it from memory (0x1223EF) did not change: the member form only removes the
  CSE of a *local's address* (`lea`) across the call; a pointer already in a register or field is unaffected.
- **0x1942F0 `CRaceProgress::RacerAhead(CRaceProgress *y)`** (game/racers.h): race_001 (0x164200 MATCH) and
  vehicle_001 (0x105FC0 MATCH) switched to `x->RacerAhead(y)` with member stand-ins: no score moved in race_001,
  vehicle_001 or score. A leaf callee with register params gets the same registers from the member and the free
  form at its call sites; only the callee's own body (esc562) differs.
- **0x731FC0 contact table**: one definition `SFxContactRec g_fxContactTable[]` (fx/fxtypes.h, named e0/e1) and
  `#define g_fxContacts ((SFxContact *)((char *)g_fxContactTable + 4))` for the +4 walker FxContactsAddAll
  0x17AAC0. Both MATCHes kept (fx_001 16/17, race_001 31/41, no score moved): `symbol + 4` as an address constant
  generates the same code as a separate symbol at that address. Use this form whenever the game's code addresses
  one object from two bases (a separate extern for each base cannot be placed in the final link).
- Full `progress.py` before/after: 3369 = 3369, no per-function status change in any TU.

Rule: once one function needs a callee as a member (esc562), make it the real member in the shared header and
switch every caller; expect no loss elsewhere (12 TUs, 0 lost). Re-score the callers that pass a local's address,
since those are the ones whose code can change (and did, toward the game, at 0x15C130).

## esc565: escape decisions go stale; a load pinned below a global store; a stack-`this` member (2026-11-07)

- **0x18EF10 DrawTag, 6 -> MATCH, driver-only.** The only residue was the entry schedule: the game loads the height
  (`movss xmm0,[edx+0xe84]`), then `car->m_matrix` (`mov edx,[esi+0x204]`), then stores `g_hudTagHeight`; ours stored
  first. harness/vehicle/vehicle_012.p170.cpp escaped `&g_hudTagHeight`, so VC had to assume the global store may alias
  the `car->m_matrix` load and kept source order. Removing it from the escape array lets VC hoist the load as the game
  does; the TU's other functions keep their scores (0x18EA50 203, 0x18F060 1203). History: esc305 un-escaped it
  (DIRECT-RW), esc336 re-escaped it because DrawTag then went 20 -> 54, but that was before esc524 fixed DrawTagSprite's
  pos register. The escape choice was right for the context it was measured in, and wrong once the context changed.
- Counter-examples, same session: un-escaping `g_hudTextures` in radialblur loses 0x2F260 InitGlassOverlay (0x2EBE0's
  `push esi` placement did not move), `g_audioTime` changes nothing, and `g_752D33` in gamemodes_007 does not move
  0x26C20's register tie. So the lever applies only to its signature, and you check it per TU against the MATCH set.
- **0x1A6A30 FlushLink, 7 -> 6:** as a free `__stdcall FlushLink(CRoadNode *node, int link)` the m_110 store came out
  `[ecx+eax+0x110]` (node + link). As `void __stdcall CRoadNode::FlushLink(int link)` (this and link on the stack,
  ret 8; the stack layout is unchanged) it comes out as the game's `[eax+ecx+0x110]`. This is esc562's "object enters as
  `this`" lever for a member whose `this` is on the stack (`__stdcall` keeps it there). The caller 0x1A3AE0 stays at 50.
  The residue `events + off` add-operand order did not move in any of 12 source forms, nor in a 600 s permuter run.
  VC orders those operands canonically, whatever the source.
- Stalls with re-measured residues (all permuter --gen mix 600 s, no movement): 0x26C20 7 (session EDX vs EAX;
  inline session member 17, `&& this` / `bool &` 7), 0x175930 7 (XMM3/XMM4 tie), 0x18440 6 (`mov ecx,0x127` before
  the reload's add), 0x2EBE0 6 (push esi one row early), 0x186D50 6 (vel/pos movaps order: `__m128` temps,
  references, a pos pointer all 6, so source order does not decide it), 0x148520 6 (FindListener ECX/EDX set-up order;
  6 argument forms all 6; the same order is in 0x1481A0).

Rule: when a NONMATCHING function's only residue is a pointer load that the game hoists above a store to a global,
check whether a driver escape array holds that global. Escapes measured before a callee or convention fix
(esc305/esc336) may be wrong now: drop it, re-score the whole TU, and keep the change only if no MATCH is lost.

## esc566: a volatile self-store as the only exact form; spill homes follow the first param store (2026-11-07)

- 0x14470 AppCallback14470 (app/app_002): the game reloads the cursor X (g_app+0x2600) and stores it back before
  `Y += 16`. esc274/esc325 tried 25+ plain forms: X = X, X *= 1, X += 0.0f / -0.0f, copies, references, struct
  copies, CVec2 operators, int puns, a float* cursor (all folded or bigger: 8-92). `_mm_store_ss(&X, _mm_set_ss(X))`
  keeps the store but always through `mov eax,&X; movss [eax]` (7). `*(MATCH_VOLATILE float *)&X = X;` and
  `X = *(MATCH_VOLATILE float *)&X;` both give the game's `movss xmm0,[X]; movss [X],xmm0` -> MATCH. Kept the first,
  with a note, as the documented only-matching-form exception.
- 0x16FCD0 GetChannelRisk (ai/ai_014): the two MaxF spill temps live in dead incoming parameter homes, and which
  class gets which home follows the pointer parameter stored FIRST. `*c = zero, *a = zero; *b = zero;` gives the
  game's homes (no stack-slot rows; residue then the c-before-a store order), any a-first order gives the swapped
  homes (9 stack-slot rows: separate statements, `*c = *b = (*a = 0)`, pointer copies declared c-first, an inline
  Clear(c, b, a) helper). The game stores a, b, c with the c-first homes; no form reproduces both. Stall at 6.
- 0x109190 (vehicle/C_vt_003B1108) 6 -> 2 (permuter, then hand-reduced): writing `row[1].y = b` AFTER the
  `row[1].z = 0` store (the game's store order is +0x28 before +0x24) hoists `lea edi,[esi+0x10]` (Mat3Mul's a,
  from the `c0 = m_local.row` copy) above the b store as in the game. Left: the two row[2] zeros go through EDI
  (`[edi+0x20]`) where the game uses `[esi+0x30]`; every form that stops them using c0 also stops the hoist (15-24).
- Tooling: the permuter's C parser (dp) rejects `ui64` literal suffixes ("re-rendered body fails to build");
  a plain `0x790798FBA1182C00` gives the same code (0x11A8F0 6 = 6) and lets it run.

## esc567: escprune.py, a sweep of stale escape decisions (2026-11-07)

`tools/escprune.py <tu> [..] | --all-gameplay` re-tests every escape a TU's harness drivers declare: entries of
`void *volatile X[] = { .. };` arrays (any name: harness_escape*, g_*Escape, g_pins ...) and, with `--kind scalar`
or the default `all`, single `void *volatile X = &g;` pointers. It compiles the TU's files once, then per entry writes a
copy of that one driver file with the entry removed under build/escprune/<tu>/ (harness/ and src/ are never edited;
the original folder goes on the include path), recompiles only that copy, relinks with the driver's own HARNESS-LINK
flags (tsweep.py's approach) and scores every `// FUNCTION:` of the TU. Rows in build/reports/escprune.tsv:
GAIN / BETTER / MIXED / LOSS / WORSE / SAME / FAIL, plus a `combo` row with the union of a file's helpful entries
(the singles do not add up: in audio C_vt_003AD188 dropping g_sfxVolumeScale or g_audio4A1EF0 alone gives
0x13EF40 189 -> 181, both together 189). Unit test: tools/test_escprune.py. Cost: about 2 s of wall time per entry
at --jobs 8 (165 TUs, 2,135 entries in ~1 h with three runs in parallel); FAIL rows are XDK function addresses whose
removal leaves the symbol unreferenced and unresolved (LNK1120), not candidates.

Sweep over every gameplay TU with a NONMATCHING function (build/lowprio_tus.txt and esc566's TUs skipped):
- 0 MATCH gained. 166 entries cost a MATCH and 184 make a score worse, so most escapes are load-bearing: never
  "clean up" an escape array without this check.
- 16 removals in 12 TUs lowered scores with no MATCH lost and were kept (progress.py confirmed per TU):
  0x183EF0 129 -> 99 (&g_fxJoltFade0), 0x184590 172 -> 153 (&g_fxJoltFadeA + &g_fxJoltFadeB), 0x17E8A0 102 -> 99
  (&g_fxListNext), 0xB7E60 245 -> 225 (&g_fe_56FBE8), 0xE5570 378 -> 370 / 0xE6320 182 -> 169 / 0xE68F0 90 -> 82
  (&g_hudGridRight + &g_hudGridLeft), 0x1888F0 86 -> 79 (&g_sunTexB), 0x15F10 139 -> 133 (&g_frameCount), 0x13EF40
  189 -> 181, 0x8C920 579 -> 571, 0xCD350 74 -> 68, 0xD0150 92 -> 90, 0xD19F0 382 -> 380, 0xEDDC0 825 -> 820,
  0x4B4D0 973 -> 971.
- Stale re-escapes: g_fe_56FBE8, g_audio4A1EF0, g_sunTexB (esc336) and g_frameCount (esc339) were put back after
  esc305 had removed them as DIRECT-RW, each measured in a context later fixes changed. The escapeaudit DIRECT-RW
  verdict was right; the score that overruled it went stale. The jolt constants (g_fxJoltFade*) are initialised
  .data floats the game only reads; un-escaped, VC treats them as plain globals again.
- Function-pointer pins that force a stand-in's register convention (`harness_pin_PartAnchorRegs`,
  `harness_pin_BuildFrustumPlanesRegs`) show up as BETTER/MIXED too (0x131F60 888 -> 884); they are not aliasing
  escapes and were left in place.

Rule: after a callee, convention or stand-in fix in a TU, run escprune.py on it; keep a removal only if it loses no
MATCH, and verify combined removals together. Final link: every removal changes the harness's alias picture only;
check each against the real program with tools/linkctx.py when its function links (another TU's real code may take
the address).

## esc569: a real body hidden behind a placeholder name; a punned member store through a pointer local (2026-11-07)

**Shadowed real body.** RetireFinishedSlots 0x111850 (vehicle/surfaces) had one residue: the loop counter `i` and
the strided slot pointer took each other's spill slots ([esp+0x10]/[esp+0x14]); every instruction was otherwise
equal. Earlier rounds tried loop shapes, hoisted locals, a `#define`d slot pointer, a 1,740-variant permuter run, and
esc325 filed it as a spill-colouring tie. The cause was the callee: the real UnlinkSlot 0x111BD0 body sat in the same
src file as `void func_00111BD0(..)` (ddc import, MATCH through its own HarnessEntry71), while surfaces.h and both
callers (0x111850, 0x111680) say `UnlinkSlot`, which the driver defined as an opaque stand-in (`g_fsink`, `g_clob`,
five sink stores). convverdict had flagged it: `conv callee 0x111bd0 UnlinkSlot: DIFF(regs) game regs[edx edi]
maybe[ecx] | ours regs[edi]`. Renaming the definition to UnlinkSlot, deleting the stand-in and pointing
HarnessEntry71 at UnlinkSlot: 0x111850 8 -> MATCH, 0x111BD0 and 0x111680 still MATCH, surfaces 20 -> 21, nothing lost.
escprune.py afterwards: no escape removal helps. The spill colouring of a caller follows the real callee (what it
reads and clobbers), so a "colouring tie" is only a tie once every callee in the TU is the real body or a faithful
stand-in. Lead scan (build/agent_esc569/namescan.py): src definitions whose VA a header declares under another name
AND whose TU's harness defines that other name. Six rows on 2026-11-07, none in this round's fence: 0x153A20
IsIdle and 0x153BE0 Func_153BE0 (audio_020), 0x17DF50 BreakerId (C_vt_003B122C, BreakerIdBody), 0x214B0
(discerror), 0x96520 PollAuth (xblserver). Some are deliberate (a body split for a convention); read each.

**Punned member store.** CBoostSprite::InitFlame 0x48800 (render/C_vt_003AB368): the game stores pos.x
(`mov [eax],edx`) before spilling the pos.y difference, ours after it (2 moved rows, score 8); ~15 earlier forms
(one expression, reference locals, size-first, CONV_STACK_THIS, the header inline) stayed at 8. Permuter `--gen mix`
found MATCH in 36 s. The load-bearing part: the closing `*(CBoostFlames **)&u = flames;` written as
`CBoostFlames **slot = (CBoostFlames **)&u; *slot = flames;`. The local works first, last, or between the other
stores (5/5 MATCH). The matched InitGlow 0x4B1C0 writes the same field with the direct cast and has the late pos.x
store in the game too, so the two forms give the two schedules. Untested elsewhere: 15 such `*(T *)&member = v`
stores in src/ (grep `^\s+\*\(\w+ \*+\)&\w+ = \w+;`); try the pointer local where a nearby store is one slot off.
The same trick did not move PackQuat 0x117240, Refresh 0x5A640 (a `float *` local for m_shown: 81) or 0x10CD10
(an `int *` local for the f[4] store: 8).

## esc571: shadowscan.py; punned stores through pointer locals, tree-wide (2026-11-07)

**shadowscan.py** (tests: tools/test_shadowscan.py) is esc569's namescan.py made precise. For every `// FUNCTION:`
definition it takes the name from the annotation's own symbol when there is one (`?Name@..` or a plain name; the
first head line after the annotation is often a `static __forceinline` helper or a stand-in prototype), then lists
other names the same TU gives that VA: a harness body whose head line or the comment directly above it reads
`// 0x<va> Name ..` / `// Name (0x<va>)` (STANDIN), or a declaration `ret Name(..); // 0x<va> ..` (the address
FIRST in the comment: `// slot 3 (called by 0x241A0)` names another function) that the TU uses and defines nowhere
(ALIAS). Driver callers (bodies that call the src name: HarnessEntryN, CallX), bodies defined in the src file
itself, and anything inside `#if 0` / `#ifdef X` / the `#else` of `#ifndef X` are skipped; src definitions in such
blocks are flagged `disabled`. namescan.py's six rows: 0x153A20/0x153BE0 (audio_020) were parse errors
(`__declspec(noinline)` and an `extern` line taken as the name), 0x96520 PollAuth (xblserver) is an `#if 0` draft
kept out on purpose (its note: the real body is worse than the stand-in). The two real ones, both fixed with no
score change:
- 0x17DF50 (fx/C_vt_003B122C): the body was `BreakerIdBody`, BreakerSlotShare 0x17DB20 and BreakerRefresh 0x17E0C0
  called `BreakerId`, a driver stand-in. Renamed to BreakerId, stand-in deleted, fxtypes.h's BreakerIdBody line
  removed: 17/21 MATCH and every score equal (0x17DB20 25, 0x17DF50 and 0x17E0C0 still MATCH). The fxtypes.h note
  "entry registers differ from the original" no longer holds for the TU build (0x17DF50 MATCH as the callee).
- 0x214B0 (app/discerror): WaitDiscReady 0x21790 stored `(FileErrorCallback)ShowDiscErrorCallback`, an alias
  declared at 0x214B0 and defined as a stand-in in discerror.m5.cpp. Now stores ShowDiscError itself; 2/3 MATCH,
  0x21790 11 = 11 (the function is only address-taken, and the driver already pins it).
After both, the tree-wide scan has 0 rows (also with --all). Neither shadow moved a score, unlike esc569's
0x111850: a shadow matters when the stand-in's convention or clobbers differ from the real body's (convverdict
DIFF on the callee), so check that column first when a row appears.

**Punned stores through pointer locals** (esc569's InitFlame form), tried in NONMATCHING functions only. Wins,
each a TU build with no MATCH change:
- SetupFontText 0x1C1B20 (cg1/render2d_005) 27 -> 12: ALL THREE stores `*(CFont **)&invSize.x = font`,
  `*(const unsigned short **)&invSize.y = text`, `*(float *)&m_28 = 1.0f / w` through named locals; one alone 23-27,
  two 18. The note's "1/w store scheduled after the font/text stores" is gone; only a stack-slot offset is left
  (permuter 480 s: 12).
- 0x12FEE0 (physics/physics_002) 77 -> 22: both per-wheel float stores in the zeroing loop through `float *`
  locals; either one alone: 77. Left: pop placement in the tail.
- Select 0xEAA10 (frontend/widgets_007) 136 -> 123: both arms' `*(int *)&s->invSize = 0/1`.
- 0xD3060 (frontend/C_vt_003AB5C8) 132 -> 114: all four `*(CVec2 *)&s->textScale = inv`; the first alone 124.
No change: 0xB6ED0 (8: the int pair through locals 11, m_28 or draw through a local 8), 0x755E0 (31), 0x17C170 (212),
0xC4690 (157), 0x1C0BD0 (146), 0xBAB00 (178), 0x759F0 (178), 0xDF960 (330), 0x33740 (630), 0x12FA40 (138).
Worse: the same three locals in widgets_007's FeListText/FeListTextAt helpers (an inlined SetupFontText) took
0xEB5E0 98 -> 121 with 0xE9DA0 unchanged (reverted). Pattern: the pointer local helps when EVERY punned store of a
group goes through one (a partial conversion is neutral or worse), and in a shared inline helper it changes each
caller differently, so test the helper's callers one by one. The punned stores to find:
`build/agent_esc571/punscan.py` (lists `*(T *)&m = v` lines with the enclosing function's status and score).

## esc573: one value at two uses, named at one; store groups through one struct pointer; escape conflicts (2026-11-07)

**Name the value at one use, keep the other a temporary.** SetupFontText 0x1C1B20 (cg1/render2d_005) was left at 12
after esc571, all rows stack slots: the game's frame (`and esp,-16; sub esp,0x18`) holds three distinct CVec2 slots
(operator* result / anchor-minus temp at esp+8, off at +0x10, the size temporary at +0x18); ours put the result at
+0x10, let off and the size temporary share +0x18 and left esp+8..0xF unused. `CVec2(sw, height)` occurs twice
(`off(*pivot * CVec2(sw, height))` and `size = CVec2(sw, height)`). Naming it at both uses (`CVec2 sz(sw, height)`,
sv22_02/esc234) gives the game's slots but costs 40-48 elsewhere. Naming it ONLY for the size store, declared before
off, while the multiply keeps its own temporary, gives MATCH:
    CVec2 sz(sw, height);
    CVec2 off(*pivot * CVec2(sw, height));
    pos = *anchor - off;
    size = sz;
The named local lives across off's lifetime, so it no longer shares off's slot. render2d_005 29 -> 30 MATCH and
render/radialblur (which #includes render2d_005.cpp) 20 -> 20. Rule: when the game has one more live stack slot than
ours and the same expression is built twice, name it for the later use and declare it before the local it must not
share with.

**Store groups through one pointer (esc571 continued).** CFeTallySprite::Setup 0xB6ED0 (widgets_002) 8 -> 6: the
punned `*(int *)&invSize.x = invX; *(int *)&invSize.y = invY;` through ONE `struct IntPair { int x, y; } *inv`
pointer (two separate int pointers: 11) puts the draw store after the xorps like the game. SetupButton 0xF2140
(render_001, lookalike.py's nearest neighbour of 0x1C1B20) 16 -> 8: `CVec2 *inv = &invSize; *inv = CVec2(1/x, 1/y);`
puts both invSize stores before the `m_28 = id` store. Both still differ in one store's place.

**A dead duplicate store moves a later load order.** Func_CDAD0 0xCDAD0 (C_vt_003AB5A8) 8 -> 6 (permuter dp): an
early copy of the function's own `m_3208 = 0x27E` store (VC deletes it) gives the game's m_18-first load order in the
closing `m_19 ^ m_18`; `m_19 = m_18 = false` or swapped stores alone stay at 8. The remaining 6 is the Func_CE2B0
call (an MVP draft, so its `this` is pushed instead of the game's EDI).

**Escape conflict (lead, not landed).** Func_C9F50 0xC9F50 (C_vt_003AB4C0) MATCHes with g_fe_570868 in the driver's
escape array and x read inside a TU-local AddChild expansion between the size and colour stores (the escaped load can
no longer rise above the size stores). The same escape costs CFeHelpBox::Setup 0xC9870 its MATCH (its x load one
instruction early, and 10 source forms stay at 6-43), so the escape was reverted (C9F50 stays 7). The two functions
want different aliasing for one global: one of them still has a source difference not found yet.

## esc574: by-value results: an [eax] read and a shared slot exclude each other; R11 counterexample (2026-11-07)

**A by-value call result is either read through EAX or shares a slot, not both (VC 7.1).** C_vt_003A9514::Setup
0x15BD10 (camera/players). The game copies CamLookAt's matrix result through the returned pointer
(`movaps xmm0,[eax]; [eax+0x10] ..`) AND puts that result in the same 0x40-byte slot as the earlier ToMatrix result
(frame 0xF8). Measured forms, all with `CVec4 d; d = TransformPoint(..)` (the game's copy of d; with it every
instruction matches and only slots differ):
- unnamed temporary (`look = CamLookAt(..)`, two statements or nested in one): read through EAX, slot NOT shared
  (frame 0x138): 20 stack-slot rows;
- `&CamLookAt(..)` into a pointer, in or out of a block, either result: read through EAX, not shared: 20;
- `CMatrix r = CamLookAt(..)` in a block, `const CMatrix &r = ..`, the CopyMatrix macro (binds a reference),
  a forceinline helper `return CamLookAt(..)`: slot shared (game frame and every slot), but the copy reads
  `[esp+0xc8+16k]`: 12 (4 operand rows);
- the earlier result (ToMatrix) named instead: never shares (39).
So VC lets a result share only when it is bound to a name or reference (which makes the copy read the slot); an
unnamed temporary keeps its own slot for the whole function. The game's combination is not reachable with any of 20
forms; the open lead is a source shape where the result is bound but used once right after the call. Kept: the
nested `look = CamLookAt(&(look = ToMatrix()), ..)` rewritten as two statements (identical code, 8).

**R11 counterexample.** AILaneLerp 0x178AD0 (ai/ai_016) is aligned in the game (`push ebp; mov ebp,esp; and esp,-16`)
and still calls After 0x178B80 with three register params (node=EAX, this=ECX, at=EDX). Ours passes `this` on the
stack. Moving every vector of AILaneLerp (a, d, m, both `out` stores) into depth-0 forceinline helpers (R11's "the
caller that only stores a vector wrote it in an inline helper") gave identical code, so in ours the two-register
limit does not come from AILaneLerp's own body. esc210's knob test puts it in the AISplineEval -> AILaneLerp edge.
Treat R11 as "an aligned ancestor CAN limit", not "always limits".

**Lerp 0x485F0 (render/render_026).** The game adds `a.x + s.x` but `s.y + a.y`. That asymmetry rules out a single
symmetric header operator+. Every symmetric form scores 12.

## esc576: a field copied into a local, and sums of globals that only the data check sees (2026-11-07)

**Read the field at each use instead of a once-read float local.** C_vt_003ABE64::Func_B4B10 0xB4B10
(online/statkeys, 1441 bytes) sat at 3 for four escalations (esc185/esc317 classed it a register tie: the RSURVDIST
value at +0x6C sits in EBX in the game, EAX in ours; 20+ forms on `dist` itself). The permuter (`--gen mix`, 89 s)
found the cause in the block BEFORE it: the best lap was `float lap = *(float *)(this + 0x40);` used in two compares and
`(int)(lap * 1000.0f)`. Reading `*(float *)((char *)this + 0x40)` at each of the three uses (no local) gives
MATCH. The local changed which values were live across the RLAPTIME calls, and so the colouring of `dist` that
follows. The lesson: when the differing register belongs to a value with no source-level lever, try removing a
nearby local copy of a field (one used only in compares and one conversion). That is the inverse of esc573's
"name one use".

**Sums of three globals: VC's load order follows the operand order; masked addresses hide it.** In the same
function, `g_fe_44D1F8 + g_fe_44D220 + g_fe_44D1D0` (one count per mode) scored MATCH, because the harness masks
addresses, but its data check printed `DATA? WRONG orig 0x44d1f8; ours g_fe_44D220` and two similar lines. Ours
loads `a + b + c` as b, c, a. The game's order (1F8, 220, 1D0) comes from the source in address order
`g_fe_44D1D0 + g_fe_44D1F8 + g_fe_44D220` (likewise 1E4/20C/234 for CRASHEVENTSCOM). A harness MATCH with `DATA?`
lines that name the operands of one commutative expression in rotation is a source-order bug, not a placement
problem: reorder the operands until the lines go away. (`python tools/datacheck.py --all` lists the rest. On
2026-11-07 its remaining rows are harness placement `WRONG?` rows, not rotations.)

**Stalls recorded this round** (all re-measured, 4-6 hand forms each plus a 500-600 s `--gen mix` permuter run; none moved):
- 0xA0BF0 (2): a commutative 16-bit `add` destination tie. The game keeps sel's register; no operand order, cast,
  `+=` or reference moves it.
- 0xA76D0 (3): DX vs AX for `pos + scroll`. Taking the sum from ListSetCountInline's return value is worse (8).
- 0x1B6310 (6): the game duplicates the epilogue. `result = n` on both n >= 0 paths matches every other row (26)
  but VC 7.1 keeps one shared exit, and without the `result` phi the EBX zero register disappears.
- 0x101790 (7), 0xA6140 (7), 0xAB850 (8): register ties. Typed views, bool values (esc560) and `&& this` (esc562)
  did not move them. In 0xAB850 every form loads the byte count with a 16-bit `movzx cx`; the game uses a 32-bit
  `movzx eax`.
- escprune over the five online/net TUs: one entry helps (`&g_46469C` out of C_vt_003AC0F0's g_onlEscapeIcon:
  0xACB90 1472 -> 1463, kept). online_003's only entry is load-bearing (0xA6140 7 -> 14 without it).

## esc578: the data-operand scan (`datacheck.py --report`), sum operand order, the esc561 lever on Setup (2026-11-07)

Report docs/research/batches/esc578.txt; scratch build/agent_esc578/.

1. **Where `DATA?` lines come from.** tools/harness.py runs tools/datacheck.py's `check()` on every MATCH (esc62):
   for each masked address pair whose game operand lies in .rdata/.data it resolves ours through the harness map to
   `symbol + offset` and compares with the game (FLOAT/STR bits, named globals by their known address). Findings
   are printed as `  0x<va> DATA? <kind> ...` and progress.py stores them per TU as `"data"` in build/progress.json
   (advisory; MATCH still counts). NONMATCHING functions have their own mode (`--nonmatching`, esc308) over
   difflib-aligned rows. New: `--report` runs both over every TU's last harness build and writes
   build/reports/datawrong.tsv with one class per finding: ORDER (the game's object is one of ours elsewhere in the
   function and vice versa: same objects, other order), WRONG (another object/value), ORDER? (a NONMATCHING
   `swap` row), ALIGN (NONMATCHING: the game's string / global / address occurs in the TU's source, so the diff
   paired the wrong rows), LOW (WRONG? or lo), INFO (STATIC/LIT). Tests: tools/test_datacheck.py.
2. **Tree-wide result (2026-11-07, 3377 MATCHes, 864 NONMATCHING).** No MATCH has a real data error. The 8 MATCHes
   progress.py reported as flagged were all audio_015 (0x14D2C0, 0x14D5F0, 0x14D8A0, 0x14DB50, 0x14F130, 0x150B90,
   0x151490, 0x1516C0): function-local `static const CgsID kSoundId = ...` objects that the LTCG map does not list,
   so ours resolved to `kTrkLoopId39CB80 + 0x20..0x68`; every one holds the game's value at the game's operand
   (0x39CB90 = 0x72231F97E86ADBC0 = 0x14D8A0's id). `check()` now reports such operands as STATIC (information):
   read-only, past a named object, with the game's non-zero 4 bytes. The 17 MATCHes left at LOW are the same
   placement artefact for writable statics or zero/pointer values (gamemodes_007 0x25500's g_25500_s0..guard,
   net_016's s_players, environment's g_envEu*, kNearBands's `[eax*4 + array-4]` displacement in 0x105FC0).
   NONMATCHING: ORDER in 44 functions, WRONG in 75, ORDER? 121, ALIGN 23, LOW 67. Most WRONG rows are still
   mis-paired rows (0x171E30's kAISteerGainA/B: the game's arm order B, A, A, B is ours too; 0x1A6B40's horn table
   is a stand-in with other values; 0x13FE10's "Lap/Touch Message Volume" exist in the source). Read a WRONG row
   with `harness.py --show --full --only 0x<va>` before acting.
3. **Sum operand order (0x6BC40 C_vt_003AC120::OnMessage, two 9-global sums).** For `g1 + g2 + ... + g9` VC loads
   the last two operands in source order and then the rest from right to left; the game's loads were 1DC, 1E0, 1E4,
   22C, 230, 234, 204, 208, 20C, which comes from `20C + 208 + 204 + 234 + 230 + 22C + 1E4 + 1DC + 1E0`. The score
   stays 113 (masked addresses: the order is invisible to it), so this is a final-link correctness fix only. The
   game's structural difference (all nine loaded into registers, ours folds one as a memory add) is untouched;
   `20C + (rest)` changes nothing.
4. **A folded constant product is a WRONG FLOAT row.** 0x162A90 PlaceAt: `Tan(lens->m_6c * 0.5f * 0.017453292f)`
   compiled to one `mulss [pi/360]`; the game multiplies by 0.5 (0x3B1684) and pi/180 (0x3A1248). A named
   `float halfFov = lens->m_6c * 0.5f;` restores both (188 -> 187; esc435's `prod` fold, found here by datacheck
   rather than constset).
5. **esc561 does not reach long-lived locals.** CB3VSelectComponent::Setup 0xF0EA0 (this=ESI, flag=CL, eight stack
   args). Game call sites with address temporaries (0x74D30: `lea edx,items; lea eax,list; mov cl,bl`) skip ECX,
   which fits the flag declared LAST (the current declaration). 0xA6140's list/items are locals formed long before
   the call (`lea eax,[ebp+4]` at +0xA6, `lea ecx,[ebp+8]` at +0xF1), and the flag declared before list, between
   list and items, or after items left it at 7 (all 46 sites + stand-ins swapped with tools/swapargs.py each time;
   the flag-first build re-ran 27 TUs: no MATCH change). Reverted.

## esc579: large near misses that stay (scheduler latency fill, register-priority splits) (2026-11-07)

Report docs/research/batches/esc579.txt; scratch build/agent_esc579/ (mkvar.py composes tryfn --variants files from
the current function plus substitutions; dlldis.py disassembles a harness case.dll range). Eight large functions
(29.5 KB together) measured and attacked; no MATCH. What the evidence says, so the next agent can skip or aim:

1. **Scheduler latency fill (SKIP CLASS).** CVehicleAudioSet::Init 0x137F50 (13,073 bytes, score 6): the game emits
   `mov eax,cfg; mov ecx,group; movss xmm0,[scale]; mulss xmm0,[vol]; mov ebp,[g_valueDB]`; ours puts the
   `g_valueDB` load between the movss and the mulss. Placing the product before or after the helper's db load
   (a TU-local helper copy: 12, and 600+ rows with the product after the load), or inside a comma expression in
   the cfg, group or var argument of the next registration (6 each) moves nothing: the post-RA scheduler works on
   the dependence graph, so source order within the block is invisible to it. 0x109560 (1,610 bytes, 6) is the
   mirror image: the game fills the `lea ecx,[esp+0xc0]` -> `push ecx` gap with `lea edx,[ebx+0x10]` (Mat3Mul's
   lhs), ours does not. A forceinline wrapper taking (out, rhs, lhs), (lhs, out, rhs) or (rhs, lhs, out), a comma
   expression for lhs, `((CRigidBody *)this)->m_local`, a `const CMat3 *` lhs local, `CMat3 c(rt)` with Mat3Mul
   writing rt in place, and `if (true && this)` all stay 6; permuter 525 variants: 6. The game's other 13 Mat3Mul
   sites push first, so the difference is a property of this graph (the rep-movsd copy temporary), not of the
   callee. Both functions have now had 5+ escalations.
2. **Callee-saved web crossing a fixed-register call.** FlowStepA/B/C 0x64BD0/0x655A0/0x65BF0 (5,785 bytes, 15
   each) share one residue in the inlined `FlowBFader(idx + 0x23)` block: the game gives `idx` ESI although
   `m_w0000.Start` needs ESI for `this`, and splits it with `lea edi,[esi+0x23]` just before the call (arg in EBX);
   ours gives idx EBX (s's register, free after the m_28 store) with no split and adds 0x23 late (arg in EDI).
   Forms that leave it at 15: split/re-read of the m_28 store (41/15), ternary, `arg` declared first, `&& s`,
   a named movie local, `idx += 0x23`, a by-reference fader parameter (forceinline local class), a copy of the
   parameter inside the fader; `arg` before FlowBBegin 34; a block-scoped copy 43. Permuter 417 variants: 15.
3. **XMM numbering of a reused constant.** StrikeScoreDraw 0x55400 (2,187 bytes, 14): `kStrike_64` (.data
   0x54FB64) is XMM1 in the game and XMM0 here, used for `size.x * (k * inv)` and `size.y * k`; 8 operand orders
   and locals (k, inv, kx, field stores, y first) all 14; plus the `tex` spill store one row earlier. Permuter
   392 variants: 14. Same family as R8b's "emission order" items.
4. **RegisterTuning 0x132D10 (4,525 bytes, 14): the record arrives in ECX, the game's in EAX** (convverdict
   DIFF). A driver that calls it from a copy of the real caller AcquireTuning 0x11A810 (`&bank[i]` stored, then
   RegisterTuning + CopyTuning) changes nothing, so the choice is made in the callee: our racer load
   `mov eax,[ebx+0x13f4]` is scheduled above `sub esp`, and the record's entry copy follows it (the RA saw the two
   overlap). An early `char *cfg = t->m_stats.m_cfg` / `CVehicleStats *` local / racer local: 14. Truncating the
   body after the m_id store moves car to ESI, so the convention depends on the TuneFloat run. Permuter 474: 14.
   Open: what makes the game's IR copy the record before the first statement's loads.
5. BBB90 (1,874 bytes, 9, off/c ESI/DX vs EDX/SI in WStrCmpInline): row local removed, row hoisted (88), bool
   result, `!Cmp`, `&& this`: 9; permuter 363 variants: 9.

## esc580: a cold default arm from merged ternaries; a value the game keeps in the push-ecx slot (2026-11-07)

Report docs/research/batches/esc580.txt; variant files build/agent_esc580/v*.txt and their *.out scores.

1. **A default arm laid out after the first `ret` = two ternaries on the same test, default first.**
   CPartDyn::Func_12C530 0x12C530 picks two thresholds from the +0x38 field. The game loads lo's default (0.1) before
   `test ecx,ecx; je cold`, the taken arm loads both globals inline, and the 0.25 block sits after the first
   `ret 4` and jumps back (`movss xmm0,[0.25]; jmp join`). Seven escalation/supervisor rounds tried if/else,
   default+override, both defaults, gotos, switch, `do { break; } while (0)` and ternaries with a named field local:
   all 17-19. What gives it:
   `float lo = !*(int *)(this+0x38) ? 0.1f : g_partWearLo; float hi = !*(int *)(this+0x38) ? 0.25f : g_partWearHi;`
   Each ternary re-reads the field (no local: with `int x` the two ternaries were 25); VC merges the two diamonds,
   if-converts lo's default to a hoisted load and leaves hi's default as the cold block. The polarity is part of the
   form: `x ? g : K` for both gave every row right except `jne` for `je` (3), mixed polarities 17/19, hi first 6.
   17 -> MATCH. A merged pair of conditional selects is worth a variant whenever the game has a one-load block parked
   after a return.
2. **A value the game computes early and keeps in the entry `push ecx` slot across calls, where ours
   re-computes it at the use (`lea eax,[ebx+2]`), is a `MATCH_VOLATILE` local.** CLetterboxWidget::Init 0x509B0:
   game `lea ecx,[ebx+2]; mov [esp+0xc],ecx` next to the pool-flags store, `mov eax,[esp+0xc]` before the fifth
   Alloc. Our frame already had the 4-byte slot (push ecx) and never used it: VC rematerialised the cheap `pool + 2`.
   Plain forms (a local at the top or after m_progress, a `const int &` helper, a CHudPoolRec pointer, short pool,
   the real Alloc body, esc123/esc156, permuter 600 s) all stayed 15. `MATCH_VOLATILE int promptPool = pool + 2;`
   declared right after `int pool = m_poolId;` matches; the declaration position decides the store's place in the
   schedule (after m_progress 2 stack-slot rows, after the flags store 11). Same family as esc566's self-store: when the
   game keeps a cheap expression in a stack slot and every plain form recomputes it, try volatile at each position
   before calling it a spill heuristic.
3. **Stalls, for the next round.** 0x4EF50 (XMM numbering: t/zero/base in XMM2/XMM1/XMM3 vs ours XMM1/XMM3/XMM2; u
   copies 20-22, a `w -= t` colour 16, permuter 600 s); 0x175190 (next ESI / count EDI swapped plus a 3-byte outer
   loop-head pad the game lacks; recursive walk helpers 110, goto loop 74, count/next at function scope 17, permuter
   600 s); 0x2F380/0x2F480 (the depth store sinks below the ratio store and the aspect reload in ours; a `depth` local
   in two positions, float/unsigned/pointer copies, CONV_EXPOSE on aspect/ratio, a `split` local in 6 positions
   (int 17, bool 24): none moved it); 0x5FD30 (switch cases 0/1 share a tail; ours keeps case 1's copy, the game case
   0's; arms written out, one arm via the helper, different-but-equal expressions, goto into case 0's tail, a
   fall-through `if (0)` and case orders 0/1 swapped are all 16: VC merges the two adjacent identical cases before
   layout regardless of source order; non-adjacent orders 55-96).

## esc581: a neighbouring loop's compare moves a loop tail; escape status is per object, not per function (2026-11-07)

Finishers round on eight frontend near misses (scores 15-18); report docs/research/batches/esc581.txt.

1. **A loop's counter compare changes the schedule of the loop AROUND it.** Func_E9C50 0xE9C50 (RACE RESULTS rows,
   MATCH_VOLATILE tag index k) had one residue, the outer row loop's tail: the game loads i, k and m_138, then
   inc/add/cmp and stores i before k; ours loaded k first and folded m_138 into the cmp (18). Nine tail forms
   (`k += 2`, `++i < n` in the condition, a comma condition, an `ni` local, i before/after k) left 17-18. The
   permuter (--gen mix, 600 s) reached 8 by rewriting the INNER column loop as `while ((j - 1) < (2 - 1))`; reduced,
   `for (int j = 0; j - 1 < 1; j++)` (or `j + 1 < 3`) alone gives the game's tail exactly, and the only residue is
   that compare's own `lea ecx,[edi-1]; cmp ecx,1` (game `cmp edi,2`). Every canonical spelling of the bound gives
   18: `j <= 1` 22, `j != 2` 21, `2 > j` 18, `unsigned j` 21, a do-while 18, `int j = -1; while (++j < 2)` 18, a
   `j < 4 / 2` 18; `short`/`char` j 94-98. So the inner compare's form decides scratch-register use at the outer
   tail (the ECX the compare occupies), not anything in the tail itself. Landed at 8 with a `// matching:` comment;
   a second permuter run on the 8 form (500 s) found nothing. Take-away: when a loop tail resists every statement
   order, permute the condition of the loop next to it, and expect the canonical form to be somewhere the
   optimiser cannot see through (the game's bound was probably not a literal 2 at IL time).
2. **Escape status is a property of the object for the whole TU.** esc573 found 0xC9F50 MATCHes with g_fe_570868
   escaped (plus x read mid-AddChild) while the escape costs CFeHelpBox::Setup 0xC9870. Re-measured: with the
   escape, Setup's residue is exactly two `!o` rows (`movss xmm0,[0x570868]` scheduled between `movss [esp+0xc],xmm0`
   and `mov ecx,[esp+0xc]`: the esc579 latency-fill skip class), SetHelp 0xCA090 15 -> 18 and Func_CA200 0xCA200
   stays 17 (its four AddChild variants under escape 18-27). Taking the address inside SetHelp instead
   (`const float *px = &g_fe_570868`, or a `const CVec2 &` view) changes Setup exactly like the driver escape: there
   is no per-function escape status to find. The C9F50/CA090/CA200 group shares one residue (parent store between
   pos and size, `add eax,8` before the colour stores, the 0x570868 load after them); parent position in the inline
   (three AddChild orders) does not move it. Left at 7/15/17.
3. **MeasureFeText 0xF67B0, half a lever.** The game multiplies `ts.x` loaded into XMM0 by `ext + sum` built in
   XMM2 (kern's register); ours builds ext in XMM0 and folds ts.x as a memory operand. Accumulating ext into `sum`
   (`sum = g->offset.x + g->uvSize.x + sum; .. result = ts.x * sum`) gives the game's tail instruction for
   instruction but swaps kern/sum between XMM1 and XMM2 for the whole function (16, 14 regalloc rows); kern/sum
   initialiser forms (ternaries, declaration order, loop sum orders) did not swap them back. `kern` reused as ext 17,
   by-value CVec2 helpers do not compile (CVec2 is align(8): C2719). Permuter 600 s: 15.
4. **A named pointer for one store keeps a store group ahead of a call's set-up.** Func_85880 0x85880 (15 since
   esc117/esc122): the game stores body[1].m_0e/m_10 between the 240.0f XMM1 load and `push ecx; mov eax,ebp; mov
   esi,widget` of Func_EF170, ours set up all three arguments first. The permuter (--gen mix, dp, 491 s) found 0
   with several changes; reduced: only `SMenuBody *row1 = &v->m_body[1]; row1->m_10 = 0;` matters (m_0e and m_04
   stay through `body`; the arm rewrites and a `(0, body)` comma were noise: 8 without the pointer, 8 with them).
   Same family as esc569/esc571 (punned stores through named pointer locals), here on a plain member store.
5. **Stalls.** 0x7C060 (per-arm `lea esi,[edi+0x80c]`; the real CFeListPos::Prev in the driver for LTCG to inline
   gives 98-128: it stays a call; `&& this`, `(l = ..) != 0` in the conditions 106-122; a `CFeListPos &` 21;
   permuter 600 s); 0x85880 (Func_EF170 call set-up: the game keeps the m_0e/m_10 stores between the XMM1 load and
   `push ecx`; permuter 600 s); 0x6AAC0 (separate ECX zero for m_sent: a two-int loop and a u64 store 17, an
   8-byte loop 92 as esc222); 0x1C1060 (register for `next` at four exits; permuter 600 s).

## esc582: dead base-class vtable stores shape folding and scheduling (2026-11-07)

**Rule.** An inline constructor of a class with a polymorphic base first stores the base's vtable, then the
derived one. The base store is dead and never reaches the binary, but it is still in the code while VC folds
address arithmetic into operands and while the post-RA scheduler places instructions. So a run of vtable
stores (a `.CRT$XCU` object constructor, a member array of polymorphic objects) whose only residue is
(a) one pointer-walk `add reg,K` folded into the next store's displacement in ours (`mov [eax+0x120],vt` vs
the game's `add eax,0x120; mov [eax],vt`), or (b) a `pop`/`push` of a callee-saved register sitting at
another point among the stores, is missing those dead stores: derive the objects from a base whose
constructor stores a vtable (`struct SVtBase { const void *const *vt; SVtBase() { vt = 0; } };`).
The stored value doesn't matter (0 and a real vtable symbol give the same code).

Evidence: ConstructRaceObj 0x15790 (game/gameobj.cpp), the constructor of g_game. esc337 had it at 19 with
two rows left: the fourth pad slot's store folded the last `add eax,0x120` (the game keeps it), and `push ebx`
/ `pop edi` placed elsewhere. Placement `new` (with or without a throw() spec: VC tests the pointer for null
either way, 40-44), straight stores, pointer loops and member-pointer loops did not move them. Deriving the
4-element pad slot type `SPadVtSlot` from SVtBase gave 19 -> 8 (the add stays unfolded and `push ebx` moves to
the game's place). The epilogue's `pop edi`, which the game puts after the +0x2E068 store (two stores before the
end) and ours put right after the loop, then followed from a dead base store in the +0x2E070 object: 8 -> MATCH.
A `do { } while (0)` or a one-pass `for` around the last two stores (a block boundary) changed nothing, so it
is the dead instruction, not a block edge, that limits how far the scheduler lifts the pop. No other function in
the TU changed.

Also measured this round (no lever found; the details are in docs/research/batches/esc582.txt):
- The batch's "structural" first differences from equiv.json were mostly not wrong fields. 0x17F7E0 (0x40 vs
  0x50) and 0x78DD0 (0x28 vs 0x30 frame) are stack slots, 0x4D310 (0x14 vs 0x10) is two spill homes, and
  0xECE60's FLOAT rows (fieldcheck: 38 vs 19) are which of two loop-invariant constants VC keeps in XMM6, not a
  wrong literal. Read the `--show` rows before taking an equiv first difference for a field bug.
- Permuter results that change behaviour are not leads: 0xE2780 19 -> 6 came from `id & 0xFFFFFFFF`
  (drops the id's high word), 0x11A810 18 -> 15 from a car copy that is uninitialised on the loop path.
  (esc584 then matched 0xE2780 with a valid form: see "esc584".)

## esc584: the esc582 sweep found no more vtable-store runs; a ternary argument for a 64-bit conditional replacement (2026-11-07)

**Sweep result (esc582 lever).** A linear sweep of all of `.text` (build/agent_esc584/sweep.py) for `mov r/m32,
imm32` whose immediate is a `.rdata` pointer to code found the vtable-store runs in ConstructRaceObj 0x15790 only;
the other hits are string/table pointers whose first dword happens to look like a code address (0x38D4F4 in
0x6B920, 0x38E8A8 in 0x6FDA0/0x64580, 0x38FFBC in 0x782F0). No NONMATCHING function stores a real vtable, so the
esc582 lever has no second target today. A harness-diff scan for the two esc582 symptoms (more unfolded
`add reg,K` in the game, or a callee-saved push/pop row moved: build/agent_esc584/sig.py, 39 functions with <= 40
diff rows) gave only plain store runs, not object construction.
Negative result: the lever does not carry over to plain dead stores. In InitBlurView 0x2EBE0 (score 6, `push esi`
one store early: the esc582 symptom (b)) an extra store to the same field before the real one (`f20 = 1; f20 = 0`,
`b30 = 1 ... b30 = 0`) left the code unchanged (6), and a dead `mask = 0` / int store at f1c went to 17. So VC
removes a plain dead store before scheduling, and only the store made by an inlined (base) constructor is still
there for esc582's folding and scheduling. Only use SVtBase where the objects are really constructed.

**Rule (0xE2780).** A 64-bit value (a register pair) that is conditionally replaced and then passed straight to a
call: `if (id < 7) id = groups[id][0]; f(id);` and `f(id < 7 ? groups[id][0] : id);` compile differently.
With the reassignment, the merged id inherits the original variable's register pair (lo ECX / hi EAX), and the
event arm's index then goes in EAX, the same register as the other arm's index. The post-RA pass then hoists the
identical `mov eax,[eax+0x25c]` above the `jne` (score 19, all regalloc/hoist rows). With the ternary, the
merged value is a fresh temporary (lo EAX / hi ECX), the arms start with different instructions and nothing is
hoisted: MATCH. `if (id >= 7) ev = id; else ev = group;` gives 7. The same change in the shared inline
EventFirstId (include/frontend/C_vt_003AB4D0.h) loses 0xE27E0 (`m_isVehicle ? g_vehicleIds[i] :
EventFirstId(i)`, a MATCH) and moves the big C_vt_003AB4D0 functions both ways (0xE0740 255 -> 173, 0xDAED0
444 -> 475, 0xDB4E0 1392 -> 1360): reverted, so the form is per site. It is not a general clamp rule: int clamps
in the same shape got worse (flow_003 0x655A0 15 -> 41..43, where the game keeps the reassigned idx in the
original register; online_004 0xA76D0 3 -> 27..31).

## esc583: a repeated field block is one inline helper; commutative operand order follows the operand's path; a store kept above a global load = an escaped global (2026-11-07)

Structural near misses (scores 20-23); report docs/research/batches/esc583.txt.

1. **Two arms that set the same group of fields from a level index are one inline helper.** OnRacerResult
   0x27250 (gamemodes_007) sets the boost bar's m_30/m_size/m_rate/m_multiplier/m_minFill from level 0 in one arm
   and level-1 in the other. Written out per arm (20 after the fixes below: 6), the else arm stored m_multiplier
   before the m_rate reload; a `static __forceinline void SetBoostBarLevel(CBoostBar *b, int level)` called
   from both arms gave the game's order exactly (6 -> MATCH). The same helper did NOT fix V23 0x29DF0
   (gamemodes_013, level `++m_30`: 21 -> 27..43 in 10 forms), where the game copies the level through EDX/ECX
   between the table loads, so that site has another shape.
2. **The order of a commutative `a * b` of two memory operands follows the operands' access paths, not the
   source order.** 0x27250's `bar->m_fill -= bar->m_multiplier * bar->m_size` loaded m_multiplier first in
   either operand order (esc334: both orders give the same code); reading one operand through another, equal,
   path, `opp->progress.boostBar.m_size * bar->m_multiplier` (bar = &opp->progress.boostBar), gives the game's
   `movss xmm1,[m_size]; mulss xmm1,[m_multiplier]` (8 -> 7, and 7 -> 6 for the same move on `g_minBoostTime *
   opp->...m_rate`). When an operand swap of `mulss/addss reg,[mem]` resists both source orders, vary the base
   expression of one operand.
3. **A base+offset pointer the game keeps in a register for ONE store (`add eax,0x119c; mov [eax+0x50],dl`)
   while ours folds it (`mov [ecx+0x11ec],dl`) = the pointer has a second use that disappeared later.** Two
   stores through the same `first` pointer (or `first->m_full = first->m_full = false`) keep the add (20 -> 8);
   a dead read, an `if (first)` test, `first = 0` afterwards, a bool* local, a reference: all fold (27-35).
   The real source's second use is unknown (an inline that stored and then overwrote the flag is likely).
4. **A game that stores through `this` and only then loads a global (ours hoists the global's load above the
   stores) = the global is address-taken in the game** (the converse of esc565). CB3HUDCrashStyle::Init 0x4F020
   stores m_progress/m_localPlayer and then loads g_hudTextures for Find; with `&g_hudTextures` in an escape
   array (hud_001.standins.cpp) 22 -> 8. The rest is the m_root reload after the m_label store (permuter 600 s:
   no gain).
5. **Pin a single-site callee whose game convention is the plain declared one.** CAwardTracker::Credit 0x1994D0
   has one caller (0x198F0A) and keeps `ecx + 4 stack args, ret 0x10`; unpinned, LTCG gave ours victim in EAX
   and Func_198E60 a `mov eax,edi` argument set-up. PIN_METHOD in score.drv.cpp: 0x198E60 22 -> 14 (the rest
   is the [p+0x500]/[p+0x68] store order; every statement order that puts the 0x500 store first re-allocates the
   whole function, 51-84; permuter 600 s no gain), Credit 428 -> 436 with the right convention.

## esc585: a two-variable register swap goes with a copy-only local; esc561 on a three-arg member (2026-11-07)

Finishers round (scores 18-22); report docs/research/batches/esc585.txt.

1. **The loaded value is the variable the game loads into.** KeyLookup 0x175570 (19): the game loads `*idx`
   into EBP (`xor ebp,ebp; mov bp,[eax]`) and copies it to EDI (`mov edi,ebp`, then stored to cur's slot), so
   the source is `node = *idx; cur = node;`, not `cur = *idx; node = cur;` (ours loaded into the copy's
   register). That alone gave 22 rows that were ALL one swap: `from` in EDI and cur in EBX (game: EBX/EDI).
2. **A pure two-variable register swap (every row `!r`, the same pair) = a copy-only local feeding one of
   them.** The 1/2 arms read `unsigned short next = nd->m_next[k]; cur = next; .. node = next;`: `next` is a
   copy partner of cur, and VC's allocation order then put cur behind `from`. Assigning cur directly
   (`cur = nd->m_next[k]; .. node = cur;`) took the game's EBX/EDI: 22 -> MATCH. Declaration orders,
   `unsigned`/`char` from, from/count order (22-48) and a 600 s permuter run (19) never moved it. Did not
   carry to RoadStepFind 0x175190's next/count swap (17; renaming the walking copy 69).
3. **esc561 also holds for member functions with two register args.** Func_154800 0x154800 built
   Func_155590's pushed `path` in EAX where the game uses EDX, skipping both register args (a=EAX, b=ECX):
   declaring path FIRST, `(char *path, int *b, int *a)` (tools/swapargs.py --order 2 0 1), gave 18 -> 7;
   0x155590 stays MATCH with the same convention (regs eax ecx, two stack args, ret 8).
   The last 7 rows were scratch picks around two member-pointer tests: `m_streamObj2->m_state > 9 ||
   m_streamObj2->m_state == 0` (case 5) and the case 8 `== 0xB` / `0xA ==` pair. **A pointer member read
   for two tests in a row where the game chains both loads through one register (`mov eax,[ebx+0x5e0]; mov
   eax,[eax+0x24]`) and ours alternates = a block-local copy of the pointer**: `CAudioStream *stream =
   m_streamObj2;` in each block (case 5: permuter `--gen own` cache_member, 7 -> 2; case 8 the same by hand,
   2 -> MATCH). The local must cover only the tests: around case 5's LoadBank call too it scored 26. The scratch
   picks of LATER blocks (LoadBank's lea, the m_format chain) moved with it: scratch rotation follows the
   number of temporaries before the block, so fix the first differing block first.
4. **A shared inline's lever applies per call site.** Func_E0740 0xE0740: EventFirstId written out in the
   body as `id = g_events[..]; first = id < kNumEventGroups ? g_eventGroups[id][0] : id;` 255 -> 173 with the
   header helper untouched (esc584 lost 0xE27E0 by changing the helper); the ternary straight into the
   GetEventTrack call (esc584's form) is 295 here.
5. decomp-permuter (`--gen mix`) pre-rejected every variant of 0x154800 (8 iterations in 600 s, 22,000
   pre-rejections); `--gen own` runs normally. If the mix log shows `iters` flat and `pre-rejected` climbing,
   restart with `--gen own`.

## esc586: a scope that closes before the trailing call hoists loads; two-outcome pointer arguments; float-store hill-climb (2026-11-07)

Finishers round (scores 23-25), 0 MATCH of 8, three improvements. Report: docs/research/batches/esc586.txt.

1. **A block that ends a large local's scope before the function's trailing call moves loads above stack
   stores.** SetupScoreShadow 0x19A3E0: the game loads the car pointer (`mov eax,[edi+0x50]`) before the
   stores of m's zeroed row 3; ours loaded it after them. `{ CMatrix m; ..; ShadowDrawSegments(&a, &b, &m, ..);
   } SetAlphaBlendStages();` (found by permuter scope_local) gives the game's order, 25 -> 17. The same
   statements without the block: 25; a block around the whole body including `racer`: 25; the block without the
   inner a/b block: 54. Typed views of the car (a struct with the fields, `const char *`, a CVec4 pointer to the
   segment) changed nothing, so it is the scope end, not aliasing by type. When a load sits below stack stores in
   ours only, try a scope that closes just before the last call.
2. **A pointer argument used once after a call has two outcomes only.** RegisterVehicleValues 0xC0080 passes
   `&widget->m_phys[slot][0/1]` to two expansions of an inline RegisterFloat that stores it after its
   Register call. One `row` local used for both gives `lea ebp,row` before the first call and `add ebp,4` for
   the second (23). Every form where the two pointers are separate expressions (direct indexing, `row + 1`,
   a row per block, a reassigned row, named per-call pointers, an `int s = slot` copy: 9 forms) gives exactly
   the same code (90): VC forward-substitutes the single-use pointer, computes it after the call from reloaded
   params and stops keeping slot in ESI. The game has a third shape (each pointer computed BEFORE its call, the
   second from reloaded params): spelling cannot reach it. The real out-of-line CValueRegistry::RegisterFloat
   0x1AEE20 defined in another harness object is not inlined by LTCG here (275-278), so the cross-module
   inline that the game had cannot be tested in the harness.
3. **Float-constant store runs: hill-climb the store order with single moves after the permuter stalls.**
   CAudioGame1150::Init 0x14B3D0 (five 16-byte records at +0x528 filled with constants): the store order
   decides which XMM register each constant gets in the 3-register rotation. Permuter swap_adjacent 23 -> 20 ->
   15, then a scripted one-move search (build/agent_esc586/gen14.py: move one store before another, eight
   variants per tryfn turn) 15 -> 14, and a third permuter run from 14 -> 13. Moves that bring a constant into
   the first group (0x550 = 0.6, which the game preloads) made it worse (18-21): the preload set is an effect of
   the order, not something to copy into it.
4. **Declaration order of float locals is the only lever left in a small product function.** PlacementDirection
   0x17E490: `float y = s.y, w = s.w, x = s.x, z = s.z;` 23 -> 22; the other 11 orders tried 23-50; operand
   orders, product/sum temporaries, `w *= x` in place and computing s.y first are all canonicalised (22).
5. Stalls with their causes: 0xD0860 is the convention of its callee Func_D0890 (this=EBX, flag=ECX in the
   game, 58 call sites; ours EAX/ECX with a body 0x135 bytes short), not workable from D0860. 0x35A80: the
   game keeps `max` and `limit` in separate slots, ours coalesces the plain copy `limit = max`; only an invalid
   variant that never writes max.y split them (address-taken limit/max, dead copies, references: 23).
   0x1A55D0: stack-param load scheduling (origin is loaded above the `t` store in ours); racer-pos locals,
   scope blocks and dropping the driver's extra direct call (the game has only the two RenderTraffic sites)
   changed nothing.

## esc588: a callee expanded at some sites only; a hub callee's register `this`; exact-clobber stand-ins keep EAX busy (2026-11-07)

CB3MessageBoxComponent::Func_D0890 0xD0890 (1255 bytes, 58 call sites) went 731 -> 29, conv DIFF -> SAME.

1. **The missing bytes were partial expansion.** Ours was 0x135 bytes short. `xbedis | grep call` showed
   `call 0x1C6850` (CFeTexDict::Alloc) only twice at the top, while the item loop (0xD0A40..0xD0A7D) and the
   selection-bar block (0xD0C77..) hold the free-list pop inline; the item labels call only 0x1C0F50
   (HudFontTextWidth), not SetupFontText 0x1C1B20: SetupFontText is expanded too (font/text/1/w stores right
   after the call). A TU-local `__forceinline` copy of each body (render2d_006 FeMoveBlock + Alloc,
   render2d_005 SetupFontText), used only at the expanded sites, plus a real HudFontTextWidth body in the
   driver: 731 -> 356 at once. esc483 covers whole expansion; this is the same fix applied per site
   (the out-of-line sites keep `g_feTexDict.Alloc`).
2. **A hub callee's `this` register comes from unaligned callers.** Called only through Func_D0860 from the
   driver's aligned CallWidget (CVec2 local), D0890 took `this` on the stack (R7d). Two direct calls plus the
   D0860 call from a plain noinline helper off HarnessEntry (as the game's 58 sites: `mov ebx, 0x556820;
   xor cl, cl`) gave this=EBX, flag=CL, four on the stack, ret 0x10: conv SAME (356 -> 320).
3. **Then body facts, one each:** the game reloads g_font after every inline Alloc (escape &g_font in the
   driver: 106 -> 29 at the end, costing 0xD2020 +5); `wide` is read as a byte (`mov al,[ebp+0x14]; test
   al,al`): bool; panelFlags = 0x1B is set in ESI before the first Alloc (`int panelFlags = 0x1B;` at the
   top, `if (wide) panelFlags = 0x11B;` later: 125 -> 76); the D1E10 result is copied out of the return slot
   (`CVec2 size; size = Func_D1E10(..)`, not an initialisation: 279 -> 125); the game pushes Func_D19F0's
   result with no movzx, so it returns int, not unsigned short (D19F0 itself 380 -> 375); `mov al,1` before
   the epilogue = `return true` (63 -> 59); the g_font store before the 1.0 store (35 -> 29).
4. **A stand-in given an exact XMM write set must keep EAX busy.** The game keeps 0.5 in XMM7 across
   SetupTextBox 0x1C2790 (its write set xmm0-5/eax/ecx/edx, tools/xmmclobber.py). Replacing the stand-in's
   `g_clob()` by `XmmBusy6(); xor ecx; xor edx` (esc418) made LTCG pass `this` in EAX instead of ESI: D0890
   -> 324, D1660 MATCH -> 27, D1E10 13 -> 66. Adding `__asm xor eax, eax` keeps this=ESI (conv SAME) and
   gives 59 -> 35 with every other function unchanged.
5. Not fixed: XMM4/XMM5 swapped for 30.0/320.0 in the loop, the label's text store before its font store in
   the game (text first through direct casts or named slots grows the frame by 0x10: 211/286), the draw
   store scheduled earlier, and the text-box pivot.x stored after the pushes (tpos declared first: 53).
   Func_D0860 0xD0860 is now 30 (it was 23 against the old EAX/ECX D0890): the game takes textId in EDX with
   four stack params and a dead `push ecx`; ours textId=ECX, c=EAX; CONV_STACK on the four puts textId on the
   stack too (35).

## esc589: a store into a local aggregate fences its later loads; the loop pointer follows the first constant store (2026-11-07)

1. One local aggregate = one memory object. SetCubeFaceView 0x40CF0 builds `CMatrix m` in a switch, then
   copies rows 0-2 into the probe's world matrix and sets row 3 of both from `*pos`. The game loads `*pos`
   (`mov edx,[ebp+0xc]; movaps xmm0,[edx]`) BEFORE re-reading `m.row[0]` from the stack; ours read `m.row[0]`
   first whenever the source copied the rows before touching `m.row[3]` (every order with the copies first:
   23-31). Writing `m.row[3] = p;` right after `p = *pos;` and before the copies gives the game's load order
   (25 -> 17): VC does not separate the fields of a local struct for memory dependences, so the store into row 3
   keeps the loads of rows 0-2 below it, and the pos load feeding that store comes first. The store itself then
   stays where it is in ours (game: sunk below `push eax`), so the residue is one store placement plus the
   `pop edi` after the w stores. Orders measured (tryfn variants, build/agent_esc589/v_cube3.txt): m3 w0 w1 w2 w3
   17; m3 w2 w1 w0 w3 20; w0 m3 w1 w2 w3 23; w0 w1 m3 w2 w3 24; m3 w3 w0 w1 w2 26; m3 w0 w1 w3 w2 27; w3 m3 ..
   30; `*world = m` after `m.row[3] = *pos` 24. Then the permuter (--gen mix, 420 s) found 17 -> 9: the four
   w stores of the inverse written through `char *base = (char *)probe;` taken AFTER the memcpy, which moves the
   `pop edi` up to right after `rep movsd` as in the game (a typed `view` pointer local had cost a register).
   Left (9): only the m.row[3] store, which the game sinks below `push eax`. Lever: when the game loads a param/global above a re-read of a
   local struct and ours does the reverse, look for a store into that struct the source can place between them.
2. Strength-reduced pointer of a struct-array loop. 0x82FC0's four-player loop stores seven fields of
   `body[player]` (0x14-byte records): the game's pointer is `&body[i].style` (`lea eax,[edi+0x14]`, title at
   [eax-0xc]); ours was `&body[i].items` with the stores written title, items, style, ... . The pointer is the
   field of the first constant store after the title store (whose value is a load): title, style, items 18;
   title, style, kind, items 19; title, style, kind, m_0e, items 20; style or items before the title 115-118
   (the title load moves); a `const unsigned short *t` local first 41-106; a pointer to style 24. The game
   emits items before style yet bases on style, which no source order reproduces (permuter --gen mix 450 s: 18).
   Lever: when only the base field of a loop pointer differs (`!i` rows whose displacements all differ by the
   same delta), put a store of the game's base field first among the constant stores.
   Stalls this round (no change): 0x242E0 RecordGoals (racer's EBP load hoisted to entry, 4 new forms all 25),
   0xB9180 (`s * size.x` operand order: 10 forms, permuter 500 s), 0xC4170 (pos stores after size/colour:
   5 forms, permuter 480 s), 0xB5770 (parent store vs `add eax,8`: every store position through n 30, through
   the block 53-59), 0x51230 (m_sprites[BONUS] store + text load after the pushes: store inside the argument
   36), 0x40310 (permuter 600 s: 23).

## esc590: a sunk member store goes through a named slot; split aggregate stores (2026-11-07)

CB3MessageBoxComponent::Func_D0890 0xD0890 (src/frontend/widgets/C_vt_003AB538.cpp) 29 -> 10; a 900 s
permuter run (`--gen mix`) at 29 found nothing, three hand forms did.

- **Sunk member store.** In the item loop (TU-local copy of SetupFontText 0x1C1B20) the game stores
  `spr->draw` (`mov [esi+0x3c], 0xF29B0`, 0xD0B82) right after the colour copy and before the `1.0/size.x`,
  `1.0/size.y` divides. Ours wrote `spr->draw = draw` the same place in source, but VC scheduled it after the
  divides and the textScale stores. Writing it through a named pointer local declared next to the existing
  font/text/1-over-w slots (`PFN_FeSpriteDraw *drawSlot = &spr->draw; ... *drawSlot = draw;`, the esc569/esc571
  form) puts the store back: 29 -> 15. The XMM4/XMM5 swap of the loop constants 320.0 (0x396EB0) and 30.0
  (g_k3A7964) went away with it. Two signs, then, that one store sits in the wrong place: a regalloc swap of
  constants in the same loop can be the same cause.
- **An aggregate stored in two parts.** The text box's pivot (0.5, 0.0) and position (320, panel.y + k): the
  game stores pivot.y before the argument pushes (0xD0C11) and pivot.x, pos.x, pos.y after them (0xD0C38..).
  `CVec2 tpivot(0.5f, 0.0f)` stores both early; the form that gets the game's order declares both
  uninitialised and assigns member by member, loading the computed value first:
  `tpivot.y = 0; tpos.y = panel->pos.y + k; tpivot.x = 0.5f; tpos.x = 320.0f;` (with the draw slot 15 -> 10).
  Worse: tpos built with its constructor (23), `float ty` first then `tpos(320, ty)` (13 with the y/x split),
  x-x-y order (23), x-y-x (16), tpos before tpivot (53).
- **Left (10).** The game stores the label's text (`[esi+0x24]`) before the font (`[esi+0x20]`). Every
  text-first source (direct casts, slot locals in either declaration order, a text copy local, the matched
  SetupFontText's slot form) scores 185: VC then spills the font (EDI) across HudFontTextWidth, sinks the font
  store below the size arithmetic and grows the frame by 0x10. The pos store order after the pushes is also
  still y, x, x against the game's x, x, y.

0xD0860 (the text-bank wrapper; one call site, 0x7F6EE in the aligned 0x7F1E0): with the D0890 convention
right, `CONV_STACK(c)` plus a driver call from a NEED helper under ALIGN_PROVIDER give the game's shape (one
register parameter, four on the stack, `ret 0x10`, the `push ecx`/`pop ecx` pad): 30 -> 27. But LTCG
always gives the register to `b` (ECX), never textId (EDX in the game): declaration orders (textId first or
third), CONV_STACK on b+c (then all five go to the stack, `ret 0x14`), a+c, a text local first, and the game's
all-constant arguments (0x8BD, 1, 1, 0, 0) all keep textId on the stack. Open.

## esc592: commutative float operands with a register-held value; the esc590 slot form elsewhere (2026-11-07)

- **Which operand is the register.** When one operand of a float add/multiply already lives in an XMM register (a
  constant hoisted for a loop, a value used again later), VC can either load the other operand and add the
  register (`movss xA,[g]; addss xA,xK`) or copy the register and add the memory operand (`movaps xA,xK; addss
  xA,[g]`). Both are two instructions; the choice follows the source operand order, reversed (esc578's rule for
  two memory loads holds here too). Func_EB5E0 0xEB5E0 (widgets_007): `float y0 = g_fe_571B2C + g_k3A1A00;`
  gave the copy form, the game loads g_fe_571B2C into XMM0 and adds the hoisted k (XMM6, also used for y1);
  `g_k3A1A00 + g_fe_571B2C` gives the game's: 91 -> 72 (the whole prologue realigned).
- **Read-modify-write with a live value.** TradingPaintImpl 0x1987A0 (score.cpp): `pa.f108 += v; pa.f104 += v;`
  then a compare of f104. The game loads each field and adds v's register (`movss xmm1,[edi+0x108]; addss
  xmm1,xmm0`), and keeps f104 in XMM1 through the compare before storing it. `float t = field; t += v; field = t;`
  gives that for f104 (81 -> 68); the f108 add still copies v whatever the form (`v + field`, `t = v; t +=
  field`, `+=`, a separate local per field: 68-84). Only the second add follows the source; the first is likely
  tied to v's spill slot (the game spills more in this function: `sub esp,8`).
- **Scanner.** `build/agent_esc592/sumorder.py` (scratch; ~1 min, no compile) counts, per NONMATCHING function in
  the last harness builds, the game-form (`movss xA,[m]` then `addss|mulss xA,xB`) and the copy-form (`movaps
  xA,xB` then `addss|mulss xA,[m]`) and lists functions where the game has more of the first and ours more of the
  second -> build/reports/sumorder.tsv. 2026-11-07: 12 rows, mostly big functions (0x5B670 PromptDrawB 30/16 vs
  2/14, 0x11D460, 0x11C7C0); worth promoting to tools/ if a batch confirms more hits.
- **esc590's slot form elsewhere.** FeListText (widgets_007's SetupFontText copy, used in Func_EB5E0's third-column
  loop): font/text/1-over-w stores through named slot locals 98 -> 91 (the stores were sunk too far; with slots
  they come a few rows early; the matched SetupFontText's `sw`/`sz` layout scores the same). The same slots in
  FeListTextAt (the column loops) cost 30 (121), and only the 1/w slot 95. Reading the column x into a local or an
  anchor CVec2 before the 1/w store (the game loads x between the divide and the 1/w store) makes the load CSE
  with colX[0] at the top of the function: 180-188. C_vt_003AB578 Open 0xBEC10's CursorSetupText already has the
  draw store in the game's place; its residue is esc337's ties (45).
- **D0860 again.** A text local first (the game computes `strings[textId]` before the first push) with
  CONV_STACK(c) / none / b+c / a+b+c / a+b+flag+c: 27, 30, 35, 35, 35. With all four others CONV_STACK'd, textId
  goes to the stack too, so textId itself never qualifies for a register in our build; the game passes it in EDX
  (`mov edx,0x8bd; mov ebx,0x556820` at 0x7F6E4). Open.

## esc594: sumorder.py; an inlined member body through its class pointer; a store through the other pointer (2026-11-07)

Report build/reports/esc594.txt (filed as docs/research/batches/esc594.md); scratch build/agent_esc594/.

- **Tool.** `tools/sumorder.py` (tests `tools/test_sumorder.py`) is esc592's scanner promoted: game `movss xA,[m];
  addss|mulss xA,xB` vs ours `movaps xA,xB; addss|mulss xA,[m]` per NONMATCHING function of the last harness builds,
  ~7 s, no compile. New: a `sites` column (memory operands G in the game and O in ours, absolute addresses as
  `[abs]`), `--gp` (the integer form, mov + add/imul/and/or/xor: one row tree-wide, 0x33740), `--loose` (one direction
  is enough: 76 rows vs 12), `--tu/--va`, low-priority TUs skipped unless `--all`. Its leads are mostly big
  functions; of the small `--loose` rows (0xF67B0 15, 0x56200 18, 0x32DC0 20, 0x1A1000 28, 0x152400 28) none is an
  operand-order case: their diffs are register ties and scheduling already annotated.
- **Operand order is not the lever when the expression is an inlined member body.** DetectAndScoreNearMiss
  0x194EE0 and TradingPaintImpl 0x1987A0 expand CBoostBar::Add's tail (`m_earned += a; m_fill += a; clamp to
  m_size`, 0x17A530) on the racer's progress. Written with raw offsets (`P_(float, 0x108) += add` /
  `RawAt<float>(pa, 0x108)`) every source order (`+=`, `t = field; t += v`, `v + field`, `field + v`, a reference
  accessor) left the first add in the copy form; through a class pointer, `CBoostBar *bar = (CBoostBar *)(p +
  0xCC); bar->m_earned += add; bar->m_fill += add; if (bar->m_fill > bar->m_size) bar->m_fill = bar->m_size;`, the
  whole block agrees: 0x194EE0 76 -> 54, 0x1987A0 68 -> 62. Not universal: the same change in MvpInlineBoost (the
  detectors' copy, whose block already matched with raw offsets) cost 0x194A80 152 -> 187 and 0x195490 39 -> 48. So
  when a sumorder lead sits inside code the game inlined from a member function, try the member form first and
  keep it per call site.
- **A store through one pointer orders loads through another.** 0x194EE0's +0x418 block is ThresholdUpdate 0x192D20
  inlined (a CThresholdTracker at progress+0x418), after the flag store `+0x428 = 1` (tracker +0x10). As a
  `ThresholdUpdateInl(tr, v)` forceinline copy with `float v` converted first (the game converts once and compares
  with XMM0 in the loop): 54 -> 47. The game stores the flag BEFORE loading value/owner/count; with `tr->f10 = 1`
  VC (same base `tr`, distinct offsets) hoisted the loads above it; with `p[0x428] = 1` (a char store through
  `p` while the loads go through the inline's `t`) they stay below: 47 -> 39. The same idea did not move the
  streak message's `+0x429` load below the `+0x134` store (level through the tracker pointer or an inline accessor:
  39); that load and +0x26C are still out of place.

## esc596: memory-memory operand order of CVec2 component ops; a grid over temporaries; a value named before its test (2026-11-07)

Report build/reports/esc596.txt (filed as docs/research/batches/esc596.md); scratch build/agent_esc596/ (mk*.py write
tryfn `--variants` grids from the current src body).

- **Tool.** `python tools/sumorder.py --mem` (~7 s, no compile; tests in tools/test_sumorder.py): game `movss xA,[P];
  mulss|addss xA,[Q]` where our last harness build has [Q] then [P] (both operands in memory, which esc594's scan
  skips). 43 functions on 2026-11-07 -> build/reports/sumorder_mem.tsv; the render2d_005 rows led to all four
  MATCHes below.
- **The swap works when only one component differs.** DrawFeCellFitB/A 0x1C3750/0x1C3A80 (6 each) differed only in
  size.x of `out.size = out.size * xf->scale`; `xf->scale * out.size` -> MATCH both. (The y component already
  agreed, so the order is not a plain function of the source order: VC canonicalises commutative operands.)
- **Otherwise search a grid, not one swap.** In DrawFeCellTextFit 0x1C4030 (20) and DrawFeIconAnchored 0x1C4510 (26)
  single swaps were byte-identical in our output (source order canonicalised away). A grid of
  {declared-then-assigned `CVec2 off; off = ..` vs initialised} x {tail `xf->scale * out.pos` / `scaled + offset`
  orders} x {`out.size` operand order} (12-16 variants per tryfn --variants call) found 0x1C4030 20 -> 14 and
  0x1C4510 26 -> 8. The effect is not monotone: in 0x1C4510 four independent neutral edits (an alias local for one
  field read, a copy of `off` before the sum, the add's operand order, `tint = xf->tint; tint = colour * tint`) each
  ALONE toggle the score between 8 and 30, all four together give 2, and the permuter's last step to 0 was writing
  the `at` sum twice (a dead repeat). The x-component order follows VC's internal temporary numbering, which any
  added or removed temporary shifts; so (1) build the grid with tryfn --variants rather than editing one form at a
  time, (2) give the permuter the best grid point (2 runs, 500 + 400 s: 8 -> 2 -> 0). Neighbouring functions with
  the same tail did not respond: Draw2DPool 0x1C6500 (36 variants, 20-82), DrawFeIcon 0x1C4320 (stack-slot family,
  36), DrawFeCellTextXformA 0x1C3DB0 (pivot/EBX cause, esc412, 102).
- **A value named before its test keeps a later sum in a fresh register.** 0x1C4030's last rows were the fit loop's
  `dots + w` computed into w's own register (`addss xmm0,xmm2`) where the game copies dots (`movaps xmm1,xmm2;
  addss xmm1,xmm0`). Computing `float w = Width(..) * size;` before `if (w > limit->x)` and reassigning it inside
  (instead of testing the expression and declaring w inside the arm) -> MATCH (`limit->x < w` the same); the
  textWidth form of 0x1C3750 scored 23 here.
- Not moved (for the next agent): UpdateUiList 0x1C0790 (12): DrawUiItem with non-aligned `float f[10]` locals loses
  its own MATCH (18), so the missing pad is not DrawUiItem's W class from its locals; BlendKeys 0x163440 (18): six more
  forms (const refs, __m128 locals, CVec4 pointers, `+=`, an index pointer) 18-96.

## esc597: sumorder --mem leads again: two counters loaded before either store, `?:` vs if/else, a do-while loop (2026-11-07)

Report build/reports/esc597.txt (filed as docs/research/batches/esc597.md); scratch build/agent_esc597/ (grid.py builds a
tryfn `--variants` file as the product of alternative replacements inside one function body: `python
build/agent_esc597/grid.py <src> 0x<va> <spec.py> <out>`, spec.py holding `ALTS = [(old, [alt, ..]), ..]`). No MATCH;
three functions moved, all by levers that were NOT the operand order sumorder pointed at.

- **Two counters incremented together.** Fx17B0A0 0x17B0A0 (fx_001): the game does `mov ecx,[cnt+i*4]; mov
  ebx,[tot+i*4]; inc ecx; inc ebx; mov [cnt],ecx; mov [tot],ebx`; `cnt[i]++; tot[i]++;` gives two `inc [mem]`.
  `int c = cnt[i]; int t = tot[i]; cnt[i] = c + 1; tot[i] = t + 1;` gives the game's form: 64 -> 30 (the registers come
  out swapped, EBX/ECX, whatever the declaration order). Same for `int t = tot[i]; cnt[i]++; tot[i] = t + 1`.
- **A constant select stored to a field.** Same function, case 0: `r->b = prev > 0.0f ? 6 : 7;` compiled to `mov ecx,6;
  ja; mov ecx,7; mov [eax+4],ecx`; the game branches to two stores (`jbe; mov [eax+4],6; jmp; mov [eax+4],7`): an
  if/else with a store in each arm. 30 -> 18.
- **Loop form plus a hoisted temporary.** Draw2DPool 0x1C6500 (render2d_006): `for (node = first; node; node =
  next) { .. CVec4 tint = a * b; .. }` -> `node = first; if (node) { CVec4 tint; do { ..; tint = s->colour *
  parent->savedColour; ..; node = next; } while (node); }` with `SFeRect spr` declared before `parent`: 20 -> 2 (found by
  the permuter's loop_form/reorder_decls mutators, cleaned by hand; esc596's 36-variant grid of operand orders and
  temporary styles had stayed at 20-82).
- **Stall class: per-component operand order of one CVec2 operator use.** In both Draw2DPool (`s->pos *
  parent->savedSize`: game x = pos.x * size.x, y = size.y * pos.y) and Lerp 0x485F0 (`a + s`: x = a.x + s.x, y = s.y +
  a.y) the game's x and y components of the SAME header-operator expansion take opposite load orders, so no source
  operand order can produce both; VC's temporary numbering decides. Tried without movement: all operand orders,
  declared-then-assigned temporaries, const-ref aliases, copies, repeated statements, TU-local multiply helpers in
  constructor / reversed / member form (probes, removed), split temporaries; permuter 310 (Lerp) and 856 (Draw2DPool)
  variants. Fx17B0A0's three frame-time adds (+0x180/+0x184/+0x188: game global, global, field first) are the same
  class: 27 source orders, a dt copy, a float pointer all leave 18, while a neutral `flag[0] = forced; flag[0] =
  flag[0] || ..` split flips some of them (16, not kept). Treat these as permuter-only and expect dead temporaries.
- Also no movement: 0xE0250 (u * kPickScale and q.x + w, 15 forms incl. a named k and qx: all 30, the operand order
  is canonical), DrawFeCaptionTextB 0x1C5500 (32-variant grid of size/shadow/outline temporaries and orders: 104-112;
  the residue is product scheduling), 0xC9460 / 0xC2FC0 (XMM numbering / frame packing, not operand order).

## esc599: global store order picks the value's register; the 360 literal reassociated behind pi/180 (2026-11-07)

Report build/reports/esc599.txt, batch docs/research/batches/esc599.md; grids under build/agent_esc599/.

- **Independent global stores: the SOURCE order decides the value registers, even where the scheduler emits
  another order.** C_vt_003AC04C::Slot0 0x84F90's accept arm (`g_fe_557A6C = g_game.input.m_b38; g_fe_557A68 = 1;
  ...`): the game loads m_b38 with `movsx ecx` and stores it first, then reuses CL for the m_backStarted test after
  the store; ours loaded `movsx eax`, so the store became the one-byte-shorter `A3 mov [abs],eax` (every later jcc
  displacement off by one: 15 `!i` rows) and the m_backStarted load was hoisted above it into CL (4 `!o` rows),
  score 26. Writing the two stores the other way round, `g_fe_557A68 = 1; g_fe_557A6C = g_game.input.m_b38;`
  (BeginScreenExit's order in include/frontend/fescreen.h), gives MATCH: the scheduler still emits the 557A6C store
  first, exactly as the game does, but the value now takes ECX. Recognise it: a `movsx`/`mov` of a global into EAX
  vs the game's ECX feeding an `[abs]` store, with jcc displacements shifted by 1 after it. Grid every order of the
  neighbouring independent stores before anything else. Not general: CMaskScreenView 0x87F40's back arm (same
  flag/m_backStarted AL vs CL shape) stayed at 27-33 over all 24 orders of its four stores in both arms, and 31-71
  with reference/char/int flag and timer locals.
- **A float literal in a one-expression product is reassociated to the end.** `x * 360.0f * g_k3A1248` (pi/180, an
  opaque .rdata const) and `x * g_k3A1248 * 360.0f` both come out `mulss [pi/180]; mulss [360]` in our build; the
  game multiplies by 360 (.rdata 0x3B1C1C, the pooled literal) first in every site (SwapRows 0xE8420, Func_E1CA0
  0xE1CA0, Layout 0xB9180). The harness masks addresses, so only `tools/datacheck.py` (FLOAT/ORDER rows) or
  `fieldcheck.py` sees it. Split statements give the game's order: `float ph = x; ph = ph * 360.0f; ph = ph *
  g_k3A1248;` (SwapRows' MATCHing form; 0xE1CA0 fixed, score 20 unchanged). In 0xB9180 the split flips the
  `start + fadeTime` add operands (24 -> 30, swapped operands too), so its wrong order stays recorded in the note.
  RULES.md's "separate statements stop reassociation" line, with a datacheck-only symptom.
- **LTCG did not propagate a constant object address.** UpdateEngineDsp 0x159240's game code keeps
  `lea ebx,[player*0x74 + 0x411C20]` / `lea esi,[ebx+0xB8]` (the CSE shape of `this->m_filters[player]` with `this`
  folded in after it), with only player=EAX and settings=ECX left. A CEngineDsp member called once as
  `g_engineDsp.UpdateFilter(..)` and a free function with an explicit `CEngineDsp *dsp` first parameter passed
  `&g_engineDsp` once both give the right base shape but keep the address in ECX (38 vs the free form's 20;
  build/agent_esc599/lab/c8_member*.cpp, c8_free*.cpp). esc154's propagation covered constant integer stack
  arguments; an address constant was not propagated in either form.
- No movement (notes in the source): RecordGoals 0x242E0 (late EBP save of a stack param; `&racer` through a
  pointer, `CRacer *&`, `CRacer *const &`, permuter 712 variants: 25), CMessageWidget::Update 0x50790 (esc590's
  member-by-member pivot loses the 64-bit pair load: 50-58 vs 22), CTimeWidget::Update 0x51FE0 (tight EDI push/pop
  around the `% 100` idiv: local-struct forceinline helpers, a block, FormatRaceTime's mins-first form: 26),
  BreakerSlotShare 0x17DB20 (`slot == 0` evaluated before the branch in the game: int/unsigned/bool, order,
  a `t` local, `?:`: 25-82), Func_C4170 0xC4170 (two inlined 8-store runs: ours puts the shared-zero pos stores
  last; not attempted, diagnosed).

## esc601: a stand-in that ignores `this`; the slot lever on a pointer member store; leaf stand-in argument mapping (2026-11-07)

- **A stand-in that never reads `this` gives LTCG a regs[-] callee, and the CALLER's callee-saved registers
  rotate.** C_vt_003A9048::OnRaceEvent 0x278B0 (this=ECX, a/b on the stack) calls RecordGoals 0x242E0 (game
  regs[ecx]) first. gamemodes_007's driver stand-in summed only `event + racer`, so our RecordGoals had no
  register params and the caller kept `this` in EDI and `b` in ESI (game ESI/EDI): 8 `!r` rows, score 14 through
  early returns, nested ifs, locals, a distinct-argument driver call and a 600 s permuter. The stand-in reading
  `this` before its opaque call (`g_sink = g_sink << (int)this; g_fp(); g_sink = event + racer;`, the form
  gamemodes_013's driver already had) gives MATCH with the body unchanged (gamemodes_007 71 -> 72/76, nothing
  lost). The harness `conv` lines said it all along: `conv callee 0x242e0 DIFF(regs) game regs[ecx] | ours
  regs[-]`. A pure callee-saved rotation in a NONMATCHING caller: read the conv lines before calling it a tie.
  `standinaudit.py --conv` lists such stand-ins only when they carry an address comment and the caller is in
  the pool; a pool-wide tryfn sweep for `conventions differ` is build/agent_esc601/convscan.py (~25 min).
- **esc590's slot form also lifts a POINTER member store out from under divides.** SUiPanel::Init 0x1C0520:
  the game stores running, count, list before the `1/ext` divides; a plain `m_list = list` anywhere after the
  count store sank below them (esc378/esc381/esc384/esc566: 7-11 over ~20 forms, permuter 7). `SUiItemList
  **listSlot = &m_list; *listSlot = list;` right after the count store: MATCH (the slot pointer declared before
  the running store and written after the count store also matches; written before the running store: 7).
- **A leaf stand-in fixes the callee's convention, and then the ARGUMENT mapping becomes visible.**
  CScreenView0D78::Show 0x72600 calls CFeTitleSprite::SetupFull 0xC7F10 (game this=EAX, pivot=ECX,
  anchor=EDX). esc431's leaf form (C_vt_003ABF14.drv.cpp, conv SAME) had scored the same 27 as the opaque form
  (this=EAX, pivot=ESI, anchor=EDI), so it was reverted; with the leaf form the diff showed the two `lea` rows
  as `!s` (slots swapped), i.e. the caller passed `&box.x` as anchor where the game passes it as pivot. Leaf
  form + `S004SetupFull(w.m_10, &box.z, &box.x)`: 27 -> 25. When a stand-in change "does nothing" to the score,
  compare the diff's KIND counts too: `!i` rows turning into `!s` rows at a call set-up are an argument swap.
  Moving the reads of an opaque stand-in in front of its clobbering call instead (to get ECX/EDX) made the
  mapping worse (32-43: this=EAX/anchor=EAX collisions, one param moved to the stack).
- **Two stores can show the target position of one.** SetupButton 0xF2140 (8): an EXTRA early `m_28` store
  through an `int *` right after the glyph copy, with the late plain store kept, lands exactly at the game's
  single store (4, one extra instruction); every single-store spelling (slot pointer, char* offset, `spr` copy,
  const-ref glyph, pointer before the glyph) moves the glyph and temporary stack slots (44). Not a form to keep
  (a dead duplicate store); recorded as a stall of the store-placement-vs-slot-colouring kind.
- datacheck ORDER fixes with no score change still belong in the source: 0x152F30 `f10 | f0c` (25).

## esc603: most `conventions differ` verdicts in esc601's scan were probe artefacts; a draft callee's convention costs its caller (2026-11-07)

Report build/reports/esc603.txt, batch docs/research/batches/esc603.md; scratch build/agent_esc603/. No MATCH
gained, none lost.

- **Four convprobe bugs, all on OUR (harness DLL) side, fixed in tools/convprobe.py.** Of the 7 TUs esc601's
  convscan flagged, 4 were artefacts:
  1. `lea ecx,[ecx]` / `mov edi,edi` loop pads DEFINED the register: FeWrapLine 0x1C1060's stand-in starts its
     loop with the pad before it reads its ECX cursor param, so it was reported regs[edx edi] (game regs[ecx edx
     edi]); esc573 had already called it an artefact. Pads now neither read nor write.
  2. An aligned frame that reuses EBP as a general register (`push ebp; mov ebp,esp; and esp,-8; push ebx;
     push ebp; ..; mov ebp,ecx`, C_vt_003ABEDC::Slot0 0x72810) kept the ebp-frame tracking, so `[ebp+0xc]` member
     reads became stack[+4,+8]. Any write to EBP other than `mov ebp,esp` now ends the tracking.
  3. The harness links NAKED CRT stubs for the 64-bit helpers (`__aulldvrm` = `mov eax,7; ret 16`), so their
     EBX:ECX / EDX:EAX results were invisible: CgsIDToString 0x1AECC0 (reads EBX after `call __aulldvrm`) came
     out regs[edx ebx edi], and every caller forwarding through it (PickRandomTrackA 0x79BF0, ..InRegion 0x79DB0)
     regs[edx(fwd)]; CgsIDFromString 0x1AEAA0 regs[eax edx] (the `__allmul` stub). The clobber set of
     `__aulldvrm`/`__alldvrm` is now EAX/ECX/EDX/EBX and of the other `__all*`/`__aull*` helpers EAX/ECX/EDX, by
     map name.
  4. Not fixed, recognise it: a cdecl callee called several times with deferred pops (Commit 0x152CC0 ->
     RwDspPushParam) makes the probe list stack[+4..+1c] for a function with no stack args.
  After the fixes C_vt_003AB540, C_vt_003ABEDC and C_vt_003AC0F8 read "conventions agree". Re-run the scan
  (build/agent_esc603/convscan2.py LO HI OUT) before acting on an older verdict.
- **A NONMATCHING draft's own convention is part of its caller's harness.** Func_CDAD0 0xCDAD0 (6) differs only in
  `push ebx` vs the game's `mov edi,ebx` before `call Func_CE2B0`: our CE2B0 (an MVP draft, 0x4F9 of the game's
  0xAC8 bytes) takes `this` on the stack with ret 4, the game's takes EDI (never written; aligned frame). A knob copy
  of the TU with CE2B0's body cut after the metric stores plus one Find call gives CE2B0 this=EDI and CDAD0 MATCH.
  So the lever is CE2B0's body, not CDAD0 or the driver: our draft keeps a cell pointer and a merged icon tail live
  across the four `CTexDict::Find` calls (Find takes ESI), so `this` is split and reloaded from [ebp+8]; the game
  recomputes `this + i*0x90` per store and writes one constant-offset block per icon row. Generally: when a caller's
  only rows are the set-up of a call to a same-TU draft, prove it with a truncated-callee knob before touching the
  caller, then decompile the callee properly.
- **A global POINTER reproduces the "constant base not folded" shape, but only whole-program LTCG replaces it.**
  UpdateEngineDsp 0x159240 (20): the game's `lea ebx,[player*0x74 + 0x411C20]; lea esi,[ebx+0xB8]; mov
  [ebx+0xFC],..` is exactly what `CEngineDsp *p = &g_engineDsp;` (non-const global, static, or a reference
  global) gives with the pointer in ECX (`lea edi,[eax+ecx]; lea esi,[edi+0xb8]`), as if LTCG substituted the
  never-written pointer's value after CSE. The harness link never substitutes it (48); a `const` pointer folds in
  the front end (20, like the plain global). No pointer to 0x411C20/0x411CD8 survives in the XBE's sections, which
  fits an eliminated global but proves nothing. Stall class: address constant propagated after CSE.
- No movement, notes in the source or report: BuildLangDir 0x1CC130 (22; the conv DIFF is its own body: name ESI vs
  EBX trades with the p4 copy), InitPoolView2D 0x1C17F0 (42; game computes `layers*0x60 + 0x10` into EDI before
  the CPool::Init call, ours keeps layers in EDI and computes after: a bytes local first, pointer arithmetic over a
  0x60 struct, a copy local, the shift form: all 42), CAILaneView::After 0x178B80 (135; ours has one call site like
  the game, so the single-site lever is not it), CNetSession::Func_FE4D0 stand-in (gamemodes_013: still this on the
  stack, ret 8; the game's two tails as helpers and two extra driver call sites changed nothing).

## esc604: a single-site callee's register `this` depends on which values its body keeps in callee-saved registers (2026-11-07)

Report build/reports/esc604.txt, batch docs/research/batches/esc604.md; scratch build/agent_esc604/. Func_CDAD0
0xCDAD0 MATCH (C_vt_003AB5A8 21 -> 22/30), no MATCH lost.

- **Func_CE2B0 0xCE2B0 (the keyboard layout, 0xAC8 bytes) got the game's convention (this=EDI, caller-pop) from its
  body alone, and that matched its caller CDAD0 with no change to CDAD0 or the driver** (esc603 had proved the
  lever with a truncated copy). Our earlier bodies kept `this` in EBX (`mov ebx,[ebp+8]`, never written) and LTCG
  still passed it on the stack; with the final body `this` lands in EDI and the conv line reads SAME. So: a
  register `this` the callee never writes is not enough; the register it gets matters (EBX failed every time
  here; the caller chain has aligned frames, compare R7d / esc422 "this=EBX on the stack"). What moved `this` out
  of EBX was taking the other long-lived values out of the callee-saved registers:
  1. `int i = r * 15 + c;` at the top of the loop body is computed once and takes a callee-saved register; the game
     computes it per arm. Writing the enabled-flag chain with `KeyCell(this, r * 15 + c)` in every arm and
     defining `i` only after that chain gave the game's per-arm stores with the known row/column folded into each
     address (`mov byte [c*0x90 + edi + 0x1FA1], 0` for row 3, `[edi+0x1D61]` for (2,11)), and put the column in
     ECX with a stack home, as in the game.
  2. The same fold shows which statements the game wrote with an index rather than through the cell reference: the
     column-1 size stores are `[edi+0x6A0]` (cell 1) and `[r*0x870 + edi + 0x6C8]` (r*15+1), while (4,2), (4,8),
     (3,9) and the default go through the tail's cell pointer (`[eax+0x638]`). `KeyCell(this, 1)` /
     `KeyCell(this, r * 15 + 1)` there was the step that flipped the convention (1114 -> 1083, conv DIFF -> SAME).
  3. A one-statement `||` enabled condition is materialised into a register and stored once (no jump threading);
     separate `else if` arms each with its own store thread like the game's.
  Rule: when a single-site callee's `this` comes out on the stack although the body never writes it, look at which
  locals hold callee-saved registers in our build and give them the game's per-arm or by-index form; the game's
  folded constant addresses mark the statements that index directly.
- **Pair stores as `CVec2(...)` temporaries.** Every `movss [esp+k],xmm; mov r,[esp+k]; mov [obj],r` pair in the game
  is a CVec2 temporary assigned to a CVec2 field (`k.box.size = CVec2(76.0f, 29.0f)`), each with its own slot; the
  loop-invariant ones (cursor offset -1,-1, offset 0,0, pivot 0.5,0.5) are hoisted by the compiler into slots
  stored once before the loops ([esp+0x18..0x2c]). Range tests: `cmp ecx,9; jle; cmp ecx,0xC; jge` is
  `c > 9 && c < 12`, not `c >= 10 && c <= 11` (that gives cmp 0xA/jl, cmp 0xB/jg).
- Left in CE2B0 (1083): the game keeps `i` in EBX for the shared tail (every chain arm computes it, `mov ebx,edx` in
  the icon arms where c == 0 is known) and homes r, c and r*15 in stack slots; ours keeps r*15 in a register and
  recomputes i in the tail. Block layout differs too (the game places the shared tail after the right-arrow arm).

## esc605: an inline Init's arguments are evaluated before its body; a named object pointer before a by-value member call (2026-11-07)

Pool: small NONMATCHING functions scoring 25-60 (gameplay + offline frontend). The cheap scans (fieldcheck default /
--abs / --args / --codeargs, datacheck, constset, sumorder, inlcmp, loopcmp, xmmclobber, rocallee, mixconv,
alignconv) found nothing actionable in the pool; callsiteaudit listed ten single-site rows, and the one tested (a
second driver site for Func_ED140 0xED140, game 33 sites all `mov ecx,0x554900`) changed nothing (25).

- **A field-init group the game stores "out of source order" is an inline member with arguments.**
  CB3HUDPrimaryMessage::Init 0x54630 (49 -> MATCH): the game loads m_owner only after the m_progress store, stores
  the zeros of the icon handler (tex0/tex2/tex1/stage[0..2]/state) first and the three computed values
  (layerB +0x48, state, dict +0x40, layerA +0x44) last. Nine open-coded store orders, an icon pointer (67) and a
  local-class helper (86, esc223) did not give it. The form that does: `m_icon.Init(dict, m_poolId + 1, m_poolId)`,
  an inline member of CB3HUDPrimaryMessageHandler (include/hud/strikeout.h) whose body stores the constants first and
  the three parameters after them. The call evaluates its arguments (the m_owner chain) where the call sits, after
  the caller's earlier stores, and the parameter stores follow the constant ones. A grid of parameter order (dict,
  layerA, layerB vs layerB, layerA, dict) x body order (arguments first vs last): only args-last MATCHes (13/13/14
  for the others). Signature: a block of constant stores to a sub-object that the game emits before the stores of
  values computed from loads it schedules late; write it as `sub.Init(values...)` with constants first in the body.
- **A pointer chain the game loads before the hidden return-slot push is a named local.** CSkeleton::DrawDebug
  0x156D50 (28 -> 8): `view = g_cameraHolder->camera->view.ToMatrix();` loads [g_cameraHolder] into ECX, pushes the
  slot, then reads +0x68; the game loads `mov eax,[g]; mov eax,[eax+0x68]` first, then `lea ecx,[slot]; push ecx`.
  `CCamera *cam = g_cameraHolder->camera; view = cam->view.ToMatrix();` gives the game's order, and the shorter code
  in front of the loop also brought back the game's loop-entry `jmp` over the head pad (esc164/loopcmp: the pad
  follows the code size in front of the loop). A `const CQuatPos &` / pointer to `view` instead of the camera: 14.
  Left (8): the game loads view.row[3] (for `d = model.row3 - view.row3`) right after row[0] of the ToMatrix copy.
- Tried without movement (do not repeat): SetBlurGeometry 0x315C0 rows as CVec4 locals + operator*= (54, same) and
  per-use `t = s` temps (57); `__m128` by-value inline params are C2719 like CMatrix. CTrailPool::Init 0x36250 tail
  store grid (`used +=`, g_trailMemoryUsed placed among the life stores): 74-82 vs 56. QuatRight 0x11D90 with the
  pool constant g_k3B168C[0] for 1.0f: 34 (the harness folds the defined constant like the literal). TestEdgeBit
  0x1A4150 with an `unsigned char shift` (the game's byte `shl cl,1; add cl,dl`): 42-56 vs 33. NextCar 0x19C2D0
  with the flags byte in a local across the do-while (the game re-tests AL after the loop and jump-threads the
  lane != 3 path past the second test): 66-69 vs 29. A permuter run on 0xED140 reached 22 only by adding
  `m_arrow0 = 0` inside the first loop (a behaviour change: rejected).

## esc606: a stand-in that keeps `this` in EBP gets a stack `this`; read the stand-in's own disassembly (2026-11-07)

Report build/reports/esc606.txt, batch docs/research/batches/esc606.md; scratch build/agent_esc606/. No MATCH
gained, none lost; gamemodes_013 0x2B690 39 -> 34, flow_004 0x66C40 53 -> 34, gamemodes_009 0x27DE0 213 -> 210,
gamemodes_011 0x284E0 128 -> 125.

- **LTCG never passes a parameter in EBP. A stand-in whose body homes `this` in EBP gets `this` on the stack.**
  CNetSession::Func_FE4D0 (game this=EAX, full on the stack, ret 4) had a "game-shaped" stand-in in
  harness/gamemodes/modec.v02.standins.h: the player loop took EBX for the walk and EDI for the counter, so `this`
  landed in EBP and came out `regs[-] stack[+4,+8] ret 8` (esc359/esc603 tried tails as helpers and extra call
  sites, no change). The minimal opaque form, `this` read before the first call plus CONV_STACK(full), gives the
  game's convention (conv SAME): 0x2B690 39 -> 36, and 0x27DE0 / 0x284E0 (the other two callers, through the same
  header) 3 better each. A stand-in only has to reproduce the convention and the clobbers; a loop that mirrors the
  game body is a liability when it changes the homes. Check `push ebp; mov ebp,[esp+8]` at the top of our stand-in.
- **A stand-in's convention is not what its comment says until you disassemble it.** flow_004's Func_1E3D0 stand-in
  (comment: flag=EAX, record=EBX) came out flag=AL, region=ECX, record on the stack (`flag + region` summed before
  one call). So its caller Func_1E5C0 took record direct in a register instead of the game's `mov ebx,eax` copy
  (R3f), and the target OnMessage's ENTER arm swapped EBX/EDI. loadscreen's form (CONV_STACK(region), three values
  live across two calls) gives record=EBX: 1E5C0 conv SAME, 0x66C40 53 -> 34. The callee has no `// 0x` address
  in the harness, so neither standinaudit.py nor the `conv` lines list it; disassemble the DLL
  (`python tools/dlldis.py <tu-substring|builddir> <symbol-substring> [n]` prints any map symbol of a harness DLL).
- **convverdict pairing artefact, fixed:** with pushes moved around a call, the mnemonic alignment put our first
  call on the game's second call row, so AmbientSlotStartHorn 0x148080 (audio_014) reported the game's FindSound
  0x1C9E50 against our NextHornSoundId and the CgsSoundParams ctor against our FindSound (esc603's "names on other
  VAs"). tools/convverdict.py now pairs direct calls by order when both sides make the same number of them; the
  audio_014 lines then read SAME (test in tools/test_convverdict.py).
- No movement (stall classes): Func_111750 0x111750 (44; the conv DIFF is its own callee-saved colouring: mgr and
  the loop-bound/row web swap ESI/EDI; hoisted count, no table cast local, table last, slot pointer, obj local,
  permuter 900 s); CSparkPool::Add 0x43FC0 (49; the XMM DIFF is height's register parameter following the body:
  the game loads pos.y once, a Land helper / py local gets XMM5 but flips the pos/vel GPR homes, 109, as esc515);
  0x2B690's g_game.current load ahead of the V62() virtual call (a `mode` local takes ESI but `ahead` then takes
  EDI and the hoisted 0xB constant is lost, 72; comparison spellings call GetLapCount first, 36/38).

## esc607: member-pointer pins make thiscall; read-only params stay in callee-saved registers (2026-11-07)

Report: docs/research/batches/esc607.md. Three stand-in convention fixes, no MATCH lost:

- **A member-pointer pin (`T (C::*volatile p)(..) = &C::F`) forces plain thiscall** (ECX + stack, callee-pop) on
  the out-of-line copy every caller uses. To keep the copy of a header-style inline while letting LTCG pick its
  registers, define it `extern inline` in the stand-in file (esc514: a COMDAT is emitted without taking its
  address), and where the game calls it out of line while other functions expand it, call it through a forwarding
  `static __forceinline` wrapper under `#pragma inline_depth(0)` (esc548's form). CNetSession::FindSlot 0xFE590:
  this=ESI/id=EDI as the game, Func_E5570 0xE5570 370 -> 235, Func_E59A0 0xE59A0 (expands it) kept its MATCH.
  Without the wrapper 0xE5570 expands it too; with plain `inline` and no pin nothing emits the body (unresolved,
  0xE59A0 72).
- **A callee-saved register parameter arrives direct only if the callee never writes that register.** The game's
  SubmitRaceRecords 0x1EE80 takes flags in EBX and never pushes EBX (it only tests `bl`); records arrives in EAX
  and is copied to EDI because EDI is reused after records' last use. The stand-in (loadscreen.profile.cpp) got
  flags=ECX, then EDI, ESI, then EAX copied to EBX (EBX written by the final `and bl,0x30; sbb`), and only the
  form with flags read-only to the end (tested, byte-stored, never modified) plus a second pointer that reuses
  records' register gave records=EAX/flags=EBX (conv SAME): Func_61FC0 0x61FC0 182 -> 126, everything before
  the profile-credit block agrees. When a stand-in needs a parameter in EBX/ESI/EDI direct, use it read-only
  across the calls; to get a register-arg-then-copy, make its home register get reused after its last use.
- **An unused esc44 wrapper is a lead:** C_vt_003AB500.cpp defined RowBreakerKind (BreakerKind called through a
  wrapper with no aligned object, R11) but FeFindRowSprite 0xE5B90 called BreakerKind directly; through the
  wrapper BreakerKind 0x17DC40 takes state=EDX as the game (conv SAME, 169 -> 165).
- **Probe fixes** (tools/convprobe.py, tools/convverdict.py, tools/harness.py; tests in tools/test_convverdict.py):
  convprobe.clobbers() counted `lea ebx,[ebx]` padding as an EBX write, so AllocTrailMemory 0x380D0 looked like it
  clobbered EBX and CB3EffectsManager::Construct 0x17E8A0 (EBX `this` read only after that call) was reported
  regs[-] (now regs[ebx] = ours, `is_pad`). convverdict now anchors call pairs before the order/alignment pairing:
  an our-side callee that is another target of the same harness (harness.py passes every target's address pair)
  or whose name is unique in symbols.csv pairs with that game address. Artefacts this removed: screens_021
  FormatGoalText 0x81BB0 (game FindCarIndex vs our FormatDistanceText), flow_018 OnMessage 0x6B920 (game 0x6B7A0
  vs our FlowStepB 0x6B830, a name repeated in symbols.csv).
- No movement: InitSpriteView 0x1C6660 (an address-taken cursor helper `SpriteCarve(&mem, &totalSize, bytes)`:
  108, totalSize still dropped); C_vt_003ABEFC Slot0 0x787C0 (ButtonAPressed 0x179D0 takes edge on the stack: one
  or three extra driver callers and the fold.cpp body form changed nothing, so the caller's own context decides).

## esc608: a pointer local taken before a by-value call hoists its lea; a cast copy of a register parameter moves loop homes (2026-11-07)

Medium gameplay near misses (120-350 instructions, scores 10-60; report docs/research/batches/esc608.md). Two MATCHes.

1. **`CVec4 *p = &m.row[3]; p->v = Call().v;` puts `lea esi,[edi+0x70]` ABOVE the call; the game's lea sits between
   the result load and the store.** Writing the member assignment first, through CVec4::operator=
   (`m_mat.row[3] = TransformPoint(m_look, m_a0);`), and taking `p = &m_mat.row[3]` after it gives the game's order.
   A `.v =` store with p taken after (`m_mat.row[3].v = ...; p = ...`) sinks the store below the next test instead
   (19). CCamRig::Refresh 0x15A790 (12 -> MATCH).
2. **A clamp written per branch as `x = MinF(d, K1) + r.y; else x = MinF(d, K2) + r.y;` builds the sum in the MinF
   register (`addss xmm0,xmm1`); the game's `addss xmm1,xmm0` (sum in r.y's register) comes from clamping into the
   variable per branch and adding once after the if/else (`d = MinF(d, K); ... x = d + r.y;`, `r.y + d` too).** VC
   still duplicates the shared tail into both arms (two returns), so the code keeps the game's two add blocks.
   Same function; tried before: `r.y + MinF`, `r.y += MinF` per branch.
3. **A register parameter copied into a cast local (`char *car = (char *)carp;`) and used in the loops gives
   different loop homes than the parameter cast at each use.** InitCrashRecord 0x120BA0 (car in EAX): the draft (copy, counter
   declared at the top) 24; the copy with the counter moved after the calls 119 (149 with `int i;` + `for (i = 0`);
   with the parameter cast at every use (`#define CAR ((char *)carp)` ...
   `#undef CAR`, the SRC-macro pattern of audio_014) and the loop counter declared after memset/CopySnapshot
   (`int i = 0;` at its first use) MATCH; the counter at the top with CAR gives 8 (2 moved: the `i = 0` spill store
   above the call). Found by `tools/permuter.py --time 600` (move_stmt plus a dp rewrite that dropped the copy),
   then reduced by a 4-variant grid: the dp output (`((char *)carp)` everywhere, `if (0) {}`) was not kept.
   The copy was harmless in the prologue only: a variant using `car` for memset/CopySnapshot and CAR in the loops
   also MATCHes, so it is the copy's live range across the loops that moves them.
4. Stalls, classed: 0x117F90 (14) `b + (int)(x * 31.0f)` is always rewritten to `b - (int)(x * -31.0f)` by our
   compiler: double literals, a written `- (int)(x * -31.0f)`, unsigned-char casts and inline/forceinline int
   helpers all keep `sub` (the game's Pack 0x18FE20 has the -31/sub form, this one +31/add); 0x1A0B70 (29) the
   sign of `UnitSignOf(d2) * (Abs(d2) - m2)` is folded into `mulss xmm0,[slot]` (the game reloads it into XMM0 and
   multiplies by the Abs result in XMM2) in every operand order and helper form; 0x17CBB0 (35) the game copies
   ToMatrix's row 0 through the returned EAX onto the matrix slot itself (temp, const-reference, scoped and
   assigned matrix forms 35-88); 0x149DB0 (12) permuter 600 s reached 6 only with junk (`lp = lp = lp`, reusing a
   dead vector as the temp), not kept.

## esc609: a stand-in must keep its callee-saved `this` live to the end; inline asm in a stand-in body costs its register params (2026-11-07)

Report build/reports/esc609.txt, batch docs/research/batches/esc609.md; scratch build/agent_esc609/. No MATCH gained,
none lost. Leads: esc607's convscan 121-300.

- **A callee-saved register is a direct parameter only if nothing in the stand-in reuses it after `this`'s last
  read** (esc607's read-only rule, the other half). hud_012's SetupTextBox 0x1C2790 stand-in read `this` across
  its opaque call (so it was homed in ESI) but then summed the stack params, and the allocator reused ESI for one
  of them (`mov esi,[esp+0x18]`): LTCG passed `this` in EAX with `mov esi,eax` at entry. One more read of a `this`
  field after the sum (`g_showSink[7] = p[9];`) keeps ESI to the end: this=ESI direct, and the CALLER's own
  convention flipped to the game's too (ShowBarEntry 0x57FA0 conv target DIFF regs[eax esi] -> regs[eax ebx],
  "conventions agree", 274 -> 245). The same fix on screens_010's CB3VSelectComponent::Setup 0xF0EA0 stand-in
  (screens_010.activate.cpp; `mov esi,[ebp+0x18]` for `list`): this=ESI, 0x769F0 184 -> 183. Check: a stand-in's
  disassembly (`tools/dlldis.py <tu> <symbol>`) that ends `mov <param reg>,[esp+..]` before `pop` is this case.
  The shared screen_standins.h copy (SS_F0EA0) already came out ESI (no reuse): adding the read changed none of
  its 12 TUs, so it was left as it was.
- **Inline asm in a stand-in's own body turned its `this` into EAX.** C_vt_003AB508's SetupTextBox stand-in
  imitated the library call's clobbers with `XmmBusy6(); __asm { xor ecx,ecx } __asm { xor edx,edx }` inline
  (esc418); `this` came out EAX (esc431 had tried adding `xor eax,eax`). The same asm in its own
  `static __declspec(noinline)` leaf (TbClobLib, xmm0-5 + eax/ecx/edx) called from the stand-in gives this=ESI as
  the game (conv SAME). Score 278 -> 280 (the caller 0xBC4F0's code dominates: 86 moved rows); kept for the
  right convention.
- **convprobe: a `push ecx` slot reserve across a conditional jump.** CSoundMgr::ApplyOptions 0x135350
  (`sub esp,0x58; push esi; mov esi,eax; ..; push edi; push ecx; je L` and both arms store the float argument
  of 0x135740 to `[esp]`) was reported regs[eax ecx ebx]. `_push_reserve` now follows both arms of a jcc (8
  instructions each, depth 2); game regs[eax ebx] = ours (tests in tools/test_standinaudit.py). Similarly
  playercarrumble's SetCarMatrix 0x10A440 DIFF (ours regs[eax], a fastcall sink stand-in) was only the probe:
  the game body by offsets (harness/vehicle/playercarrumble.crashobj.cpp) reads SAME with no score change.
- **No lever found for an EBX `this` in an aligned callee.** Skin 0x156AB0 (physics_002) and Func_10DD20
  (playercarrumble) are both `and esp,-16` callees taking this=EBX. Stand-in forms: held across a call -> ESI;
  ESI/EDI taken by two held values -> homed in EBX but passed on the stack (`push ebx; mov ebx,[esp+8]`, the
  esc456/esc498 re-home); an aligned stand-in (escaping CVec4 local) got `this` direct (ESI/EDI) but then took its
  EAX/ECX params on the stack instead (10DD20: 263-267 vs 247). Callers' scores did not move (0x12E4D0 250-251),
  so the minimal stand-ins stay. Stall class: aligned-callee EBX parameter.

## esc610: a CVec2 member pair stored through a named CVec2 pointer (2026-11-07)

The HUD bar set-up (`HudDrawBar` sprites: invSize = k*38 / width * height, k*19 / width * height) appears in
several front-end widgets. In SetRowType 0xE3F20 (src/frontend/widgets/C_vt_003AB500.cpp) the only rows left
were 6 `moved`: the game multiplies and stores invSize.x (`movss [eax+0x20],xmm7`) right before the pos.x
store; ours scheduled the multiply and store after the pos and size stores.

- **Lever.** Write the pair through a named pointer to the sub-object, not through two field accesses:
  `CVec2 *invSize = &spr->invSize; invSize->x = kx * inv * sz.y; invSize->y = ky * inv * sz.y;`
  0xE3F20 24 -> MATCH. This is esc590's slot form, but on the CVec2 member: `float *` slots on x alone, on y
  alone, or on both stay 24 (grid build/agent_esc610/e3f20_spec.py, 11 variants); y-first order through the
  pointer 25.
- **Same idiom elsewhere.** CB3TableComponent::Func_ECE60 0xECE60 (widgets_007) 19 -> 2 (x then y through
  the pointer; the earlier 29-variant grid over k/ky/kx/inv order and local declaration order was 19 everywhere:
  VC canonicalises those); Func_ED6C0 0xED6C0 (widgets_009) 73 -> 58; BuildRow 0xC4690 (C_vt_003AB480)
  157 -> 101. Neutral in Func_E5570/E68F0/E6320 (same TU as 0xE3F20; kept there for one form). No gain on
  0xCD350's `bar->u/v` pair (separate float fields, not a CVec2: CVec2 pun or float slots 68-70).
- **Left in 0xECE60 (2).** Only the &head/&sz slots of the i == 0 arm are swapped (game sz at [esp+0x1C],
  head at [esp+0x2C]). Declaration order, ctor vs member init, a 360 s permuter run: 2 or worse.
- **Tried without effect (0xEA220, 32).** The outro angle `nt * g * 180 * k`, which our build emits as
  `g * 180 * nt * k` (g copied into XMM1, the game multiplies nt in place in XMM0): esc599's split statements,
  `nt *=` in place, explicit parentheses, a re-read of the stored field, unnamed: all 32. VC reassociates
  them the same way, so the cause is the register choice (nt's XMM0 not reused), not the source order.
- **Tried without effect (0x871D0, 43).** The inlined SetMode(0) copies the old mode (`mov esi,eax` ...
  `lea eax,[esi-1]`) where every matched SetMode(0) user does `dec eax`. A TU-local copy with a copy-only
  `int prev = old` local gives 43: the copy is propagated away.

## esc612: the inlined CGt2dFrame::AddChild (0x1C1530) node set-up: sub-object pointers and the block advance (2026-11-07)

The node set-up of every inlined AddChild (parent at n+0x48, pos zeros, size/colour ones; n = block + 8) is where
the moved rows were (scanner build/agent_esc612/storescan.py, `ADDCHILD=1` mode: NONMATCHING functions whose diff
has non-equal `add e?x,8` / `[e?x+0x50|0x48]` rows). Three source shapes give the game's three orders:
- **The pos zeros (xorps) sink below the 1.0 stores** in ours: write the size pair through `CVec2 *sz = &n->size`
  (and, where a constant load still comes too early, colour through `CVec4 *col = &n->colour`), in the AddChild AND
  in the FeResetRect copy that follows. 0xBD180 (C_vt_003AB4E0) 38 -> MATCH, 0xC9240 (C_vt_003AB490) 31 -> MATCH,
  0xC9F50 (C_vt_003AB4C0) 7 -> MATCH (size pointer after `block++`), 0xCA3A0 61 -> 38, 0xEF170 30 -> 12.
- **`add eax,8` comes after some stores** (game stores parent/pos/size block-relative first): the esc291
  `block++; n = (CGt2dFrame *)block;` advance placed right after the stores that are block-relative in the game.
  0x53AA0 hud_009 SetRoot 10 -> MATCH (plain parent, pos, advance, rest; sv82_09's "block++ no change" no longer holds).
- **The parent store's place**: plain `n->parent = parent` vs a named slot `CGt2dFrame **par = &n->parent; *par =
  parent;` (esc590/esc601). SetHelp 0xCA090 15 -> MATCH (slot between pos and size), 0xB5770 23 -> 6 (slot first:
  the store lands right after the add), 0xCA200 17 -> 5. The slot does not always go later: in 0xBD180 and 0xEF170
  the slot went before the add and the plain store was right once the size pointer was in.
Pick the shape per call site from the game's order (one helper copy per order, C_vt_003AB4C0 has F/G/H/I).
No effect: 0xC8F10 m_14 slot (17), CA3A0 slots for the text-heap member stores (38), CA200's px/0.5 XMM swap (5).

## esc613: esc612's lever on the remaining AddChild sites; sub-object pointers beyond CVec2 (2026-11-07)

Leads from `tools/storescan.py` (esc612's scratch scanner, promoted; modes moved / addchild / vec). Table:
docs/research/batches/esc613.md.
- **Scanner precision.** esc612's addchild regex (`add e?x,8` or a `[r+0x48|0x50]` store in a non-equal row) also
  flags CVec2 pointer walks in vertex loops: 0x1C81C0, 0x1C0430, 0x1C7430, 0x4FCA0 were all false positives. The
  tool now needs a parent store within 8 rows of the advance; 45 rows became 7.
- **The size pointer again.** Func_C4170 0xC4170 (C_vt_003AB4B0) 24 -> MATCH with `CVec2 *sz = &n->size` in both
  FeAddChildInline and FeResetRect (its note had "store order in the helpers: no effect at all"; the pointer is
  what moves the scheduler, not the order). Setup 0xD0150 (C_vt_003AB498) 90 -> 64: the game stores parent, pos,
  size and colour all block-relative and only then `add eax,8`, so `block++; n = (CGt2dFrame *)block;` goes after
  every store, plus the size pointer (the `float zero/one` locals it had made no difference). Setup 0xF0EA0
  110 -> 101 (pos block-relative, advance, parent, size/colour pointers), Prepare 0x56DB0 (strikeout) 162 -> 148
  (`if (!block) block = 0;` + parent/pos/size block-relative, advance, colour) and its FeResetRect copy 69 -> 48.
- **Any small aggregate member, not only CVec2.** AddParticle 0x3C0D0 (render_013) 16 -> MATCH: spin through
  `RwV3d *sp = &p->spin` (spin.z's store had sunk below the size store; a `float *` slot on spin.z alone matched as
  well). No effect on a CVec4 row loop (0x12FEE0 hits[i].dirTime: 22 -> 81), a CMatrix copy (0x159E80 m_look 21),
  a CVec4 member (0x109270 m_150 14-19).
- **The esc610 invSize pointer sits where the game stores it.** When the game stores invSize right before pos,
  declare the pointer after the pivot/anchor locals: Func_E68F0 0xE68F0 82 -> 75, Func_E5570 0xE5570 235 -> 214,
  Func_ED6C0 0xED6C0 58 -> 57; Func_E6320 got worse (169 -> 175) and keeps the old place.
- **Read-backs and small forms found on the way.** 0x56DB0: `m_progress = &m_racer->progress` (the member read
  back, 132 -> 71; it also undid a player/mask EBX/EDI home swap that four declaration orders had not), `(mask & 1)
  == 1` for the game's `dec/neg/sbb/inc` (148 -> 132; `!= 0` gives a bare `and`), GetLapCount() into a local before
  the `pointToPoint ||` test (the game calls it first: 48 -> 36). 0xF0EA0: `d.list->count` in both the d.y sum and
  the loop condition (101 -> 60; the read-back in only one of them 94 / 182).
- **Left.** 0xF0EA0 returns true in the game (`mov al,1`; widgetmgr.h declares void and ~10 stand-ins define it, a
  header owner's call). 0xD0150 keeps the zero in XMM7 for the body (ours XMM1). 0x56DB0: m_root loaded early,
  the tail m_138/m_13c from a fresh `xor edx,edx`.

## esc611: what one more permuter run does on the nearest misses (2026-11-07)

Fourteen NONMATCHING functions scoring 1-7 (gameplay and offline frontend), each given a 500 s
`permuter.py --time 500 --jobs 8` run with the semantic guard on, after datacheck/fieldcheck/sumorder audits (no
wrong global or field anywhere). Table and per-function notes: docs/research/batches/esc611.md.

- **The stall classes hold.** No move on 0x18510 (`cmp [mem],reg` operand order, 1), 0x2AEA0 (lea [first+second], 1),
  0x109190 (store base edi vs esi, 2), 0x13FA60 (one load ECX vs EDX, 2), 0x1C6500 (esc596 CVec2 order, 2),
  0x1C7EC0 (`add esi` / `add edx` IV order, 2), 0x1EDB0 (esc317 tie, 4), 0x18440 (`mov ecx,imm` / `add esi,imm`
  order, 6), 0x1A6A30 (6), 0x186D50 (movaps order, 6), 0x175930 (7), 0x197040 (7). Each had 1-3 earlier 600 s runs.
  For 0x18510 also by hand: a forceinline accessor `ProfileStamp(p)` returning the timestamp on either side of the
  `!=` (2 / 1), a `SameStamp(a, b)` helper (2), a `continue` form (71), a `unsigned *mine` pointer (10).
- **A prologue push placed among stores moves with a copy of a copy.** InitBlurView 0x2EBE0 (6): the game emits
  `push esi` after the f1c store, ours one row earlier. The permuter's dp generator found 0; reduced by hand,
  `SBlurView *b = view; SBlurView *a = b;` with `a->f00` (the first store) and `b->f1c` (the store the push follows)
  is MATCH (`a = b = view;` too). One copy for both stores, a copy for either alone, two independent copies
  (`a = view; b = view;`), and forceinline Head/Zero helpers (alone, both, nested) all stay at 6. The chained copy
  adds a copy-propagation step that changes the scheduler's tie-break; no natural source form was found. Rejected
  under the batch's no-junk rule and recorded in the note. The same lever is already landed in 0xF2220
  DrawFeButtonSprite ("a chain of pointer copies", permuter_near1103b), so whether this class is acceptable is a
  coordinator call. Likely the same class: 0xF2010 InitFeGlyphUvs (entry `push esi` among `xor`s, 6), which has
  no pointer to alias.
- **Semantic-guard gap: access width.** 0x26C20's 7 -> 6 variant read the mode pointer as `((char *)session)[0x1BC]`
  (a byte load where the game loads a dword pointer); every other edit of it alone stays 7. The guard watches
  globals, call order, data symbols and uninitialised reads, not the width of a member load through a local
  pointer. Read each permuter win for retyped accesses; a width check (movzx/movsx byte vs mov dword at the same
  base+displacement) would catch it in tools/permuter_core/semantics.py.

## esc615: one object constructed per path for one frame slot; constset.py finds a wrong literal (2026-11-07)

CTrackAudio::Func_150670 0x150670 (src/audio/audio_015.cpp) 66 -> MATCH.

- **Symptom.** The game builds a CSoundParams (0x48 bytes, inline constructor) on two paths, Play and
  SetParams, and both write the same `[esp+k]` slots: the frame is `sub esp,0x50`, one object plus 8. Ours,
  with a `CSoundParams params;` in each branch, had a 0x9C frame (two objects); one local at the loop top
  hoists the constructor above the branches (shorter code).
- **VC7.1 does not share a frame slot between two scoped aggregate locals.** Measured: two block-scoped
  locals 0x9C (66); the same with non-escaping Play/SetParams stand-ins (SOUNDCORE_PLAY_NOESCAPE and
  SOUNDCORE_SET_NOESCAPE, so the address does not escape) still 0x9C (113); the second path in a
  `static __forceinline` helper with its own local 0x9C (66). esc300 found the same for unnamed temporaries.
- **The form that matches**: one object declared once *without defaults*, and the constructor run in each
  path with an explicit constructor call (MS extension, already used by 0x1509F0 in the same TU):
  `struct CSoundParamsSlot : CSoundParams { CSoundParamsSlot() : CSoundParams(NoInit()) {} };` at function
  scope, then `params.CSoundParams::CSoundParams();` followed by the field stores in each path. Assigning
  `params = CSoundParams();` instead copies a temporary (frame 0xEC, 356).
- **When to try it**: alignaudit.py SIZE rows where ours is bigger by one object's size, and the game's two
  paths store the same slots. Leads (gameplay TUs, ours >= 0x20 bigger): 0x10A490, 0x521F0, 0x4E960,
  0x126D40, 0x367C0, 0x1239C0, 0x5AC20, 0x15C130, 0x4B4D0, 0x123FD0, 0x12B390, 0x16D420, 0x303D0 (not
  checked for the pattern). It does not cover two by-value *return* temporaries sharing one slot
  (0x15BD10, esc300/esc574) or two different types sharing one (0x186C20's dt and uv).
- **Behaviour fix found by constset.py.** C_vt_003AD188::Update 0x13FB30: the listener's forward offset is
  `row[1] * 2.0f` (0x3B1688 = 2.0) in both arms; the source had 0.5. Literals are masked by the harness,
  so the score did not move (46). Among the 98 candidates, `constset.py` was the only audit with a real
  hit; fieldcheck's FLOAT rows on the same functions were alignment noise.

## esc616: the named-pointer lever on HUD u/v pairs and tail stores; a void declared function that returns true (2026-11-07)

Leads from `tools/storescan.py --mode moved|vec|addchild` in offline front end and HUD. Table:
docs/research/batches/esc616.md.
- **u/v through a float pointer.** The HUD bar set-up (`bar->u = 0; bar->v = texScale / size.x * size.y;` then
  pos/size/colour/draw) appears in several Init functions; the game stores u early and v right before the pos
  stores, ours sank both. hud_007's MATCHed Init 0x51650 (esc107) already wrote them as `float *uv = &bar->u;
  uv[0] = ..; uv[1] = ..;`. Applied: CB3HUDTakedowns::Init 0x59D20 (awards) 87 -> 49, CB3HUDPos::Init 0x53ED0
  (hud_010) 98 -> 76, CB3HUDScoreList::Init 0x58AD0 (hud_013) 373 -> 339 (both bars). Neutral on 0x585B0
  (hud_012), whose game order is v then u (157 either way). u and v are separate members (not a CVec2), so this
  is the float-slot form esc610 found useless for invSize: the pointer must match how the members are laid out.
- **A tail CVec2 store through a named pointer.** CB3HUDPos::Refresh 0x542D0 (hud_010): the closing
  `m_sprites[POSITION]->pos = ..; ->size = ..;` sank one store each; `CVec2 *ps = &spr->pos; *ps = ..` and
  `CVec2 *sz = &spr->size; *sz = ..` put both back (23 -> 17 -> 9). The last 9 were a register swap (AL vs CL for
  the m_useSlot test, colour2 copy order): the game tests the bool and only then loads m_progress, so read
  `m_progress` in both arms and declare the `progress` local after the `if` (9 -> MATCH; a
  `CVec4 colour2; colour2 = Lerp(..)` split was worse, 18). Same lever on 0x53ED0's label pos: 76 -> 71.
- **A bool member stored before its neighbour.** OpenClassMenu7B970 0x7B970 (screens_015): the game stores
  items 0/1 highlight before enabled (items 2-7 the other way); a `bool *hl0 = &screen->items[0].highlight;`
  slot on items 0 and 1 gives that order (32 -> 16). Left: the Setup call's list/items `lea` registers (game list
  ECX/items EAX, ours swapped) and the list.pos copy (AX vs CX), the same pair as in C_vt_003ABEE4::Activate
  0x7BE00 (52); list/items pointer locals (16/18 here, 53 there) and a 480 s permuter run (16) did not move it.
- **Return type from `mov al,1`.** CB3VSelectComponent::Setup 0xF0EA0 ends with `mov al,1`; no game caller
  reads AL, but declaring it void changes the tail and the prologue scheduling. widgetmgr.h now declares the
  nine-argument overload `bool`, the body and the 8 harness stand-ins (screen_standins.h, online_standins.h,
  C_vt_003ABE14.state1, online_005.drv, awarddebug.activate, C_vt_003ABEEC.drv, screens_010.activate,
  screens_015.drv) return true: 60 -> 50, and a full incremental progress.py (182 TUs rebuilt) lost no MATCH.
  Left (50): the game pushes EBX/`xor ebx,ebx` before the width load and EDI before the m_active store. A 480 s
  permuter run reached 44 only with an `unsigned long` loop counter and chained `= m_0B = false` stores (not
  applied: changes the loop's compare signedness).
- **No effect:** 0xB6ED0 / 0x5A640 / 0xC8F10 (scheduler ties already worked by esc573/esc569/esc331; not retried),
  0xD5180's SetImage locals (pivot split around the colour declaration: 67), 0x53ED0's frame (0x10 too large:
  `{}` blocks for the bar and colour, totalPivot as a reference to pivot, the HUD Place inline: all 71).

## esc617: when VC7.1 shares a frame slot between scoped locals (loop bodies); frame-size leads (2026-11-07)

**Correction to esc615.** VC7.1 *does* share a frame slot between address-taken aggregate locals in disjoint
scopes. Measured in a /GL harness DLL (build/agent_esc617/exp/case_gl.cpp, `--dump "?T"`), every pair escaping
through an opaque callee (`use(&v)` / `m->take(&p)`):

| case | frame |
|---|---|
| two `{ V v; .. }` blocks, two forceinline expansions, `if/else` arms, two by-value temporaries, two template expansions, an aligned (`__m128`) type, a user-ctor type | one slot |
| each local in its own loop, sequential (also nested loops, a `return` between, loop + plain block either order) | one slot |
| **both locals inside the same loop body**: `if/else` arms, or two sequential `{}` blocks | **two slots** |

So the trigger is a loop: aggregate locals scoped inside one loop body never share with each other (the
allocator treats an address-taken local in a loop as live for the whole loop). 0x150670 (esc615) is that case:
Play and SetParams paths inside one loop. The esc615 recipe (one object declared once, ctor per path) is the fix
for **same-loop** paths only; two separate loops already share without help.

- **0x367C0 DrawLightTrails 551 -> 459** (src/render/render_006.cpp): DrawTrailRing's quad locals p0, p1, n,
  v0..v3, uv0..uv3 declared once in the caller and passed by reference (`n.CVec4::CVec4(expr)` constructs in
  place; `n = expr` would copy through operator='s by-value result). Frame 0x234 -> 0x224 (game 0x204). The two
  ring loops are separate loop nests, so by the table above they should share already; ours did not, and the
  remaining 0x20 is the expansions' other temporaries (TransformPoint results, TrailNormalised/TrailPointAt
  locals), which map to two of our slots per game slot. Open: why these two loop nests do not share.
- **Never a struct of the locals.** `struct { CVec4 p0, p1, .. } q;` passed by reference: 1101 (0x367C0) and
  1037 (0x115130): members of a local struct are kept in memory, every store/reload stays.
- **0x115130 CarMgrCall (not applied).** Hoisting BlastObject's pos/d/rv/at/p to caller locals: 604 -> 601,
  frame 0x134 -> 0x124 (game 0x114). But the game's two pool loops use pos=0x80/at=0x60 in the first and
  pos=0x60/at=0x80 in the second: separate per-loop objects packed by the allocator, so the original keeps
  per-expansion locals and the extra frame comes from elsewhere. Reverted.
- **Different types, one slot (0x186C20 FxTrailSparks 59 -> 55).** The game stores dt (a float the scale reads
  through `lea`) and the 0x180650 points (SFxPoints, 8 bytes) at [esp+4]. A `union { float dt; SFxPoints uv; }`
  gives the game's 0x4C frame; the union then lands at +8 and the spilled k at +4 (game: +4 and +0xC) whatever the
  declaration order or scope. k as a struct member beside the union fixes the slots but loses its register (62).
- **Not attempted:** 0x15BD10 (ToMatrix and CamLookAt results in one return slot read through EAX: only an
  out-pointer API, the 0x109190 form, gives that; CamLookAt has callers in 4 TUs), 0x10A490 (esc398's d/t/w merge
  swaps r/tmp), 0x521F0 / 0x113960 (many-slot packing, no two-path aggregate).

## esc618: a biased view reference is a second base pointer; a hoisted load before a bool test; mov al,1 again (2026-11-07)

Offline front end, store-order leads from `tools/storescan.py`. Table: docs/research/batches/esc618.md.
- **A biased view of `this`.** CB3VSelectComponent::Setup 0xF0EA0 (src/frontend/widgets/C_vt_003AB558.cpp) reached
  its data block through `C558Data &d = *(C558Data *)m_data;` (m_data = this+0x0C). The game addresses every field
  from `this` (ESI). The reference is a second pointer to the same object, so VC schedules (and orders the prologue
  pushes) as if two bases were live. Writing the cast at every use (a TU-local `#define d (*(C558Data *)m_data)`
  ... `#undef d`, so the body text stays the same) gives 39 -> 16. A 450 s permuter run found it as `inline_local`
  (mixed with noise: the loop counter reusing `layer`, `0xD0 = m_0B`); knobs (`/DKF=n`, `harness.py --score all`)
  isolated it. Slot0 0xF1410 1155 -> 1133 with the same change; neutral in Release 0xF1DB0 and in C_vt_003AB518's
  0xC3620 / 0xC3E90 (reverted there). esc244 had already written 0xC3370 in raw this-relative offsets for the same
  reason ("a C518Data &d view biases the pointer by 0x0C"). A plain pointer local to a member block is not the same
  case: SetText 0xF68E0's `SFeTextTail *t = this + 0x20` is the game's form (this-relative macro 120 -> 129).
- **A load hoisted above a bool test, and a behaviour bug behind it.** Also in 0xF0EA0: the game loads the title
  sprite (`mov eax,[edi]`) before the highlight `je`, then tests it in both arms, and the highlighted arm `jne`s into
  the free path. So the game frees a stale title also when the item is highlighted; our `if (hl) { if (!title)
  Alloc; } else if (title) Free;` did nothing there. `CFeSpriteDef *old = title;` before the test (50 -> 40) and the
  arms as `if (hl && !old) title = Alloc(..); else if (old) Free(old);` (40 -> 39) give the game's code; the nested
  form with the free in both arms expands the inline twice (102). When a game load moves above a test, write the
  local before the `if` and re-read the arms against the disassembly.
- **`mov al,1` again.** SetPromptTexts 0xCBE40 ends `mov al,1` like esc616's Setup: widgetmgr.h now declares it
  bool, the body and the 5 stand-ins (online_standins.h, C_vt_003ABE24.drv, C_vt_003ABEEC.drv, screen_standins.h,
  widgets_003.drv) return true: 151 -> 126. The FUNCTION line's map symbol has to change with it
  (`QAE_NHPBG00H_N`, else "symbol not found"). Before that, in the same function: the zero CVec2 at +0x68 through a
  named CVec2 pointer (181 -> 164, esc610's form), the `first` sprite read inside the else of the first overlap test
  instead of before it (the game loads it after the `ja`: 159), and `else if (x != 15) rows = n; else rows = 0;`
  where the game's `je` goes to `rows = 0` placed last (151).
- **No effect:** 0xC1BD0 (the +0x10/+0x14 copy split around the 1.0 store, float/CVec2 slots: 38-53), 0xEB5E0
  (FeListText plain stores 79, slots after 1/w 72), 0x7B970 / 0x7BE00 (list/items pointer locals at the game's lea
  points, item 0 bool/text slots, a CFeListPos* for the pos copy: 16 / 51-52; the list `lea` is scheduled before
  item 0's stores with EAX/ECX swapped in both: one cause, open). A second 420 s permuter run on 0xF0EA0 from 16
  found nothing (left: prologue `xor ebx` and the l3/textLayer spills before the m_active/m_0B stores).

## esc619: audit false positives on the gameplay near-miss pool; two negative results (2026-11-07)

esc619 ran the cheap audits (constset, callset, inlcmp, loopcmp, fieldcheck default/--args/--codeargs, datacheck
--report) once, tree-wide, over 100 gameplay functions scored 8-80 that esc589/esc592-esc617 had not worked
(the batch doc lists them). Result: no constset, high-confidence fieldcheck, args, codeargs or abs row; 0 MATCH,
0 behaviour fixes. The remaining rows were all false positives. Know these classes before acting on a row:
- **callset "ours expands X" where X is the function itself.** A recursive function (0x19F3B0
  CTrafficCar::SettleOnLane) is listed with itself as game_unpaired; our diff has the recursive call.
- **datacheck STR on an end-of-table compare.** `cmp ebx, 0x3a3e94` in 0x17EE00 is `p != names + 3`; the harness
  end pointer happens to equal a string literal's address.
- **datacheck FVAL on a harness table copy.** 0x1A6B40 reads g_trafficHornTimes 0x41A440 on both sides; only the
  harness copy's values differ.
- **datacheck ORDER from mispaired pool addresses.** In 0x1959A0 both sides load g_frameTime, then multiply by
  g_score3F75C0; the row pairs our two harness addresses the wrong way round.
- **inlcmp rows older than the fix.** 0x4AE40's ??_H / Draw2DRects row predates esc386, which made the calls agree.

Negative results:
- **A dead store the game keeps (0x1959A0, `mov [esp+0x1c],0` = the loop's dist slot).** `dist = 0.0f` at the
  block head, with `float *pd = &dist; *pd = d.NormaliseLength();` in the loop: VC optimises the pointer away and
  still deletes the store (53, unchanged). Bringing it back needs a real escape of the local, which the game shows
  nowhere.
- **One byte read on two disjoint arms of a bool test (0x164AD0 FlowQueryCb, `car[0x215]` in the live and !live
  arms, with live re-tested in between).** Writing the kind test out in both guards, with no `racer` bool, lets
  VC7.1 HOIST the two loads into one load above the live test: 183, worse than the bool local's 105. This is code
  hoisting, not CSE, so the inline-helper forms (esc382) fail the same way.

## esc620: argument order under register conventions; out-pointer vs by-value return; return-temp slots (2026-11-07)

Shared-header candidates. Report: docs/research/batches/esc620.md.

- **Arguments are evaluated right to left in declaration order, also when LTCG passes some in registers.** When
  the game pushes a stack argument *before* it computes a register argument, the register parameter is declared
  to the left of the stack one. CMenuInput::Update 0x19A10 (src/game/game_009.cpp) calls CPadRepeat::Update 0x19900
  (this=EAX, value=XMM1, repeat=ECX, dt on the stack) as `push ebp; movaps xmm1,xmm5; subss xmm1,[edx]` (0x19C95);
  declared `(float dt, float value, int repeat)`, ours computed `0.0f - x` first and pushed after. Declared
  `(float value, float dt, int repeat)` (include/game/input.h, the inline twin UpdateBody too): 28 -> 12, 0x19900
  still MATCH (its body does not depend on the order). Signature: an `!o` pair of one `push` moving across the
  computation of a register argument at a call whose conv line is SAME. Plain loads (`movss xmm1,[edx]`) do not
  show it; only an argument that needs arithmetic does.
- **An explicit out-pointer is a different convention from a by-value return.** Tested for 0x15BD10
  (src/camera/players.cpp): `CMatrix *CamLookAtP(CMatrix *out, from, to, up)` makes LTCG pass `out` in ESI (conv
  DIFF, and Setup loses its EDI this), while the game pushes the slot at +4 like the by-value hidden return of
  `CMatrix CamLookAt(from, to, up)`. A slot pushed and read back through EAX is a by-value return; do not turn
  such a callee into an out-pointer API (0x109190's Mat3Mul is the case where the game's convention allows it).
- **Two by-value return temporaries share a frame slot only across basic blocks.** Probe
  build/agent_esc620/exp/tmp_case*.cpp (two 0x40 results, one 0x40 local): `look = F(q); look = G(&look, ..);`
  frame 0xC0 (no sharing), also with `{}` blocks, a user ctor/copy/dtor type, a forceinline helper, `if (1)`,
  `if (Yes())` (inline returning true) and `if (up)` with `up = &g_up` (all folded); a real branch (`if (to) look =
  G(..)`, or if/else arms) shares: 0x80. This refines esc617's "by-value temps share": they do in disjoint
  control-flow arms, not in sequential statements. 0x15BD10's game shares the ToMatrix and CamLookAt temps with
  no branch between them, so the cause is still open (score 8).
- **Not solved in 0x19A10 (12):** the loop's variable-index CPadDevice::Get puts the zero arm before the load in
  the game; six source forms (|| / && / ternary / split returns / assignment) all produce the same canonical
  layout. The tail block loads 0.67 before 0.01 (same registers, load order only).

## esc623: switch layouts made by jump threading and by tail-merging calls written per arm (2026-11-07)

Two switch shapes where the game's block layout or a half-shared call sequence comes from code VC's optimiser
rewrote, not from a source layout. Every earlier attempt on both functions rearranged the switch itself (goto,
case labels inside an `if`, fall-through), and VC laid those out the same way each time.

- **A case whose test enters another case's body, with that body laid out right after the test = a flag set in
  the switch and tested after it.** CB3PromptsComponent::Slot0 0xD5180: jump table 2/5 -> `test [esi+0xAC]; je
  slideIn`, 3/4 -> straight to the slide-out code that follows the test; the slide-in arm comes after it. Written as
  `case 2: case 5: if (!AC) {slide in; break;} /* fall */ case 3: case 4: slide out;`, VC places the slide-in
  arm first and `jne` to the slide-out. Four more layouts gave the same build: case labels inside `if (AC) {..}`
  with or without `else`, `goto` to a label after `default: return;`, and both arms written out with the
  slide-out duplicated (the duplicate is cross-jumped into case 3/4's copy, still after the slide-in). The form
  that builds the game's layout:
  `switch (phase) { case 2: case 5: slideOut = AC; break; case 3: case 4: slideOut = true; break; default: return; }
  if (slideOut) {slide out} else {slide in}`. VC jump-threads the constant `true` of case 3/4 straight into
  the then-arm, and the then-arm follows the AC test as the fall-through: 67 -> 42, with the `!o` block gone.
  The signature: a jump-table target that lands one instruction block after another target, past its test.
- **A shared call at a switch join whose argument push sits in some arms and not others = the call written in
  every arm, then tail-merged.** CB3PostEventComponent::Func_E7640 0xE7640: arms 0 and 2 end
  `mov ecx,[esp+0x14]; push ecx` in front of the shared `call 0x158B10` (arm 2 jumps to the push), arm 1 ends
  `mov edx,[esp+0x14]; push edx; jmp` to the call itself. VC merged the identical tails of three calls
  backwards from the call; arm 1's push uses EDX, so the merge stops there. The source had one
  `cls = FindNextCarInl(cur, lim, cls)` after the switch, with cur/cls set per arm. Writing
  `cls = FindNextCarInl(req[..], lim, k);` in each arm gives the game's tails and also moves arm 1's g_44D14C
  into EDI as in the game: 104 -> 75. The same idea as esc170's one WStrFormat per arm (0x615D0), now proved for
  a plain call whose arguments differ per arm.
- Not moved: 0x64580's 0x31/0x32 tails (0x32 written in the game's `if (dev == 0 || dev == 0xD) Open; else
  state = 0x10;` shape builds the same as before); 0xD5180's SetImage colour (the game loads 1.0 into XMM0
  before pivot's 0.5 and stores colour after the `&colour` push; colour first 71, pivot split around colour 70,
  chained `colour.w = colour.z = .. = 1.0f` 42).

## esc624: a bump allocator advanced with `+=` on the global, not `g = t + n` (2026-11-07)

- **`mov eax,[g]; mov ecx,eax; add eax,K; mov [g],eax` (old value copied, the add done in place) = `t = g;
  g += n;`. `t = g; g = t + n;` builds `lea ecx,[eax+K]; mov [g],ecx` and keeps the old value in EAX.**
  CB3HelpBarComponent::Func_CA3A0 0xCA3A0 (two 16-character g_feTextHeap blocks for m_48/m_4C): written as
  `unsigned short *t0 = g_feTextHeap; g_feTextHeap = t0 + 16; Raw(0x48) = t0;` it scored 38, with the second
  member store sunk below the `push edi; xor edi,edi` and the registers swapped. `g_feTextHeap += 16;` gives
  the game's copy-then-add in both blocks and the member stores where the game has them: 38 -> MATCH
  (progress.py C_vt_003AB4C0 9/13 -> 10/13). `*(char **)&g_feTextHeap += 0x20` builds the same (also MATCH);
  int arithmetic (`int t0 = (int)g_feTextHeap; g_feTextHeap = (unsigned short *)(t0 + 0x20)`) stays at 38.
  Earlier attempts esc338/esc382/esc530/esc612 had tried a local `h += 16`, `(g += 16) - 16`, `g += 16;
  member = g - 16`, a post-increment through a 32-byte element pointer and slot pointers: the compound
  assignment must be on the global itself, with the old value read into a local first. Func_E7A70 0xE7A70
  already uses this form and its two bumps line up with the game (`mov edx,eax` copy rows at +0xD5/+0x140 in
  its esc624 diff); C_vt_003ABFAC still writes `g = p + 0x20` (low priority TU, not checked).
- Leads that did not respond (all already well tried): 0xBDD90 (ternary baseY 59, baseY assigned after the
  mode block 106, x declared first 67, product order 46: the game does not jump-thread mode == 0 past the
  `mode == 1` test, ours does), 0xCF510 (stale note: 0xCF640 MATCHes now, 28; box kept in EDI across
  FeVec4Equal in the game, six forms build identically), 0xE0250 (`w + q.x`, a q.x local 30; temp.y stored
  first 44), 0xF1DB0 (the game counts the nine-pair loop up in a stack slot, `cmp eax,9; jl`; ours reverses it
  to `dec; jne`: `for(;;)` + `if (++i >= 9) break`, `i++` at the end of a do-while 78, a `for` with a sprite
  local 205), 0x871D0 (MUSIC_MODE_VOLATILE empty 43 -> 47: the default arm then skips the `m_mode == 4` test).

## esc625: esc624's bump-allocator rule applied tree-wide; when `lea` is the game's form (2026-11-07)

- **Read the form off the game, not the source.** The two advances are told apart by the game's bytes at the
  store: copy-then-add (`mov ecx,eax; add eax,K; mov [g],eax`) = `t = g; g += K;`; `lea ecx,[eax+K]; mov [g],ecx`
  = `t = g; g = t + K;`. Both forms are in MATCH functions: Func_C4170 0xC4170 (`g_feTextHeap = dst + n`, game
  `lea edx,[edi+eax*2]`) and FormatVehicleSlotText's `lea eax,[ecx+eax*2+0xC]` site keep the lea form.
- **A variable addend folds into `lea` with either source form.** `g_feTextHeap += len + 0x20` in 0x9C360 builds
  the game's `lea edx,[eax+ecx*2+0x40]` (its heap rows are equal); 0x73CE0 / 0x782F0 (`g = buf + length + 4`,
  `g = dst + WStrLen(..) + .. + 0x42`) are lea in the game too. The rule only decides constant advances.
  CORRECTED (h4l): the `lea` itself is the same, but `+=` after `dst = g;` also matters for a variable length: it
  decides whether an unrelated text pointer is spilled and reloaded (0x782F0 81 -> 8, then MATCH).
- **Sweep.** Game-side scan of every NONMATCHING function in build/reports/scores.tsv for `mov rA,[M]` followed
  within 6-14 instructions by `mov rB,rA`, `add/sub rA,..`, `mov [M],rA` (scanner build/agent_esc625/gscan.py,
  deleted after the run; the `lea` mode looks for `lea rB,[rA+..]; mov [M],rB`): 57 hits at 6, all on g_feTextHeap
  (0x559278) except four `seed = (seed << 16) + (seed >> 16) + c` random-number updates; at 14 the extra hits are all
  that RNG (corona, audio_015, traffic_001, vehicleaudio, physics_002, crashprops, race_001, C_vt_003AB368, game_010,
  world_001), none a cursor. Every g_feTextHeap copy-add site already used `+=` in the source except
  COnlineScreen3ABFAC::Activate 0x90FC0 (two `g_feTextHeap = p + 0x20`): `g_feTextHeap += 0x20` gives the game's
  `mov edx,ecx; add ecx,0x40` in the five-text loop and the `mov ecx,eax; add eax,0x40` after it, 1188 -> 1133
  (TU 3/4 unchanged; the rest is register homes and the Alloc-loop constants, low-priority TU). Source-side
  `X = t + n` sites (scanner: a local copied from the same lvalue within 12 lines) in NONMATCHING functions were
  checked against the game one by one: g_trailMemoryUsed 0x36250 (game keeps `used` in ESI, no copy), g_2dBatchCount
  0x1C7430/0x1C75C0 (`lea edx,[edx+esi*4]`), m_cur 0xA9A90 (`lea ecx,[eax+1]`), fx_001 0x17B0A0's counters (esc597
  load/load/inc/inc form), net_013 0xFDBA0's m_numSlots: none is the copy-add shape. No gameplay bump cursor is left.

## esc622: the store-order levers in gameplay code: integer stores among float stores (2026-11-07)

Pool: `tools/storescan.py --mode moved|vec` gameplay rows (18), then `fieldcheck.py --swaps` FIELD rows whose
both sides are stores (gameplay, score <= 150). Table: docs/research/batches/esc622.md.
- **An integer (or byte) store that sinks below its float neighbours goes back through a named slot.** The
  common gameplay shape: a run of plain field stores mixing ints and floats; VC schedules the float stores
  (constant load, movss) first and sinks the int store (or the reverse). Writing the int field through a pointer
  local (`int *d = &v->depth; *d = x;`) pins it where it is written. SetSplitViews 0x2F480 (radialblur) 16 ->
  MATCH (depth per view; a ratio/aspect `float *` and a width/height/depth `int *` also MATCH, an aspect slot
  alone stays 16); SetView 0x2F380 17 -> MATCH (width/height/depth through one `int *wh`; the depth-only slot 7);
  CVehicleSoundBank::Play 0x149510 14 -> 2 (`int *ic = &r->fc0`, fc0/fc4 before fb4); Func_122830 73 -> 45
  (`char *mode = &+0x20C` before the 0x1C0 floats, +0x1164/+0x1160 through slots before +0x1168); Construct
  0x17E8A0 99 -> 91 (`int *cap = &m_ad78`, kept before m_ad70's lea); Func_11F890 133 -> 123 (m_1430/m_1440).
  esc610/esc612 used CVec2 pointers on float pairs; here the slot is on the INT field, and the floats stay plain.
- **Float slots in a mixed run: one per field, not on the one that must sink.** FxInit17EE00 0x17EE00 (corona)
  67 -> 22: in the layer loop a_one/a_neg/b_one through `float *` slots, but b_neg plain (a slot pinned it before
  the m_f4 load the game puts first: 48 vs 40); m_ambient through `CVec4 *amb` including the w store (46 -> 27:
  the pointer on x..z only gave 40); `int src = y.m_f4` read before the a_* stores (the game's load placement,
  25 -> 22). Pick the slot per store from the game's order: a slot freezes a store, plain lets it sink.
- **Two immediate stores whose registers are swapped (`mov eax,K1; mov ecx,K2; [a]=eax; [b]=ecx`, ours the
  pairing crossed): write the second store first in source** (0x17EE00's rng.b before rng.a: 27 -> 25). The
  scheduler keeps the store order but assigns registers in source order.
- **A plain source-order swap is still the first thing to try.** DetectAndScoreTailgating 0x1959A0 53 -> 47:
  the game stores +0x1BC0 (float) before +0x1BC4 (int), as SlamImpl 0x1989A0 writes the same pair.
- **A wheel loop's base register follows the pointer you write through.** Func_122830's wheel loop: the game's
  base is w+0x70 (`lea edi,[esi+0x890]`), ours w+0x6C; `int *wp = &w+0x70; wp[0] = ..; wp[-1] = ..` gives the
  game's base (alone 65, with the +0x20C slot 55: the two interact).
- **No effect** (each has an older long note): 0x51230 (m_sprites[BONUS] slot/local/top pointer forms 24-37),
  0x189C40 (CVec4*/float* on m_color 13-20), 0x14B3D0 (the +0x514/+0x518 zero pair through int slots, a zero
  local: 13; the game's own `xor eax,eax` stays), 0x198E60 (+0x500/+0x68 slots 14-20), 0x149510's last 2 (which
  constant is hoisted to the fa8 merge: 1.0 in the game, 0.1 ours; fa0/fbc slots and placements 2-17, permuter
  300 s). Not store-order cases: 0x1645A0 (branch layout), 0x147800 / 0x43FC0 (register homes), 0x29140 /
  0x29DF0 (commutative operand roles, esc306/esc125).

## esc626: `storescan.py --mode intfloat`, esc622's int slot on its rows (2026-11-07)

Scanner: `tools/storescan.py --mode intfloat` (tests in tools/test_storescan.py). For each NONMATCHING function's
harness diff it lists the heap stores of each side in order (key = class I/F + width + bracket with registers
masked, n-th occurrence named apart) and tags `IF:` an int/byte store whose order against a float store within 6
stores differs game vs ours (at least one of the two in a non-equal row), `IFo:` a moved int store with a float
store within 6 rows, and `SWAP:` two store rows within 3 rows, same keys, sources (register or immediate) crossed.
94 rows tree-wide (~10 s, no compile). Table: docs/research/batches/esc626.md.
- **Precision.** Rows whose diff is mostly store order (few kinds, score < ~200) are the real leads: 4 of the first
  9 gameplay rows moved. In big diffs the tags are usually key collisions or branch-crossing order (0x105340,
  0x12FA40, 0x1659A0, 0x3BA10: nothing to do with stores), and a `movaps [ebx]` vs `[edi+0xa0]` pointer form
  breaks the key (0x159D60: a lea placement). Treat rows with `!o` rows next to the tagged stores as the pool.
- **The slot lever, confirmed on new rows.** Func_109270 0x109270 14 -> 7: esc225 had written m_20c/m_208 before
  m_150 to get them near it; m_150 back in source order with `char *b20c` / `int *p208` slots after it gives the
  game's order (left: `pop edi` placement). CB3HUDScore::Prepare 0x56DB0 36 -> 20: the tail ints m_c0 / m_c4 /
  m_138 / m_13c had sunk below `pop edi`; slots on all four keep them up (m_134 stays plain: it sinks in the game
  too). FlowShotSetup 0x159E80 21 -> 16: `int *c8 = &v->m_c8` keeps m_c8 after the m_look matrix copy (a bool slot
  on m_d0 as well: 19). Func_109EA0 0x109EA0 176 -> 146: `char *hit` / `char *b214` / `short *s190` slots on the
  three narrow stores of the SetupPairFromBody arm (they had sunk below the CVec4 copies).
- **A plain float store the game places after an int run: move it after in source** (environment state 0x16
  0x1888F0 79 -> 74, the 1/480 store after the four zero ints). The slot is for the int; a float just goes where
  the game has it.
- **Float pair copied through integer registers** (SetupTextBox 0x1C2790): the game stores invSize.y (from the
  divide's stack temporary through EDX) before m_2C/m_34 and invSize.x after; `struct IntPair {int x, y;} *inv`
  plus slots on m_2C/m_34 reproduces the whole store order, but the argument loads then shift (19 -> 37: `a` and
  `pos` are loaded early); a float `inv->y = q.y` copy goes through XMM (36). Not kept unless the permuter closes it.
- **No effect:** 0x122500 (slots on +0x1164/+0x1352 23-31, long history), 0x17B0A0 (the crossed cnt/tot pair:
  an `int *` slot 18, separate +1 temporaries 39), 0xB6ED0 (a `char *` slot on mode: 6, unchanged).

## esc629: frame-slot sharing across types; three small-frame causes that are not slot sharing (2026-11-07)

0 MATCH, 0 lost. Report: docs/research/batches/esc629.md. Probe: build/agent_esc629/probe1.cpp (`harness.py
probe1.cpp --dump "?A"` / `"?B"`), every local escaping through a noinline `use(&x)`.

- **Disjoint-scope sharing does not need the same type or size.** One slot for: float/float, float/8-byte struct,
  8-byte/8-byte, 8-byte/16-byte struct (frame 0x10 = the bigger one), int/float, a float whose address only goes
  into `_mm_load1_ps` and an 8-byte struct. An outer-scope local declared *between* the two blocks does not stop it
  (B1 0x18 = S8 + S16). **The exception: a 16-aligned type never shares with a non-aligned one** (A5: float block +
  `V` (__m128) block = 0x20, float at +0xC, V at +0x10), while aligned/aligned shares (esc617). So a union is the only
  way to put a scalar and a CVec4/aligned struct in one slot.
- **In a real function the small locals of a realign16 frame can still fail to share.** FxTrailSparks 0x186C20 with
  dt and the SFxPoints in disjoint `{}` blocks: frame 0x5C (59), dt at +0x10, k at +0x14, uv at +0x18, and the 12 bytes
  below unused: the small locals form one block above an aligned boundary. The esc617 union (55, 0x4C) stays. Its
  last difference is slot order inside the 12-byte area (game union +0/k +8 of the frame; ours k +0/union +4) and
  goes with the k spill store's position (game stores k after the oldPos dword copies, ours at once): k computed late
  or with no local is worse (67).
- **An unused frame dword can be a spill home reserved under register pressure.** 0x78DD0 (17, every row a slot):
  removing the vehicle do-while, or only its `text` store, gives the game's 0x28 frame; every rewrite of the text
  expression (ternary, if/else, inline helper, no `i < 0` arm) and a two-dword CgsID copy keep 0x30. So the dead slot
  belongs to the register allocator in that loop (0, 1 and 0x2CB stay live across it in ESI/EDX/EDI), not to a
  local; declaration and scope changes cannot remove it. Look at what the loop keeps live, not at the locals.
- **A bigger frame from a hoisted load is not a slot question.** CTrafficAxle::Follow 0x19DFD0 (67, 0x58 vs 0x48):
  ours computes `pos - tgt` before the out-of-line Dot call, so the subtracted pos gets a second slot; the game loads
  *target after the call and keeps one pos slot (tgt then goes into rel's dead slot). Same code from a pos pointer, a
  scoped rel, `*target` used directly, `const CVec4 &tgt`, and an `extern inline` Dot copy (LTCG still moves the load
  above it, so an `extern inline` body is register-clobber-all but not memory-opaque here).
- **0x15BD10:** moving `look = ToMatrix()` and/or `look = CamLookAt(..)` into forceinline helpers (CMatrix &look)
  leaves the two return temps unshared (8). Still open.

## esc628: the rest of the intfloat rows; a local that swaps two loads' registers; param copies and SIB order (2026-11-07)

Batch report: research/batches/esc628.md. 0 MATCH; 0x17EE00 22 -> 7, 0x36250 56 -> 55, 0xECB60 80 -> 72,
0xDDCF0 92 -> 84. After esc626 the intfloat rows with small diffs are used up: the gameplay rows left are
conventions (0x365D0, 0x1A6680), frames/slots (0x3FA20, 0x3FEE0, 0xDDCF0) or long init runs (0x22F60, 0x192EA0).

1. **A load hoisted into a named local can swap two registers.** FxInit17EE00 0x17EE00's layer tail is
   `y.a_last = y.a_count - 1; y.a_one = 1.0f; y.a_src = y.m_f4; ..`, and the game loads a_count into EAX and m_f4
   into ECX before the stores. esc622's `int src = y.m_f4;` (needed to get the m_f4 load above the a_one store)
   gave the pair the other way round (ECX/EAX, 6 `!r` rows). Dropping the local and pinning the int store with a
   slot at its own place, `y.a_one = 1.0f; int *as = &y.a_src; *as = y.m_f4;`, keeps the load early and gives
   the game's registers (13 -> 8). With the float store through a `float *` slot as well (esc622's form) the
   m_f4 load sinks again (14). Rule: when a local exists only to hoist a load, try the int slot on the store
   that consumes it instead, and keep the float neighbour plain.
2. **Temporaries read through an inline return follow their source order.** The three `FxEnvColour()` CVec4
   temporaries (one lane read from each) were in esc401's y, z, x order; x, y, z (declaration order = the
   game's store order of the temps, x first) took 9 `!s`/`!i` rows off (22 -> 13). All six orders: xyz 13,
   yxz 19, yzx 22, xzy 29, zxy 34, zyx 36. Grid all orders before keeping one.
3. **SIB base/index order follows temporary numbering; a param copy can flip it.** In 0x17EE00's a_items loop
   the game addresses `[edx+ecx+0xc]` (items + offset), ours `[ecx+edx+0xc]`, while the b_items loop matched.
   The permuter's `param_to_local` (`CB3EffectsManager *mgr = fx;` and `f` cast from `mgr`) fixed it (8 -> 7);
   none of `(p + i)->`, a pointer local for the items, `++i` or a texture local did. Not general: the same SIB
   residue in 0xDDCF0 (the inlined CFeTexDict::Alloc address `[edx+ecx+4]`, ours `[ecx+edx+4]`) did not move
   with a `layers` local or a copy of the layer parameter.
4. **Epilogue `pop` placement is not a store lever.** 0x17EE00 and 0x109270 (esc626) are each one `pop edi`
   away (7): the game pops after the f->rng stores in one and before two movaps stores in the other. No form
   moved it: rng stores through fx / mgr / `CRandom *` / int slots / a seed local / a struct copy
   (`g_fxRng = f->rng` drops the immediates: 17), g_fxRng first, a/b order. Treat as esc611's stall class.
5. **CTrailPool::Init 0x36250 is not esc624's bump allocator:** no copy-add, the cursor is a local `used`.
   The game's `add esi,eax` (used += n in place) with `last` in EBX means `last` lives past the add; ours
   rematerialises `lea [esi+g_trailMemory]` at the end. `used += n; g = used;` with ring[3].groups last is 55;
   g after life[0] 68, ring[3].groups mid-run 76, an int slot on ring[3].count 105.
6. Sub-object pointers (esc610/esc612) still pay in front-end set-up: `CVec2 *invSize = &s->invSize` in
   CB3TableComponent::Func_ECB60 0xECB60 (80 -> 72), `CVec2 *sz = &quad->size` in Func_DDCF0 0xDDCF0 (92 -> 84);
   pos/colour pointers were neutral or worse in both.
7. No movement: Func_122500 0x122500 (a `char *` slot puts +0x1352 at the game's place, 12, but +0x1164 before
   the record loop costs the 0.0 XMM home at all five positions, 28), Func_82010 0x82010 (slots on m_634/m_630
   70-71, but the hoisted 0.0/gap XMM homes dominate; arm/ternary/order forms 72-125).

## esc630: behaviour-bug audit of the large gameplay functions; constset --tunables / --cmpimm (2026-11-08)

Audit of the 237 NONMATCHING gameplay functions scored > 80 (build/agent_esc630/pool.tsv; esc619 had done 8-80):
constset (values, --signpairs, new --tunables and --cmpimm), fieldcheck --abs / --args / --codeargs / default
FIELD/IMM at hi confidence, datacheck WRONG rows, deadscan, callset. Three behaviour bugs, all hidden by the
harness's literal/address masking (scores unchanged, no MATCH lost):
- **0x123FD0 (playercarrumble) debris landing threshold**: `0.01f > D->m_17c`, game `comiss` against
  [0x384208] = 0x37800000 = 1/65536 at 0x124787 (constset game_only 1.52588e-05 / ours_only 0.01).
- **0x112E70 Func_112E70 (surfaces) height gap of a plain contact pair**: `> 0.5f`, game `comiss [0x3B1688]` = 2.0
  at 0x112F06 (datacheck WRONG hi + constset --signpairs `recip`: a recip pair can be a real wrong literal, not
  only an `a / K` vs `a * (1/K)` fold).
- **0x1935F0 ScoreUpdate (score) prop-hit chain window**: the literal `2.0f` where the game adds the registered
  tunable g_score3F741C (`addss [0x3F741C]` at 0x193A5B; RegisterScoreFloat "Prop Hit Chain time (Seconds)").
  Same value, but a debug-menu or tuning change would not reach our build. constset skips .data reads by design, so
  this class needed a new mode: `constset.py --tunables` lists game float reads of a .data global whose value ours
  reads as a literal, with the number of code references to the global: refs 1 = read only here (in practice a
  constant: the 0x3EBF70-0x3EBF80 traffic part floats, g_crashSettleFrames), refs > 1 = registered or written
  elsewhere (check those; g_score3F741C has 3: register 0x19105C, unregister 0x1926EC, the read). Tree-wide run: one
  real row.

False-positive classes seen (know them before acting on a row):
- **Dead vector component.** 0x12C860 / 0x131F60 game-only 0.4: the game computes a whole CVec4
  (`pos + vec150 * k`, `.y += (m264 - m164) * 0.4`) and uses only .z; ours computes .z alone. Follow the stored
  value to its last read before calling a missing constant a bug.
- **Guarded / dynamically initialised statics.** Game-only values that are a static's initialiser (0x57FA0 s_box
  {1.5, 1.5, 30, -5}, 0x18A170 pi/10 and 2pi/5, 0x5DFD0 kScale/kOffset). Likewise datacheck WRONG rows on
  "uninitialised data" (0x54F444 g_spriteTuneA, 0x54FC8C, 0x494E70): .bss globals set by an XCU initialiser
  (0x264C40, 0x267EA0) or by another function; the row is alignment, the multiset agrees.
- **Reassociated products.** 0x1A6070: `(r - 0.5f) * 2.0f * p * 0.3f + p` compiles in ours to
  `p * ((r - 0.5) * 0.6 + 1.0)` (ours reads 0.6 and 1.0; the game reads 0.3 with `fadd st0,st0`); 0x1121F0 `x * 2 * 0.5`
  folded to `* 1.0`. Same value up to rounding: a matching lead, not a bug.
- **Biased base pointers / strength-reduced counters.** fieldcheck ABSFIELD 0x13DE10 (game base cfg+8, ours cfg+0x30),
  FIELD rows with one constant delta (0x110AF0 -0xC), IMM `cmp eax, 0xbc` vs `cmp k, 24` (0x1891F0: a byte counter
  from -4 in steps of 0x10), 0x12B390 `cmp ecx, 0xafa` (a halfword counter), `add eax, 0x6a0` vs `0xc0` (0x13DCA0).
- **Register-reused arguments.** fieldcheck --args on 0x33740: `xor edi, edi` / a register kept from the previous
  call are not immediates, so the pairing shifts; the calls agree with the source.
- **Equivalent range tests.** cmpimm 0x1239C0 game `b <= 11 || (b >= 12 && b <= 20) || b == 0x26` vs ours
  `b <= 0x14 || ..`; 0x57040 `>= 8` vs `> 7`. Same set; possibly two inline range helpers in the original.
- **recip/count pairs from a register-kept constant.** 0x1797F0 game keeps 2.0 in XMM6 and reloads 0.5 per test;
  ours the reverse: value counts differ, every use agrees.

## esc631: push/pop placement follows dead inlining tuples that live until after scheduling (2026-11-08)

Report build/reports/esc631.txt (batch docs/research/batches/esc631.md). Probes: build/agent_esc631/probe1-7.cpp
(`harness.py probeN.cpp --dump "?X"`, tail.py / pos.py print the tails and each pop's distance from its register's
last use). 3 MATCH, 0 lost: Func_109270 0x109270 7 -> MATCH, FxInit17EE00 0x17EE00 7 -> MATCH, InitBlurView
0x2EBE0 6 -> MATCH. This settles the esc628 "epilogue pop placement" stall class and esc271's `push esi` row.

1. **Default placement.** A callee-saved pop that is not the last one goes right after the register's last use
   (probe6: 1..40 independent stores after it, frameless and `and esp` frames: always +1); the last pop stays in front of
   `mov esp,ebp` / `ret`. When the last use is a `rep stos` (memset) or the block holds many stores, the list scheduler
   moves the pop down among the stores (probe4: +8..+27).
2. **The scheduler still sees dead instructions left by inlining.** The discarded result of an inlined call is
   deleted only after scheduling, so it takes a slot and adds dependence edges, and the push/pop moves with no extra
   instruction in the output. probe5 (0x109270's tail with four vector types): `W operator=` returning *this by value
   (CVec4's form) or by reference and `W &HW(W &dst, z)` keep `pop edi; pop esi` below the two movaps; a void
   operator=, the implicit copy assignment and `.v = z.v` let them rise above (pop edi 19 rows after its last use vs 8);
   a helper returning the parameter pointer itself (`S *HR(S *s)`, `S &HRef`) or an int constant changes nothing (no new
   tuple: the value already exists). `_mm_store_ps` pins like operator= (D8).
3. **A plain dead store is not such a tuple:** VC deletes it before scheduling (esc584: `f20 = 1; f20 = 0` left
   0x2EBE0 at 6). Only the inliner's leftovers count (also esc582's dead base-constructor store).
4. **Lever.** Where the only difference is a moved push/pop row, add a tuple with an inline that returns its
   destination by reference, `static inline int &AssignI(int &dst, int v) { dst = v; return dst; }`, on one
   statement near the row, or remove one by writing a CVec4 store as `dst.v = src.v`. Grid which statement gets it:
   AssignI on f->rng.a moved 0x17EE00's pop one row but swapped the constant registers (9); on the next statement,
   g_fxRng.a, it matched. Cases: 0x17EE00 (game pops edi after the f->rng stores: AssignI(g_fxRng.a, ..)), 0x2EBE0
   (game pushes esi after the f1c store: AssignF(view->f1c, 0.0f)), 0x109270 (game pops edi before the m_1e0/m_1d0
   movaps: `.v =`). Earlier forms that did not move it (esc628: rng through fx/mgr/CRandom*/int slots/seed local/struct
   copy; esc565: chained zero stores, float view, bool b30, permuter 600 s) changed the stores, not the dead-tuple count.
5. **Store-store order vs address-taken globals (probe7).** Stores through a pointer parameter and stores to a global
   whose address is never taken interleave freely (`mov [esi+x],eax; mov [g],eax; ..`); in the game the f->rng and
   g_fxRng stores keep source order (g_fxRng is address-taken: RandPointInRange(&g_fxRng)). A driver that never takes a
   global's address can reorder its stores against pointer stores.
6. **Candidates.** build/agent_esc631/popscan.py (storescan plumbing over the last harness builds) lists NONMATCHING
   functions with moved callee-saved push/pop rows: the pure ones were 0x2EBE0 and 0x17EE00; mixed rows (fix the other
   rows first, then try the lever): 0x242E0 (25), 0x51FE0 (26), 0xBFCB0 (40), 0x36250 (56), 0x18FFB0 (64).

## esc632: behaviour audit of the small gameplay and offline front-end functions; constset --matches (2026-11-08)

Pool: 404 NONMATCHING functions esc630 did not cover (174 gameplay scored <= 80, 230 frontend/screens, widgets,
flow, render, loadscreen and hud), build/agent_esc632/pool.tsv, plus `constset --tunables --matches` over every MATCH.
Five fixes, all proven from the game bytes (report: docs/research/batches/esc632.md):
- **Literals where the game reads a global that something else writes** (`constset.py --tunables --matches`, new
  `--matches` flag: the harness masks addresses, so a MATCH can hide this). 0x150E80 CTrackAudio::Func_150E80
  multiplied by `0.7f` where the game reads g_audio3EC418 (mulss [0x3EC418] x3); its .data value is 0.7, but
  Func_14A710 overwrites it with g_audio3EC41C = 2.0 (0x14AE03), so the game really scales by 2.0. 0x71000/0x715F0
  (moviegains SetMusicMode) stored `0.455f` where the game reads g_sfxScaleC (0x3EC930, written at 0x153BA5). Both
  stay MATCH after the fix. Check a --tunables row by listing writes to the global (any `mov [abs], reg` outside an
  XCU initialiser): refs > 1 with a write elsewhere is a real bug even when the initial value agrees.
- **A wrong bool in an inlined set-up copy.** 0x73CE0 (C_vt_003ABEBC::Start) expands Setup 0xE2D80 through a TU-local
  copy; Setup stores `+0x5A = 0`, but the game's Start stores 1 there (0x73F7B, `mov byte [0x550c16],1`) and only
  that store, before the Func_E3140 row loop that reads it (row colours). fieldcheck IMM row `1 vs 0` on an
  absolute byte store. A TU-local copy of an inline body can differ from the out-of-line body in the original.
- **An uninitialised local the game initialises.** 0xD4C80 CB3PromptsComponent::Func_D4C80: `mov [ebp-0x10],0xa`
  at entry, then loaded into EAX/EDX/XMM0: e and j start at 10. Ours left them uninitialised although `j < 11` is
  read on a pass that skipped the search loop (fieldcheck IMM `0xa vs 0` on a stack store).
- **Fidelity, not behaviour:** 0xD6D20's icon size is a literal 26.0 (.rdata 0x397540 at 0xD72B5) in the game; only
  the badge reads the kEntryIconW/H statics (constset game-only 26.0).

False-positive classes seen (in addition to esc619/esc630):
- **constset's .rdata window started at 0x380000**; game constants at 0x36B7C0-0x380000 (0x372B18 = 1.15, read by
  0x186E70, 0x49FD0, 0xF1160) showed as ours-only and as --tunables rows. Fixed: RDATA is now the whole section.
- **Floats pooled in the D3D section.** 0x35BF1C = 64.0 (read by 0x787C0 and 8 other front-end functions) lies in
  the writable D3D section; constset still reports ours-only 64.0 for them. Ignore when the game reads [0x35BF1C].
- **Inline-vs-call constants.** 0xD2020 game-only 0.0025/1.0 come from Func_ED090, which the game expands inline.
- **argcheck pairing across switch cases.** 0xB7A30 SetPromptText `4 vs 3`: cases are laid out in another order in
  ours; the jump table (0xB7E28) shows case 1 -> style 4, as in the source.
- **Biased bases again:** fieldcheck ABSSYM 0x1839E0 (ours g_fxHitSlots+0xC = the car pointer field of the same
  0x64B380 array), ABSFIELD 0x8BFF0/0x88CF0 (+0x244 vs +0x248: the game's ESI walks `[esi-8]`, `[esi-4]`, `[esi]`),
  FIELDR 0x1871E0 (`car + 0x590 + i*0x40`).
- **datacheck WRONG/FLOAT rows with matching multisets** (0x1834E0 4/-4, 0x14B3D0, 0xEA220, 0x149510): build-order
  differences; constset reports nothing for them. Trust constset over a datacheck FLOAT row.
- **`push -1` vs `push 0xff`** for an unsigned char parameter (0xDAED0 -> 0xD7610): same low byte; the original
  parameter was probably signed or int. Not a bug.
- **Run harness.py with every harness file of the TU** (src, `.drv.cpp` and all `harness/<tu>.*.cpp`, as progress.py
  does). A hand run with only the driver left CHudSprite::SetPromptText unresolved and moved 0xCA200 from 5 to 36,
  and it overwrote the build dir that the audits read. Re-run progress.py --force on the TU afterwards.

## esc634: behaviour audit of codeargs / callset / deadscan / lo-confidence fieldcheck rows; uninitialised-local scan (2026-11-08)

Report build/reports/esc634.txt (batch docs/research/batches/esc634.md). One behaviour bug, found by a new check:
- **A call the game makes only inside an `if` that ours made unconditionally.** 0x111CD0 Func_111CD0 (surfaces)
  computes the two heat deltas fA/fB only `if (scoreHeat)` (network replay) and passes them to
  CBreakerState::Func_17DD20 0x17DD20, which adds them into the breaker times. The game's call sits inside the second
  `if (scoreHeat)` (0x112111 `je 0x112150` jumps over the pushes and the call at 0x11214b); ours called it on every
  car-car hit with fA/fB uninitialised, i.e. it wrote stack garbage into g_breakerState outside a replay. Fixed (call
  moved into the if): 467 -> 457, no MATCH lost. The harness cannot see this class when the extra call is a paired
  `call` row among many differences; the compiler can.
- **Uninitialised-local scan (new): compile each TU without /GL at /W4 and grep C4700/C4701**
  (build/agent_esc634/warnscan.py: 452 in-scope TUs, ~3 min at 8 jobs, 85 warnings). Most C4701 rows are the
  original's own uninitialised reads, reproduced on purpose: switch without a default (0x29140 startTime, 0x74750
  idA/idB: the game's jump-table default reads `[esp+0x14]` unset), if/else-if chains without an else (0x583B0
  PlaceBarGauge reads `[ebp-4]`), a loop that may run zero times (0x151D30 `active`: the game reloads `[esp+0x10]`
  unset when numLocal is 0), or flows the compiler cannot prove (a `lit` flag guarding `icon`, `haveF` guarding `f`).
  The rows to check first are those where the unset value **reaches a call or a store to memory**: look at whether the
  game guards that call/store, and whether it writes a constant to the slot at entry (esc632's 0xD4C80 `e = j = 10`).
  C4700 rows (definitely unset) were all documented PORT/original cases (0xD61E0 tmp1, CModeCOnline::V25 result,
  vehicle_001 `unused`).

False-positive classes seen (in addition to esc630/esc632):
- **codeargs UNDEF/MISSING**: UNDEF = the harness never defines the callee (our source passes the right function:
  0xEF600 / 0xEBE20 Draw2DTextB, 0xE9DA0 g_2dTextDraw[1] = Draw2DTextShadowA at 0x3A7AE0); MISSING with the callback
  in a register (0xC1BD0 DrawFeCellFitB stored twice from one register in ours).
- **callset**: recursion expanded in ours (0x19F3B0, 0x114910), D3D internals of an inlined D3D API
  (RenderEnvCube's CommonSetViewport/CommonSetPassthroughProgram, InitCubeProbe's XMemAlloc/PixelJar), a callee under
  another name (0x1ADA40 = Mvp_RenderStreamCube_1ADA40), an unbuilt `#if B3_MVP` body (0x10DD20 "symbol not found").
- **deadscan**: TAIL-STORE through a pointer member of a struct copy (0x135350 / 0x84DD0 `preset.entries[i].flags`:
  entries is a CMusicEntry * at +0x4C, the game writes through `[esp+0x54]`), stores read on the next loop iteration
  (0xF29B0 `o.x = nx`), structs whose address is passed (0x3D690 videoMode), member names of a local struct type
  (0x1C1480 SRect2D), a dead computation the game has too (0x120F30 `j`: the game negates it and zeroes .y at
  0x121207-0x121212, then never reads it).
- **lo-confidence fieldcheck IMM/FIELD rows** are almost all row misalignment: the same constant stored elsewhere in
  ours (0x778D0 `g_feFlag_55927D = true`, 0xDA0B0 FLT_MAX push, 0x26050 `m_50 = false`), strength-reduced counters
  (0x32020 `add eax,3` x2 vs `add eax,6`; 0xD8530 `cmp ecx,8` step 3 from 2 vs `k < 2`), equal tables (0x128180's 60
  triangle bytes checked one by one against 0x128265-0x12842f: all equal). 0 bugs in ~20 rows checked.

## esc633: where the esc631 dead-tuple lever reaches, and where it does not (2026-11-08)

Report build/reports/esc633.txt (batch docs/research/batches/esc633.md). Scratch build/agent_esc633/: gen8.py +
cmp8.py (probe 8), mk.py (tryfn --variants file from the current src function plus `OLD ||| NEW` substitutions and
`+ ` prelude lines), genpairs.py (every single and pair of a substitution list), onlyo.py (NONMATCHING functions
whose diff is only `!o` rows plus up to N `!r`, storescan plumbing; build/agent_esc633/onlyo.tsv). New shared header
include/core/assign.h: `AssignRef(dst, v)` (template, v not deduced), the esc631 helper for every TU.

0 MATCH; CB3CarViewComponent::Func_BFCB0 0xBFCB0 40 -> 18 (no MATCH lost in frontend/widgets/carstats.cpp, 14/14).
About 200 variants over 10 functions.

1. **Probe 8: the lever moves ordinary stores, not only pops.** gen8.py `mix`: one block of 10 mixed int/float/byte
   stores and loads through two pointers; Pk puts statement k through `AssignX` (reference-returning). P6 (a byte
   store of 0) moves its `mov [eax+0x85],dl` above `push esi`; P8 and P9 move the int copy store `mov [eax+0x5C],ecx`
   above the `mulss` of the next statement. In both cases the WRAPPED statement's store moves EARLIER: the dead
   tuple is a successor, so the store's height (list-scheduler priority) rises. 7 of 10 positions change nothing.
   `call` (the same stores between two calls) and `glob` (pointer stores mixed with global stores, no slack): no
   position changes anything. So the lever works only where the list scheduler has a real choice inside one block,
   and it pulls the wrapped statement up; to push a store DOWN, wrap the statements that must go before it.
2. **Where it did nothing (all scores unchanged over every single and pair position):**
   - call set-up order (argument pushes vs a register-argument `lea`): 0x109560 `push ecx` vs `lea edx,[ebx+0x10]`
     (13 variants), 0x183BD0 `push 0` vs `add edx,0x30`, 0xC8F10's m_14 store against the SetImage argument
     set-up (15 variants);
   - spill/home stores of locals across a call: 0x10CD10 `mov [esp+0x18],1` (`kind`, 10 variants);
   - constant materialisation and copy set-up: 0xB6ED0 `xor cl,cl` vs the invX store (21 variants; AssignRef on
     inv->y moves the invX store the wrong way, earlier: 7), 0x18440 `mov ecx,0x127` (rep movsd count) vs
     `add esi,0xE390`, 0xF2010 `xor ecx,ecx` vs `push esi` in the loop pre-header (21 variants: the block holds only
     the induction-variable set-up; AssignRef on a register local leaves no tuple);
   - 0x5A640 m_shown store vs `subss` (12 variants; AssignRef(m_shown, t) itself 81: the dead `this+0x30` address
     keeps `this` in a second register).
   These look like post-RA scheduling or code-generation order (esc579's class), which runs after the dead tuples
   are gone. Before gridding positions, check that the moved instruction is a source tuple in a call-free store
   block (or a callee-saved push/pop next to one).
3. **Shrink-wrapped saves are another mechanism.** 0x242E0 (game saves EBP mid-function, ours at entry) and 0x51FE0
   (game's tight push/pop edi around the idiv) are save placement across blocks, not within one; not attempted with
   the lever.
4. **0xBFCB0 (40 -> 18):**
   - AssignRef on the third head store `*(int *)m_b8 = 0xFD462907` keeps `push edi; xor edi,edi; test al,al` below
     the +0xB4..+0xBC stores as in the game (40 -> 22). On m_b4, the +0xBC store or m_active it is worse (30-41):
     the one-statement grid matters.
   - Place's `movaps` colour load: the function-scope `colour` had its address passed to SetImage in the fade arm,
     so in the flash arm the load of the same local may alias the sprite stores and waits behind pos/size. A
     separate `flashColour` in the flash arm loads first like the game (22 -> 18). Fully block-scoped colours or
     SetFadeImage with its own colour move the frame (29, 15 stack-slot rows).
   - Left (18): frame 0x38 vs 0x28 (the game packs both colours into one 16-byte slot, which ours does not do for a
     function-scope + block-scope pair), and the 9.0f orbit distance (game loads it into XMM1 at the turn join,
     before the m_88 store). AssignRef on any one or two of CarViewSetOrbit's four stores: unchanged.
5. **0x122500:** moving `+0x1352 = 1` to just before +0x1160 through AssignRef puts that store in the game's place
   (moved rows 3 -> 2), but the constant load order then flips (11 operand rows, score 12). 11 extra positions on top
   of that: 12-31. The constant order seems tied to which store comes first, not to the dead tuple.

## esc635: tools/warnscan.py (compiler-warning behaviour scan); switch defaults that skip the shared tail (2026-11-08)

Report build/reports/esc635.txt (batch docs/research/batches/esc635.md). esc634's scratch scan promoted to
`tools/warnscan.py` (tests tools/test_warnscan.py): each src TU compiled alone without /GL at /O2 /W4, warnings
attributed to the enclosing `// FUNCTION:`, build/reports/warnscan.tsv; objects in a deleted temp dir under build/.
- **Only NONMATCHING functions need a byte check.** Of the 61 functions with C4700/C4701 rows, 35 are harness MATCHes:
  the game has the same unset read (masked addresses aside, the bytes are equal), so they are the original's own
  bugs. Review the "differs" ones only (26; 6 had been done by esc634).
- **Switch without a default followed by statements that use the case values: check where the game's `ja` goes.**
  0x104E20 Func_104E20 (vehicle_001): the flagB switch sets ca/cc per case and our source stored them (plus m_on and
  m_timer = hold) into the ease record after the switch. The game's out-of-range jump (0x104F94 `ja 0x105071`) lands
  AFTER the five stores (0x105053-0x10506C is the cross-jumped tail of the cases), at the flagA update. So in the
  original the stores are in every case and the default stores nothing; ours wrote uninitialised floats into the
  record. Fixed with `default: goto skipEase;` and a label before the flagA test: 280 -> 242 (the schedule note's
  "tail-merges" diff shrank too). Latent in play (flagB is always `rnd % 5`), but the bytes prove it. When the `ja`
  target is the join itself (0x15D340 `s`, 0x782F0 `v`, 0x828F0 `a`, 0x12D460 `a/b/wide`, 0x1A20F0 loop result,
  0xDA910 `s`, 0xCB040 `text/id`), the unset read is the original's: leave it.
- **C4806 (bool compared with a constant it can never equal) is a type bug, even when the bytes match.**
  CB3SatNavComponent::m_8e4 (+0x8E4) was declared `bool` but is a state byte (0/1/2/3/5/6; other code reads it as
  `signed char`): Func_E1CA0's `m_8e4 == 2` / `== 3` are always false by the language. VC7.1 still emitted
  `cmp al,2` (score 20 before and after), a conforming or newer compiler folds the branches away: a port bug. Now
  `signed char`; 160 frontend TUs rebuilt, no status change.
- **C4288 rows are benign when cl's note says the later declaration is used.** VC7.1 prints
  `definition of 'i' used` / `ignored` lines after a C4288; in a probe (`for (int i..); int i = ext[15] + 7;
  return ext[i];`) and in all 88 in-scope rows the later declaration wins, which is what a conforming compiler picks.
  warnscan keeps a C4288 row only when the used definition is the `for` line.
- Noise counts (454 in-scope TUs): 4201 1200, 4244 588, 4127 202, 4245 98, 4288 88, 4099 85, 4725 84, 4701 79,
  4100 29, 4310 25, 4238 20, 4189 15; the rest single digits. 4702/4706/4805/4800/4018/4309/4533 rows all read and
  benign (unreachable `return` after an all-returning switch, intended assignment in a condition, char holding 0/1).

## esc637: lo/near-confidence fieldcheck FIELD/FIELDR/IMM rows are not a behaviour lead (2026-11-08)

Report build/reports/esc637.txt (batch docs/research/batches/esc637.md). Pool: `fieldcheck.py -v` (build/agent_esc637/fc.tsv),
in scope (no lowprio/online/debug, no hud_001/hud_002), kinds FIELD/FIELDR/IMM: 265 rows in 88 NONMATCHING functions
(hi 88, near 89, lo 88). **0 behaviour bugs**, no source changed. With esc634's ~20 rows, about 200 lo/near rows have now
been read against the game bytes without one real finding: the earlier audits' bugs all came from constant/literal
checks (constset, --tunables, datacheck), IMM rows on absolute or stack STORES (esc632), call-guard and switch-default
checks (warnscan) and type warnings (C4806), never from a lo/near FIELD/FIELDR row. Spend audit time there instead.

Triage aid: build/agent_esc637/dispset.py classifies each row by whether the game's displacement/immediate occurs
ANYWHERE in our function (same access width, non-stack base) and ours anywhere in the game's. 98 of 265 rows were "both
present" (pure row misalignment: the access exists on both sides, the diff paired the wrong rows). The 144 "one side only"
rows were opened in the game (build/agent_esc637/win.py VA OFF prints the game window) and all fell in these classes:
- **Biased loop/base pointers** (most of the rest): the register points into the struct at another member on each side,
  so every displacement shifts by one constant. 0x8BFF0 SBoardEntry (game ECX = cur+1: `[ecx-1]` used, `[ecx]` f1,
  `[ecx+0xF]` count +0x10; ours ECX = cur+3, `[ecx+0xD]`), 0xD19F0 (`[esi-5]`/`[esi-1]` vs `[esi-4]`/`[esi]`), 0x5DFD0
  (game `cmp word [ebx+2],0x5C` with EBX = next = text+1, i.e. text[2], as in the source), 0x1A13F0 (vehicle-stats
  stride 0xB0, game EDI = s+0x98, ours s+0x90), 0x12EBA0 (`an = m+0x90`: 0x1A0/0x1E0 vs 0x110/0x150 = an[4].b/an[5].b),
  0xCE2B0 (+0x5F0..+0x650 vs +0x20..+0x80: constant 0x5D0), 0x123FD0 (+0x40), 0xD2020 (+0x11C vs +0x118: the loop pointer
  sits on the 2nd or 1st float of a 12-byte record), 0x187E40 (`(i + 0x644D) << 4` vs `(i << 4) + 0x644D0`), 0x1A4710.
- **Equivalent loop bounds**: `cmp k,N; jl` vs `cmp k,N-1; jle`/`jg`: 0x1CBC0 (`i <= 0x48` = game `< 0x49`, `<= 99`),
  0xD6D20 (ours tests `v + 1 >= 100` before the increment, game `inc; cmp 0x64; jl`), 0x57040 (`whole < 6` vs `cmp 5; jg`),
  0xE9C50 (esc581's permuter bound `j - 1 < 1`), 0xF31E0 (`cmp 0x40` vs `0x3F`).
- **Strength-reduced counters / merged strides**: 0x2DF00 and 0xB6F90 (game `add esi,8` twice, ours one `add esi,0x10`),
  0xF31E0 (`add edx,0x82; cmp edx,0x1923` vs `cmp eax,0x861`, `cmp edx,0x410` vs `cmp ecx,0x11030`: other IV scale).
- **Register-kept constants**: 0xCE080/0xCE140 (game keeps 1/12 in EAX/EDX and compares `[esi+0x14],eax`; already in
  those functions' notes).
- **Inlined D3D internals**: 0x40B90 (CreateTexture2's internal call 0x352560 args), 0x41480 (device +0x1A14 vs +0x1A04).
- **Same multiset, other order**: 0xEAC60 (frames = rec[0x13], carIdx = rec[0x12] read in another order), 0x176290
  (four corner words +0/+2/+4/+6 summed in the same order), 0x1935F0 (position-change test, same fields).
warnscan `--extra useful --inscope` (89 rows) gave nothing new against esc635's run (only fewer rows: in-scope filter).
The two C4806 rows in physics/corona.cpp SpawnSparksAlongLine 0x181A80 (`b &= ~0xff` on a bool) are benign in behaviour
(b becomes false either way, the next pass returns at `(char)b == 0`), but the type is odd: report to the corona owner,
not changed (esc636's file). trafficmodels 0x1A5E30 `unset` is a deliberate reproduction of the game's unset default.

## esc636: the dead-tuple lever moves a constant's materialisation too; colour slots in 0xBFCB0 (2026-11-08)

Report build/reports/esc636.txt (batch docs/research/batches/esc636.md). 1 new MATCH (0xB5770), 0 lost; esc631's
TU-local AssignF (radialblur, 0x2EBE0) and AssignI (corona, 0x17EE00) are now include/core/assign.h's AssignRef, both
still MATCH (progress.py per TU: 23/28 and 23/54 before and after).
- **AssignRef on a store that consumes a constant moves the constant's load.** C_vt_003AB488::Open 0xB5770 (6): the
  only rows were `xorps xmm1,xmm1` (the 0.0 of FeAddChildInline's pos stores) against Open's `movss xmm2,[320.0]`
  (game: xorps first). `AssignRef(n->pos.y, 0.0f)` in the TU-local FeAddChildInline: MATCH. The same with AssignRef on
  any later 1.0f size/colour store of the node, on the first node only or all three (16 of 22 variants MATCH); AssignRef
  on pos.x, on the parent store or on FeSetPos's stores did not move it. So esc633's "constant materialisation: no
  effect" skip class is too broad: inside one call-free store block, the dead tuple raises the height of the wrapped
  store's chain, and a constant that feeds it (or a later store in the chain) is scheduled earlier. It still did not
  work where the constant sits in a loop pre-header or entry block with no store in it (0xF2010 `xor ecx,ecx`), nor
  for 0xB6ED0's `xor cl,cl` against the invX store (AssignRef on every triple of x/y/m_28/mode/kind/draw/white: 6),
  nor for 0x122500's constant registers (112 variants, natural store order plus AssignRef singles/pairs: best 12).
  Try it from inside the inline helper that makes the stores, not only in the caller's body.
- **0x149DB0 (12): a load-vs-load order in a CVec3f copy is not a store lever.** The game loads x, y, z of the
  listener CVec3f before the movss reload of x; AssignRef on every listener store (singles+pairs), a ref-returning
  CVec3f copy helper, CVec4-from-CVec3f helpers (ref and by value): all 12.
- **0x159E80 (16):** AssignRef on all 11 head stores, singles and pairs: best 16 (no change).
- **0xBFCB0 (18): the colour slot.** Two disjoint-scope colours (`if (m_fade) { CVec4 colour; .. }`, flash arm its
  own) give the game's 0x28 frame and the free movaps (the 4 moved rows go), but the fade colour lands at frame +0x10
  and Place's two CVec2 temporaries at +0x08 (game: temps +0x10, both colours +0x20): 15 `!s` rows, 29. The same for
  the flash colour at function scope (before or after), an extra `{}` block around either arm, `CVec4 colour = ..`
  initialisers. One shared colour (pre-esc633) has the game's slots but the alias wait (22). Copying the shared colour
  into a fresh local for Place (`.v`, `=`, init, `__m128`): 55-61. The SetImage stand-in (fe_setimage.h) has a dead
  `__asm` (CONV_STACK_THIS); removing it does not free the load (22), so LTCG does not see through SetImage for
  capture. Open: what makes the game's temporaries avoid the dead fade-colour slot.

## esc638: where esc636's constant-load lever reaches; storescan --mode constload (2026-11-08)

Report build/reports/esc638.txt (batch docs/research/batches/esc638.md). 0 MATCH, 0 lost; 2 improvements:
InitBlurEffects 0x2EF90 56 -> 45, Func_82010 0x82010 72 -> 64. About 350 variants over 5 functions (scratch
build/agent_esc638/: gen.py = `template <int M>` mask grid over a helper's stores per call site, gen3.py = base
substitutions + singles/pairs, mk.py = esc633's mk.py that skips conflicting pairs; the helper templates fx2.h,
fn2.h, mb.h follow esc636's hb57.h).
- **Lead list.** `tools/storescan.py --mode constload`: moved (`!o`) `xorps xN,xN` / `movss xN,[abs]` rows with a
  store through a base register within 4 rows (CL:, `>` = ours only). 76 rows tree-wide (gameplay + offline front
  end), but few are near misses: of the NONMATCHING functions with <= 40 non-equal rows only ~10 have a moved
  constant at all, and most of those sit in call argument set-up (0xC3E90, 0xD5180, 0x148080, 0x2F650), which the
  lever does not reach (esc633). The front-end helper sites esc612/613/636 left are all large (addchild mode:
  5 rows, scores 169+).
- **Stack and global stores are out of reach.** 0x17D1F0 (CModelFx2::Update, 18): Fx2VertT<M> over the five vertex
  stores of the 4th set's v[0]/v[2] (local stack array), each site alone and both, every mask: 93 variants, all
  18, not one instruction moved. With esc633's probe 8 `glob` (global stores, nothing moved) this says the dead
  tuple needs an address computation of its own: a store through a base register (`[reg+disp]`) has one, a frame
  slot or an absolute address does not. storescan's constload mode therefore counts only such stores.
- **It does not break register ties.** 0xC3620 (4, the free-list ECX/EDX tie it shares with 0xEA640/0xF0910/
  0xB5AE0/0xBF860/0xC5670): FeFreeNodeT<M> over all 7 unlink stores, every one of the 127 subsets: all 4.
- **Wrap every store the constant feeds.** 0x2EF90: the zero (xorps) feeds v1c.x and v1c.y; AssignRef on one of
  them alone did nothing, on both 56 -> 45 (54 single/pair variants over 10 head statements); further AssignRefs on
  top (c0[], +0x3B0, b0c, v28/v30 copies) 45-80. With the pair in, `c0[0] = 0; c0[1] = 0;` stores +0x38 first like
  the game (the chained `c0[0] = c0[1] = 0` +0x3C first; esc370 had found the one-by-one form neutral without it).
  The xorps still follows the c0 stores (game: first after the call). 0x82010: AssignRef on the m_630 and m_634
  head stores 72 -> 64 (66 variants over 11 head stores, 64-115: the lever moves a lot here, mostly for the worse).
- **No effect:** 0xD0890's text-before-font int store pair right after the HudFontTextWidth call (MsgBoxFontTextT
  masks over font/text/invWidth/pos/size/draw + textScale/m_2C, singles and pairs: 28 x 10, the size store 45).

## esc640: the ECX/EDX free-list push tie is VC's local-temp rotation; no source form reaches it (2026-11-08)

Report build/reports/esc640.txt (batch docs/research/batches/esc640.md). Probes build/agent_esc640/: gen.py writes
one /GL case per variant set (vN.py: `(name, signature, body)` rows over a Blk/Heap/List/Node stand-in of the
FeFreeRootSprite tail), builds it with harness.py --dump and prints the push's heap registers (h1 = first
`list->heap` load, fl = the freeList value, h2 = the reload for the final store). scan.py / scan2.py / scan3.py scan
the game .text. 0 MATCH, 0 lost: the class stays a skip class, now with its mechanism.

1. **What a tie site is.** scan.py lists every inlined unlink+push in the game (217 sites, registers per role:
   list, block, prev, prev-arm value, else temp, h1). The else temp and h1 share a register at 215 of 217 sites,
   but at all except 10 the choice is forced: the prev-arm value (`mov V,[block]; mov [prev],V`) sits in a
   callee-saved register (EDI/EBX/EBP/ESI) because ECX or EDX is busy. The 10 sites where the prev-arm value is
   EDX (so ECX and EDX are both free at the push) are exactly the class: 0xB5B43 (0xB5AE0), 0xBFA24 + 0xBFAB4
   (0xBF860), 0xC36C9 (0xC3620), 0xC59F4 (0xC5670), 0xD9AA4 (0xD9860), 0xE9C20 (0xE99A0), 0xEA8E8 (0xEA640),
   0xF0C7C (0xF0910), 0xF1F69 (0xF1DB0). Every MATCH site is a forced site, so no MATCH shows how a tie resolves.
   scan2.py: no game site has the else arm laid out first (0 of 217); the original's polarity is `if (prev)`.
2. **Mechanism (probe v9, v15).** VC7.1 gives block-local scratch temps (defined and dead in one basic block:
   the else arm's `block->next`, the heap loads) registers in rotation, in block order; values live across blocks
   (the freeList value, `prev`) are allocated separately and do not advance it. In our build the else arm's temp
   (ECX) is the last local before the join, so h1 takes EDX, the freeList value ECX (global) and h2 ECX again. One
   extra local temp in the else arm (`g = block->prev`, X1) or at the join (X4) gives exactly the game's h1=ECX /
   h2=EDX; two extra temps (X2) flip back. The game behaves as if one more local had been allocated after the
   else arm, or as if the else arm were allocated before the prev arm while still laid out after it.
3. **Layout and allocation order move together.** `if (!prev) {else} else {prev}`, every goto arrangement
   (U..U6) and every negated spelling (`== 0`, `0 ==`, `!(p != 0)`, inline NoPrev/HasPrev; N1-N9) that gives the
   game's registers also lays the else arm out first (`jne`), which the game never does; every form with the
   prev arm first gives ours. VC allocates in final block order.
4. **Source-invariant (about 110 variants, all 32 instructions, all h1=EDX).** Statement order inside the arms,
   the zero store's place (in the arm, at the join, after the push), the first `if` after the second, locals for
   next/prev/heap/freeList (also one variable reused for every role, G1-G4), copies, `Blk *n = ..` in the else
   arm, conditions (`!!p`, bool locals, `&& list`, inline predicates), type puns (`int`, `void *` list, `(char *)
   list + 4`), inline/forceinline accessors returning values or references (Nx, Hp, Fl, Used, Get), unlink and
   push as free helpers by pointer/reference (`Blk *&head`, `Heap *&h`) or as List/Heap members, AssignRef and
   value-returning dead helpers on every statement (v4 grid: 29 masks), other dead-value helpers (v8), `volatile`
   on each load and store (v16), and context (loop before, zero in a register, list callee-saved because of a
   later call; K1-K5). None moved h1.

Rule: do not spend time on a function whose remaining rows are the 4 ECX/EDX rows of this push (h1/h2 swapped
after an else arm `mov ecx,[eax]; mov [esi+4],ecx`). Source-level levers cannot change the tie: it follows the
rotation of block-local temps, and every form that flips it also changes the instructions or the block layout.
If a new lever is ever found, probe it first in build/agent_esc640/gen.py (variant A reproduces ours in 1 s).

## esc642: which values advance VC7.1's scratch-register rotation (2026-11-08)

Report build/reports/esc642.txt (batch docs/research/batches/esc642.md). 0 MATCH, 0 lost. Probes in
build/agent_esc642/: gen2.py builds one /GL case from a module of `(name, body)` rows and prints each variant's
instructions on one line; p1-p4 and p10 are straight-line rotation probes after a call (all of EAX/ECX/EDX free),
p5-p13 model CVehicle::Func_11FE90 0x11FE90; summ.py prints the replay-block registers per variant.
rscan.py ranks NONMATCHING functions by `!r` rows that swap only EAX/ECX/EDX (from the last harness builds, no
compile; `pre=` = the non-register rows before the first one).

1. **The rotation (refines esc640).** After a call, single-use temps take EAX, ECX, EDX, EAX, ... in order (p2 T0,
   p3 U0). Calls do not reset it (p2 T5: one temp before a second call shifts every temp after it by one register;
   T6: two temps shift by two). Named locals count the same as unnamed temps when they are single-use (p3 U1 = U0).
   A load-chain's links each count (p4 W6 `mov eax,[esi]; mov ecx,[eax+0xc]`: B starts EDX; W7 three links: EAX).
2. **What does not advance it.** (a) A value with two or more uses (a CSE'd load, a local read twice, `t; t+1`):
   it takes the current rotation register and the pointer stays (p4 W0/W4/W8, p2 TA: the next single-use temp
   gets the same register again). (b) A load used only by `test`+`jcc` (`mov cl,[eax+0x30]; test cl,cl`, any
   spelling: `p[k]`, `!= 0`, `!!`, inline predicate, bool or char local: p10 F1-FB; p3 U5). (c) Precoloured values:
   call arguments in fixed registers, `this` in ECX, call results (p2 T8/TB, p4 W5). (d) Values that cross
   blocks (esc640). A busy rotation register is skipped.
3. **Use.** For a pure EAX/ECX/EDX rotation diff, count the single-use temps from the last point where both
   sides agree; when the instruction streams before the first `!r` row are identical, the difference is in the
   CLASS of one earlier value (single-use vs multi-use/cross-block/test-only), not in a missing instruction, and
   source forms rarely change a class without changing an instruction. A `!<`/`!>` row before the first `!r` row
   (rscan.py `pre=`) is the "missing temp" case: fix that instruction first (0xC0080: the game recomputes
   `&widget->m_phys[slot][1]` from the stack args, ours reuses `ebp+4`; the rotation rows follow from it).
4. **0x11FE90 (10, unchanged).** The probe (p7 A0) reproduces our registers exactly and A6 (no mid section) the
   game's. Counting with rule 2, ours has four advancing temps before the replay block (+0x06 m_racer, +0x2B
   m_racer, +0x46 vtable, +0x63 m_racer), which puts the multi-use replay `m_racer` in ECX; the game's EAX needs
   the +0x63 load to be non-advancing. G1rctop (a `racer` local read before the 0x215 tests: a cross-block value)
   gives the game's replay registers but hoists the load (real TU: 15). 30 instruction-identical forms of the mid
   and head (helpers, goto, ok flag, a reused `other`, ternary, char/int flag, else-arm null, `char **` slot,
   `rc` locals in the arm) all keep ours. 0x1A55D0 (pos-first add, an origin local: 25-29) and 0x169D70 were
   looked at, not solved.

Rule: in a pure EAX/ECX/EDX rotation diff, count single-use temps (rule 2) from the last common point. If the
streams before the first `!r` are equal, the cause is a value's class, and in 0x11FE90 no instruction-identical
form changed it: treat such ties like esc640's and skip them unless a probe in build/agent_esc642/gen2.py finds
a form first (copy p7.py: one probe run tests ~10 forms in 15 s, against ~20 s per variant in the real TU).

## esc643: an address the game computes BEFORE a call from a reloaded pointer param = the param is memory (2026-11-08)

Report build/reports/esc643.txt (batch docs/research/batches/esc643.md). 1 MATCH (0xC0080), 0 lost. Tool
tools/regswap.py (tests tools/test_regswap.py), promoted from esc642's rscan.py; probes in build/agent_esc643/
(gen3.py: one /GL probe of many variants with a chosen calling convention and escaped addresses; q2.py models
0xC0080; mkrep.py: variants.py blocks from search/replace pairs on the src function).

1. **Forward substitution stops at a call when an operand is memory.** VC forward-substitutes a single-use
   address expression such as `&widget->m_phys[slot][1]` (an inline argument) into its use after a call when
   every operand is a register-allocatable param or local. If the pointer param's address escapes (probe q2.py
   A2esc/A5escw/A6escw0: `g_esc = &w`), or the param is `volatile`, the call could change it, so the expression is
   evaluated BEFORE the call: the param is reloaded from its stack slot at that point, the other operands stay in
   registers, and the result lives in a callee-saved register across the call (`mov eax,[esp+N]; lea ebp,[...]`
   then `call`). A `W *const &` reference helper (A7ref) or a `W **pw = &w` local (A9addr) is optimised back to
   the register form; a `W *volatile` local copy (A8vol) adds a store.
2. **Signature in a diff:** game rows `mov reg,[esp+param]` + `lea`/arithmetic on it just before a call, the
   value then stored after the call, where ours computes the same expression after the call (or keeps an older
   pointer and adds a constant: 0xC0080's `add ebp,4`). Lever: the pointer param as
   `T *MATCH_VOLATILE p` (top-level cv does not change MSVC's mangled name here: `?RegisterVehicleValues@@YGXPAV
   CB3CarViewComponent@@H@Z` in the map either way, so header declarations and callers stay as they are).
   RegisterVehicleValues 0xC0080: 23 -> MATCH (carstats 14/18 -> 15/18). The esc254-hk3_30 forms (row pointer,
   direct, per-call locals, named pointers, CONV_STACK, non-forced/member/reference RegisterFloat helpers) were all
   23-95, so it IS the only matching form found (volatile policy, RULES.md).
3. **regswap.py classes** (no compile, ~1 min): `temp` (a missing/extra row before the first scratch swap with no
   register-masked twin), `moved` (the same instruction elsewhere in another register: 0x89A20, a scheduling tie),
   `pure` (esc642 rule 3), `other`. Of 98 rows scoring <= 40 (2026-11-08): 29 temp, 27 pure, 6 moved, 36 other.
   Most `temp` rows are not this lever: 0x29DF0 (level copies), 0x163440 (base in EDI), 0x1CBE00 (in-place shl),
   0x24400 (unrolled first-iteration load), 0x16A3E0 (reloads after an asm block), 0x12D460 (EAX->EDI homing) are
   documented ties with many forms tried.
4. **Harness gotcha:** the symbol of a `// FUNCTION:` target is taken from the signature line up to its LAST `(`.
   A trailing comment with parentheses on that line (`// MATCH_VOLATILE: ... (esc643)`) makes the target
   "symbol not found"; keep parentheses out of comments on the definition line.

## esc645: VC propagates `x == K` into the then-block; test through a `const int &` to keep x live (2026-11-08)

Report build/reports/esc645.txt (batch docs/research/batches/esc645.md). 0 MATCH, 0 lost; 0xC24E0 47 -> 9.
Probes: build/agent_esc645/*.py are esc643's mkrep.py specs (`python build/agent_esc643/mkrep.py <tu> <va> spec`);
eqscan.py lists NONMATCHING functions whose aligned row is game `cmp reg,K` vs ours `cmp [mem],K`.

1. **Equality propagation.** After `int st = *sp; if (st == 1) { ... COL(st) ... COL(st + 1) ... }` VC7.1
   knows st == 1 inside the block and folds the indexing to constants (`lea esi,[ebx+0x80]`, and the compare
   becomes `cmp dword ptr [ecx],1` because st is no longer needed in a register). The game keeps st in ESI and
   computes `(st+7)*16 + this` at run time, so its source did not let the compare feed that propagation.
   CB3ConnectionAnimationComponent::Slot0 0xC24E0 (build/agent_esc645/c24e0.py), the blend loop:
   - `st == 1`, `1 == st`, `*sp == 1`, `!(st != 1)`, `(unsigned)st == 1u`, `(__int64)st == 1`, a bool local, a
     ternary, an inline `OneK()` constant, a BY-VALUE predicate `IsLerpState(int)`: all 47 (folded);
   - `st - 1 == 0` / `!(st - 1)` / `!(st ^ 1)`: 20 (no fold, but `lea edi,[esi-1]; test edi,edi`);
   - `(short)st == 1`: 16 (no fold, but `cmp si,1`); range forms (`st > 0 && st < 2`) 187;
   - **`static __forceinline bool IsLerpState(const int &s) { return s == 1; }` called as `IsLerpState(*sp)`**:
     9, the game's `mov esi,[ecx]; cmp esi,1; jne` with the unfolded `lea edi,[esi+8]; add esi,7; shl..`.
   The compare reads the state through the reference (a separate load the optimiser merges with st's only
   after the propagation point), so nothing is known about st in the block. Use it where the game compares a
   register with a constant and then indexes or does arithmetic with that same register, while ours folds the
   constant in (signature: ours `cmp dword ptr [m],K` or no register for x at all, plus constant `lea`s where
   the game has `shl`/`add` on x).
2. **Not found elsewhere yet.** eqscan.py over all NONMATCHING (2026-11-08) gives 5 aligned `cmp reg,K` /
   `cmp [m],K` rows, all in big functions with other causes (0x12FA40, 0xEF600 x2, 0x1674B0, 0x5DFD0,
   0x303D0); the 0xC24E0 row itself was misaligned (`!<` load + `!i` cmp), so a wider scan should pair a
   game-only `mov reg,[m]` followed by `cmp reg,K` with ours `cmp [m],K`.
3. **Other regswap `temp` rows checked, no lever** (scores from tryfn, 2026-11-08): 0x36250 55 (the `last`
   in EBX / `used += n` in place; groups-store and g-store orders 74-78), 0x1C0430 44 (corner operand order
   no effect), 0x25CC0 40 (`*last != kind`: reversed operands, prev/k locals, by-value/by-ref SetChanged
   helpers, a `const int &k`: all 40), 0x159750 73 (loop base bias +0x998 vs +0x994), 0x1959A0 47 (dead
   `[esp+0x1c] = 0` store), 0xD0860 27 (convention), 0x4BFC0 25 (slidePos store schedule). **Drift:**
   0x18C510 (vehiclemodel Slot1) was 15 by its note, now 65: ours builds an `and esp,-16; sub esp,8` frame the
   game's plain function lacks (calls Func_18C940/Func_18D790 in src; game 0x18E2F0 FindFreeRoadNode is
   mode ALIGNED); an alignment lead, not a temp. (Solved by esc646 below.)

## esc646: drift sweep; a direct call of an aligned function turns its caller into a NEED callee (2026-11-08)

Fresh build/scoreall.py + `tools/driftnotes.py --min 5`: 3 live rows (2 STALE in esc644's open TUs).

- **0x18C510 CB3PlayerCar::Slot1, 15 -> 65: real drift, fixed (65 -> 15).** `tools/scorebisect.py 1525ce76
  vehicle/vehiclemodel:0x18c510` (trail 844ddfea=15 6e154435=65 fce55f54=15 67eef61c=65 ... 67025494=15
  70765ef6=65): first bad **70765ef6 (esc500)**, which compiled the real Func_18C940 0x18C940 in harness builds.
  Not esc598's ZeroModelDir helper: the inline store, a `.v = _mm_setzero_ps()` store and no store at all all
  scored 65 (tryfn --variants). Mechanism, proven in a scratch copy (build/agent_esc646/vm.cpp, /D switches):
  0x18C940 calls Func_18E3E0 0x18E3E0 directly, an `and esp,-16` function with CVec4 locals (W16), so 0x18C940
  becomes NEED; the aligned Slot4 0x18C820 (its other caller) pads for it, and then Slot1 also realigns for
  it (`push ebp; mov ebp,esp; and esp,-16; sub esp,8`). Dropping the 0x18E3E0 calls gave Slot1 15 at once.
  Fix: the two calls go through `static __forceinline void PlaceAtFreeNode(self)` (an `inline` wrapper does the
  same): NEED is judged before inlining (esc97), so the wrapper hides the W callee. Slot1 65 -> 15, 0x18C940
  107 -> 60, the other 32 targets unchanged (TU 27/34). Whole-program link: `ebxhunt sub --ltcgfull ai/ai_016
  ai/C_vt_003B1204 vehicle/vehiclemodel` with HEAD's vs the new vehiclemodel: TargetSpeedA/B (esc598's
  concern), IsRacerIdFree, Slot1/Slot4, 0x18C940, Update 0x171A10 all `same`; a full ltcgfull run (with other
  agents' uncommitted work in the tree) 3080/4250, 0 functions MATCH -> differs against the 2026-11-07 20:07
  snapshot (3023), vehiclemodel 24/34 as before. In the sublinks Slot1 was not aligned even before: the drift
  was harness-only, but the wrapper is neutral in the final link.
  Rule: when a game-plain function grows an `and esp` frame after a callee's real body is compiled, look for
  the callee calling an aligned (`and esp`) function directly while another caller of that callee is aligned;
  wrap the direct call in a forceinline helper. The reverse of esc97's FE_SET_PROMPT_DIRECT (written-out call
  to GAIN a pad).
- **0x12CEF0 (physics_002), "40" -> 111: false alarm.** scorebisect a433ad38 (esc545) = 111 = HEAD; the 40 is
  EdgeAnchor's `(probe: 26 -> 40)` inside the same note, which driftnotes read as an event of this function.
- **0x1994D0 Credit (score), 428 -> 436: trade-off kept.** scorebisect c2b766b8: first bad d57dcf60 (esc583),
  which pinned Credit to its declared thiscall (the game's convention at its one call site 0x198F0A) for
  0x198E60 22 -> 14. The 428 was measured under LTCG's custom convention, so 436 is the faithful number (note
  updated). Like esc367's bests measured against stand-ins later made faithful.
- scores.tsv vs scores_1102pm.tsv (no notes needed): 0xAA4D0 186 -> 327 (C_vt_003ABE74, low priority; that file
  got esc602's IntToWStr/AddHint whole-program-link wrappers, which count for more), 0xCF2E0 243 -> 286 (esc472 behaviour
  fix), 0x113890 68 -> 74 (esc348 documented trade), 0x48C00 +15, 0x117870 +9 (not chased).
- Lead list, aligned-prologue mismatches in NONMATCHING targets (build/agent_esc646/alignextra.py over the
  last harness builds): ours-aligned 0x81140 (`and esp,-8`, score 91, the R7b provider rule) and 0x5DFD0;
  game-aligned 0x76110, 0x769F0, 0x44170, 0x118E60, 0x123000, 0x18CBC0 (+3 low priority).

## esc649: an aligned frame in a not-AE function = the provider rule plus a dead CVec4 (2026-11-10)

esc646's lead list of aligned-prologue mismatches (docs/research/batches/esc649.md). Terms as in esc187 and
alignscan: AE = every game caller calls the function with an aligned stack; W = a function with a 16-byte stack
object; NEED = a callee that realigns (`and esp,-16`) or calls a realign16 leaf directly; provider = a function
that aligns its own frame so its callees need not (R7b).

1. **A game `push ebp; mov ebp,esp; and esp,-16; push ecx` (or `sub esp,8`) frame with no 16-byte stack object,
   in a function that is NOT AE (its game callers call it misaligned, alignscan `m`), is the provider rule plus
   a dead CVec4.** VC7.1 makes such a function a provider once it has at least 4 W direct callees, and the dead
   CVec4 of an inlined helper (here FeFaderOpen7's) then sits in the 16-aligned frame. In the harness, give the
   stand-ins of the game's W/NEED direct callees ALIGN_NEED (a dead double / W body) until they reach 4: in
   0x769F0 (screens_010, harness `screens_010.activate.cpp`) the SetText, Refresh and Setup stand-ins gave no
   frame, the 4th (Func_D4700) gave exactly the game's prologue: 183 -> 148, TU 16/18 MATCH unchanged
   (ForceCompletion 119 unchanged). Harness-only: no source wrapper, so the whole-program link is untouched.
2. **The same frame in an AE function is still open.** 0x76110 (score 36): the game callees BA100/D3AF0/C8F10/
   C4170 are NEED16 (direct calls of the realign16 leaves 0x1C19A0/0xFA780/0xF8590/0x5AA60) and B9C30/C4170 are
   W16. Making Update NEED16 (a direct call of a realign16 leaf), then Update + FeTitleSetStyle W16 (4 W16
   direct callees with Start/C4170) gave no realignment: ours keeps `push ecx`. Not esc646's mechanism either:
   our 0x76110 is AE (both src callers align for it). Reverted.
3. **Ours aligned where the game is not: our link needs EVERY direct caller aligned (esc375 re-confirmed).**
   0x81140 (score 91): without Play's ALIGN_NEED, Show 0x81090 is AE (`push ecx`) and calls 0x81320, Slot0 calls
   it misaligned (args=4), and our 0x81320 realigns. Calling Slot0 through a real vtable dispatch
   (`CScreen *volatile vs`) instead of the devirtualised call changed nothing. The game has 0x81320 AE while
   Slot0 calls it misaligned (alignscan m,m): unexplained. Reverted.

Not attempted: 0x5DFD0 (game ebp8 = AE + W; our 4 callers realign16 and align at the call like the game, ours
still `and esp,-8`; the body is far off), 0x1C0790 (esc190's class: the recursive DrawUiItem is not NEED in ours),
0x18CBC0 / 0x44170 / 0x118E60 / 0x123000 (body differences dominate).

## esc651: address-taken callbacks lose the NEED pad; a dead CVec4 doesn't realign an aligned-entry function (2026-11-11)

Batch doc: research/batches/esc651.md. No MATCH change (3412).

1. **An address-taken cdecl function (only a code reference) loses the pad for a recursive NEED callee. With no
   address taken it keeps the pad.** UpdateUiList 0x1C0790's only game reference is Init's `mov [esi+0x3C],0x1C0790`
   (byte search of the XBE: one hit), and the game pads it (`push ecx`) for DrawUiItem 0x1C07F0 (recursive, SUiItem
   CVec2 locals, an ebp8 frame with no `and` in both builds).
   - In ours, with Init's store removed and CallA (ALIGN_PROVIDER) as the only, direct, caller, UpdateUiList pads, so
     DrawUiItem is NEED there (against esc190's reading); LTCG then gives UpdateUiList a custom convention
     (view=ESI, one stack argument), score 35.
   - Any address take removes the pad: Init's store, the driver's data pin, or ALIGN_TAKE alone.
   - The game's definition order and dropping the driver's direct DrawUiItem call changed nothing (12).
   - CONV_ALIGN_NEED in an address-taken function always gives `and esp,-8`, even when ALIGN_TAKE is its only
     reference, so a dead double is no aligned-entry test for callbacks (confirms esc7's side finding t6).
   - Open: why the game's address-taken copy keeps the pad.
2. **A dead CVec4 in an aligned-entry (AE) function does not reproduce the game's `and esp,-16`; it switches
   alignment mode off.** 0x76110 in the game: `push ebp; mov ebp,esp; and esp,-16; sub esp,8`, then esi/edi pushed
   late (after the first jne), so every call sits at esp = 0 mod 16; both game callers call it aligned.
   - With CONV_ALIGN16_OBJ in the fader block (the 0x769F0 form), ours drops its `push ecx` pad and gets no realign
     (45); the same with a 5th W stand-in, ALIGN_NEED in the CVec4 stand-ins, or a misaligned third direct caller.
   - Without the dead CVec4, a misaligned third caller left ours AE: one aligned caller is enough to make it AE.
   - So esc649's recipe (provider count plus a dead CVec4) works only in a function that is not AE (0x769F0). In an
     AE function the 16-byte realign has another cause, still unknown (also 0x96520's `and esp,-8`).

## esc653: a "body differences dominate" draft rewritten in the game's shape (0x18CBC0 676 -> 182) (2026-11-11)

Batch doc: research/batches/esc653.md. No MATCH change (vehiclemodel 27/34, tree 3412). Func_18CBC0 (world-stream
copy with a local bump arena) was skipped as body-dominated since esc513; its differences had 6 separate causes:

1. **`and esp,-16` with no aligned local = the CMatrix copies go through CVec4::operator=.** `d->row[k] = s->row[k]`
   (by-value operator=, a dead 16-byte temporary each) gives the game's frame; the struct copy / CMatrix::operator=
   (`.v` copies) does not. With the frame right, EBP is no longer free and most stack slots line up (676 -> 652).
2. **A local copy of a global pointer kept in a spill slot (`mov ecx,[esp+0x18]; movsx ecx,[ecx+0x54]`) where ours
   re-reads the global = the global is escaped in the game.** Unescaped, VC rematerialises `idx` from 0x7397B4.
   Likewise a global re-read after a leaf call (`mov eax,[0x3FA644]` after TryAcquire) where ours keeps one copy in
   EBX: escape it (harness/vehicle/vehiclemodel.p289.cpp; 280 -> 199 for g_localOwnerId alone).
3. **One bump-allocator helper, two select shapes: `jbe; xor eax,eax; test; mov [res],eax` where the arena's
   `result` member stays live (a Release call follows on the failure path) and `cmp end,new; sbb; not; and` where
   that store is dead = `if (cur > end) { result = 0; return 0; } result = p; return p;`.** `if (cur > end) p = 0;
   result = p;` branches everywhere, `result = cur > end ? 0 : p` gives sbb everywhere (440 vs 426 / 525).
4. **Duplicated exit tails (one owner-guard copy per late return, some partly cross-jumped) = an inlined
   Release-like guard per `return`, not one `goto done` label.** Exits that share the success tail in the game
   (`je` to it) are `goto out` before the final guard; the others get their own copy (426 -> 199). A destructor
   calling the out-of-line Release was never inlined in the harness (530).
5. **A store per field through the full pointer chain (`mov edi,[esi+0x18]; mov edi,[edi+edx*4]; mov edi,[edi+eax*4]`
   before each of the three stores) = each field written as `self->lists[j][i][k].f = ..`**, not through an entry
   pointer `e` (317 from 426 with the type fixed to `SStreamRun ***`).
6. A redundant flag store per Alloc (ours) missing in the game = the flag is set once in the Init helper.
   `unsigned short`/`unsigned char` locals for counts the game spills as word/byte (`mov [esp+0x20],cx`,
   `mov [esp+0x13],dl`).
Also: the draft skipped both Release calls when the counts-table allocation failed (the game calls it twice there).

## esc654: reading a struct layout off a member-wise copy; loop unrolling of small arrays (0x118E60 2003 -> 40) (2026-11-11)

Batch doc: research/batches/esc654.md. 0x118E60 was a `memcpy(dst, src, 0xF88)` MVP draft; the game's body is the
copy assignment of a 0x1040-byte struct (this=ESI, o=EDI, returns this), now `CCarSimState::operator=`
(include/vehicle/carstate.h). The copy itself gives the layout:

1. **The copy is the layout.** One `movaps` pair per CMatrix row / CVec4, one `mov` per dword or byte scalar,
   `call` for a member with an out-of-line operator= (CCarStateBlock 0x119A10, this=EAX o=ECX), and a counted loop
   (`mov ebx,N; jmp L; lea ebx,[ebx]; L: ..; dec ebx; jne L`, src-dst difference in EDX) for each array member.
   The draft also copied too little (0xF88 of 0x1034 bytes: the part target and mode/flag bytes at +0x1000..+0x1033
   were never saved or restored; behaviour fix).
2. **Which arrays are loops and which are unrolled tells the source form.** VC 7.1 unrolls a constant `for (i < 2)`
   of a 6-dword struct copy (and the implicit operator= does too), but the game keeps a two-trip loop with its counter
   spilled (`mov [esp+0xc],2 .. dec ebx; mov [esp+0xc],ebx; jne`): `int i = 0; do { a[i] = o.a[i]; } while (++i < 2);`
   gives the loop, the spill and the `and esp,-16` frame. A 12-trip `for` stays a loop either way. The implicit
   (compiler-generated) operator= turns every array member into a loop, scalar arrays included (`mov ecx,0x12`
   dword loop): a run of unrolled moves in the game is separate members, or an explicit per-element body (182 vs
   1558 in the harness).
3. **A stand-in lever can be undone by the real callee.** 0x119C00's esc562 MATCH needed an always-true `&& this`
   after its flag test while 0x118E60 was a clobber-all stand-in; with the real copy as the callee that form swaps
   the loop's SIB base/index again (score 1) and the plain test matches. Re-test such levers when a stand-in
   becomes real.
Left (40): in the two-trip loops ours addresses field 1 through the src-dst difference and anchors the pointers at
+4 / +0xC, the game uses field 0 and +0 / +8 (12 forms tried, see the function's note).

## esc656: same-typed parameters swapped between header and definition are invisible to the harness (2026-11-14)

The MVP's sun and its rays were blood red. `SetupFlareA` 0x32DC0 takes the sun's colour (EAX, scaled by 128 into
g_flareSunA 0x4D9220 / g_flareSunB 0x4D9300) and its direction (EDI, transformed by the view matrix). esc230 had
reordered the header declaration to `(p, a, height, size)` to give the four CEnvironment callers their slot order;
the definition in render_006.cpp kept `(a, p, height, size)`. Both are `const CVec4 *`, so:

1. **Nothing fails.** The mangled name is the same (`?SetupFlareA@@YAXPBUCVec4@@0MM@Z`); compile, harness link,
   ltcgfull and mvplink all succeed.
2. **No harness score moves.** The callers' stand-in (environment.drv.cpp) and render_006's driver follow the
   header; under LTCG the registers follow each parameter's *use*, not its position, so the conv line was
   `regs[eax edi]` with either order, the callers MATCHed and SetupFlareA scored 20 before and after the fix.
3. **Only the linked game is wrong.** The body scaled the direction by 128 as the colour: g_flareSunA =
   (-19.25, 102.4, 109.2) in the MVP against (128, 127.0, 120.5) in the original (xemurun `--peek` at race+20 s;
   FlushFlareC packs `(unsigned)x & 0xFF`, so -19.25 became red 0xED). After swapping the definition's parameter
   names the MVP's values equal the original's bit for bit.

Lever / check: `python tools/paramswap.py` (text scan, ~3 s) lists every src definition whose parameter names occur
at another same-typed position in another prototype of the function. It found three more header rows (MakeUVRect
0x4D990, TexProjection 0x1C8870, Func_E5570 0xE5570), harmless because their only src callers sit next to the
definition; the headers now carry the definitions' names. Field names had the same swap and fed the confusion:
`CEnvEntry` +0 is the sun's direction (BlendEnvSun 0x189C40) and `CEnvironment` +0x70 its colour, now `m_sunDir` /
`m_sunColour`. Details: batches/esc656.md.

## esc657: a pointer local read twice, a double local, one result variable (2026-11-14)

Batch docs/research/batches/esc657.md. 4 MATCH (0x11FE90, 0x11A490, 0x117240, 0x175930), 0 lost. Variant specs in
build/agent_esc657/ (run with build/agent_esc643/mkrep.py: one variants.py run of ~8 search/replace forms).

1. **A pointer local with two uses is the class change esc642 could not find (0x11FE90, 10 -> MATCH).** The game's
   replay block takes m_racer in EAX; ours took ECX because the mid `m_racer` load (+0x63, feeding m_2440)
   advanced the EAX/ECX/EDX rotation. `rc = (char *)m_racer, *(char **)(rc + 0x2440) && (*(char **)(rc +
   0x2440))[0x1550]` emits the same instructions (the second m_2440 read is CSE'd), but rc now has two uses, so
   its load is non-advancing (esc642 rule 2a). The same test with the MEMBER read twice (`m_racer->.. &&
   m_racer->..`) stayed 10, as did an `other` local and the 30 forms of esc642. Natural source:
   `if (racer->m_other && racer->m_other->m_1550)` on a local.
2. **The same form decides load-then-lea against load-then-add (0x11A490, 10 -> MATCH).** Game:
   `mov eax,[ebx+0x204]; lea edi,[eax+0x30]` before the m_217 load; ours `mov edi,[ebx+0x204]` after it, then
   `add edi,0x30`. With `p = &m_matrix->row[3]` the load is coalesced with p and sinks to its first use. With
   `const CMatrix *m = m_matrix;` and `&m->row[3]` written at both calls, m is a two-use scratch temp, the
   CSE'd address gets its own callee-saved register by lea, and both are computed at m's statement. (An inline
   helper taking the matrix or the `row` pointer matches too; one taking `const CVec4 &p` / `*p` does not.)
3. **A `double` local is x87 at its own statement (0x117240 PackQuat, 6 -> MATCH).** Game tail:
   `mulss xmm2,[K]; fld az; mulss xmm2,[511]; fmul [K]; cvttss2si; ..; fimul [2k]; call __ftol2` with K =
   0x3B1A4C read by both multiplies (one pooled literal). A float `t = azimuth * 0.63661975f` is forwarded into
   its single use, after the 2k store (`fild; fld az; fmul; fmulp`, 23); an opaque g_k float is computed in
   place but as `fld K; fmul az` (6). `double t = azimuth * 0.63661975f; j = (int)((float)t * (k * 2));`
   gives the game's code: the double is evaluated in x87 where it is declared (`fld az; fmul K`), and the
   float cast keeps `fimul` (a double product converts the int with fild + fmulp, 7).
4. **One result variable across the if/else join is allocated before a parameter (0x175930, 7 -> MATCH).** Game:
   f in XMM4, `dot - f` in XMM3; ours the reverse with `return (dot - f) / (..); .. return 0.5f;`. Written as
   `float r; if (..) { r = dot - f; r = r / (len - f * 2.0f); } else r = 0.5f; return r;` the join-crossing r
   takes XMM3 first. An early `return 0.5f` (42), num/len locals, `f *= 2`, a const ref to f: all 7.
   The same idea found no form for 0x1792F0's t/t2/t3 homes (9; ~30 forms in its note).

Not solved: 0x11A8F0 (6), the `mov ecx,eax` copy before the +0x1440 store. The value is a float (0x117F90 and
the 0x123xxx functions use +0x1390/+0x1430/+0x1440 as floats) that the game copies through an integer register;
float-typed copies give movss (19-45), a 4-byte struct copy the same 6 as int.

## esc658: forward substitution of a call result; diamond results take EDI; one-block orders (2026-11-14)

Diagnosis only (no MATCH; full report docs/research/batches/esc658.md).

1. Forward substitution of a single-use call result moves a constant store above the call. `dp = F(); kind = 1;
   if (!(0 > dp)) kind = 2;` is compiled as `kind = 1; if (!(0 > F()))`: the store sits in the call's argument set-up
   (`mov ecx,..; lea eax,..; mov [kind],1; call`), where the game has `call; xorps; comiss; mov [kind],1; ja`.
   Statement order, commas, helper inlines, aggregate fields and dead second uses do not stop it; an address-exposed dp
   does (and proves the cause) but costs a slot and a store. Evidence: 0x10CD10, tools/dlldis.py of the CONV_EXPOSE(dp)
   build (`comiss xmm1,xmm0; movss [esp+0x18],xmm0; mov [esp+0x1c],1; ja; mov [esp+0x1c],2`).
2. A diamond result outranks a function-long pointer for the last callee-saved register. The `?:` / if-else / switch /
   goto forms of the same assignment give the select shape after the call, but the result then takes EDI in BOTH arms and
   the record pointer is spilled function-wide (0x10CD10 8 -> 150). When a ternary scores far worse than the straight
   form, look at the register homes before concluding the shape is wrong.
3. A commutative order inside one block that survives every statement order is not a source-order problem: check with
   tools/dlldis.py where the block starts (the switch default's `ja` target) before trying more orders (0x40CF0: 23 forms,
   one block, the m.row[0] load always first).
4. Strength reduction joins two same-step accesses into one walker family (one walker + a difference register) only when
   the walked base is a pointer VARIABLE; with the base written as an expression each access keeps its own addressing
   mode (0x197040: `[ebx*4+racers]`, 67). The game's folded difference `(racers - 0x4D8) - p` therefore needs both a
   family and a transparent base, which no form tried gives.

## esc659: a register-pair "free function" that is really a member (2026-11-14)

Full report: docs/research/batches/esc659.md.

1. A two-register "free function" whose game call sites load the FIRST declared argument before the SECOND is a
   member function of the second argument's object. R9: arguments are evaluated right to left and `this` last. As
   `__fastcall F(pos, set)` every caller emits `mov edx,set; mov ecx,pos`; as `set->Find(pos)` it emits
   `mov ecx,pos; mov edx,set`. The register pair alone (ECX, EDX) looks like __fastcall and hides it. Evidence:
   0x1CA270 (CListenerSet::Find), call sites 0x148295 (in 0x1481A0) and 0x1485E5 (in 0x148520) 6 -> MATCH; the sites at
   0x1CD935 / 0x1CDA5C load the set early and `lea ecx` late in both forms (the pos temp is built in between), which
   is why esc565 read the orders as mixed. Apply R9b to the plain-register sites only: a site whose argument is a
   stack temp built before the call says nothing about the order.
2. Check the member reading with an UNPINNED build of the callee's real body. Written as a member, 0x1CA270 gets
   pos=ECX, this=EDX from LTCG with no PIN and no __fastcall (harness conv line SAME); as a free function LTCG
   gives EAX/ECX, which is why it had been pinned. A callee that needs a PIN_FUNC + explicit __fastcall to reach the
   game's registers is a lead that its declaration (owner class, parameter order) is wrong.
3. Stand-in for such a leaf: use the real body. A small stand-in member (`x = pos[0]; y = pos[1]; n = m_count`)
   gets pos=EAX, this=ECX under LTCG (the callers then score 2 and 70); a copy of the game's leaf body in the
   stand-in gets the game's registers and clobber set by itself (harness/audio/audio_014.standins.cpp).
4. A pinned __fastcall free function hides the mismatch in the harness but not in the whole-program link: 0x1486D0,
   0x1CD8D0 and 0x1CD9F0 were harness MATCHes that differed in ltcgfull until the callee became a member (+5 there
   for +2 in the harness).
5. (negative) Store order of float constants follows the source; which constant is preloaded into the second XMM
   register at a block top does not, and no placement, alias, dead duplicate or phi form of the assignment moved it
   (0x149510, 17 forms).
6. Keeping the COMDAT: Find is defined `inline` out of class in src/cg1/audio/audioengine.cpp; other TUs link to the
   copy that TU emits for its own two callers. If those callers ever stop calling it, move the definition into the
   class in include/cg1/audioengine.h.

## esc660: an aggregate copy is an unforwarded load (`cmp [mem], reg`); memcpy vs struct-assignment set-up order (2026-11-14)

Full report: docs/research/batches/esc660.md.

1. **A 4-byte aggregate copy is a load the compiler does not forward (0x18510, 1 -> MATCH; 0x25CC0, 40 -> 35).**
   For `a != b` with both operands in memory VC loads the LEFT operand and compares it with the right one in
   memory, and a scalar local (`unsigned ts = b;`) is forwarded into the compare, so `m != ts` and `ts != m`
   give `mov r,[m]; cmp r,[b]` and `mov r,[b]; cmp r,[m]`. The game's `mov r,[b]; cmp [m],r` (right operand
   loaded, left in memory) needs `b` as a real temporary. A struct copy does that:
   `struct SStampView { unsigned value; }; SStampView ts = *(const SStampView *)&b; if (m != ts.value)`; so does
   `memcpy(&ts, &b, 4)` into a scalar local. This replaces esc559's "only where the loaded value is used again
   later": the value need not be reused, it only has to come from an aggregate copy (a small struct returned
   or passed by value in the original). The lever does not move EAX/ECX/EDX rotation ties (0x1EDB0, 0x26C20) and
   turns a 3-register `lea` sum into `add` (0x2AEA0).
2. **memcpy and struct assignment set up `rep movs` in different orders (0x18440, 6 -> MATCH).** Struct
   assignment: source (`lea esi`), count (`mov ecx`), destination (`mov edi`). memcpy: count, source,
   destination (right-to-left arguments). When a block copy's `mov ecx,N` sits before the source address
   (`mov esi,[spill]; mov ecx,0x127; add esi,0xe390`), write it as memcpy; if the source base is a spilled value,
   take the source pointer in a local before the spill point (`const T *src = &obj->member;` at the top), which
   puts the reload ahead of the count as its own step.
3. Negative: an inline's parameter order does not decide the order of the strength-reduced IV increments at a
   loop's bottom (0x17450: six FillCarSlot parameter orders, all the same code).

## esc661: argument-order scans over pinned callees and the whole-program link; COMDAT callees keep EDI (2026-11-15)

Full report: docs/research/batches/esc661.md. Verdicts of `tools/argorder.py --pinned`: MEMBER-CANDIDATE (every plain
game site loads the first-declared argument first: esc659's member case), SWAP-CANDIDATE (R9 swap), ROLE-SWAP
(crossed registers the conv line calls SAME), MIXED (scheduling), CONV, NO-OURS, AGREE, NO-PLAIN. 116 pinned or
explicit-convention callees with two GPR argument registers: MEMBER-CANDIDATE 1 (a false positive from an ebp-based
stack temp, now set aside), ROLE-SWAP 1, MIXED 16; over all 1021 callees ROLE-SWAP 7, SWAP-CANDIDATE 10.

1. esc659's class is rare because a pin keeps the DECLARED convention: only a pinned `__fastcall` can hide a
   two-register order. Search for the order mismatch itself, over every callee, and over the whole-program link:
   `argorder.py --pinned --all-callees` (harness builds) and `argorder.py --ltcgfull` (the sites file lists
   exactly the "MATCH in the harness, differs in the full link" call sites; it reproduces all five esc659
   functions on the pre-esc659 image).
2. Both orders fixed and the caller still differs by one register home across the call (game keeps a pointer in
   EDI and copies it back after the call, ours leaves it in ECX because the callee never writes ECX) = the callee
   is a COMDAT: `extern inline __declspec(noinline)` on its definition (esc514). 0xCD780 FeVec4Equal, 0xCF510
   28 -> MATCH. The hand-asm body does not stop LTCG from seeing which registers it leaves alone.
3. R9 swaps of a MATCHing callee are safe when LTCG chooses the registers by the body: FeVec4Equal (b, a),
   DrawFeIconAnchored (xf, icon, ..) and UpdateEngineDsp (settings, player) all kept their registers and their
   own scores; only the callers' set-up order moved. (A pinned / __fastcall callee would have moved registers
   instead: that is the esc659 member case.)
4. ROLE-SWAP: a commutative stand-in body (`g = (int)this + (int)other`, `(int)picks + stage + ..`) lets LTCG give
   the two arguments each other's registers; the register set is right, so standinaudit --conv and the harness
   conv line say SAME. `argorder.py` flags it from the instruction kinds at the paired sites. Fixing the stub is
   not automatically a gain (PickEventCar: 122 -> 126), so score it.
5. A harness-MATCH callee with crossed or missing argument registers in ltcgfull (argorder --ltcgfull ROLE-SWAP
   on a real body) is a convention loss, not a declaration error: check a 2-object sublink first
   (`ebxhunt.py sub --ltcgfull <caller TU> <callee TU> --va ..`); if that has the game's registers, run
   `ebxhunt.py hunt --ltcgfull --all-objs --with <caller TU> <va>` and wrap the WRAP edge it prints (esc568).
   BindMgrObj 0x1069C0: 17 links, culprit playercarrumble's aligned Func_11BE50; the CrashPartsCall wrapper fixes
   the 3-object sublink but not the full link (at least one more culprit; open).

## esc662: cmpform.py; register-register compares are 64-bit compares, not aggregate copies (2026-11-15)

Batch docs/research/batches/esc662.md. 0 MATCH, 0x18B250 254 -> 208, 0x2AF10 108 -> 107 (volatile removed), 0 lost.
`tools/cmpform.py` population: esc660's lever 1 has almost no rows left (1 strict gameplay row, a spill).

1. **`mov r1,[a]; mov r2,[b]; cmp r1,r2; jne; mov r1,[a+4]; cmp r1,[b+4]` over two adjacent ints is `__int64 !=`
   (esc523's rule), and the copy that follows is an `__int64` assignment, not esc660's aggregate copy.** Signs:
   both lo halves loaded (ours with two int compares: `cmp [m],reg` / `cmp reg,[m]`), the hi half compared
   against memory or a second register, the store reusing the lo register and reloading hi (the lo store may
   alias). `tools/cmpform.py --loose` lists these as class RR. Cases: 0x2AF10 (header id and racer ids, shapes now
   the game's), 0x18B250 (esc523). Do not put the right-hand id in a local when the game indexes it
   (`[eax*8+abs]`): a local changes the induction variables (0x2AF10: 146-155 against 107).
2. **A loop bound the game re-reads through the object (`mov ebp,[edi+0x560]; cmp edx,[ebp+0x260]`) while an
   invariant is hoisted: write the bound through the object (`i < ((T *)e->lock)->count`), not through a pointer
   local, and leave the hoisting to the compiler** (0x18B250, 254 -> 208; an explicit local: 257 / 307).
3. **esc660's aggregate copy is forwarded when the address is a link-time constant** (an unrolled loop over a
   global array: 0x24400, 11 forms at the same score) and did nothing for a loop bound read in a rotated loop's
   entry test (0xED140, 9 forms). It needs a pointer-based operand, as in 0x18510 and 0x25CC0.
4. A function-wide zero register the game does not have, with exactly the game's zero stores (0x2AF10), is not
   esc50's count: removing any one store removes it, and another loop form has none. It follows the loop's
   register demand (numLocal pushed out of EDX into a callee-saved register). Open.
5. Block copies: a third `rep movsd` set-up order exists, source, destination, count (`lea esi; lea edi; mov
   ecx,N`, 0x126C87 in 0x126520), besides esc660's two. Source form unknown.

## esc663: argument evaluation order as a declaration lead; wraps change a shared callee's other callees (2026-11-15)

Full report (hunt logs included): docs/research/batches/esc663.md. 0 MATCH, 0x167150 70 -> 27, 0x1935F0 725 -> 721.

1. A callee's declared parameter ORDER shows in the caller as the order its argument expressions are evaluated
   (right to left), not only as the register set-up order esc661 scanned for. When a caller computes a late
   parameter's expression before an early one's (0x167150: `active ? 0 : 2` before the type flag, the float load
   between them), re-declare the callee with the parameters in reverse evaluation order: stack parameters keep
   their relative order (they are pushed right to left), register parameters can go anywhere because LTCG picks
   registers by the body. CFlowTimer::Start (i174, i180, i170, f168, mode): body still MATCH, caller 70 -> 27.
   argorder.py's SWAP-CANDIDATE on a one-site callee is this case when the two registers' set-up instructions are
   interleaved with a computation.
2. A flag argument written in the argument list is an int (`xor r,r; setne rl; push r`); through a bool local it is
   `setne rl; movzx r2,rl; push r2`. Read which one the game has before choosing (0x167150).
3. A stand-in that must hold a pointer in EAX: do not use `/` to pin it (idiv's EDX clobber sends the parameter to
   the stack: CSfxPlayer::Func_140480, 274 -> 309). Subtraction with the wanted parameter on the left pins EAX
   (CBoostBar::Update `(int)racer - (int)this`, 725 -> 721).
4. Wrapping every aligned caller of a shared callee takes the callee itself out of the aligned context, and the
   callee's OTHER callees change with it: 0x123000 with both callers wrapped (playercarrumble's Func_11BE50, esc661,
   and traffic_001's PoolCarUpdate 0x120F30) gives BindMgrObj 0x1069C0 and CarMgrFind 0x111340 their registers in
   the whole-program link and takes DetachPart 0x125A50's match (+2 / -1; the traffic_001 wrap was reverted). Before
   keeping a wrap, sublink every harness-MATCH callee of the functions below the wrapped edge (`xbedis.py`'s calls
   of the callee, then `ebxhunt.py sub .. --va <each>`), not only the loser being hunted.
5. ebxhunt's printed WRAP edge is the topmost aligned function of the path; when a lower function of the path aligns
   as well (BoardApply under BoardShow, FormatArgs 0x641C0's hunt) the edge that matters leaves the lowest one.
   Check with `sub --aligned`. FormatArgs: wrapping BoardApply's FormatTime call fixes the 2-object sublink but not
   the full link (another of FormatTime's 8 call sites carries the context).
6. `static __forceinline` wrappers expand under `#pragma inline_depth(0)` (traffic_001's PoolCarUpdate).

## esc664: reading an unnamed by-value temporary twice; the test-then-copy tail (2026-11-15)

Full report: docs/research/batches/esc664.md (0 MATCH of 8; all rules negative or partial; evidence 0x156D50 unless
noted).

1. **A `const T &` bound to a by-value result is not the unnamed temporary.** `const CMatrix &t = q.ToMatrix();`
   gives the temporary a named lifetime and another slot (8 -> 64, ten `!s` rows). To read the unnamed temporary
   more than once without moving it, bind it to the reference parameter of a `static __forceinline` helper:
   `CopyRows(view, cam->view.ToMatrix())`. The slots stay where `view = cam->view.ToMatrix()` puts them.
2. **Loads through a pointer to the temporary are not CSE'd with the copy.** With
   `const CMatrix *t = &cam->view.ToMatrix();` an element-wise copy into `view` followed by `t->row[3]` reloads
   row 3 (25-28): the stores into `view` may alias `*t`. Through the forceinline reference parameter of rule 1 the
   compiler knows both objects and the row 3 load is shared.
3. **Of two loads ahead of the first store, the two-use row 3 load came out first in every form (13), whatever
   the source order.** The game has `movaps xmm0,[eax]; movaps xmm1,[eax+0x30]` (L0 L3 S0); ours L3 L0 S0, or
   L0 S0 L3 with r3 read after the row 0 store. A 16-byte aggregate copy (esc660's unforwarded load) and CVec4
   locals take stack slots instead (109-135). Source form of L0 L3 S0: open.
4. **`mov rA,[m]; test rA,rA; je; mov rB,rA` (pointer tested in a scratch register, then copied to its
   callee-saved home) occurs at exactly two sites in all decompiled game functions: 0x151CDB and 0x151E77.**
   0x151990, the same ReleaseVoice tail in the same TU, loads EDI directly in the game as ours does, so the copy is
   not the signature of an inline helper or a tail form (24 forms, identical code). What the two share and
   0x151990 lacks: a 0/1 `active` flag reset at the top of every iteration. Open.
5. **A pointer variable declared before a loop and assigned inside it is a real variable** (0x151D30: `CVoice
   **slot;` 115-153). The game's `lea r,[esi+0x878]` in the loop is the CSE of the two call arguments.

## esc666: a flag re-test that reuses the loop's load; a value moved out of its variable; struct locals above the temporaries (2026-11-15)

Full report: docs/research/batches/esc666.md (+2 MATCH: 0x19C2D0, 0x40310; 0x450E0 49 -> 17).

1. (0x19C2D0) A re-test of a memory flag after a loop reuses the byte the loop loaded only when the loop is the
   test's sole predecessor. Game: `mov al,[esi+0x4B]; test bl,al; jne pending` in the loop, `test bl,al; je next`
   after it, and the outer `lane != 3` jumps straight to the next car. Written `if (!pending && lane == 3) { loop }`
   followed by one joined `if (pending) {..}`, the joined test has three predecessors and tests memory again (29).
   Written `if (!pending) { if (lane != 3) goto next; loop; if (!pending) goto next; }` it MATCHes. Do not put the
   byte in a local (62). Sign: a `test reg,reg` after a loop on a value last loaded inside it, next to a branch that
   skips the following block without re-testing.
2. (0x40310) `movaps xmmB,xmmA` followed at once by a fresh load into xmmA is a value computed into one variable
   and then moved out of it as an __m128 (`c = a * k; h.v = c.v; c = b * s; c = Vec4Add(c, h);`). A fresh
   `CVec4 h = a * k` goes straight to its own register (no copy), and `CVec4 h = c` is the four-integer union copy
   through memory.
3. (0x450E0) Stack-slot order of 16-byte locals: named CVec4 locals take the lowest slots in declaration order,
   then compiler temporaries (by-value arguments, call results); a struct local (CSkidPoint, 0x20) sits ABOVE the
   temporaries. So two "locals" that are adjacent, in member order, above a call's result slot are one struct local,
   and a slot that holds an argument copy, then a difference, then a cross product is one named scratch local
   written three times. 26 stack-slot rows -> 0. A named local for the call result moves the result read off the
   returned pointer (55); a reference bound to the result does not move its slot (47).
4. (0x19B1E0, negative) VC merges two arms whose tails are identical instruction for instruction (14 instructions
   including a call), and also tails that differ only in which register holds which operand. The game has two
   identical 14-instruction tails unmerged at 0x19B33F / 0x19B3AE, so identical final code is not enough to
   conclude identical source. Helper inlines around either arm do not prevent the merge.
5. (tooling) variants.py keeps each variant's full harness output in build/variants/<tu with __>/N_<name>.out.
6. 0x243A41 is atoi (`jmp 0x2439E9` = atol); symbols.csv renamed.

## esc665: the reset tail vs the select; where to cut an aligned context; survey, don't bisect (2026-11-15)

Full report with the sublink table: docs/research/batches/esc665.md. ltcgfull 3118 -> 3121 (BindMgrObj 0x1069C0,
CarMgrFind 0x111340 back; 0x125A50 kept; 0x5F4A0 the esc593 link-order flipper lost).

1. A tail `return (k != n) ? k : 0` / `if (k == n) return 0; return k;` compiles to a branch-free select
   (`sete al; dec al; and eax,esi`). When the game has `cmp; jne L; xor eax,eax; <epilogue> .. L: mov eax,esi;
   <epilogue>` (two epilogues, a branch), the source resets the variable: `if (k == n) k = 0; return k;`. The select
   changes the callee-saved homes of the whole body and can cost a register param its direct arrival (PickOffset
   0x1A6680: this EDI direct only with the reset form; 168 -> 131, caller 0x1A09F0 33 -> 19). Look at the tail form
   before the declaration order in a rotation diagnosis, and re-test old "tried" levers after the rest of the body
   has moved (esc152/esc258/esc411 judged the reset form by `this`' register alone).
2. The caller's `mov ecx,eax` after a call (whole register) against our `mov cl,al` = the callee returns int and the
   caller's local is int, even when only a byte is stored (0x1A0A7F).
3. Where to cut an aligned context (refines esc663 rule 4): when wrapping the callers of a function X gives a loser
   its registers but frees another callee of X (DetachPart), leave X's callers direct and cut BELOW X, on every path
   from X to the loser. List the loser's direct call sites (`xbedis.py --callers`) and wrap the ones under X: here
   CarMgrFind's sites 0x1231F1 (in 0x123000) and 0x125A7B (in DetachPart); 0x125AFF (Func_125AC0, not under X) left
   direct. One site alone is not enough.
4. An ebxhunt bisect names ONE culprit object; a second object with the same effect stays hidden until the first is
   fixed. For a hub with few callers, survey instead: 2-object sublinks of its own object + each caller object
   (FormatArgs: screens_030 and C_vt_003AB500), then one whole-program sublink with all fixes.
5. A plain (unaligned, frameless) function passes its callers' aligned context on: AddTime 0xE3AF0 and DetachPart
   are not aligned themselves, yet their direct calls carried it. The wrap can sit in the plain function.
6. Whole-program sublinks are cheap: `ebxhunt.sub` over every snapshot object with `--cc` scratch replacements
   answers "does the full link agree" for conventions in ~2.5 min (worth a `sub --ltcgfull --all-objs` flag). Its
   convention verdict is evidence only: FormatArgs had the game's registers in the sublink but still differs in the
   full link.
7. Before acting on a "stand-in role swap" lead, read the built stand-in (`tools/dlldis.py <tu> <name>`): EitherMet's
   was already right.

## esc667: an address-taken local frees its slot at the end of its scope; a destination overwritten by a nested sum that reads it (2026-11-15)

Full report: docs/research/batches/esc667.md (+2 MATCH: 0x55C90, 0x141D0; ltcgfull 3121 -> 3123).

1. (0x55C90) An address-taken local gives its stack slot to later temporaries only when its SCOPE has ended. The
   game reused the title pivot's slot ([esp+0x38], passed by address to SetPromptText) for every later CVec2
   operator result and for the pip origin; with one function-scope `CVec2 p` used for both, p keeps a slot of its
   own for the whole function and the temporaries pack elsewhere (30 stack-slot rows). Form: `{ float maxWidth;
   CVec2 p; ..; spr->SetPromptText(.., &p, .., maxWidth); }` and later, inside the if block,
   `CVec2 org = o + icon->base;` -> MATCH. Signs: stack-slot rows only; a named local whose address is passed to a
   call shares its slot with operator temporaries after that call. The declaration order of function-scope locals
   changes nothing (4 orders), and the new local must be declared WITH its initialiser (`CVec2 org; org = ..;`
   leaves 9). Negative: the same lever on 0x56570 did nothing.
2. (0x141D0) `movaps xmmB,xmmA; movaps xmmA,xmmC; addps xmmA,xmmB; addps xmmA,xmmD` = the destination is assigned
   the product and then overwritten by ONE nested by-value sum that reads it:
   `line.a = X; line.a = Vec4Sum(Vec4Sum(cursor, line.a), ya);`. The inner sum's result temporary takes the
   destination's register while the destination's old value is still an operand. Not esc666's rule 2: explicit
   move-out forms and the same sum split into two statements compile to the plain `movaps; addps; addps`.
3. (0x4EF50, fact) VC 7.1 folds `x + 0.0f` away but keeps `x * 0.0f` (xorps + mulss).
4. (0x17D1F0, negative) Two member-wise position copies written as statements run one after the other through one
   XMM register; the same copies inside __forceinline helpers with reference parameters interleave through two
   registers (the game's shape). A chained assignment stores right to left (`a = b = c = 0.0f` stores c, b, a).
5. Leads for rule 1 (src notes "stack slots only"): ai_014 0x16FCD0, corona 0x1824C0, render_016 0x42BC0,
   render_006 0x367C0. Other src callers that call `atol` for 0x243A41
   (0x1B900E, 0x1B92F4, 0x1B9356, 0x219CFE.., 0x21B9EE, 0x224353..) should call atoi (harness-neutral).

## esc668: the scope rule on inlined reference arguments; function-scope loop locals; swapped arguments shown as slot rows (2026-11-15)

Full report: docs/research/batches/esc668.md (+2 MATCH: 0x42BC0, 0xECE60; ltcgfull 3123 -> 3124, 0 lost).

1. (confirms esc667 rule 1) The scope rule holds for CVec4 and for reference-bound arguments of INLINED callees.
   In 0x42BC0 DrawGlowPool the local is the argument of the inlined TransformPoint(m, p); its address lives only
   in a hoisted pointer slot. `CVec4 t; { CVec4 p; p = *(CVec4 *)s; t = TransformPoint(m, p); }` moved all 70
   slot rows (98 -> 4). In 0x1C4320 DrawFeIcon (36 -> 11) and 0xED280 DrawFeIconBox (96 -> 53) the locals are
   CVec2 arguments of an out-of-line SetImage. The block holds only the locals whose address the call takes,
   plus the call; the result variable is declared before the block. A block around locals that are never
   address-taken changes nothing (0x53ED0 size, 0x1824C0 e/f: identical code), as esc47 says.
2. (0x1824C0 FxSpawnGlass 92 -> 82) The opposite direction also exists. A loop-body local that the game keeps in
   a slot of its own, below locals that are dead by the loop, is declared at FUNCTION scope. The sign: ours
   shares the loop local's slot with an earlier dead local, and the operator temporaries that the game puts in
   that dead local's slot get a new one.
3. (0x1824C0 82 -> 51) A "second local" that is stored into the first one's slot and then passed by address is
   the same variable written back (`v = Vec4Add(Vec4Add(hv, rest * rf2), v)`). Check where the game stores a
   "new" value before inventing a name for it.
4. (0xECE60, behaviour bug) Two crossed `lea reg,[esp+k]` rows at ONE call site, with every store into the two
   objects agreeing, are swapped arguments, not stack packing. Decode which object each slot holds from the
   stores (correcting for the pushes in front), then compare with the callee's parameter order at its other call
   sites. Here `SetupPanelEx(&sz, &zero, &head, ..)` became `(&head, &zero, &sz)`: the panel had used the line
   size as its position.
5. (0x42BC0 4 -> MATCH) Before a by-value-returning member call on `g->a->b`, the game emits
   `mov ecx,[g]; mov eax,[ecx+k]; lea edx,[ret slot]; push edx`; ours mirrors ECX/EDX. The fix is a local for
   the middle pointer (`CViewTarget *tg = g_currentView->m_target; m = tg->m_placement.ToMatrix();`). A local
   for g (63) or for &g->a->b (6) is not it.
6. (tool) tools/slotscan.py lists NONMATCHING functions whose diff is at least 80% stack-slot rows (+ operand
   rows), with game/ours frame sizes and the named CVec2/CVec4/CMatrix locals passed by address
   -> build/reports/slotscan.tsv; ~1 min, no compile. Untried leads: 0x4E450 (187), 0x120F30 (89), 0x114270
   (38), 0x113960 (311), 0x1B1370 (190), 0x19FFA0 (239); 0x367C0 needs the blocks inside the DrawTrailRing
   template body.
7. (final-link lead) 0x42BC0 matches in its harness but not in ltcgfull: linkctx kind 2 (link-only escapes) on
   g_2dBoundTexture, g_currentView and g_glowViewBlock. Try an escblame relink.

## esc669: stack slots that follow identifiers (locals of inlined __asm helpers); a pointed-at value is its own local (2026-11-15)

Full report: docs/research/batches/esc669.md (+2 MATCH: 0x152800, 0x114270; ltcgfull 3124 -> 3126, 0 lost).

1. (0x114270 InitCrashSlot 38 -> MATCH) The stack slots of locals bound to the reference parameters of an
   INLINED __asm helper (SlotMin/SlotMax: `const CVec4 *pa = &a; __asm mov esi, pa ..`) follow the locals'
   IDENTIFIERS, not their declaration order, statement order or scopes. With one body and one declaration
   order, the names scored: xlo..zhi 6, pa..pf 12, qa..qf 12, g..l 18, v1..v6 12. The names
   `zb, maxx, minx, za, maxy, miny` MATCH, in both declaration orders. Renaming any other identifier, in the
   function (cx, minX, slot, lo) or in the helper (pa, r), changes nothing.
   - The order is not alphabetical and not a fixed order per name (g sorts before k and i in the set g..l,
     after them in g,i,k,n,p,s). A name hash in the compiler's symbol table is a plausible cause, not tested.
     So the order is found by search, not computed. With colliding names (xlo..zhi) the declaration order
     also takes part, which is why sv72_06's 24 orders moved the score without reaching 0.
   - It is not the general case. Plain address-taken 16-byte locals in a /GL function keep declaration order
     whatever their names (probe build/agent_esc669/hash/exp3.py, aligned and unaligned frames). Renaming the
     locals of 0x2C140 (aligned frame, no __asm helper) changes nothing. That the asm helper is the trigger is
     inferred: the same body with a non-asm helper was not tested.
   - Signs: stack-slot rows only; locals passed to a hand-asm inline; the score moves with declaration order,
     but not monotonically; the frame size is equal.
   - How: put the function alone in a one-function harness case (2-3 s per build instead of the TU's 25 s),
     then search names x declaration orders (build/agent_esc669/hash/search.py: 4 workers, ~250 builds here).
     Write a comment at the declaration saying the names are load-bearing.
   - Leads: math_001 0x1B1370 (190), 0x1B1780, 0x1B24A0 (LerpDirect; there the reference arguments are
     seg->from / seg->to, not locals); audio_014 0x146FA0 (ClampF / MinSS temporaries); callers of
     collisionhull.h's hand-asm Vec4Min / Vec4Max. Grep `__asm` in include/ and cross with slotscan.tsv.
2. (0x152800 SDspFilterSlot::Create 67 -> 20) A value that a parameter record points at (`p.data = &value`) is
   its own local when the game keeps it away from the record (here below the inline-asm temporaries, the record
   above them). A draft struct `{ int value; SDspParam p; }` keeps the two adjacent and moves everything between
   them: 48 stack-slot rows. The scope rule does NOT apply: a block around the locals made it worse (78 / 85).
   Then `p.data` before `p.mode` and `desc[2]` last: 20 -> 4.
3. (0x152800 4 -> MATCH) "score N; instructions agree but addresses map inconsistently", with
   `new X <- orig A and B` lines, means stand-ins with identical bodies were folded by ICF in the harness DLL.
   Give each one a distinct sink global (foldaudit's recipe).
4. (negative, 0x120F30) When the game shares a slot between a local passed by address and a later block local
   of the SAME block chain (pb and v), the packing is by lifetime and no `{ }` form reproduces it. Declaring
   everything up front in the game's slot order makes it worse (89 -> 98-104).
5. (check before work) A note's "best score" can be stale: 0x114270's note said 9 while the tree scored 38,
   because the recorded forms were no longer in the file. Re-apply the note's forms before new work
   (driftnotes.py lists these).

(esc670 answers rule 1's open question: the inlined __asm helper is the trigger; see the next section.)

## esc670: what triggers identifier-ordered stack slots; the names are solved, not searched (tools/namesearch.py) (2026-11-15)

Full report: docs/research/batches/esc670.md (0 MATCH; 21 leads all insensitive; tools/namesearch.py).

1. (corrects esc669 rule 1) What makes stack slots follow identifiers. The probe (build/agent_esc670/probe.py)
   is a function with six 16-byte locals, each loaded from in[k] and handed in pairs to a helper H. The listing
   gives each local's slot.

   | helper form | slot order of the six locals |
   |---|---|
   | inline, __asm, reference params, pointer locals (esc669's shape) | BY NAME |
   | inline, __asm reading the reference params directly | BY NAME |
   | __forceinline, same | BY NAME |
   | inline, __asm, POINTER params, called as H(&x, &y) | BY NAME |
   | the asm helper with __declspec(noinline) | declaration order |
   | inline C helper, an opaque call gets &a, &b | fixed (1 0 3 2 5 4), names irrelevant |
   | inline C helper storing &a, &b into volatile pointer locals | fixed (1 0 3 2 5 4), names irrelevant |
   | no helper: __asm in the function reads the locals | fixed (1 0 3 2 5 4), names irrelevant |
   | plain g_fp(&local), no asm | declaration order |
   | the same + an unrelated __asm block in the function | declaration order |
   | the same + an unrelated INLINED __asm helper | declaration order |
   | inline __asm helper with by-value params | locals stay in registers |

   - The trigger: the local's ADDRESS is an argument (reference or pointer) of a function that contains __asm
     and is inlined into this one. asm alone, inlining alone, or address-taking alone does not do it.
   - A local that C code ALSO takes the address of leaves the class. With one extra `g_fp1(&first)`, the
     first local sits at the lowest slot whatever its name, and the other five stay name-ordered.
   - The order: all 30 ordered pairs of a..f give one total order, a < f < b < {c, d} < e, the same as the
     six together. c and d TIE, and a tie is broken by REVERSE declaration order. So for one count of locals
     there is a key per name. The key depends on the count: sixteen single-letter names give other ties, and
     b sorts below a. Not identified: a hash of the name modulo something that grows with the count fits the
     data, simple models did not (data: build/agent_esc670/r2_pairs.log, r3.log).
   - Scope in the tree: 21 leads tried, 0 sensitive. Callers of TransformPoint / TransformDirection / Lerp /
     Vec4Min / Vec4Max mostly pass one or two such locals of different lifetimes, and their slot rows have
     other causes. Run the tool (1 minute) before spending time on names.
2. (tools/namesearch.py, direct solve) With K name-ordered locals, build once with the names as they are and
   once with the names rotated one local along: local i takes local i+1's name, and a declaration statement
   keeps its sequence of NAMES, so ties break the same way. Each build gives a slot map, our slot -> game
   slot, from the aligned listing. Let rho(name) be the slot a name lands on. Local i needs the game slot
   D(i) = pi0[rho(n_i)] = pi1[rho(n_i+1)], so rho(n_i+1) = pi1^-1(pi0(rho(n_i))). That fixes rho up to its
   start slot: at most K choices, each a complete assignment of the same names to the locals.
   - Validation: 0x114270 from the old names (xlo..zhi) took 2 + 3 builds to MATCH (6 candidates). The
     random search alone found nothing in 150 builds.
   - Triage: the same two builds. Equal maps and equal scores mean the names do not matter (INSENSITIVE).
3. (tooling) Parallel cl.exe runs that share a working directory wait on each other (vc70.pdb in the cwd).
   Four workers got 6 builds a minute until each compile ran in its own directory. Even so, one compile of a
   1,000-line cut costs 5-8 s, against 1 s for a hand-made mini case, so `--case` stays the fast path for a
   long random search.
4. (tooling) A cut of a TU (the other FUNCTION bodies dropped) links only with /FORCE:UNRESOLVED, because the
   TU's driver still names the dropped functions. Unannotated helpers that call a dropped function do not
   compile at all (corona.cpp FxSpawnGlassCall). The tool falls back to the full TU when the cut does not
   build or scores differently.
5. Untested: about 40 more callers of reference/pointer asm helpers (build/agent_esc670/asmcallers.tsv), for
   `namesearch.py <tu> <va> --solve-only` in a cheap batch; 0x367C0 needs a re-run (it ran before a tool fix).
   (Done in esc671: 2 of the 71 were sensitive; 0x367C0 is insensitive.)

## esc671: the constant-in-register compare; ten mid-score functions that hold; namesearch over the remaining __asm-helper callers (2026-11-15)

Full report: docs/research/batches/esc671.md (0 MATCH; 0x13B270 45 -> 36; 2 name-sensitive leads).

1. (0x13B270 UpdateRacerSounds 45 -> 36) `movss xmmN,[K]; comiss xmmN,[slot]; jae skip`, with the CONSTANT in
   the register, the value in memory and jae, is `if (!(value <= K))`. `K < value` and `value > K` both
   compile to `comiss value,K; jbe skip`. The two forms differ only when the value is NaN. Seen with an x87
   Abs() result that lives in a stack slot; cmpform.py's RM/MR classes list such rows.
2. (0x1B2F90, negative) A 16-bit loop character keeps AX whether or not the function's return value is computed
   from it. Rewriting the return to re-read memory removes the `movzx` rows but not the register names.
3. (0x29140, negative) esc594's "raw offsets give `movaps copy; addss [field]`" does not carry over to a
   `float *raw` index or to a reference-returning template in this function. There the field is loaded and the
   register added whenever the addend is still live. The copy form appears only for `float e = v; e += field;`,
   and then the next `field2 += v` loads its field.
4. (0x11D90, negative) VC 7.1 forwards `float t = s.y; t = 1.0f - t * t;` completely (t's first value is never
   a register copy), in every statement shape and through by-value inline parameters.
5. (namesearch, fact) Of 71 more callers of reference/pointer __asm helpers, 2 are name-sensitive: 0x18E3E0
   vehiclemodel (8 CVec4 Lerp locals, 153 -> 151) and 0x12EBA0 physics_002 (5 CDebugBox locals of GetBoxFrom,
   957 -> 939). Counting esc670's 21, that is 2 of 92. The identifier rule matters only where three or more such
   locals are live together. Both functions are far from a match for other reasons; no name set was applied.
6. (tooling) Three variants.py batches plus a namesearch queue at once slow each other 3-4x (a 6-variant
   gamemodes_013 batch took 15 min). Run at most two build streams.
7. Open: 0x19A3E0, 0x19A7C0 and 0x1664E0 share one unsolved shape. A pointer is copied to a second register for
   one access group (`mov edi,eax` / `mov eax,ecx`); neither a second local, an inline helper nor a re-read
   reproduces it.

## Host note: CL.exe leaks kernel File handles on drive C: (2026-11-15)

Not a matching rule, but it shapes how long a machine can run rounds. On this machine, each XDK CL.Exe compile
leaves about 6 `File` handles per file it opens (source + every header) in the System process, and they are
never released. A harness TU compile leaks a thousand or more; one progress.py + ltcgfull.py pass leaked
~620,000. After three days of rounds, 13.6M handles held ~47 GB of kernel pool, and pagefile.sys grew to
60 GB.
- Not affected: link.exe, lib.exe, python, cmd, mmap, the temp directory's location, and batching files into one
  CL process (the cost is per file opened).
- The same compile with its files on another NTFS volume (D:) leaks nothing, so the cause is a filter attached
  only to C:.
- Measure with `(Get-Process -Id 4).HandleCount`. A reboot clears it.
- Root cause (2026-11-16): `luafv`, Windows' UAC file virtualization minifilter (on C:, not on D:, per
  `fltmc instances -v`). It acts on 32-bit processes without a manifest; the XDK's CL.Exe and Link.Exe have none,
  so their token has virtualization enabled (python and cmd: disabled). 30 compiles of one small file: +8,953 and
  +8,991 System handles with virtualization on, -3 and +0 with it turned off on the suspended process
  (SetTokenInformation, TokenVirtualizationEnabled = 0). An external `CL.Exe.manifest` with
  `requestedExecutionLevel level="asInvoker"` next to the exe also turns it off. Short 8.3 names (on for C:, off
  for D:) were not the cause. The repo now lives on D:\Projects\burnout3recomp, where nothing leaks; a tree or
  worktree on C: would leak again unless the XDK exes get that manifest.

## esc672: the register copy of a live pointer is a pair of re-reads (2026-11-16)

Full report: docs/research/batches/esc672.md (0 MATCH; 0x19A3E0 17 -> 9, 0x19A7C0 64 -> 27, and 0x19A7C0 MATCHES in
the whole-program link; tools/ptrcopy.py).

1. The game's `mov r2,r1` copy of a live pointer (`mov eax,[edi+0x50]` .. `mov edi,eax; movsx ecx,[edi+0xd]` ..
   `[ecx+edi+0xb38]` while `[eax+0xe90]`, `[eax+0xbf8]` keep using EAX). Source: a named local holds the pointer
   (`char *car = racer->car`), and the SAME memory is read again TWICE close together: `int i = racer->car->idx;
   char *base = racer->car;`, or one expression that names the member twice. The two re-reads become one temporary,
   which is then found equal to the local's load and left as a register copy of it. The copy is emitted where the
   first of the two re-reads stands; move the statement pair to move the copy.
   - One re-read never gives a copy (it folds into the local). The pair must be adjacent. A dead second re-read
     still makes the pair (`char *base = racer->car; (void)base;`), but the copy then lives only up to its first use.
   - With `this->member` the same holds (0x19A7C0): a local copy of the member for some reads, the member written
     twice in one expression for the others.
2. A value the game holds in XMM1 from just after the pointer load to a late store is an `__m128` local read there
   (0x19A3E0). It takes XMM1 only when the statements between are short constant stores; with a 16-byte copy in
   between (0x19A7C0) it takes XMM0 and pushes the other temporaries to XMM1. A `CVec4` local is a stack copy.
3. A statement between `m = F()` (struct returned through a hidden pointer) and the stores that overwrite row 3
   brings back the dead copy of row 3 (as in esc306). Copy only the live rows through the returned pointer:
   `struct CRows3 { CVec4 r[3]; }; *(CRows3 *)&m = *(const CRows3 *)&F(..);`. `const CMatrix &t = F(..)` reads the
   rows from the stack slot instead.
4. Negative: 0x1664E0's `mov eax,ecx; mov edx,[eax+0x88]; mov eax,[eax+0x84]` is not rule 1. There both argument
   loads come before the CVec2 temporary of the same call is built; 27 forms (second local, references, float
   locals, every order) give the base code. Open.
5. Probe table (0x19A3E0; 17 = unchanged code): a second local, a modified copy (`w += idx * 0x40`), `const`
   aliases, references, `__assume`, casts through int, `?:`, a single-trip `for`, struct/union/ctor wrappers,
   out-/reference-parameter inlines, by-value modified parameters, `const int &` index and 21 spellings of the index
   expression all give 17. Taking an address (`char **pw = &w`, or of an inline's parameter) gives 27 and no copy.
   Only two adjacent re-reads (rule 1) give the copy.
6. Tooling: scores mislead across forms that add the copy (the 21-28 forms had every game instruction, only moved;
   the 17 form lacked two). Read the `!<` rows before ranking forms by score.
7. Harness vs whole-program: 0x19A7C0 MATCHES in ltcgfull (3126 -> 3127) while its harness scores 27. The remaining
   harness rows are load-hoisting decisions that follow the callee ShadowDrawSegments 0x43570: the stand-in in
   harness/score/score_007.drv.cpp stores its pointer arguments into a global, so the callers' locals escape; the
   real body (src/render/shadow.cpp) only reads through them. A read-through stand-in gives 0x19A7C0 27 -> 9 but
   moves 0x19A3E0 9 -> 26; none of three variants reproduced the whole-program code for both, so the driver is
   unchanged (follow-up: link the real shadow.cpp body into the case, as harness/physics/physics_003.render.cpp
   does). General point: a stand-in that stores a pointer argument makes the caller's locals escape and blocks
   load hoisting across their stores; use a read-only form when the real callee only reads (the stack-local
   relative of esc370/esc372's read-only callee audit). (esc673: the real body, not a read-only imitation, is the
   fix.)

## esc673: an unfaithful stand-in is fixed with the real body, not a read-through sink (2026-11-16)

Full report: docs/research/batches/esc673.md (2 MATCH: 0x19A7C0, 0x19A3E0; tools/ptrescape.py, tools/fullscore.py).

1. When a function scores better in the whole-program link than in its harness, the harness is wrong, and the fix
   is the REAL callee body in the harness, not a better imitation. Recipe: an extra harness file
   `harness/<dir>/<tu>.<name>.cpp` that #includes the callee's src file, defines the globals that file declares
   extern, stands in only for what lies beyond it (RW: `../render/rw.standins.cpp`; RenderWare draw as a pinned
   opaque cdecl), and carries `// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED`
   when the body calls D3D/XG. Remove the driver's stand-ins of the same names. Three imitations of
   ShadowDrawSegments scored 9/26, 48/34 and 50/31 on 0x19A7C0/0x19A3E0; the real body (harness/score/score_007.shadow.cpp)
   gave 0/0 after one source line. Corollary: scores against an unfaithful stand-in do not rank source forms
   (esc672's "21" form of 0x19A3E0 was the right one; the landed "9" form scored 19 in ltcgfull).
2. Negative (8 TUs, 17 variants): replacing `g_sink = (int)p` by `g_sink = *(const int *)p` in a stand-in whose game
   callee only reads p gained nothing (13 -> 14, 24 -> 101, 16 -> 19, the rest unchanged; CLine3D::Draw's caller
   0x2C140 stays 140 under four read-only imitations while ltcgfull scores 6). A stand-in is tuned as a whole
   (pins, clobbers, opaque calls); changing only its escape property moves the caller to a context that is
   neither the old nor the real one.
3. tools/fullscore.py (2026-11-16): of the gameplay NONMATCHING functions present in both builds, 4 MATCH only in
   the whole-program link (0x81140 91, 0x51FE0 26, 0x56200 18, 0x722C0 13 in their harnesses), 111 score better
   there, 244 worse. Largest gaps: 0x2C140 140 -> 6, 0x1C5500 104 -> 21, 0x168380 436 -> 103, 0x145F60 142 -> 65,
   0x116E30 96 -> 37. 0x51FE0 is not an escape case (its harness saves EDI at entry; the game and ltcgfull
   shrink-wrap `push edi` around the idiv). Each FULL-MATCH / large FULL-BETTER row is a harness to repair before
   more source tuning.
4. 0x130C80 (negative so far): esc672 rule 1 does produce the copy (`SPartBoxState *c = m_state` with the member
   pair), but with the registers crossed (c EAX, copy ECX; the game c ECX, copy EDX), because ours reads c->fa70
   before V is stored; 175 -> 201. Statement reorders score 207-249. Open.
5. ptrescape.py details: a stale register is not an argument of an indirect call unless the function wrote it, and
   `push esi` of an unwritten callee-saved register popped later is a save, not an argument.

## esc674: vtable-only entry, exported entry alignment, and real callee pairs (2026-11-16)

Full report: docs/research/batches/esc674.md (5 MATCH: 0x2C140, 0x51FE0, 0x56200, 0x722C0, 0x81140; all five were
FULL-MATCH or FULL-BETTER rows of esc673's tools/fullscore.py, i.e. harness repairs).

1. (0x51FE0 26 -> MATCH) A function the game reaches only through a vtable must have no direct call site in the
   driver. `g_timeWidget.Update(t)` on a global object is devirtualised into a direct call; with it LTCG saved EDI
   at entry for the whole function. Through a `T *volatile` pointer (a real virtual call) EDI is pushed and popped
   around the idiv only, as in the game and ltcgfull. Signature: a callee-saved push at entry in ours against a
   tight push/pop pair in the game, everything else equal.
2. (0x81140 91 -> MATCH, 0x81320 kept) An address-taken function that calls an aligned-entry callee: /EXPORT it in
   the driver (`#pragma comment(linker, "/EXPORT:<decorated name>")`), as tools/ltcgfull.py does for every
   address-taken function. LTCG treats the exported entry as aligned: Slot0 gets no `and esp,-8` and its callee
   Func_81320 keeps its pad-only frame. esc375's ALIGN_NEED could only get one of the two right. Object order
   matters: with the TU's object first Func_81320 still realigns; tools/progress.py now links a driver carrying
   `// HARNESS-ORDER: drv-first` before the TU (variants.py, tsweep.py and permuter.py do not read it yet).
3. (0x56200 18 -> MATCH) Two stand-ins can each be necessary: esc291's real Alloc alone changed nothing, so it
   ruled the callee out. A sublink of ltcgfull objects showed both were needed: strikeout alone 83, + Alloc 52,
   + SetupFontText 60, + both 14. Method: `python tools/ebxhunt.py sub --ltcgfull --dir <ltcgfull dir> --name X <tu>
   <callee TUs> --cc src/<tu>.cpp=<tu> --va 0x..` (1-5 s per link), score the function in
   build/ebxhunt/sub/sub_X/x.dll, add callee objects until it reaches the ltcgfull score. No fresh ltcgfull run
   needed. Not for a function whose convention depends on its callers (0x722C0 alone: 154).
4. (0x722C0 13 -> MATCH) LEAF_CLOBBER models of a small leaf are not safe: FindVehicleIndex's model changed which
   of EAX/ECX/EDX the caller used around the call. The real 8-line loop fixed it. A pure !r/!i EAX/ECX/EDX diff
   around a call to a modelled leaf: try the real body first.
5. (0x2C140 140 -> MATCH; 0x156F20 64 -> 29; 0x116E30 96 unchanged) The real CLine3D::Draw (shared
   harness/app/line3d_real.h, which #includes src/app/app_002.cpp; each TU needs its own two-line case file
   because harness.py reads HARNESS-LINK lines from case files only). Do not escape g_420C60 / g_420C5C in the
   harness: with their address in a volatile array the body re-stores the count between the vertices instead of
   keeping it in EBX. 0x2C140 then needed one statement moved (`count = g_numNearTraffic[0]` before
   `corner[3].z = ..`).
6. (0x156F20) Forms ranked against the old stand-in (esc517 and earlier) score 70-135 against the real callees;
   declaration order and a block around ToMatrix are neutral (29). The slot swap is open.

## esc675: 2D batch-draw stand-ins, a wrong ALIGN_NEED two levels down, and the esc674 sweeps (2026-11-16)

Full report: docs/research/batches/esc675.md (0 MATCH; 0x1C5500 104 -> 14, 0x145F60 142 -> 65, 0x147800 53 -> 30;
ten more NONMATCHING functions in the same TUs moved with them).

1. The 2D batch draws (Draw2DRects 0x1C7430, Draw2DTexturedStrip 0x1C7710, Draw2DFlatRects, Draw2DColouredVerts,
   Flush2D) had per-driver stand-ins that store their pointer arguments (esc672 rule 7). Linking the real
   src/cg1/render2d/render2d_006.cpp through harness/cg1/render2d/render2d006_real.h and a `<tu>.r2d6.cpp` case file:
   render2d_005 0x1C5500 104 -> 21 (then 14 with `black.w = a2` before the `col` copy), 0x1C5330 53 -> 25, 0x1C23E0
   211 -> 190, 0x1C2D90 199 -> 188; game_010 0x5C380 430 -> 384, 0x5AC20 813 -> 724, 0x5CA10 885 -> 863 (0x5DD40 and
   0x5B670 rose 4-5 points, toward their ltcgfull scores). 24 more drivers carry the old stand-in.
2. A wrong `ALIGN_NEED()` (audio_014's FindBankSound stand-in; the game's 0x1C99D0 has a plain `sub esp` frame) pads
   the frames of its callers two levels up: ours exactly 4 bigger, callee-saved pushes at entry. Check every
   ALIGN_NEED against `alignscan.py 0x<callee> --hint`. Removing it: 0x145F60 142 -> 65 (its ltcgfull score),
   0x147800 53 -> 30.
3. esc674 rule 1 (vtable-only targets called through a volatile pointer) swept tree-wide: 33 candidate rows outside
   lowprio TUs, none with the signature; four drivers changed neutrally, one (screens_008) broke because the link
   dropped the virtual-only target Slot2 0x755E0 (reverted). esc674 rule 2 (/EXPORT): four entry-realignment rows,
   none address-taken-only. Neither is a blind sweep.
4. Negatives: 0x116E30 (96; ltcgfull 37) reaches 37 with no combination of app/render objects plus one other group:
   a combination or a full-link-only property. 0x168380 (436; ltcgfull 103) takes its context from six or more TUs.
5. Scratch tools (build/agent_esc675/): tuscore.py (every annotated function of a TU scored from any DLL dir, ~2 s),
   subscan.py (esc674's sublink method, one ltcgfull object at a time), vtonly.py, andextra.py. tuscore.py and
   subscan.py were promoted to tools/ by esc676.

## esc676: real 2D batch draws in 19 harnesses, copy propagation vs CSE (0x55400), and the ALIGN_NEED audit (2026-11-16)

Full report: docs/research/batches/esc676.md (1 MATCH: 0x55400; 0x4B4D0 971 -> 847, 0x1891F0 236 -> 197, 0x1C0BD0
146 -> 118; tools tuscore.py, dllcmp.py, subscan.py, alignneed.py, r2d6switch.py, dropifdef.py).

1. Copy propagation vs CSE (StrikeScoreDraw 0x55400 1 -> MATCH): `a.x = n;` from a named local makes later reads of
   a.x come from n's home. Where the game re-reads the member, write the expression again (`off.x = 0.0f -
   off.x;`): the store reuses the earlier result, the later read stays on the member. Signature: one stack-slot
   row on a load whose two slots hold the same value.
2. After a harness repair, re-try the variants a note rejected: they were scored against the wrong callee
   (0x55400: `tex` after `col` scored 29 with the stand-in; with the real Draw2DRects the game's order gave 7 -> 1).
3. tools/r2d6switch.py switched 19 TUs to the real 2D batch draws with no MATCH lost. Moved: 0x4B4D0 971 -> 847,
   0x4A740 583 -> 557, 0x48C00 971 -> 957, 0x488A0 76 -> 62, 0x1891F0 236 -> 197, 0x1C0BD0 146 -> 118, 0x18F060
   1203 -> 1196, 0xF8B90 699 -> 689, 0xF9CE0 538 -> 530, 0xF29B0 279 -> 278. Worse: 0x55150 168 -> 173 (= its
   ltcgfull score), 0xB6F90 919 -> 946, render_004 0xF7C20 688 -> 700 and 0xF6DC0 1081 -> 1098 (away from ltcgfull
   631 / 1040: another stand-in callee is unfaithful there; subscan.py). Not switched: hud_003 / C_vt_003AB32C (their
   stand-ins live in hud_standins.h, shared with hud_001's driver), C_vt_003AB4C0 / C_vt_003AB4D0, net TUs.
4. ALIGN_NEED audit (tools/alignneed.py; esc676 first wrote it over esc34's alignaudit.py, renamed at landing): 320 stand-ins, 234 BACKED, 29 CALLEE, 10 NOVA, 47 UNBACKED. Of 10
   UNBACKED removals 8 were neutral (kept) and 2 lost a MATCH (gamemodes_013 SetRumbleEnabled: 0x2A5D0 0 -> 51;
   C_vt_003AB538 Free: 0xD1440 0 -> 19; restored with a comment): the stand-in was one of the provider's counted
   aligned callees. No score gains: use it per function on esc675's padded-frame signature, not as a sweep.

## esc677: real BuildFrustumPlanes / SetupTextBox in the harness, crossed parameter roles (0x1AF280), and drivers without an inline threshold (2026-11-16)

Full report: docs/research/batches/esc677.md (2 MATCH: 0x166DA0, 0xD0150; 0x155FD0 102 -> 58, 0x131F60 888 -> 797,
0xBC4F0 280 -> 263).

1. (0x1AF280 / 0x166DA0 2 -> MATCH) "Roles differ, register set agrees" on two same-typed reference params is a body
   bug, not a convention problem. Of two tied pointer/reference params the last-declared gets the register (R3c);
   if the game's register param does the job our source gives the earlier one, the names are crossed in the body
   and at every call site (so behaviour was right). Swap the uses in the body, keep the declaration, rename the
   callers' locals. Signature in the caller: a small diff whose only rows are two crossed `lea` slots at one call
   (esc668's crossed-lea rule, here swapped locals).
2. (0x166DA0 31 -> 2, 0xD0150 64 -> 36, both = their ltcgfull scores) Two more unfaithful stand-in shapes: (a) a
   pinned `__fastcall` sink + `g_fp()` + four float stores for a callee that only reads its two CVec2 arguments
   (BuildFrustumPlanes); (b) a stand-in ending in an opaque call for a callee the game knows writes XMM0-5 only
   (SetupTextBox: the caller could not keep its zero in XMM7). Shared headers: harness/cg1/math/geometry_real.h,
   harness/cg1/render2d/render2d005_real.h. A name the driver must keep from a shared stand-in header is renamed
   in the extra case file (`#define X X_r2d5_unused` before the include), not by editing the shared header.
3. (0xD0150 36 -> 0) A CVec2 local built from constants is stored where it is declared when the neighbouring
   local's initialiser has loads to schedule: `pivot` before `anchor` matched. The note's "zero in XMM7, frame
   0x28" residue had been the stand-in.
4. (0x155FD0, 0x131F60) A driver without `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` links at the default inline
   threshold: tiny CVec4 members (operator= 0x116A0, operator+= 0x13BD0) are expanded where the game and ltcgfull
   call them. Signature: FULL-BETTER, ours has fewer instructions and a smaller frame, dllcmp shows `call ??4CVec4`
   / `??YCVec4` only on the ltcgfull side. Check with `tools/tsweep.py <tu> --t 56`; not a default (of 16
   FULL-BETTER TUs without a threshold 2 gain, 12 unchanged, 2 lose: widgets_007, gamemodes_007). inlcmp.py and
   callset.py miss this direction when the call count differs but the callee set does not.
5. (0xCF2E0) FULL-BETTER is not always a harness fault: a callee that loses its register convention in the
   whole-program link (fullgap) can let its caller score better there by accident (a freed EBX). Check the conv
   lines first. subscan's "alone" score has every callee unresolved: compare its rows only with each other.
6. dllcmp diffs: a filter that drops address-bearing lines also drops our `call ext 0x10..` rows; filter the
   game's addresses only.

## esc678: inline helpers the whole-program link calls (11 ltcgfull MATCHes), a repair that loses a MATCH for the right reason (0xE1AF0), and FULL-WORSE harnesses (2026-11-16)

Full report: docs/research/batches/esc678.md (harness 3439, 0 lost; ltcgfull 3132 -> 3143: 0xE1AF0, 0x152E0,
0x19BF30, 0x197430, 0x197750, 0x1B1050, 0x1B1780, 0x24940, 0x27250, 0x27CC0, 0x2BFE0; 0x11BC60 26 -> 17, 0xDA910
270 -> 199).

1. A harness MATCH that fails in the whole-program link with fullgap class `3+` naming one of OUR helpers ("?Helper@@
   ours N game 0", not UNRESOLVED, not `_f_`) is an inlining decision: LTCG expands a plain `inline` / `static
   inline` helper in the small harness program and calls an out-of-line copy in the whole program. Fix by what the
   game has:
   (a) no out-of-line copy in the game: make it `__forceinline` (LayoutPointOff, FeReleaseVoice, GetTrafficCar,
       UnregisterValue, DrawTexStrip/Rects, CFeTexDict::FreeInline; header edits in include/core/valuedb.h,
       include/world/trafficlight.h, include/cg1/twodtext.h, include/frontend/feheap.h);
   (b) the game has an out-of-line copy other sites call (LengthSq 0x38BC0, Normalise 0x11640): leave the header
       alone and give the expanding function a TU-local `static __forceinline` copy of the body, or write the body
       out when the call sits inside a helper that is itself forceinline (a forceinline wrapper around the header
       inline does not help: the inner call is decided on its own).
   List: `awk -F'\t' '$4=="3+" && $5 !~ /^UNRESOLVED/ && $5 !~ /^_f_/' build/reports/fullgap.tsv` after
   `B3_LTCGFULL_OUT=<dir> python tools/fullgap.py` (41 rows left). The harness cannot see this class, so each row
   is a silent final-link loss. Five more functions matched in the whole-program link untouched (0x24940, 0x27250,
   0x27CC0, 0x2BFE0, 0x197750). Not gained although the helper call went: 0x14B600 (an EBX param the game lacks),
   0x503E0, 0x1C2110 / 0x1C5230 (convention).
2. (0xE1AF0) A harness repair can lose a MATCH for the right reason: with render2d_006.cpp's real bodies the harness
   made the whole-program link's inline-vs-call decision and 0xE1AF0 went 0 -> 249. Before reverting a repair for a
   lost MATCH, score the function in the ltcgfull dir (`tools/dllcmp.py 0x<va> <name> <ltcgfull dir>`): the same
   score there means the repair is right and the source is missing a `__forceinline`.
3. (0xC2FC0 76 -> 88, 0xCC080 242 -> 245, both exactly their whole-program scores) FULL-WORSE rows are unfaithful
   harnesses too: a clobber-set or opaque stand-in can flatter a caller. Variants ranked against the stand-in are
   void (0xC2FC0's block scopes: 114-143 before, all 88 against the real SetupTextBox).
4. (0x11BC60 26 -> 17) esc673's ptrescape class again: WalkMesh's stand-in handed the sphere pointer to an opaque
   call; the real math_001.cpp body only reads it (harness/vehicle/playercarrumble.math001.cpp, with the functions
   the harness already defines renamed by `#define X X_m1_unused`).
5. (0x87F40, 0x66C40) Two more FULL-BETTER shapes that are not harness faults: the whole-program build drops a stack
   argument the game pushes, or the only difference is one load-order tie (esc593). Check with an address-masked
   harness-vs-ltcgfull diff before a subscan (scratch: build/agent_esc678/mdiff.py).
6. r2d6switch --own leaves widget_standins.h's Alloc / Free: a driver using FE_W3B_SET drops them by taking
   `#define FE_FREEROOT_FUNC` plus the four globals itself (C_vt_003AB4C0.drv.cpp); a driver that must keep
   FE_ALLOC renames the real one in the case file (`#define Alloc Alloc_r2d6_unused`).
7. Host: on D: 56 TUs build in 47 s and 247 in 178 s at --jobs 4; an incremental full progress run is cheap enough
   after every shared-header edit.

## esc679: the remaining `3+` helper rows: 15 real, 26 name pairing / tail jumps / twins; tools/gap3.py (2026-11-16)

Full report: docs/research/batches/esc679.md (harness 3439, 0 lost; ltcgfull 3143 -> 3158: 0x21B40, 0x16F400,
0x2AB80, 0x2AC30, 0xE59A0, lowprio 0xA1250, 0xA1450, 0xA1870, 0xA19B0, 0xAC9A0, side effects 0x18170, 0x18250,
0x66490, 0x87AD0, 0xB4B10).

1. esc678 rule 1 holds on every row where it applies: `__forceinline` for a helper with no game copy (SendRumble in
   include/game/input.h, Lerp in include/core/vec4.h, OnlineIsController, ChangeState in
   include/cg1/statemachine.h), a TU-local `static __forceinline` copy where the game has one (FindSlot 0xFE590 in
   gamemodes_013 and C_vt_003AB500). No harness MATCH moved (vec4.h rebuilt 444 TUs).
2. A fullgap `3+` row is NOT proof of an inlining decision. fullgap counts direct calls per name; "?Helper ours N
   game 0" also appears when (NAMING) the game calls the helper's own address and the two sides name it
   differently (a `5` row pairs it with `_f_<addr>`: __ftol2 0x244DF0, CVec4 operators, members reached through a
   second declaration), (TWIN) one game body has two of our names or the game's linker folded two identical bodies
   (0x6EEE0, 0x6E730, GetQuatOf / GetQuat), or (TAIL) the game tail-jumps to the helper and ours calls it because
   the callee's convention differs. Quick test: ours has FEWER instructions than the game and the function's `3-`
   rows list the helper's own callees. `python tools/gap3.py` classes each row (26 of the 41 rows were not inlining
   decisions).
3. (0x104A90) Under `#pragma inline_depth(0)` a header forwarder (`void F(x) { ((CBase *)this)->F(x); }`) is not
   expanded, `__forceinline` or not: the whole-program link emits it as a second function calling the real one. In
   such a region call the real member through the cast (gap3 class WRAPPER). 0x104A90 still differs: its callee
   0x1204C0 takes `this` in EDI where the game uses EAX.
4. (0x14B600) A convprobe `regs[ebx(fwd ..)]` on our side can be a register the function loads late, not a
   parameter: the game caches zero in EBX, ours a string-literal address. Writing CgsIDToTrimmedString out inline
   lost the harness MATCH (0 -> 416; reverted).
5. Removing an out-of-line helper copy changes the whole-program layout and call graph enough to move unrelated
   functions (five side-effect gains here): always compare the full gained/lost list.
6. Left: TAIL rows (0x26B90, 0x18C3B0, 0x18C2C0, 0x104D30, 0x10F670, 0x188880: each the callee's `this` register;
   0x11ECF0 would fix two), 0x25050 / 0x26D30 (184 -> 60, only escape rows left: escblame candidates), the folded
   twins 0x6EEE0 / 0x6E730. (esc680 fixed all but 0x188880 and the twins.)

## esc680: TAIL rows = dead base-class virtuals; a callee's convention two levels down (CGearbox::Select); ButtonAPressed's wrapper (2026-11-16)

Full report: docs/research/batches/esc680.md (harness 3439, 0 lost; ltcgfull 3158 -> 3179, +21, 0 lost).

1. gap3's TAIL rows (the game tail-jumps to a callee whose `this` is ECX, ours calls it) are not a caller effect:
   each callee already has the wrong `this` register with its own object linked alone. They are esc56's dead
   base-class virtuals: the callers are one vtable slot index in several vtables, and the address is referenced
   nowhere else in the XBE. Declared virtual and called qualified, driver pins dropped: 0x278B0 (new
   `CModeSlotsBase::V23` in include/gamemodes/modes007.h, which takes CModeSlots's data members; layout unchanged),
   0x18D790 (virtual in the TU's CModelSlot1 view), 0x18D0E0 (`CModelBase::Slot0`), 0x11ECF0 and 0x11BE50 (new view
   `CCarSlot9Base : CPlayerCar` in include/vehicle/playercar.h). New ltcgfull MATCHes: 0x26B90, 0x273F0, 0x278B0,
   0x18C3B0, 0x18C2C0, 0x1706A0, 0x170820, 0x104D30, 0x10F670. 0x188880 stays: its callee 0x1C8E20 needs
   D3DResource_Register inlined from d3d8ltcg.lib, which ltcgfull leaves unresolved.
2. (0x1204C0, `this` in EDI where the game uses EAX) The root was two levels down: CGearbox::Select 0x121B50
   (NONMATCHING) re-reads its loop count each pass in the game, which keeps `this` in ECX; ours kept it in ESI.
   Re-reading the bound through MATCH_VOLATILE took 0x121B50 45 -> 27 and made 0x1204C0, 0x105AA0 and (with
   0x11BE50) 0x104A90 match in ltcgfull. The natural source of the reload is not found. Rule: for a harness-MATCH
   caller whose `this` register differs in ltcgfull, find the call whose argument register differs and fix that
   callee's body, whether or not it matches.
3. (0x25050 / 0x26D30) The kind-2 escape rows were not the cause: both differed by ButtonAPressed 0x179D0's EBX, and
   `ebxhunt hunt` named C_vt_003ABEFC alone. A `static __forceinline MovieAccept()` wrapper around the call in Slot0
   0x787C0 (esc568) fixed 0x179D0, 0x25050, 0x26D30, 0x25500, 0x2A5D0 and 0x8DA30 in ltcgfull, at the cost of 0x787C0's
   own harness score (93 -> 103, NONMATCHING both ways): the trade esc502/esc568 had declined, taken here for six
   final-link MATCHes. Read `dllcmp --game --mask` before treating kind-2 rows as an escape lead.
4. Never run ltcgfull.py into the dir an escblame snapshot was taken from while relinks are pending: the snapshot
   hardlinks its objects, and the relink then reports the new run's result (the `--cpp-escape 0x3F7530` relink's
   "+20 -0" was this, i.e. +0 -0).
5. Side-effect ltcgfull gains, not analysed: 0x106290, 0x111230, 0x11FE90.

## esc681: final-link losers ranked by convention root (tools/convroots.py); four more dead base-class virtuals, a virtual-only view for vptr-less structs (2026-11-16)

Full report: docs/research/batches/esc681.md (harness 3439, 0 lost; ltcgfull 3179 -> 3194, +15, 0 lost).

1. tools/convroots.py probes every annotated function in a finished ltcgfull dir against the game, groups the
   harness-MATCH losers by the callee whose entry convention differs and ranks roots by `sole` (losers with no other
   differing callee). Each root fixed this round gained exactly its `sole` losers. Its `basevirt` column flags dead
   base-class virtuals (game `regs[ecx]`, >= 2 direct callers that override one vtable slot).
2. Four more dead base-class virtuals (+10): 0x17450 is CTaskLink::Start (the base's slot 1; was `= 0` plus a
   separate StartRace), 0x11A8F0 a virtual of the CCarSlot9Base view, 0x109560 / 0x109EA0 virtuals of a new
   virtual-only view CVehicleBaseView whose bodies are forceinline members of the vptr-less structs
   (CVehicle::IntegrateStep, CVtCar::BodyContactStep). A basevirt root needs no tail jump; extra qualified callers
   do not change the rule. Their own NONMATCHING scores are unchanged.
3. One aligned-holder wrapper (+4): `ModelVehiclePath` in 0x18D0E0 gives GetVehiclePath 0x157210 its EAX back
   (0x157210, 0x18D0E0, 0x1490E0, 0x1A4260 match). Inside a harness MATCH, pass the caller's existing pointers and
   evaluate the arguments inside the helper: a by-value 64-bit, a const reference or a new int temporary at the
   call site each cost 0x18D0E0 its harness MATCH. 0x14FC80's wrapper gained nothing in the full link (reverted).
4. Behaviour fix (+1): CCarMgr::GetPlayerCar 0x1A8F0. vehiclemodel.cpp's TU-local CCarMgr had the wrong element
   stride (0x1560 for 0x4AD0) and the whole-program link kept that copy, so player 2's car address would have been
   wrong in a linked build. Signature: a one-immediate `imul r,r,SIZE` difference in ltcgfull = two TUs defining one
   inline member over different element types (ODR); check game.map for the owning object.
5. Left: the three hubs IntToWStr, WStrFormat, FindSound still lead convroots' ranking; then the CMusicStream
   Stop/Update cycle, RenderWater, 0x10DCA0 and Show 0x86F70. The const tables g_carIds / g_vehicleIds are defined
   nowhere in src (0x158AA0, 0x74640): generate them with a script, not by hand.

## esc682: hubs scanned by call-graph layer (tools/hubscan.py): IntToWStr and WStrFormat closed; const tables from the XBE (tools/gentables.py) (2026-11-16)

Full report: docs/research/batches/esc682.md (harness 3439, 0 lost; ltcgfull 3194 -> 3225: 32 gained, 1 lost =
0xB4B10, a known layout flipper).

1. tools/hubscan.py: for a hub that loses a register param in ltcgfull, links base + one call-graph layer of its
   callers' objects at a time (on ebxhunt's ltcgfull snapshot); a clean layer joins the base, otherwise base + each
   object alone names every single-object culprit of the layer in one pass (a minimal set when only a pair moves it).
   Fix each culprit with an esc568 `static __forceinline` wrapper and test it against the scan's BASE rows with
   `ebxhunt sub --cc` before a full run.
2. IntToWStr 0x1B2EF0: three culprits left (hud_001, hud_004, hud_013), one wrapper each: now MATCH in ltcgfull.
   WStrFormat 0x1B2FF0 lost EBX through its forwarders (FormatInt, FormatWithText, FormatTextArgs,
   FormatMoney/FormatBankText), not its direct callers: six culprit objects at depth 2 and one at depth 4
   (C_vt_003AC084 Slot0, a realigning provider that kept its harness MATCH under the wrapper). Now MATCH in ltcgfull.
   The wrapper level is a measurement: the holder's call and one level down can both fix the sublink with different
   NONMATCHING scores.
3. Const tables the game folds (g_carIds 0x39FC90, g_vehicleIds 0x39D870) had no definition in src: generated from
   the XBE's .rdata by tools/gentables.py into src/camera/carids.inc and src/assets/vehicleids.inc, included by one
   `extern const` definition in the owning TU (camera_005.cpp, assets_010.cpp). 0x158AA0 and 0x74640 now match in
   ltcgfull.
4. The loss: 0xB4B10 (statkeys Func_B4B10, lowprio online) differs only in the first three-global sum (an add after
   the second load instead of three loads first); the second sum of the same shape matches. Not g_carIds (run
   without it still lost it), not the tables' escape (escblame relink with both denied: +0 -0), callees unchanged.
   esc593 already listed it as flipping with link order, and esc679 gained it as an unanalysed side effect: treat
   it as a layout flipper, not a regression.
5. Left: FindSound 0x1C9E50 (scanned: 22 culprit rows, build/reports/hubscan_findsound_esc682.log), the CMusicStream
   Stop/Update cycle, RenderWater, 0x10DCA0, Show 0x86F70; 0x4F630 and 0x503E0 got wrappers but differ in ltcgfull
   for another reason.

## esc683: FindSound closed in one hubscan pass; the wrapper inside the forwarders (SfxPlayInline in the cue members); plain helpers only (2026-11-16)

Full report: docs/research/batches/esc683.md (harness 3439 -> 3440: 0xB9180; ltcgfull 3225 -> 3237, 12 gained, 0 lost;
0xB4B10 matched in two of three runs: the layout flipper).

1. FindSound 0x1C9E50: all 22 hubscan culprit rows (the same 22 as esc682 on a fresh snapshot) fixed in one pass:
   21 TUs got `static __forceinline` wrappers around their sound calls, each tested against the scan's BASE rows
   before the full run. Gained in ltcgfull: 0x1C9E50, 0x141010, 0x13F2C0, 0x1419F0, 0x141D20, 0x14E510, 0x156300,
   0x135F40, 0x136F80, 0x137600, 0xB9180 (also a new harness MATCH, C_vt_003AB478::Layout 24 -> 0, from the wrappers
   alone). One trade: NONMATCHING 0xE8BC0 1212 -> 1243.
2. The wrapper can sit inside the hub's forwarders. fx/C_vt_003B122C's Update is under `inline_depth(0)` and cannot
   take a helper, so every cue member in src/audio/C_vt_003AD188.cpp now calls Play through include/audio/
   sfxplayer.h's new `SfxPlayInline` (68 sites; AD188 keeps 45/50, 0 changed). That alone did not close the hub
   (FindSound stayed 22 in the full sublink): it is the fix for holders that cannot take a wrapper, combined with
   wrappers elsewhere.
3. Provider / harness-MATCH aligned holders (Slot0 0x8CDB0, esc577's blocked case; 0x101120): wrap the calls in the
   plain function they call (0x8CDF0 / 0x8D020, 0x102810), leaving the holder untouched.
4. The esc568 helper must be a plain function: a template over the member pointer expands to the same call and the
   object stays a culprit (0x871D0, 0xEA220).
5. A hubscan row can pass its sublink only because the callee's object is a SETCULPRIT outside the base
   (C_vt_003AB478 vs audio_012): add that object to the test.
6. Not fixed: 0x4F630 / 0x503E0 differ through CFeSprite::SetText 0xF68E0 (NONMATCHING, 44 call sites): the same
   register set as the game, other roles (game text=EAX, pivot=ECX; ours pos=EAX, pivot=ECX, text on the stack);
   convroots shows such a root as "none". `CONV_STACK_ASM(pos)` was worse. Show 0x86F70's root Func_CB5F0 0xCB5F0
   (this=EBX in the game), 0x10DCA0 and RenderWater 0x3D9E0 lose with their own object alone: body work, not
   wrappers.

## esc684: SetText's convention from the asm helper's form; CB5F0's EBX from its second caller; hubscan --try / --calls (2026-11-17)

Full report: docs/research/batches/esc684.md (harness 3440, 0 lost; ltcgfull 3237 -> 3258, 21 gained, 0 lost; 0x5F4A0
among the gains is a documented layout flipper).

1. CFeSprite::SetText 0xF68E0 (120 -> 6, NONMATCHING; convention now the game's text=EAX, pivot=ECX, pos on the
   stack). The shared `Vec4Min` helper copies its reference params into address locals before its asm reads them
   (`pa = &a; mov esi, pa`), which gives each pointer argument a second slot and inflated the other parameters'
   allocation weight so that text lost its register. A TU-local `FeVec4Min` whose asm names the reference params
   directly (`mov esi, a`) fixed the convention (120 -> 22); one reused `CVec4 b` for two locals that never live
   together fixed the slots (22 -> 6; one scheduling swap left). 17 callers matched in ltcgfull, including 0x4F630;
   0x503E0 went 119 -> 14. A parameter that stays on the stack in every declaration order (esc74) can be such a
   weight loss: a diagnostic second use of it (a second text store) flips it.
2. Func_CB5F0 0xCB5F0 gets this=EBX back in ltcgfull (72 -> 59; harness 102): the cause was its other caller,
   Activate 0x778D0 (NONMATCHING), which had `CVec4 dead` and CVec2 locals in its own body. Activate now uses a
   `FeAlign16Frame()` forceinline helper and float pairs, as Show already did; Show 0x86F70 went 41 -> 6 in
   ltcgfull. Rule: when hubscan says "lost with its own object alone" for an aligned function, check every game
   caller's body for CVec2 / CVec4 objects (R11 / esc43), NONMATCHING callers included.
3. No source fix: 0x10DCA0 forwards to the undecompiled CSlotCar::Func_10DD20 0x10DD20 (unresolved in ltcgfull);
   RenderWater 0x3D9E0 is an ltcgfull artefact (UpdateViewBlock 0x40660's d3d8ltcg inlines are unresolved there,
   so it takes its block in ESI).
4. tools/hubscan.py gained `--try TU[:depth][=scratch.cpp] ..` (fixed TUs against the scan's BASE rows) and
   `--calls SRC FIRST LAST` (removes one call statement at a time in a line range: the call to wrap).
5. Left: CMusicStream::Stop 0x155C00; 0x503E0 (14); render_004's FeTextDrawA / FeTextDrawB score 700 / 1098 against
   688 / 1081 in scores.tsv, unchanged with the old SetText body, so not from this round.

## esc685: Func_10DD20 visible with the game's convention; forwarder wrappers; D3D CIL libraries in ltcgfull (2026-11-17)

Full report: docs/research/batches/esc685.md (harness 3440, 0 lost; ltcgfull 3258 -> 3263: 0x10DCA0, 0x10DAC0,
0x10F370, 0x197260, 0x24F10, 0x25C50 gained, 0x5F4A0 lost = the documented layout flipper).

1. CSlotCar::Func_10DD20 0x10DD20 (the MVP build's crash start) was a `B3_MVP`-only draft because, visible, it cost
   its matched caller 0x10DCA0. Rebuilt in the game's block order (the pair arm first, one CMatrix `inv` assigned
   twice, the two row-2 pointers kept as locals, TransformPoint results through esc254's out-of-line CopyVec4, a
   single kick float, ClampF, `(unsigned)Next() % 5`, each tail arm storing the whole record) it got the game's EBX
   `this` with no convention macro: 916 -> 253. Declared (zeroA, slot, table, zeroB) slot took EAX and zeroA ECX;
   declared (table, zeroB, slot, zeroA), stack params first and the EAX one last (esc224), the roles are the game's
   (233; 214 with scopes, 86 of the rows stack slots). 0x10DCA0 keeps its harness MATCH against the real body.
2. Behaviour fixes in that draft: the two outputs of Func_10D9E0 were swapped (the game passes +0x0C / +0x14 second,
   +0x08 / +0x10 third; record fields renamed quadA / edgeA / quadB / edgeB); `Next() % 5` is unsigned in the game;
   the car matrix (+0x204) is re-read after the Func_125100 / Func_125380 kicks.
3. A register lost by a stdcall forwarder's callers takes the forwarded-to function's register param with it:
   0x10DD20 lost EBX and 0x10DCA0 ESI through five aligned caller objects (playercarrumble, surfaces, score,
   net/C_vt_003AC6E8, fx/C_vt_003B122C), each found with a 2-object sublink. Fixed with the plain `static
   __forceinline CrashStartCall` (include/gamemodes/modes007.h) at 7 sites plus TU-local CrashStartRacer /
   CrashStartWall; in playercarrumble the direct call's wrapper alone was not enough, the six forwarder calls needed
   it too. Trade: CEnvSlot::Update 0x17C170 212 -> 233 (its inline_depth(0) makes the wrapper a real call).
   `ebxhunt.py sub` uses only the last `--cc`: test one per sublink.
4. tools/ltcgfull.py `$B3_LTCGFULL_LIBS` (default off): with "d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib" the D3D CIL
   libraries join LTCG as in the real final link. Snapshot relink: 3258 -> 3279 (+28 -7); RenderWater 0x3D9E0,
   CPackedTexture::Fixup 0x1C8E20 and BeginDebugDraw's callers match, so they were artefacts of the plain run. Lost:
   0x39140, 0x3A740 (render_009), 0x3C790 (render_014) and four lowprio debug/entitymgr functions, whose plain-run
   match relied on the opaque D3D calls. Not yet the default.
5. CMusicStream::Stop 0x155C00 (game this=ESI, ECX in ltcgfull): Stop and Update 0x155900 form a cycle; the member
   compiled first gets the custom convention. The game's Stop=ESI means the walk entered through Update; untested
   lever: make the first object that reaches the cycle in link order call Update before Stop (find it with a removal
   sublink).
6. convroots `ebx(fwd ..)` rows that forward to the unresolved `__aulldvrm` are probe noise (CgsIDToString 0x1AECC0,
   IsRegionAvailable 0x158920 and others).

## esc686: ltcgfull links the XDK CIL libraries by default; native references pin library conventions; LTCG's walk order and call cycles (2026-11-17)

Full report: docs/research/batches/esc686.md (harness 3440, 0 lost; plain ltcgfull 3263 -> 3265: 0x503E0, 0x81800;
library ltcgfull 3294 = plain +30 -1).

1. tools/ltcgfull.py now links d3d8ltcg.lib, xgraphicsltcg.lib and xboxkrnl.lib by default, as the real final link
   does. The 7 functions esc685's library relink lost (0x39140, 0x3A740, 0x3C790 lost a `push 0`; four in
   debug/entitymgr) were a link fault: with no RenderWare in ltcgfull, nothing native references the CIL library
   functions, so LTCG gave them custom conventions (D3DDevice_SetStreamSource 0x34EDB0 took its first argument in
   EAX). In the game RenderWare's native calls pin them to their declared convention. Fix: tools/nativerefs.py lists
   the library functions the game's native code references (calls from RenderWare / CRT / XDK sections, pointers in
   data; 58 names in config/ltcgfull_native_refs.txt) and ltcgfull.py links a native object taking their addresses.
   /EXPORT of library names crashes the linker (LNK1000), and so do native references to three XG functions (skipped).
   6 of the 7 are back; 0x1AABD0 (lowprio debug) stays lost (the library link inlines D3DResource_Release where the
   game calls it). `B3_LTCGFULL_LIBS=""` = the plain link, `B3_LTCGFULL_NATIVE_REFS=0` = no native object.
2. Baselines: library runs compare against build/esc686_ltcgfull_libs.json (3294), plain runs against
   build/esc686_ltcgfull.json (3265); 31 functions differ by link kind, so never compare across kinds. fullgap,
   convroots, fullscore, escblame snap/relink and ebxhunt snap/sub run on library output (ebxhunt sublinks stay
   plain); subscan and hubscan were not checked.
3. 0x503E0 14 -> MATCH: g_minusSign 0x3F7B0C was exported by ltcgfull's stand-in though the game never takes its
   address; the export cost CSE across pointer stores. One config/data_noescape.csv row (also gains 0x81800).
   `escblame.py relink --deny` takes addresses, not names.
4. CMusicStream::Stop 0x155C00 is a link-order artefact: LTCG walks a link's objects last to first; a call cycle is
   entered through the first walked function that reaches it, and the member compiled first gets the custom
   convention. Stop is ESI (the game's) in sublinks where audio_021 is walked first with Stop defined before Update,
   ECX as soon as a later object calls Stop (game/gameobj.cpp ShutdownRace 0x16D00). esc685's "earlier object"
   reading was the wrong way round. Moving Stop above Update in audio_021.cpp gained nothing in the full link and
   was reverted at landing.
5. 0x10DD20 (214): `static __forceinline` on CrashCopyVec4 gives the game's third operator= call (a `static
   inline` helper under inline_depth(0) is not always expanded) but flips the tail's vtable register (EAX for EDX);
   not landed. The game's slot-sharing map is in the report.

## esc687: a linker alias pins a callee's declared convention; cuts below a must-stay-direct edge; judging a wrapper by its loser (2026-11-17)

Full report: docs/research/batches/esc687.md (harness 3440, 0 lost; 0x113890 74 -> 60; library ltcgfull 3294 ->
3306: 13 gained, 1 lost = the 0xB4B10 flipper).

1. src/vehicle/surfaces.cpp reached GenerateContacts 0x10ABC0 through a `/alternatename` alias. The alias is an
   external reference LTCG cannot see through, so the function kept its declared convention (pair on the stack; the
   game passes it in EAX) in the whole-program link. Calling the real name through a cast fixed 0x10ABC0 and 0x10A9D0
   with no wrapper. A hubscan CULPRIT that no wrapper fixes: grep its source for `alternatename`. The only other
   function alias in src/ (Min 0x114E0) is harmless.
2. esc568 cuts, each sublink-verified before the full run: PartBangSound in Func_126520 (0x14FC80 EBX back);
   DetachSound in DetachPart 0x125A50 (0x14FE60 EBX back; a cut below esc665's must-stay-direct edge 0x11BE50 ->
   0x123000, at the last plain function above the hub's forwarder; 0x125A50 keeps its MATCH); TrafficUpdateLink in
   CB3TrafficVehicle::Update 0x1A6B40 (Attach 0x1A09F0 EBX back); NetSlam in DealWithShuntsAndSlams 0x102810 (SlamImpl
   0x1989A0 EAX back); CrashedHullTest's call of Func_1084E0 (EAX back): a call inside a forceinlined helper that holds
   the aligned locals is not cut, so the call needs a plain helper of its own.
3. Judge a wrapper by the loser's sublink score, not the root's register line: a wrapper around UpdateSpeed's
   Func_111750 calls gave the root EBX back, but its loser 0x26A70 went 29 -> 52 and UpdateSpeed 510 -> 610 in the
   harness (reverted).
4. A new helper goes ABOVE the `// FUNCTION:` comment of the function it serves: tuscore / progress give the
   annotation to the next definition (0x102810 briefly showed as lost).
5. config/data_noescape.csv rows for g_decimalPoint 0x3F7B04 / g_plusSign 0x3F7B08 / g_thousandSep 0x3F7B00 (never
   address-taken, like esc686's g_minusSign): +0x63F50 +0x640B0.
6. BeginDebugDraw 0x43920 is a false convroots lead: its losers call undecompiled register callees (DrawStreamDebug
   0x116CB0, a CPhysicsDebug draw). subscan.py now honours $B3_EBXHUNT_WORK. Left: the "lost with own object alone"
   roots 0xCDAD0, 0xCFDE0, 0xD3F30, 0xD45E0, 0xBFCB0, 0x41480, 0x12FA40, 0x1434E0, 0x165F0 (scanned only);
   TradingPaintImpl 0x1987A0 needs its body.

## esc688: an unread aggregate parameter pins a plain convention; a static inline helper kept out of line only by the whole-program link (2026-11-17)

Full report: docs/research/batches/esc688.md (harness 3440, 0 lost; 0x1987A0 62 -> 55; library ltcgfull 3306 -> 3314,
+8, 0 lost).

1. TradingPaintImpl 0x1987A0 is plain cdecl in the game with all four arguments pushed, among custom-convention
   neighbours, and its fourth argument is never read. An unread aggregate parameter pins more than its own push
   (esc384): `arg` and the never-read `flag` became one-member PODs passed by value (`SMeetArg`, `SMeetFlag`, with
   forceinline builders MeetArg / MeetFlag in include/score/scoreprogress.h). Whole-program link: the game's cdecl;
   gained 0x1976D0, 0x197D20, 0x102810. PIN_FUNC in the driver had hidden the difference in the harness; an `extern
   inline` COMDAT does not pin a convention.
2. Func_166C90 0x166C90 was the hidden root behind CFlowSnapshot::Build 0x165750 (hubscan: clean, no culprit caller
   object). Its `static inline` BlendKeysInline was expanded in the harness but stayed a real call in the
   whole-program link, which moved ctx from ESI to EDI. `static __forceinline` fixed it: gained 0x165750, 0x165840,
   0x1655A0, 0x165F30, 0x165940 (0x166C90 itself stays NONMATCHING, ltcgfull 95 -> 63). For a root with no culprit
   caller, diff its callees between the harness and ltcgfull builds first (`dllcmp --mask`).
3. 0xCDAD0, 0xCFDE0, 0xD3F30, 0xD45E0 are hub cases, not body cases: fullgap lists 25 / 15 / 112 aligned ancestors
   through the forwarders 0xCDDD0, 0xCF2E0, 0xD0060 and 0xD4700 (our Func_D4700, 236, also keeps `this` in ESI where
   the game has EBX). hubscan's "lost with its own object alone" was a sublink artefact: unresolved callees are
   opaque cdecl calls with other register homes (0xCFDE0 scores 159 alone, 47 in the full link with the game's EBX
   home).
4. 0x10DD20: namesearch on its seven locals is INSENSITIVE (20 builds, all 214). The game shares frame slots between
   locals (+0x20 lb / v / q, +0x40 la / p, +0x60 inv / st): a scope / lifetime job.

## esc689: a /GL CRT leaf stand-in and two unescaped read-only globals; libleaf.py, escadd.py (2026-11-17)

Harness 3440 -> 3442 (0x5A640, 0x4F520), 0 lost; ltcgfull (libraries) 3314 unchanged. Report:
docs/research/batches/esc689.md. Of the 70 near misses (score <= 12) exactly three are FULL-MATCH in
`tools/fullscore.py` (0x5A640, 0x4F520, 0xCB040): harness faults, not source work.

1. **A CRT stand-in written as a /GL leaf is transparent** (0x5A640, 6 -> MATCH). hud_text_standins.h's `_snprintf`
   was a call-free C body compiled with /GL, so LTCG knew exactly what the "library" reads, writes and clobbers, and
   CB3HUDTimer::Refresh's `m_shown` store moved one instruction earlier (`movss [ebx+0x30],xmm0` before
   `subss xmm3,xmm2`); ~25 source forms and two permuter runs had all scored 6. The same body in
   `harness/hud/hud_016.snprintf.nogl.cpp` (no /GL; opt-in macro `HUD_SNPRINTF_NOGL`) matches. Signature: FULL-MATCH,
   one or two moved rows in a block that ends in a CRT / RenderWare call. Naked clobber-only stand-ins behaved the
   same in both forms (`_CIacos` ai_016, `_CIpow` profile_001, naked `_stricmp` C_vt_003AB568).
2. **Globals the game escapes must escape in the harness even when the function only reads them** (0x4F520,
   11 -> MATCH). SetLabel reads g_hudManager.colourLo/Hi and g_textBank->strings and writes only stack locals; with
   the two unescaped, the Lerp-result copy's four dword stores interleaved with the pushes in another order. Fix:
   `void *volatile g_escHud689[] = { &g_hudManager, &g_textBank };` in hud_001.standins.cpp. Not a sweep: escaping
   every driver data symbol (escadd ALL) over the 64 near-miss TUs gained 0 and lost MATCHes in most TUs; in hud_001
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
   variants. `harness/frontend/widgets/C_vt_003AB568.settext.cpp` includes `src/frontend/render/render_004.cpp`
   (+ a `g_font` definition, `// HARNESS-LINK: /FORCE:UNRESOLVED`) and gives the game's code. The real SetText is
   itself NONMATCHING (6), which did not matter: the caller needs its read/write/clobber summary and convention. An
   "XMM register tie, skipped" label on a FULL-MATCH function is a harness fault, not a tie.
2. **The naked /GL `_stricmp` is not always neutral** (correction to "esc689" rule 1): replaced by the opaque non-/GL
   form in five TUs, 0 lost, one better (0xEF600 427 -> 412), no gain. libleaf rows are safe to convert (0 lost in
   7 TUs) but only hud_016's was a match lever.
3. **Single escapes from `escadd.py --each`:** no MATCH gained; engine-wide singletons help alone (g_frameTime
   0x11F890 123 -> 91, g_font 0xF7C20 700 -> 631 / 0xF6DC0 1098 -> 1040 = their ltcgfull scores, g_audioTime
   0x15C130 889 -> 838, g_aiTuning in ai_014 0x16E5E0 96 -> 80, g_textBank + g_fontSmall 0xBC4F0 263 -> 245).
   Must stay unescaped: `g_k<addr>` float constants and plain state the game stores directly (playercarrumble
   g_k39B2B0, g_k3A69B4, g_audio3EBFD0, g_contactLock; ai_014 g_k3A2808, g_ai3F72D4; C_vt_003AB508 g_font).
4. hud_001: g_textBank alone is the 0x4F520 lever.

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
3. **Not on a function that is not FULL-BETTER**: hud_006 0x51230 24 -> 91 with the real SetText (its stand-in is
   tuned to it). fullscore.py decides, not ptrescape.py alone.
4. **The included TU can resolve other callees**: vehiclemodel + carstats.cpp moved 0x18DA00 19 -> 97. Score the
   whole TU (tuscore --cmp); rename unwanted functions away (`#define X X_unused` before the include, as in
   playercarrumble.math001.cpp) or copy the one leaf body.
5. **One real body is not always enough**: worldtime 0x1A1E0 180 -> 205 with only IntToWStr real (ltcgfull 153).
6. `_ftol2` as a non-/GL naked stand-in is neutral for render_009 0x38D10.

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
   it. Sublinks with unmodified source: camera/C_vt_003A93D0, camera/cameratuning, race/race_001, race/race_003,
   ai/ai_016, vehicle/vehiclemodel in game address order: KeyUpdate 0x1633F0 `push ecx; push ebx` (the game's pad);
   reversed: no pad. Of 19 vehicle objects only vehiclemodel (callers of KeyAcquire sharing Score 0x173790 / KeyLookup
   0x175570 with KeyUpdate) flips it. Before giving a function a dead aligned object for a pad missing only in
   ltcgfull, sublink its chain (target, callers up to the provider, other callers of its W callees) in address order
   and reversed: a pad that follows the order is not a source problem.
2. A function whose pad is missing although its callee carries CONV_ALIGN_NEED: a dead double in the target itself
   made its real aligned callers align for it (0x179FD0 SetupBoostFx, 0xE8B70 SetItemsOfType). Unproven whether that
   is the cause or masks an order effect (follow-up: remove and re-run --order addr). Not where the target has three
   or more W callees: the own object makes it a provider (0x174960 KeyAcquire gets `and esp,-8`).
3. A sublink root is an aligned context: alignment sublinks need the chain up to the real provider (CFlowPartState::
   Update 0x165940 and its caller's TU race/race_003).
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
   matter (order-only experiments over all 523 objects). 0x76010 Activate (callers 0x6AAC0 in flow/C_vt_003AC150,
   aligned, and 0x672C0 in flow/C_vt_003AC1E8, unaligned) and 0x8A730 UpdateOnlineScreen (0x96A90 in
   online/C_vt_003AC084, provider; 0x88CC0 in screens/screens_026): good with the aligned caller first, bad otherwise.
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
6. CMusicStream::Stop 0x155C00: ECX in every order tried, including address order; ESI only with audio_021 last and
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
5. The 8 TUs whose address range overlaps another's (render_006, C_vt_003B1108, C_vt_003B1188, playercarrumble,
   surfaces, fx_001, corona, score) cannot be ordered right by any whole-object order; the fix is the split.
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

0x5CA10 DrawGradientQuads (game_010.cpp) 863 -> 735, frame 0x454 as the game (ours was 0x464), 823 insns vs 825.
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

SFxCarRows::Func18A170 (0x18A170, world_001) 747 -> 653, instruction count 492 -> 496 (= the game's), harness
world/world_001 (0 lost). The streak loop was `CVec4 dir = SphereDir(yaw, pitch, ySquash); dir *= rad;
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
- **0x722C0** C_vt_003AC054::Open (screens_002): case 4 was text 0xFD and case 5 was 0xFC. The game's byte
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
- **CB3TableComponent::Func_ECB60 0xECB60** in BoardShow 0x8BD20 (screens_030.cpp), site 0x8BFC3: anchor c (s+8)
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
   the link's code (only cg1/render2d/render2d_005 moves the sublink score, 1783 -> 1547): a multi-object context.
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
   0x9D580 online, 0x5F0A0 game/eventrecords, 0xEAC60 widgets_007 twice). The same reasoning may explain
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

Refactor: the two tally numbers at 0x004D4960 have ONE declaration now, include/game/teamcrashtally.h
(`TeamCrashTally().m_numbers[i]`, the nested view f42d found); the stand-alone `extern int g_fe_4D4960[2]`
(screens_012, C_vt_003AB500) and the raw `(char *)&g_game + 0x2D7C0` (C_vt_003AC12C, loadscreen.cpp) are gone.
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
   count, and it moves the count's register.** CMusicPlayerImpl::Func_154A70 0x154A70 (audio/audio_020.cpp):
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
   - rocallee READONLY-WRITES on CVec4::Length 0x13C10 in camera/C_vt_003AA0C4: esc541's deliberate sink store
     (it keeps the call ahead of an opaque call); on CAudioStream::IsLoading 0x1CED70 the stand-in was simply
     an old opaque form: replaced by the 0x12-byte leaf body, neutral for 0x154A70.
   - ptrescape on NormaliseLook 0x40AE0 in physics_002: the real 0xAB-byte `extern inline` body in the stand-in
     file is neutral for 0x12FA40 (kept, it is the faithful callee).
   - diffiv MISSING on 0x194A80 (`mov ecx,0x739C80; sub ecx,esi`): a struct view at `&g_raceState - 0x504`
     with the racers at +0x528 compiles to the same code as `g_raceState.racers[i]` (the constant folds into
     the symbol's displacement); f42d's nested member worked because its symbol was another one. What is left
     to try is a real object at 0x739C80 for the whole TU.
6. **SpawnDebrisPiece 0x12FA40's last parameter is a bool in the game** (`mov al,[ebp+0x30]; test al,al`);
   `if (!(char)one2)` in the body alone scores 37 -> 35 in the harness. Not landed: the type has to change in
   all 10 declarations (5 TUs) together. Relink caveat found on the way: recompiling src/physics/physics_002.cpp
   into the build/ltcgfull_f42 snapshot loses 0x12F9B0 even with the body unchanged from HEAD (relinks f42g_r1
   with the byte test, f42g_r2 without: the same single loss), so a relink that replaces this TU cannot judge a
   change to it until the next full ltcgfull run; the cause (a header changed since the snapshot?) is open.

## f42i: per-arm loads, per-arm tail calls, int flag arguments, CVec2 globals (2026-11-28)

Front-end near misses, harness scores 31-150 (docs/research/batches/f42i.md). Two MATCHes and one large drop,
each from reading where the game LOADS a value, not from allocation levers.

1. **A value the game loads inside each arm is not a local.** Func_720B0 0x720B0 (frontend/screens/
   C_vt_003AC044.cpp, 106 -> MATCH). The game picks the cursor entry's flag with `mov edx,[0x556334]` (the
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
   MATCH. include/frontend/C_vt_003AB4C8.h has `SetItem(int, int, float)` and a forceinline bool overload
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
2. **A global through a named local, per site.** Func_25CC0 0x25CC0 (gamemodes_007): the game reads
   `g_session` into one register and the mode (+0x1B8) into another at its three ScoreFlags() sites; ours
   reused ECX at two. `void *session = g_session;` at the second site only: 35 -> 31; at the third 37; at
   the first no change; all three or one shared variable 33. An inline accessor, a typed view member and
   a local for the mode are the same code as the in-place read.
3. **Negative results.** 0x154A70 (audio_020, 28): eight source forms of the flow-target id test (helper
   around the whole test, id by value, reference, pointer, 64-bit switch, re-read global, two-dword
   struct) give the same 13 rows; the pointer's EAX / ECX choice is decided outside the test. 0x135900
   (vehicleaudioai, 40): f42g's plain-loop rule does not apply to a zero-register tie (8 loop forms).
   0x18FFB0 (vehicle_013, 64): the tail-merged `return false` block stays at the last source site with
   check helpers, check + read helpers (127), inverted arms (147) or a goto to a label in the first arm.
   0x166C90 (race_001, 63): the game loads both key indices before the first point; index locals in a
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
   source is build/agent_f42l/flow_018_twin.cpp; flow_018.cpp carries the note.
   Relink scoring caveat: replacing a TU whose function names also exist in another TU (FlowStepA / B / C in
   flow_003 and flow_018) reports them `lost` (tuscore `? (2 symbols)`: the replaced object's name no longer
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
   is seen as not writing memory (esc370's read-only shape; the callee is src/camera/camera_004.cpp),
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

Batch report: docs/research/batches/f43c.md. One landed case, AILanePoint 0x175390 (ai/ai_016, 108 -> 73).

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

Batch report: docs/research/batches/f43h.md. Pair: BuildFeTextRects 0xF6B40 (render_004) and its twin
FeTextRectsB 0x1C4FA0 (render2d_005).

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
   }`) does. RoadLinkReaches 0x178630 (ai_016): `CONV_EXPOSE(count)` for `CONV_STACK(count)` 120 -> 72, every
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
   - FeFindRowSource 0xE4E10 (widgets/C_vt_003AB500) 4 -> MATCH: `CONV_EXPOSE(flag)` as the first statement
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
`p + i`, `i + p`, `&p[i]` nor another destination expression changed it. In LobbyApiIdle 0x215CD0 the same strcpy
shape matches (`[edx+eax]`); its destination is `pUser + 0x18`, its source a local array.
(ea10e: the protoaries lea is solved, see the next section; the strcpy row is still open.)

## ea10e: a non-/GL static's parameter order picks its registers; base/index order; flat && chains

Batch ea10e (2026-11-28), src/eaonline: cryptrsa 3 -> 12 / 16, protoaries 11 / 11, eaonline_226500 8 / 10, tagfield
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
- Tail walk of a singly linked list: `for (pp = &head; *pp != 0; pp = &(*pp)->pNext) {}` then `*pp = node` (EaDnsAdd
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
in a branch: `int r = 1; if (total >= limit) { r = (BuddyApiProbeAll(p) == 0); } return r;` inlined into 0x212C60 gives
its `neg/sbb/inc; mov [esp+0x14],eax` (47 -> 34 with a two-return helper, 0 with the local). /Ob1 vs /Ob2 makes no
difference to the TU (76 identical scores), so the SDK marked these helpers inline (or used macros that expand to
the same IL); the exported getters at 0x211340..0x2113D0 are separate copies. In src: TU-local `static __inline`
helpers above their first caller, each documented as the inline copy of its exported twin.
- BuddyRosterIsInGame 0x211C80 52 -> 0: `int iIn = 1; unsigned f = p->pRec->uFlags; if (((Blocked(f) || Invited(f)) ? 1 : 0)
  | ((Pending(p) || Busy(f)) ? 1 : 0)) iIn = 0;` (the declaration order matters: uFlags first gives 3 regalloc rows),
  and the same inline helper in BuddyApiProbeLimit 0x212320 (59 -> 0 with rule 3) and BuddyApiDropOldest 0x212450.
- BuddyRosterSend 0x211CD0 24 -> 0: `if (Pending(pEntry) == 0 || ..)`.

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
BuddyApiProbeLimit 0x212320 16 -> 0); `iIndex = 0;` just before the count call when the game zeroes it after the push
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
  BuddyClientInviteReply 0x220460, BuddyClientAction 0x21F290 and BuddyClientRosterSend 0x21F320 read 3 / 2 / 2
  arguments, but BuddyApi passes 7 / 6 / 5. They are declared in include/eaonline/buddyclient.h with every argument
  the callers push. The callee's code doesn't change (cdecl, caller pops), and neither TU loses a match.

## ea16e: non-/GL cursors are local copies; a shared name copy is an inline function; a test in a flag local

Batch ea16e (2026-11-28, docs/research/batches/ea16e.md), src/eaonline: tagfield 14 / 27 -> 21 / 28, eaonline_226500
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
- **A two-word compare laid out "else arm last" is a flag local.** EaDnsStepUser 0x2265E0: the game's `cmp; jne
  lookup; cmp; je same; lookup ..; jmp; same: ..` came from `int bSame = (a == x) && (b == y); if (!bSame) {lookup}
  else {same}` (28 -> MATCH); `||`, `&&` with swapped arms, nested ifs and gotos all gave 28.
- **Byte swaps through a byte array.** SocketHtonl 0x214BF0 (`xor ecx,ecx; mov ch,al; movzx edx,ah` and a reload of
  the argument for the top byte) is `*(unsigned int *)aByte = x; return (((aByte[0] << 8 | aByte[1]) << 8 ..`, the
  mirror of the matched SocketNtohl 0x214C20; every shift / mask expression of x scored 25-31.
- **Loop variables: initialise and step in the game's order.** TagFieldFind 0x2134B0 (ea1's score 2): `for (pTag =
  pLast, pRec = pData - 1; ..; --pTag, --pRec)` with `aUpper[*pRec] != aUpper[*pTag]` MATCH; either change alone
  stays at 2 / 4.
- **Fresh-allocation zeroing through a pointer copy is memset** (`xor ecx,ecx; mov edx,eax; mov [edx],ecx;
  mov [edx+4],ecx`), also for 8 bytes: EaDnsCreate 0x2267E0 15 -> MATCH (ea8e / ea11e found 20 / 28 bytes).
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
(tuscore --cmp per TU): protossl 10 -> 13 / 16, cryptrsa 12 -> 14 / 16, cryptarc4 3 -> 4 / 5, eaonline_221e80 16 -> 18 / 20.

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
  MATCH (the `(unsigned char)` cast gave other registers and a byte add); EaCacheOldest 0x222340 `(ucClock -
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
  writes, so the source draws the test-stream byte into the character itself (`CryptArc4Apply(&g_Arc4Test, &ucChar,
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
  EaCacheTouch 0x222710 (94; ea20e suspected an inlined find helper): `iFound = -1; for (..) if (match) { iFound = i;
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
  RankQueryFunc_21AD80 0x21AD80 (`cmp -0x62; je; cmp -0x5c; je; sete`-tail for -91 / -7): `switch (iSel) {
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
stack local). BuddyClientInviteReply 0x220460 64: the game loads -3 into EAX before the switch range test and returns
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
the other way round (CTexDictNodes::AllocNode, already in hud_012.cpp).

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
   over the raw `..Constant4(0x70, p)`: with it in render_010.cpp another function precedes 0x38200. `tools/allocstate.py 0x<va> --drop ebx` scores a function in that state.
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
   (operator* costs 0x5AC20 its MATCH), copy constructors +20h but 0x5DFD0 or 14 functions of corona.cpp lost, an `int` local in the two channel accessors of 0x16C4B0 +20h. Reference accessors for casts,
   byte offset helpers, loop forms, declaration order, constants written as `/ 255.0f * 8.0f` (folded before numbering): nothing. No helper form was found that helps an open
   function and keeps all MATCHes.
7. **Two windows that overlap prove little.** The good shifts of 0x5CA10 (220h-280h) and 0x131F60 (1A0h-260h) overlap, but two unrelated windows of that width in 400h do so
   about one time in four. Compare the decisions, not the counts.
8. The match-only `* one` of 0x5AC20 is not about the count: without it 79 at 16 shifts and with every other operator form.

## m43y: equal beginnings, hidden references, and symbol numbers from dead first values (2026-12-25)

From 0x123FD0 (23 -> 0), 0x11D460 (592 -> 0 in the harness, 6 in the link) and 0x11C7C0 (599 -> 71), all in src/vehicle/playercarrumble.cpp. The order of attack that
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
6. A file's `static const float` values stand together in .rdata in source order, also those the code reads from the literal pool (0.48f: object 0x389DCC, read at 0x3B19E4): 0x389D90 .. 0x389DE8 looks like game_010's list (0.4, 0.5,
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

0x156AB0 (`CSkinData::Skin`) 45 -> MATCH in one build, plain C++. 0x16D420 (`AIAddSweptBox`) 259 -> 12, and 0 once three walks in `src/ai/ai_016.cpp` lose their dead assembler (merge item of batch n1x).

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

0x4B4D0 (`DrawBoostGlow`, src/render/C_vt_003AB368.cpp) 153 -> 0 in the harness, plain C++, 30 many-forms links. The steps in the order they were found, with the score that each left.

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

Both functions are in src/game/game_010.cpp: 0x5B670 PromptDrawB 239 -> 222, 0x5CA10 DrawGradientQuads 60 unchanged. Tools and logs: build/agent_n7x/ (clib.py, hx.py, rk.py, dist.py, notes.md).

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

0x5F0A0 SetupSingleRace 59 -> MATCH (src/game/eventrecords.cpp), 0x1BB6B0 CLobbyClient::QueryPlayers 31 -> MATCH (src/cg1/online/C_vt_003AC6F8.cpp), both plain C++ with the old pins gone. Tools: build/agent_n12x/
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

0x16D420 AIAddSweptBox: 0 in the harness, 141 in the whole-program link -> 0 in both (the link with one line in audio_014.cpp; relink n11x_a: gained 1, lost 0). 0x4A470 BoostFlameSide3 106 -> MATCH.
Evidence in batches/n11x.md, tools in build/agent_n11x/.
1. **Wrong only in the link and no object is guilty: the inliner's thresholds.** Exchanging stand-ins for real bodies led nowhere: the score followed the AMOUNT of code (ai_014 + ai_016 alone 4, 141 from the 94th object
   on; 8,000 synthetic loop functions do it as well, 128,000 data symbols or 8,000 empty functions do not). The thresholds fall with the size of the program (esc27), and this driver had no `/d2` line. First test for such a
   function: one harness build with `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"`. If it shows the link's score, keep the line and repair the source against it.
2. **A call whose result nobody uses leaves its code only where it is expanded.** The game computes a length at 0x16DEEE..0x16DF26 and drops it. With `float len2 = right.Length(); (void)len2;` the call stays a call at the
   game's thresholds and is then deleted as unused: 13 instructions missing. `static __forceinline float LengthV(const CVec4 &a) { return a.Length(); }` keeps them (141 -> 0). `right.Length();` 143, dividing by it or
   multiplying with it 141.
3. **The order of two neighbouring reloads can hang on a literal in another file** (0x16D7EE, 2 in the link only). A float value has one home in the program, given by the first function compiled that needs it in memory:
   a named constant or a literal `__real@..`. SoundCurveSetDefaults in audio_014.cpp wrote 500.0f, the game reads the named 0x3A2808 there. The literal is one symbol more in front, 0.015258789's component moved from
   #3f to #40, its live-range number changed and the reloads changed places. fl.py lists the game's readers of a value with the address each one uses, homes.py the function that gives a value its home in a link.
4. **A slot order that the final code's references contradict shows code written in both arms** (0x4A470 106 -> MATCH, plain C++). References are counted before equal tails are joined (s1x rule 2). The game's 4-byte slots
   are uScale, fade, len, x0; uScale and fade have four references each in the final code, and fade reaches its fourth first, so the sort would put fade in front. uScale must have been counted at least five times: one of
   its uses stood in both arms. `u = (x - xs) * uScale` at the end of each arm gives the slots and, with them, all registers. Method: list the game's slots with their references, sort them by s1x's rules, and ask
   at each disagreement which reference is missing (build/agent_n11x/gs.py prints game and ours side by side).
5. **Do this before any search over statement orders.** 29,480 forms with that use behind the join never had the registers. Solving w16a's keys for the block counts gave a true condition on them, but my reading of it
   (two values that are memory objects) was wrong: moving one use into the arms changes counts and savings of several blocks at once. Compile-only searches stay useful for the last step: 120 head orders in 2 s found the
   one with no wrong row (cc11.py, shp.py, tr11.py, lst11.py; about 2,000 forms of a 150-instruction function in 13 s and 100 MB; n9x's method).

