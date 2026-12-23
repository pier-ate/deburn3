i1p (Opus): physics (corona too), camera, cg1/math, core
STATUS: finished; 7 new MATCH, 1 improved, 0 lost in the harness

va | status (harness old -> new) | link | attempts | note
0x15D7C0 | MATCH, 15 -> 0 | | ~300 (climb; MATCH at build 6) | sum as one __m128 tree (rule 1)
0x15D340 | MATCH, 29 -> 0 | | ~560 | rule 1, plus Length's result used by reference, operator-'s read via a pointer to the temporary
0x11D90 | MATCH, 22 -> 0 | | ~6,000 (micro) | QuatRight through GetX() .. GetW() (rule 2)
0x17E490 | MATCH, 14 -> 0 | | ~8,000 (micro) | PlacementDirection, the same
0x11B10 | MATCH, 6 -> 0 | | 50 (micro) | CMatrix::GetQuat, every element through GetX() / GetY() / GetZ(); core/vec4.cpp is now 19/19
0x181A80 | MATCH, 27 -> 0 | | 40 (sweep found it at build 7) | `float wd = r2.GetY()` for `r2.y` in the clamp (rule 2)
0x186030 | MATCH, 6 -> 0 | was 6 in ltcgfull_h20 | 32 | it had drifted: the ledger said MATCH, base_i and the worktree 6. V0's three stores before Q2's (rule 4)
0x130C80 | NONMATCHING, 80 -> 22 | | ~70 | heights through GetY() / SetY() (32), dot arguments through SubDirect (22); the 0.05 of the width tests left
0x13D10 | NONMATCHING 76 | | ~19,000 (micro) | CQuat::ToMatrix (app_001.cpp, header core/matrix.h): 64 at best with accessors, not kept
0x15C130 | NONMATCHING 210 unchanged | | 336 climbed | toggle, pose pointer, tail, pitch, sum and product forms: none better
0x1834E0 | NONMATCHING 120 unchanged | | 21 | setters, SetRange helpers, accessors 120-285; `start` has ESI where the game keeps pos
0x131F60 | NONMATCHING 213 unchanged | | 19 | SubDirect / AddDirect, colour helpers, row pointer, load order: 213 or worse
0x12E4D0 | NONMATCHING 235 unchanged | | 17 | accessor / setter / direct sweep
0x1B24A0 | NONMATCHING 46 unchanged | | 50 | by-value getters for verts / dims / end, verts in a struct, declaration places: 46 or worse
0x1AFC90 | NONMATCHING 10 unchanged | | 60 | accessor and by-value sweeps
0x184BE0 | NONMATCHING 38 unchanged | | 27 | accessor / setter / direct sweep, all combinations by base
0x183140 | NONMATCHING 6 unchanged | 79 in the link | 14 + 20 | order of the four ranges' set-up: 6 or worse
0x1AF280 | NONMATCHING 8 unchanged | | 39 + 38 | StoreSide through accessors / by-value normals / orders, block swaps
0x1807C0 | NONMATCHING 3 unchanged | | 7 + 10 | colour bytes through by-value accessors, by-value sweep
0x12B390 | NONMATCHING 372 | | 16 | 371 with every Vec4Add direct, not kept
0x132950, 0x12D640, 0x1634A0 | not attempted | | | notes and diffs read only: 6,000 orders, the wrapper trade-off and h16a's forms are already recorded

RULES
1. ONE TREE. `mulps xmmA,..; movaps xmmB,xmmA; <xmmA loaded with something else>` = the product is a temporary of ONE __m128
   expression tree (`_mm_add_ps(_mm_add_ps(acc, a), mul(b, k))`); CVec4 operators / Vec4Add nests never give the copy. Bind the whole
   to `const CVec4 &sum = CVec4(tree); acc = sum;` so the later code stays separate. 0x15D7C0, 0x15D340, also 0x18AB50 (h1b).
   The small form of it: Vec4Sub's named result (`CVec4 r; r.v = ..; return r;`) cuts the tree; `return CVec4(_mm_sub_ps(a.v, b.v))`
   (SubDirect) keeps it, which gives the game's `subps xmm0,..; movaps xmm1,xmm0` in front of a Dot (0x130C80, 32 -> 22).
   build/agent_i1p/scancopy.py lists every site (NONMATCHING ones: 0x32DC0 0xB53F0 0x10A490 0x1121F0 0x11C7C0 0x11D460 0x126520
   0x136610 0x15C130 0x16D420 0x171E30 0x1807C0 0x184BE0 0x1AF280 0x1C8870).
2. THE ACCESSORS. `v.GetX() * v.GetX()` is not `v.x * v.x` to VC 7.1: every by-value accessor result is a value of its own. The
   compiler then (a) keeps the WRITTEN order of float sums, which it canonicalises for plain member or array reads, (b) makes an extra
   register copy (`movaps xmm1,xmm2; movaps xmm3,xmm1; mulss xmm3,xmm1`), (c) picks other homes. 0x11D90, 0x17E490, 0x11B10 and
   0x181A80, left at 22, 14, 6 and 27 by thousands of climbed forms, match with the plain formula written through GetX() .. GetW();
   0x130C80 80 -> 32. One read can be enough (0x181A80: `float wd = r2.GetY()`, then changed in place).
   Where to look: a sum's operand order or XMM homes around vector components. Of ~100 unmatched functions with component reads
   swept so far (build/agent_i1p/accall.py, scores up to ~62) only 0x181A80 moved, so it is a precise rule, not a general lever.
3. Leaf functions: put 50-250 bodies into one translation unit (build/agent_i1p/micro.py + tape.py): ~70 forms a second.
4. CONSTANTS RELOADED AFTER A CALL (`xorps xmm2,xmm2; movss xmm3,[1.0]` at a join) come back in an order that follows the earlier
   stores: which vector set-up comes first (0x186030: `V0 = (0, 1, 0)` before `Q2 = (r, 0, r)`). Swapping whole blocks of stores
   finds it; stmtsweep.py, which moves one statement at a time, does not. build/agent_i1p/blk.py TU 0xVA does block swaps.
5. No effect anywhere: wrapping every member / element read in a by-value template (build/agent_i1p/acc3.py), 32 functions of score 1-4.

MERGE ITEMS
- docs: rules 1, 2 and 4 for docs/research/ltcg-matching.md and docs/RULES.md (left to the coordinator's wave digest).
- tools/webbuild.py: nothing needed for 0x15D340's pointer to a temporary: the source has an `#else` with a named copy.

FILES CHANGED
include/core/vec4.h (added GetW, SetX, SetZ), include/core/matrix.h (QuatRight and GetQuat bodies, same formulas),
src/core/vec4.cpp (annotations), src/camera/C_vt_003AA0C4.cpp, src/physics/corona.cpp, src/physics/physics_002.cpp

BEHAVIOUR BUGS: none found; no change of behaviour.

LINK EFFECTS (one relink of ltcgfull_h20, log build/agent_i1p/relink.log; 11 sources replaced: corona, physics_002, C_vt_003AA0C4,
boottask, cameratuning, C_vt_003A9384, C_vt_003A93BC, C_vt_003A93D0, players, carstats, core/vec4): 3,799 -> 3,806.
All seven new matches hold in the link, 0x186030 included. Also gained: 0x5F4A0 and 0xBA6A0. Lost: 0xB4B10 (a known layout flipper,
PROGRESS.md esc682 .. esc693) and 0x66C40 (flow_004.cpp, a file I did not touch; cause NOT checked). 0x183140 stays 79 in the link.
RULE BROKEN: this relink was started with 2.3 GB free (the limit is 2.5) while another session's Link.exe (PID 52464) was running:
the check and the start were in one command, so its result was not acted on. The link finished and scored normally; if another
session's link failed for memory around 22:55-23:00 on 23 December, this is a likely cause.

CHECKS
Full progress.py --jobs 2 (the headers reach most TUs): 3,830 matched in the shared worktree (other agents' work included), no DRIFT,
no ERROR. tuscore.py --cmp of every TU in build/coord/base_i: 0 lost, 0 worse (build/agent_i1p/cmpall.log).
switchcheck: all SAME. constset: no difference. argroles over the eight changed functions: no crossed argument.
The three tree-wide sweeps (accall.py, acc3all.py, blk through sweepall.py) were stopped before their end; 98, about 32 and 19 functions done.
