i8w: SatNav, globe, options and prompts widgets, fourth pass (Opus)

COORDINATOR NOTE: 0xE0740 did not land as a match. The form that scores 0 in the harness scores 116 in the whole-program link;
the second read placed in front of FindEventVehicle scores 2 in the harness and 32 in the link (before: 21 and 51) and is the one
in src/. So this batch has 0 new matches. Both merge items at the end are done.

Totals: 1 new harness MATCH (0xE0740 21 -> 0), 4 improved (0xEFF90 16 -> 5, 0xD4C80 243 -> 157, 0xC4AC0 119 -> 82; 0xEF600
14 -> 11 came from i7t's stand-ins), 24 functions worked and 3 read only, 0 harness MATCH lost. Item 4 done in my files.

va | status | attempts | note (cause of the first differing row)
0xE0740 | MATCH (21 -> 0), HARNESS ONLY | ~230 | the selection expression written again in the status lookups and in the lock test. See "0xE0740 in the link".
0xEFF90 | NONMATCHING 16 -> 5 | ~800 | (1 - t) * 320 written out at the bar and in the loop (10), the column through a const reference (5). Left: two load orders in case 5's loop preheader, two SIB orders on items[i]+0xD, `cmp [i],keep`.
0xD4C80 | NONMATCHING 243 -> 157 | ~380 | hint local read through kHintOrder[i] while slot comes from `ord`; the slot's text re-read through SlotText; NextHint inline; one local for the scaled sprite. Left: loop values (game i-1, 10-i, &kHintOrder[i]). Not kept: loop counted from -1 (155), j / e without a value (146: j would be read unset, esc632).
0xC4AC0 | NONMATCHING 119 -> 82 | ~370 | `extra` has no start value, every case sets it: the constant 0 gets EBX. Left: the title loop loads text[i] three times in the game; text[1] before `extra` in case 15 (the game's order scores 112 here).
0xC9460 | NONMATCHING 19 | ~730 | the game tests +0x28 before the time step (step in both arms, hoisted); that form matches all but one extra movaps, score 34.
0xD4080 | NONMATCHING 9 | 48 | x / half in XMM1 / XMM0 exchanged.
0xB8BC0 | NONMATCHING 49 | 41 | second prompt block: the game keeps v1 in EDI and the new sprite in EDX, ours reloads m_sprites[2].
0xD6D20 | NONMATCHING 111 | ~68 | the game reloads entryPtr from [ebp+8] at the status head; event arm first gives its block layout but 152.
0xDF960 | NONMATCHING 6 | 33 | lea of FormatInt's destination before the fmt push.
0xC8F10 | NONMATCHING 2 | 36 | dead icon index register reused for the texture (EDI), game EDX.
0xD5AD0 | NONMATCHING 2 | 117 | SIB order of the second free's lea in both loops.
0xDAED0 | NONMATCHING 1 | read, 1 form | second box result's slot (tint's in the game, zero's in ours). Now calls GetLayoutBoxPosAt (item 4), still 1.
0xDDCF0 2, 0xC24E0 2 | read only | - | `parent` through ECX / EAX; lea of &zero in EAX / ECX.
0xC1BD0 | NONMATCHING 20 | 36 | the table header's three array addresses are formed first; a SetLogTable inline (3 parameter orders x 10 store orders) and named pointers in 6 orders: 20 at best.
0xC9B00 8, 0xCA8F0 16, 0xD3060 6, 0xD6980 11 | unchanged | 54 / 32 / 48 / 38 | accessor sweeps, causes: two walked pointers' order; constant loads against size.y; one lea a row early; the last sum's store order.
0xE0250 11 | read only | - |
0xEF600 | NONMATCHING 14 -> 11 (i7t's stand-ins) | 76 | only the reload order of 0.5 / pivX / xr after the type 5 call; pivot, digits and declaration forms: 11 at best. Its unresolved names do not touch those rows.
0xDC3E0 | NONMATCHING 40 | 54 | XMM3 / XMM4 exchanged from the third image on, last panel's +0x20 / +0x28. Its link score is 21 (the exchange is a harness effect), so look at the panel stores only.
0xD8530 | NONMATCHING 169 | 84 | stack slots 8 apart; base / index order of the block-list leas does not follow any spelling of the offset; layer inside the tile loop 248.
0xDA0B0 | NONMATCHING 81 | 110 | pt / size slots exchanged, the zero formed after pt.x (game before).
0xDB4E0 | NONMATCHING 314 | 8 | frame 0x54 / 0x74: five by-value results have their own slots in the game and one slot in ours; `?:` chains 467-743, one-return-per-arm inlines 483-644, named results 314.
0xC6720 | NONMATCHING 395, full read | 110 | frame 0x44 / 0x54: in the game state 0's white (0x40), the other whites and the Lerp result (0x50) and the tints (0x30) sit in three slots and the scratch pair is at 0x28 with 0x20 unused; ours overlaps state 0's tint with the scratch pair. Tint / white declared earlier, per function or shared between any states: 395-808.
0xC5B20 | NONMATCHING 109 | 166 | uv1 before uv0 gives 100 with the two stores exchanged (mask 62 against 50): not kept.

0xE0740 in the link
  The harness score is 0, but in the relink the function is 116 (snapshot: 51), because the repeated reads come after
  FindEventVehicle and the link does not carry the value across the call. The game keeps it in ESI, so the original
  probably has no such read. `int sel = <the expression>` in front of the call, used for the later tests, scores 2 in
  the harness and does not need a reload; it is the better base if somebody works on the link. Coordinator's choice.

New rules (leads, one case each unless noted)
1. An index written out again after a value was tested keeps a second test of it (jump threading runs before the reads are
   joined) and sets base / index order (0xE0740). If a call stands between, check the link: the harness may join reads
   the link cannot.
2. A product used by several statements: write it out at each use instead of naming it (0xEFF90 16 -> 10); a table value
   used once in a sum: read it through a const reference (10 -> 5).
3. A local that every switch case sets should have no start value: the start value keeps a zero alive across the switch
   and takes a callee-saved register from it (0xC4AC0 119 -> 82). Add the missing `= 0` to the cases that relied on it.
4. One array entry read two ways (index and walked pointer) keeps two values, so one of them can die early (0xD4C80).

Item 4 (GetLayoutBoxPosAt / GetLayoutBoxPos): the five out-of-line call sites (0xDAED0 two, 0xDB4E0 three) and the
  camera driver's two now use the plain GetLayoutBoxPosAt, which carries the 0x158840 annotation; the inline
  GetLayoutBoxPos stays for the sites the game expands (0xE0CA0, 0xE1300). Same split as GetLayoutPointAt and
  GetLayoutBoxEndAt. No users in other agents' files. One name for both is not possible: the inline's own copy would be
  a COMDAT, and 0xDB4E0 keeps XMM1 / XMM2 across the calls (i6w: 480 against 363).

Checks: progress.py --force on the 5 TUs, tuscore --cmp: 0 lost. switchcheck SAME, constset 0, storec --sites 0 rows,
  annbind clean. argroles: one low-confidence CROSS in 0xC4AC0 at 0xC52C6 read by hand: text in ECX and the sprite in EDI
  on both sides, a false alarm. The gate was not run (it uses git).
Link: relink i8w against build/ltcgfull_i6: gained 0xD77A0 (not from this batch's edits: the snapshot is older), lost
  0x1314D0 (the known false alarm). 0xEFF90 24 -> 5, 0xC4AC0 119 -> 82, 0xD4C80 277 -> 219; 0xE0740 51 -> 116 (above).
Behaviour bugs: none found. Unsafe forms: none added.

Merge items
- include/camera/screenlayout.h: line 65's `0x00158840` comment belongs to GetLayoutBoxPosAt (line 63).
- config/symbols.csv 0x00158840: name GetLayoutBoxPosAt instead of GetLayoutBoxPos, note "plain twin".
Symbols: none new. Split corrections: none.

Files changed: src/frontend/widgets/C_vt_003AB480.cpp, C_vt_003AB4C8.cpp, C_vt_003AB4D0.cpp, C_vt_003AB5D0.cpp;
  src/camera/camera_003.cpp; harness/camera/camera_003.drv.cpp
