i6w (Opus): SatNav, globe, options and prompts widgets, second pass over the large functions
Result: 0 new MATCH, 6 functions improved, 0 lost in the harness, 1 behaviour bug fixed.
Baselines: build/agent_i6w/<478..5D0>.base.json (tuscore.py --save before any edit).

va | size | status | attempts | note
0xDB4E0 | - | NONMATCHING 527 -> 363 | ~40 | plain GetLayoutBoxPosAt (480), `sc = a * b; sc = sc / c;`, event arm's flag store in its own break-out block, real GetTrackInfo in the driver; behaviour bug fixed (below). Left: the game gives each by-value call result its own slot (frame 0x74, ours 0x54)
0xD8530 | - | NONMATCHING 330 -> 205 | ~35 | insns 1190 both: `l7 << 4` in the bar loop (249), the list's fields on `this` from a byte offset (205). Left: slots 8 apart, `mov eax,esi` before the region switch, the tile loop's base
0xC6720 | - | NONMATCHING 505 -> 395 | ~45 + 500 generated | last LerpCall's result bound to a const reference before the store, tint before white, TurnBlend's share in place, `x * 360` in a local
0xDC3E0 | - | NONMATCHING 191 -> 149 | ~28 | title text in a local before PickSetText
0xEFF90 | - | NONMATCHING 58 -> 24 | ~50 | case 2's value box written back through m_lists[1][i], not `box` (58 -> 24 with one if / else for the flash value). Left: the 3/4 loop's float slots and add order
0xD77A0 | - | NONMATCHING 109 -> 82 | ~680 generated | one function-scope `h` and `text`, named origin, text scale stored in place; only slots left
0xD6D20 | - | NONMATCHING 111 | 33 | the known-entry arms: event arm first has the game's layout but another register for entryPtr (152); no form gave both
0xDA0B0 | - | NONMATCHING 81 | 22 + 35 generated | pt / size slots never swap; `off` built by a constructor 310, caption offsets as a vector 117
0xC4AC0 | - | NONMATCHING 119 | ~33 | ours keeps two zero registers, the game one (EBX)
0xC5B20 | - | NONMATCHING 109 | 40 | the i4v copy (kIcon6Pos by copy) was read: safe, but it scores 114 in the full TU, so not a gain. Setting uv1 before uv0 for icon 6 only gives 100: not applied, it needs a second copy of FeIconSprite
0xB8BC0 | - | NONMATCHING 49 | 11 | text in a local, sprite in a local, helper, slot reference: 134-174
0xEF600 | - | NONMATCHING 14 | 6 | the text pivot in one of the shared pairs: 14 at best
0xD4C80 | - | NONMATCHING 243 | 0 | diff read only, no edit tried (h16w logged about 1150 builds)
0xDAED0 | - | NONMATCHING 1 | 1 | the twin there is neutral
0xC28B0 | - | MATCH (kept) | 1 | FreeInLayer removed, the header's FreeInline used; still matches in the harness and in the link
0xD5AD0 0xDDCF0 0xC8F10 0xC24E0 0xDF960 0xD3060 0xC9B00 0xD4080 0xD6980 0xE0250 0xCA8F0 0xC9460 0xC1BD0 0xE0740 | - | not-attempted | 0 | no new idea

== Behaviour bug fixed
0xDB4E0: the event list panel's tint.w is 1.0f (the game stores the same 1.0 register in all four, 0xDC1B8..0xDC1D0); ours was 0.0f, so the panel was invisible.
Checks: switchcheck clean on 4D0 / 4C8 / 530; constset reports no differing constant on the six functions; argroles run on DB4E0, DC3E0, D8530: no crossed arguments.

== Rules (candidates for ltcg-matching.md)
1. `x << 4` and `x * sizeof(16-byte struct)` are not shared by VC's CSE. Where the game computes the same index twice and ours keeps the first in a slot, write one as a shift (0xD8530 330 -> 249; `(unsigned)x * 16u` and a renamed local do not help).
2. When the game copies a whole CVec2 back with integer moves after changing x, and `p->pos = tmp` makes ours store the float directly, reach the target again through its array (`list[i]->pos = tmp`) instead of the kept pointer (0xEFF90 58 -> 24; ten copy helpers gave 62-203).
3. A by-value call result that is then stored in a member: bind it to a `const T &` first (0xC6720 489 -> 405, the generated edit; one site).
4. `sc = a * b; sc = sc / c;` when the game stores the product back into the variable's own slot (0xDB4E0).
5. The text pointer in a local before an inlined SetText that takes CVec2 temporaries (0xDC3E0 191 -> 149). It does not carry over to 0xB8BC0 (139-174).
6. A stored flag duplicated in one arm only: that arm sets it and breaks out, the other paths share one store (0xDB4E0 392 -> 378).
7. Member stores through a pointer local to the struct, or through `this`: check the game's base register. 0xD8530's list pointer cost 44.

== Links (tools/relink.py on build/ltcgfull_i4, 3,864)
All changed files plus C_vt_003AB480 (build/relink/i6w_all): 3,862. Gained 0xC5670 (C_vt_003AB480, i5w's change). Lost 0x3D690 and 0x103F50 (known artefacts of this snapshot) and 0x186030.
Which file moves 0x186030 (corona.cpp untouched):
  C_vt_003AB480 alone (i6w_480): 0x186030 matches; gained 0xC5670, lost only the two artefacts (3,863)
  camera_003 alone (i6w_cam): 0x186030 matches (corona.cpp 45/54 as in the snapshot; the DLL was scored for corona.cpp only)
  C_vt_003AB4D0 + camera_003 (i6w_4d0): 0x186030 lost (3,861)
So C_vt_003AB4D0 moves it. This is the current 4D0 (i5w's and this batch's edits together); i5w's version alone was not linked.
4D0's functions in that link against the snapshot (which predates i5w's edits): 0xDB4E0 749 -> 481, 0xDC3E0 1149 -> 132, 0xD8530 573 -> 221, 0xD77A0 109 -> 82; 30/45, 0 lost.
Lerp 0x485F0 as `extern inline __declspec(noinline)` (scratch copy build/agent_i6w/render_026.cpp, link i6w_lerp, not applied): 0xDB4E0 481 -> 399 in the link, no other 4D0 function moves, and no function is lost beyond i6w_4d0's three. relink.py also lists 0x485F0 as lost there: false, dllcmp scores it 0 (the annotation is bound through the scratch path).

== Merge items
- screenlayout.h / camera_003: GetLayoutBoxPosAt duplicates GetLayoutBoxPos. The game has one copy with five call sites (0xDAF87 0xDB0A6 0xDB5DF 0xDB914 0xDBA90); using the twin in 0xDAED0 too is neutral, so the 0x158840 annotation and the camera driver could move to it.
- render_026.cpp (i5b's folder): Lerp 0x485F0 as `extern inline __declspec(noinline)`: tested in one link, worth applying (0xDB4E0 481 -> 399 there, nothing lost). Its harness TUs were not re-run.

== Files changed
include/camera/screenlayout.h (one declaration added), src/camera/camera_003.cpp (its definition)
src/frontend/widgets/C_vt_003AB4D0.cpp, C_vt_003AB4C8.cpp, C_vt_003AB530.cpp, C_vt_003AB5B8.cpp
harness/frontend/widgets/C_vt_003AB4D0.daed0.cpp (real GetTrackInfo)
Re-run in the harness: 4D0, 4C8, 530, 5B8 and camera_003. NOT re-run: the other TUs that get screenlayout.h through core/hconst/h5.h (the header only gained one function declaration); the next full progress run covers them.
Unsafe forms: none. Symbols: none. Split corrections: none.
