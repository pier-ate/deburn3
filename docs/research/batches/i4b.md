i4b (Opus): rendering, the large drafts (after i1b, i2b, i3b). STATUS: finished
0 new MATCH, 2 improved, 0 lost. Whole-program relink over build/ltcgfull_i3: 3838 -> 3840 (gained 0x15A60, 0xC28B0; lost 0).

va | size (insns) | status (harness old -> new) | attempts | note
0x3C8A0 | 842 | NONMATCHING 696 -> 1 (applied) | ~60 by hand + ~1,470 climbed | CGraphicsManager::Construct. One row left: 0x3CB23 `mov esi,[edi+ecx+8]` in the third image's register loop, ours `[ecx+edi+8]` (SIB order). See rules 1-3
0x4A470 | 150 | NONMATCHING 120 -> 109 (applied) | ~2,300 climbed | BoostFlameSide3, now tidy: corner pairs written by one helper. Left: c / yT / the 1.0f temporary in XMM7 / 6 / 4 in the game, 6 / 4 / 7 in ours
0x48C00 | - | NONMATCHING 566, src unchanged | ~2,600 climbed | generator's best: masked rows 226 -> 203, but plain 701, so not applied. See notes
0x459C0 | 295 | NONMATCHING 196, src unchanged | ~2,100 climbed | 152 only with a second name for the pooled 0.0f (g_k3B16E0), which is not allowed; best allowed form 198. See notes
0x33740 | 441 | NONMATCHING 128, src unchanged | ~330 climbed | the draft is the best of two generators. See notes
0x32020 | 226 | NONMATCHING 184, src unchanged | ~1,950 climbed | masked rows go 77 -> 65, but plain 188, so not applied. See notes
0x3AAD0 0x17C170 | - | read and compared, no build tried | 0 | leads below
0xF31E0 0x41EC0 0xF9CE0 0x41480 0x4B4D0 0x4A740 0x32930 0xF5D50 | - | masked difference counted only, not attempted | 0 | counts below
The small list (0x365D0 0x2F650 0x488A0 0x461C0 0x34130 0x2EF90 0xF59B0 0x43FC0 0x17CBB0) | - | not attempted | 0 | turns went to the large ones

NEW RULES
1. (0x3C8A0, 696 -> 1) `movzx eax,al; and eax,1; cmp eax,1; sete al` where ours has `and al,1; dec; neg; sbb; inc`: the masked int has one more use
   that leaves no code (here an argument the callee never reads: OpenRenderWare(videoFlags, widescreen == ..)). That use also keeps the constant 1 in a
   register, which changes who wins EBX, and `this` then arrives in EAX instead of on the stack.
2. Undefined driver globals and callees share one address under /FORCE:UNRESOLVED and so look like one object: 164 of 0x3C8A0's 696 points. Define the
   data (graphicsmgr.data.cpp) and stand-ins first. foldaudit.py had shown the row only as `other = 0`.
3. One helper called out of line in one expansion and expanded in the others = two helper copies in our source (CopyFirstResourceImage calls Fixup,
   CopyResourceImage expands it).
4. (0x4A470, one case only) A climb over a generator whose units are whole corner pairs (PutPair(point, x, y)) beat one over single stores (109 against
   120) and gave readable code: put the natural unit in the generator first.

NOTES FOR THE NEXT ROUND
0x48C00: the game's frame 0x2E4 comes with `pts[i * 6 + k]` / `uvs[i * 6 + k]` and no q / t pointers. The game also keeps five pointer induction variables
  (&pts[0].y, &pts[1].y, &pts[4].y shared with pts[3].y, &uvs[0].y, &uvs[2].x) and counts [esp+18] down from 3. Not reproduced by 2-D arrays, struct
  arrays, triangle structs, n += 6, walked pointers, or CVec2 constructor / Set / field stores.
0x459C0: the 0.0f register. The game loads 0.0f into XMM0 for f20 and `last > 0` only and compares the blend with memory (0x45C42); ours keeps it in
  XMM6 throughout. 0x40AE0's stand-in keeps the pointer (ptrescape: ESCAPES-OURS); the real body (render/normaliselook_real.h) was not tested.
0x33740 and 0x32020 share one lead: the game copies the LEFT operand and multiplies the copy (`mov ebx,[g]; imul ebx,edi`; `movss x1,[sn]; mulss x1,x2`),
  ours copies the other factor. Not reproduced by: a named copy with *=, by-value and by-reference helpers, a struct of the factor, an array of the channels.
0x32020's first index loop keeps two bases (EDI, EBX); ours folds the second to base + 8. Local types, operand order, helpers and `b = a + 8`: no change or worse.
0x3AAD0: the game keeps M.row[3] in XMM2 across joins (reloads at 0x3ACAC, 0x3AD3E) and has 16 more bytes of frame ([ebp-0xb0] against [ebp-0xa0]).
0x17C170: matrix pointer in EAX; sphere.z stored after `cmp cl,4` (0x17C2AD); case 4 loads g_slotCars[other].car before the byte store (0x17C801);
  0x17CA5D in AL; 0x17CB3C `pt` in EAX. Rule 1's kind of unread argument is untested there.
Masked difference rows (game / our instructions): 0x3AAD0 18 (311/310), 0x17C170 32 (610/610), 0xF5D50 113 (499/498), 0x32930 146 (191/192),
  0x4A740 157 (319/322), 0x4B4D0 164 (549/551), 0x41480 213 (444/438), 0xF9CE0 227 (419/414), 0x41EC0 439 (503/505), 0xF31E0 558 (2094/2075).

BEHAVIOUR BUGS: none found.

CHECKS
progress --force and tuscore --cmp against the start: render/graphicsmgr 0 lost, render/C_vt_003AB368 0 lost, render/water, render_004, render_006, render_010
  no change. radialblur 25/28 and render_016 2/2 build after the header change (no start score saved for those two). The other TUs that include
  render/graphicsmgr.h were not re-run in the harness; the relink used the snapshot's objects for them.
Relink build/relink/i4b (one of two allowed), both changed TUs replaced: gained 0x15A60 CB3Game::Init and 0xC28B0 (C_vt_003AB5B8, which I did not touch;
  cause not looked into), lost 0. 0x3C8A0 in the link: 665 -> 149 by dllcmp; its masked listing shows the SIB row and the gamma-ramp table's address, the
  rest of the 149 was not explained. 0x4A470 109.
annbind, switchcheck, constset, fieldcheck, foldaudit on the two functions: nothing. argroles paired 3 call sites in one of them: nothing.

FILES
src/render/graphicsmgr.cpp, src/render/C_vt_003AB368.cpp
include/render/graphicsmgr.h (one added overload declaration; the comment on the old one changed)
harness/render/graphicsmgr.drv.cpp (includes src/cg1/movie/movie_002.cpp for the real CreateFromRasters)
new: harness/render/graphicsmgr.data.cpp, harness/render/graphicsmgr.crt.nogl.cpp

MERGE ITEMS
include/render/graphicsmgr.h: delete the superseded `void OpenRenderWare();`; the function is now OpenRenderWare(int videoFlags, int widescreen).
config/symbols.csv: 0x3C8A0's callee OpenRenderWare is now ?OpenRenderWare@CGraphicsManager@@QAEXHH@Z, if the row carries a mangled name.
harness/render/graphicsmgr.align.cpp and graphicsmgr.d3d.cpp are stale placeholders.

UNSAFE FORMS: none. OpenRenderWare's two parameters are never read (needed for rule 1); harmless in the PC port.
SPLIT CORRECTIONS: none. SYMBOLS ROWS: none.
