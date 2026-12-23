i7v (Opus): vehicles, traffic, world, game modes: the functions i5v / i6v did not reach
STATUS: finished. No new MATCH, 0 lost, 2 improved.

va | size | status | attempts | note
0x10AC20 | 426 insns | NONMATCHING 213 -> 48 | ~1,900 this round + 2,069 earlier | code complete (426 / 426 insns, the game's frame); left: stack slots and one `lea esi` a row early. Harness number needs merge item 1 to hold in the link
0x123FD0 | 938 insns | NONMATCHING 372 -> 345 | ~330 | wheel records indexed at each use, dy named, up row through a null fold, comp before y1. Left: damp / vel / wheel-model pointer slots, CL against AL for the first count. `bool doImp` gives 322 but the game stores an int: not taken
0x126520 | 483 insns | NONMATCHING 54 | 116 | stack slots only. v or keep in vel / f / g / P, Length forms, R per scope, hinge in vel / f: 54 at best
0x10FCE0 | 371 insns | NONMATCHING 89 | 328 | 85 on the climb's fast measure before and after: d1 / d2 / w forms, operand orders, shared or separate vectors all equal or worse
0x11D460 | 1,291 insns | NONMATCHING 674 | 169 | indexed wheel records, `fl` in the airborne loop, declaration orders: 674 at best. Read in part, not restructured
0x166C90 | 56 insns | NONMATCHING 10 | ~200 | plain argument read: every row right except ESI / EDI (ctx against the table row pointer); that form costs seven neighbours their MATCH
0x167150 | 65 insns | NONMATCHING 27 | ~200 | static __stdcall callee, parameter orders, flag / timer forms: 26-27, not applied
0x1B58E0 | 162 insns | NONMATCHING 47 | ~170 | volatile second read of m_pending with every accumulate form: 54 at best
0x111750, 0x121B50, 0x122830, 0x19D400, 0x1A20F0 | read only | 0 builds | source, notes and diffs read; my ideas were already in their notes
0x11ECF0, 0x112E70, 0x1AB820 (item 3), 0x115130's harness gap (item 4), item 5 | not attempted

Of the 11 functions in item 1, six were worked with builds (0x166C90, 0x167150, 0x1B58E0, 0x126520, 0x10FCE0, 0x123FD0) and one of them improved; five were only read. The order asked for at least seven.

MATCHING RULES
1. A plain function whose callers reload spilled values after the call is a COMDAT in the game (esc514 again): TransformPointsSSE
   0x38C00 as `extern inline` moves CollideHulls 0x10AC20 213 -> 115 with nothing else changed.
2. A field the game loads and stores but never reads (hull +0x00 at 0x10AC57 / 0x10AC70) is kept by one volatile local per
   load, declared at the load's place; with it the pointer locals and the frame agree (109 -> 48 with rule 3). One volatile for both: 133.
3. A result that the game copies straight after the call wants a named vector assigned from the call (`worldDirA = f(..)`), used directly
   in the next expression. A const reference plus a copy into the final vector is a different slot layout.
4. `up` through `(m ? m : 0)->row + 1` takes a scratch register without an instruction (i6v rule 1): 0x123FD0 355 -> 352.

MERGE ITEMS
1. src/render/render_008.cpp (not mine): TransformPointsSSE 0x38C00 as `extern inline __declspec(noinline)`. harness/vehicle/vehicle_004.drv.cpp
   already has that form, so until render_008.cpp follows, the harness score of 0x10AC20 is better than the link's. See LINK below. The TUs whose harness includes render_008.cpp
   (assets/assets_004, assets/assets_005, render/render_008) were NOT re-run with it.
2. KeyLookup's `idxHint` parameter (0x166C90's callee) is not a real parameter: LTCG drops it and its value makes no difference.

BEHAVIOUR BUGS: none found. storec --sites, constset: 0 rows for 0x10AC20 / 0x123FD0 / 0x11D460 (storec also 0x126520).

UNSAFE FORMS: none. The two volatile locals in CollideHulls are plain reads (MATCH_VOLATILE).

CHECKS: progress.py --force and tuscore against the saved baselines for both changed TUs: vehicle_004 11/13, playercarrumble 48/56 at score 0, 0 lost.
switchcheck: nothing. annbind: exit 0. argroles on 0x10AC20 and 0x123FD0: 54 paired call sites, no crossed argument.

LINK: one relink (build/relink/i7v_a, --dir build/ltcgfull_i5) with both changed TUs plus a scratch render_008.cpp that has merge item 1
(build/agent_i7v/rl/render_008.cpp): 0x10AC20 213 -> 48, 0x123FD0 342 -> 314. No function gained. relink.py prints 3878 -> 3880 and
"lost 1"; neither is a real change:
 - the total counts the scratch render_008.cpp's 3 functions a second time (3878 - 1 + 3);
 - the lost one, 0x1314D0 PartMeshRefit, is "not emitted" only because i7p's uncommitted physics_002.cpp changed the annotated
   parameter order; dllcmp gives score 0 for it in this link and in the snapshot.
The link was made only WITH merge item 1; without it 0x10AC20 was not measured in the link.

FILES CHANGED: src/vehicle/vehicle_004.cpp, src/vehicle/playercarrumble.cpp, harness/vehicle/vehicle_004.drv.cpp
Tools (scratch, build/agent_i7v): cd.py (coordinate descent over a gene spec: every option, every position of every ordered item, then pairs), mk.py.
Symbols: none proposed.
