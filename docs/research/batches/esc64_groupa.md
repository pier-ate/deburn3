esc64_groupa: why final-link group A was still ~679 functions (2026-10-13)
========================================================================
Doc section: docs/research/final-link.md "esc64 group A". Scripts: build/agent_esc64/ (nb.py, nb2.py, whyblob.py,
whysym.py, guards.py, traps.py, trapref.py, coffrel.py, kinds.py). All links --data-at-orig --data-redirect --blob-libs.

NUMBERS (finaldiff + finalclass)
run                          change                                   ident  m-eq   differs  not-em  MATCH-lost  A          B
build/finallink_esc64        baseline, old classifier                 816    950    2441     39      857         678        179
build/finallink_esc64        new classifier (blob calls only)         -      -      -        -       -           656 +22 Aw 179
build/finallink_esc64c       annotation-name fallback (src_va_map)    830    1035   2354     27      760         505        233
build/finallink_esc64d       (measurement: 21 TUs with -DB3_MVP)      839    1064   2308     35      699         414        271
build/finallink_esc64h       + B3_FINAL_DRAFTS, DISABLED-FUNCTION,    880    1150   2185     31      581         264 +13 Aw 304
                              overload pick, stale-blob filter
("MATCH-lost" = harness MATCH whose final-link state is differs.) Harness MATCH x link at the end: 878 identical,
1127 masked-equal, 581 differs, 20 not emitted (was 812 / 914 / 857 / 17). Blobs: 46 -> 13 game functions.
Default layout (no --data-at-orig) still links: build/finallink_esc64i (relink of the same objects), 0 unresolved.

BOUNDARY NEIGHBOURS OF GROUP A (baseline, 678 functions)
kind -> functions (a function can have several)
- callee called by blob code (blob-code-calls)       578 (503 with nothing else). Top callees: CSfxPlayer::Play
  0x141010 (142 callers; called only by the 0x96520 and 0xE8BC0 blobs), CStateMachine::SetState 0x146E0 (83; blob
  0x6E370), 0xCCC90/0xCBE40 (59/53; blob 0xB2350), CFeTexDict::Free 0x1C68C0 (43; blob 0xEF600), Func_D4700 0xD4700
  (36; blob 0x80BD0), CRaceObj::IsShowingReplay 0x17310 (36; blobs 0x10DD20/0x150D40/0x1989A0/0x1AE340).
- next to a blob function (blob)                     161
- itself called by blob code                          97
- not emitted neighbour                                6
- constructor called by the .CRT$XCU initialiser blob  4 (+2 callers): 0x1C9600, 0x603A0, 0x63B80, 0x64230
- nofunc (interior call target)                        9
- trap                                                 0
Where the blobs came from: all 46 carried-over game functions were decompiled src that finallink did not use:
- 17 annotation/name misses (definition present in our link): `// FUNCTION: 0x.. NONMATCHING` read as symbol
  "NONMATCHING" (0x6E370, 0x121560, 0x121B50, 0x150D40, 0x159750, 0x1B2C60, 0x1B2EF0, 0x1C6660);
  `?Sym@@(NONMATCHING:` (0xB2350); function-local class members matching the substring (0x1AB820, 0x1AC430,
  0xCF640, 0xED530, 0x11D460); guard line between annotation and definition (0xCA090); overloads (0xF0EA0,
  0xEF600, 0x115C0, 0x11610).
- 22 drafts guarded out (#ifdef B3_MVP 19, #if 0 2 (0x96520, 0x80BD0), B3_ENTITYMGR_PREPARE_BODY 1 (0x1AE340));
  3 DISABLED-FUNCTION drafts (0x5EC40, 0x162A90, 0x1BCA20).
- the rest: header inlines / inlined into every caller (0x1588A0 GetLayoutBoxEnd, 0x11000 compiler-generated...).
Traps: all 269 trap stubs are referenced nowhere in the final image (no rel32 call, no dword; build/agent_esc64/
trapref.py): they close references from IL that LTCG discards, so they cost no convention and are not boundary
neighbours. They still occupy ~4.3 KB (0x10C0) of stub code in the layout (esc63 cause 1); finallink could drop them.
RW/EA/XHV callers of game callbacks: the RW/EA/XHV code blobs name only 7 src functions; game blobs take the
address of 9 (DIR32). Both are the original's own boundary (RW/EA/XHV were not LTCG in the original; an address taken
by original code was taken in the original too), so finalclass no longer counts them: classifier artefact, 22
functions (now Aw/B).
A dropped (not emitted) blob still forces its callees: SetState 0x146E0 stays 96 bytes (original 80) while blob
g_06e370 is "not emitted": LTCG decides the convention before /OPT:REF.

FIXES
1. tools/finallink.py src_va_map: annotation_hints() (definition symbol when the annotation's symbol is a status word
   or has one glued on; skips a guard line between annotation and definition), prefix filter against
   function-local-class symbols, overload choice by the parameter list's class types (param_text) and by elimination
   of symbols claimed by another address, `// DISABLED-FUNCTION:` annotations mapped (disabled_targets). New output
   DIR/unmapped.csv (annotated functions still blobs + candidates).
2. B3_FINAL_DRAFTS: finallink defines it by default (--no-final-drafts restores the old behaviour); 17 draft guards
   in 15 src files now `#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)`; PollAuth 0x96520's `#if 0` is
   `#if defined(B3_FINAL_DRAFTS)` (mvplink must not get it). Harness/progress define neither: identical
   preprocessed text, harness counts of every touched TU re-run and unchanged (ai_014 8/20, xblserver 3/6,
   C_vt_003AB4C0 6/13, C_vt_003AB500 26/61, C_vt_003AB518 4/9, C_vt_003AB538 5/13, hud_009 12/16, net_004 1/2,
   race_001 19/41, render_006 3/11, render_020 2/4, water 7/20, crashprops 13/21, vehiclemodel 21/34,
   eventrecords 5/10, C_vt_003AC6F8 90/95). LobbyTranslateError 0x1BCA20 is identical as src too.
3. tools/finallink.py --mvp-tus SUB,...: measurement only (compile those TUs with -DB3_MVP; private --obj-root).
4. tools/finalclass.py: only REL32 calls from g_* / xcu_init blobs count (blob_kinds via COFF relocations); caller-
   only forced neighbours -> class Aw; stale pass-1 g_*.obj (not in blob_funcs.csv) ignored.

CHECKS
- mvplink.py --out build/mvp_esc64: rc 0, unresolved 0, 217 traps (unchanged).
- relocs.py && delink.py: sha1 2b25b18c759f72386917b711291cf2fb79da5d5c == TARGET (delink unchanged).
- blobrelink.py not touched/affected (no shared code changed).
- LNK4037 15 -> 25: the 10 new names are src functions mapped now but inlined into every caller in the final pass
  (BuildWalls 0x1AC430, GatherWalls 0x1AB820, CGearbox::Select 0x121B50, CVec4::GetY/SetY, EntityMgr_AddDebugQuad,
  ...): previously the blob carried the original out-of-line copy. That is the inlining difference of esc63 (15
  inlined functions), not a regression of the source.

WHAT REMAINS OF A (264, build/finallink_esc64h)
- blob 0xEF600 C_vt_003AB4C8::SetItem: 119 A. Same one-line guard change needed in src/frontend/widgets/
  C_vt_003AB4C8.cpp line 437 (`#ifdef B3_MVP` -> `#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)`); not done: the
  file had another agent's (p577) uncommitted edits. Same for score.cpp 3267 (SlamImpl 0x1989A0, 43 A), corona.cpp
  3048 (0x187E40, 14), cameratuning.cpp 969 (0x162A90, 6, DISABLED-FUNCTION), playercarrumble.cpp 3828 (0x118E60, 2).
  Expected after those: A about 80.
- 0x80BD0 CExtrasCredits::Show (65 A): `#if 0`; returns bool where include/frontend/flowscreens.h declares void and
  harness/frontend/flow/C_vt_003AC138.drv.cpp:23 has the stand-in: change the declaration + stand-in together.
- 0x1AE340 EntityMgr_Prepare (48 A): the annotated B3_ENTITYMGR_PREPARE_BODY version calls address stand-ins; the
  B3_MVP one (entitymgr.cpp 2267) calls real names but has MVP glue (Mvp_ViewComposite): needs a clean final body.
- not-emitted 11 (src functions inlined everywhere that the original calls), init-blob constructors 4, nofunc 7.

SPLIT CORRECTIONS (candidates, not verified): interior call targets in the original that
harness.original_function_starts lists but finallink.game_functions (the 4,246 list) does not:
0x0011B3F0 (inside 0x11AEF0-0x11BBE0), 0x0012B590 (0x12B390-0x12BEB0), 0x0016E910 (0x16E5E0-0x16EA40),
0x00033270 (0x33130-0x33740), 0x000B7120 (0xB6F90-0xB79A0), 0x000EBB00 (0xEB5E0-0xEBE20), 0x000EFA90 (0xEF600-0xEFC60).
Each is a `call` target: either a second entry/shared tail or a missed split.

NEW RULES (docs/RULES.md esc64, final-link.md esc64)
- Build every harness-excluded draft in the final link (B3_FINAL_DRAFTS); a blob's call forces its callee's standard
  convention for all callers, even if the blob is later dropped by /OPT:REF.
- Annotation form: `// FUNCTION: 0x... ?Sym@@ (NONMATCHING ...)`, never `// FUNCTION: 0x... NONMATCHING`.
- Classifier: only REL32 calls from carried-over LTCG code are a boundary; addresses taken by it and RW/EA/XHV
  references are the original's own boundary.

MERGE ITEMS FOR HEADER/FILE OWNERS
- C_vt_003AB4C8.cpp:437, score.cpp:3267, corona.cpp:3048, cameratuning.cpp:969, playercarrumble.cpp:3828: guard ->
  `#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)` once p577 has landed (harness unaffected).
- Annotations still in the `// FUNCTION: 0x... NONMATCHING` form are now tolerated by finallink only; harness and
  progress still read the status word as the symbol (harmless for NONMATCHING, but fix when touching the file).
- PROGRESS.md: add the esc64 line (coordinator).

SYMBOLS: no new config/symbols.csv rows.

FILES CHANGED
tools/finallink.py
tools/finalclass.py
src/ai/ai_014.cpp
src/frontend/online/xblserver.cpp
src/frontend/widgets/C_vt_003AB4C0.cpp
src/frontend/widgets/C_vt_003AB500.cpp
src/frontend/widgets/C_vt_003AB518.cpp
src/frontend/widgets/C_vt_003AB538.cpp
src/hud/hud_009.cpp
src/net/net_004.cpp
src/race/race_001.cpp
src/render/render_006.cpp
src/render/render_020.cpp
src/render/water.cpp
src/vehicle/crashprops.cpp
src/vehicle/vehiclemodel.cpp
src/game/eventrecords.cpp
src/cg1/online/C_vt_003AC6F8.cpp
docs/research/final-link.md
docs/RULES.md
(src/core/vec4.cpp and src/frontend/widgets/C_vt_003AB558.cpp were edited and reverted to their original text.)
