i4w: front-end widgets (SatNav, globe, options, prompts), the pass after i3w

Baselines: build/agent_i4w/<478..5D0>.base.json (tools/tuscore.py, saved before any edit).
Harness: 6 new MATCH, 0 lost. Whole-program relink against build/ltcgfull_i3 (build/relink/i4w): the same 6 gained,
1 lost: 0x3D690 (src/render/graphicsmgr.cpp), not from this batch: the code is identical in both links, the i4a, i4p and
i4x relinks lose it too, and graphicsmgr.cpp / .h were edited at 02:39, after the snapshot (02:16). Its owner should look.

== Results (harness scores)
va | status | attempts | note
0xC3620 | MATCH (4 -> 0) | few | rule 1 (FeFreeNodeInline)
0xF0910 | MATCH (4 -> 0) | few | rule 1 (FeFreeNodeInline)
0xD9860 | MATCH (4 -> 0) | few | rule 1 (FreeRootInline)
0xDF6E0 | MATCH (16 -> 0) | few | rule 1 (FreeBlock)
0xB5AE0 | MATCH (11 -> 0) | ~20 | rule 1 (11 -> 3), rule 5 (3 -> 0)
0xC28B0 | MATCH (267 -> 0) | few | rule 1 (new TU-local FreeInLayer, see merge item 3)
0xC5B20 | NONMATCHING 315 -> 109 | ~620 builds | rules 7-9; left: sprite 6 stores its second uv and the white colour before the
          first uv; x before y in the last two text scales
0xD5AD0 | NONMATCHING 121 -> 2 | ~150 | rules 1, 4; left: base / index order of the second free's lea in both loops
0xDF960 | NONMATCHING 8 -> 6 | ~60 | rule 4
0xD8530 | NONMATCHING 689 -> 688 | 0 | from the harness repair only
0xDAED0 | NONMATCHING 9 -> 70 | ~120 | WORSE in the harness on purpose: the 9 came from a wrong SUiPanel::Init stand-in (the link
          scored 82). With merge item 2 it is 1 (measured in scratch). 119 further forms at 1: none reaches 0
0xDDCF0 | NONMATCHING 2 (same) | 97 | loop / head forms and dead tests
0xC8F10 | NONMATCHING 2 (same) | 34 | dead tests
0xC24E0 | NONMATCHING 2 (same) | 41 | dead tests
0xC1BD0 | NONMATCHING 20 (same) | 312 | statement order and pointer forms; best 19, not kept (contrived order)
Dead-test sweep only (one variable at a time, none better): 0xD3060 6 (29), 0xC9B00 8 (21), 0xCA8F0 16 (28), 0xEF600 14 (55),
0xC9460 19 (19), 0xB8BC0 49 (39), 0xC4AC0 119 (101), 0xEFF90 58 (76), 0xD4C80 243 (19), 0xD4080 9 (15), 0xD6980 11 (13),
0xE0740 21 (33).
0xC5670 16: MATCH in scratch, needs merge item 1.
Read, no repeated blocks that look like an unrolled loop, not built: 0xC6720 505, 0xD6D20 111, 0xD77A0 109.
Not attempted: 0xDC3E0 1154, 0xDB4E0 783, 0xDA0B0 81, 0xE0250 11. The rule-1-of-i3w search (small unrolled loops) was therefore
NOT done for the largest functions; start the next pass there.

== Harness
harness/frontend/widgets/C_vt_003AB4D0.uipanel.cpp (new) links the real render2d_004.cpp; the SUiPanel::Init stand-in is gone from
C_vt_003AB4D0.drv.cpp. No other TU includes that driver.
Audits: standinaudit --conv 0 DIFF stand-ins with NONMATCHING callers in all TUs; storec 0 rows; ptrescape: only PINNED-OURS
SetFontText in 5D0 (0xD4080), not acted on. rocallee / fullscore read. loadonly.py was not run.

== Rules
1. SOLVED: the ECX / EDX tie of the free-list push (docs esc563 / esc640: "no source form reaches it"). In the unlink's else arm:
       list->used = block->next ? block->next : 0;
   (or if / else). VC folds the test, no instruction is added, but the value is no longer a block-local temporary and does not
   advance the scratch-register rotation. Same value, safe C++. Probes: build/agent_i4wtie/ (w1-w3.py + .out, 100+ forms).
   Evidence: 0xC3620 0xF0910 0xD9860 0xDF6E0 0xC28B0, and 0xE99A0 0xEA640 0xC5670 0xBF860 in scratch.
2. The same dead test on other once-used loads did not help in any of the ~15 functions swept: it is a rule for this unlink, not a
   general lever.
3. A callee that takes the address of its own pointer parameter makes the caller's local escape (0xDAED0's tint slot).
4. SIB base / index order: write the expression again instead of the named local at one of two uses (0xD5AD0), or store through a
   pointer named first (0xDF960).
5. `nodes++, row++` against `row++, nodes++` in a for header moves the scratch register at the loop end (0xB5AE0).
6. The last store of an inlined init through the already named parameter pointer, not `s->p.x` (0xDAED0, a moved store pair).
7. A block the game lays out far behind a loop, reached from several switch arms: `goto` from the arms to one shared block. A bool
   from an inline helper kept it in the loop in every form (0xC5B20, 231 -> 166; six bool forms were 311-412).
8. The game reads a sprite from its slot again after a call: pass the slot by reference to the inline helper and read it there
   (0xC5B20, 267 -> 233).
9. Array members written as member accesses, not through a kept block pointer: VC then knows two accesses share a base and moves the
   slot store behind the argument loads (0xC5B20, 125 -> 109).

== Merge items
1. src/cg1/render2d/render2d_005.cpp line 31 (FeFreeRootSprite 0x1C1610, stays MATCH: checked) and
   harness/frontend/widgets/widget_standins.h FeListFree (under FE_REAL_FREEROOT; drivers 480, 558, 578): rule 1's line.
   Together: 0xC5670 16 -> 0, 0xBF860 8 -> 0, 0xF1DB0 67 -> 63, nothing worse.
2. src/cg1/render2d/render2d_004.cpp, SUiPanel::Init 0x1C0520: `const CVec4 *const &c = color; m_color = *c;` instead of
   `m_color = *color;`. It stays MATCH; 0xDAED0 70 -> 1.
3. include/frontend/feheap.h FreeInline: rule 1's line. All 36 TUs tested in scratch: 0xE3980 (C_vt_003AB588) 60 -> 2, nothing
   worse. FreeInLayer in C_vt_003AB5B8.cpp can then go back to FreeInline.
4. i4x's files: C_vt_003AB500.cpp FeFreeRootNode (0xE99A0 4 -> 0), widgets_007.cpp line 51 (0xEA640 4 -> 0): rule 1's line
   (line numbers as of the scratch test; i4x has edited both files since).
5. docs: esc563 / esc640 and the "skip class" line in docs/RULES.md are superseded by rule 1. Several annotations in src/ still
   carry the old "source-invariant" text behind the new note.

== Checks
progress.py --force --no-map and tuscore --cmp on 488, 4C8, 4D0, 518, 530, 5B8, 5D0: 0 lost. switchcheck (530, 4D0): 6 SAME.
argroles (the last --tu given, 45 functions, so 4D0 only): no crossed arguments. constset (0xC5B20 0xDAED0 0xDF960 0xD5AD0): none.
annbind: 0 hits. websubst_check: no such tool in tools/, not run.
Behaviour: no behaviour bug found, no behaviour change made. Unsafe forms: none added.
C5B20's text buffer is now 8 bytes ("%d/" of at most 519).

== symbols.csv rows
none
