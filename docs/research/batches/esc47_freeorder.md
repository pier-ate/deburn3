esc47_freeorder report: CFeTexDict::Free (FeFree 0x1C68C0) parameter order (void *mem, int layer) -> (int layer, void *mem)

Result
va         | size | status | attempts | note
0x001C68C0 | 0x56 | MATCH  | 1        | declared Free(int layer, void *mem) (esc46_sib's cause); NONMATCHING note replaced by a short explanation

Whole tree: 2581 -> 2582 matched (build/esc47_before.json vs build/progress.json after the fix-up run). Per function: the
only status change caused by this work is 0x1C68C0 differs -> MATCH. No function lost a match. Unrelated changes seen in
the same comparison (none of these TUs calls Free or was touched; "symbol not found" -> "differs", not losses, likely
another agent's work in the tree): traffic/C_vt_003B1188.cpp 0x122270, vehicle/playercarrumble.cpp 0x11A490, 0x11A8F0,
0x11BC60, 0x11C490.
No other function newly matches.

Convention check (python tools/convprobe.py xbe 0x1C68C0 --callers 3): regs[eax ecx] stack[+4] ret 4; the call sites in
0x4F220 (0x4F294/0x4F2A1/0x4F2AF) load layer into ECX (movsx ecx, word [edi+0x10]) and mem into EAX, this pushed. Same
convention as ours after the swap; no caller's code changed status.

What changed
- include/frontend/feheap.h: `void Free(int layer, void *mem);  // 0x1C68C0`. FreeInline (header copy for loops) keeps
  (mem, layer): its inlined sites already match (0xD3860), per esc46_sib.
- src/cg1/render2d/render2d_006.cpp: definition swapped; NONMATCHING note removed.
- All call sites, prototypes and stand-ins swapped by the new tool tools/swapargs.py:
    python tools/swapargs.py Free --arity 2 --receiver "g_feTexDict|dict|CFeTexDict|^$" src include harness --apply
  230 sites in 82 files: 184 g_feTexDict.Free(...), 13 dict/m_dict/icon->dict->Free(...), 1 ((CFeTexDict *)this)->Free in
  hudwidget.h FreeSprite, the feheap.h declaration, the render2d_006 definition and drv call, 26 harness stand-in
  definitions. The unfiltered dry run showed no 2-argument Free of any other class (CAudioStreamPool::Free and
  CStrikeIcon::Free have 1 and 0 arguments and are excluded by --arity). Log: build/agent_esc47_freeorder/apply.txt.
- By hand (Edit): three member-pointer typedefs `typedef void (CFeTexDict::*PFN_FeFree)(void *, int)` -> `(int, void *)`
  in harness/frontend/widgets/{C_vt_003AB568.drv.cpp, feheap.standins.h, w3b_feheap.h}. The first after-run showed these
  as compile errors (6 widget TUs: C_vt_003AB528/548/568/578/580/5B0); after the fix they compile and every function is
  back to its before status.
- include/hud/hudwidget.h: comment now names the parameters (int pool, void *spr).
- docs/research/ltcg-matching.md esc46_sib section: "Applied in esc47_freeorder" note. docs/RULES.md esc46_sib line updated.

tools/swapargs.py (new, generic): swapargs.py NAME PATHS --arity N [--swap I J] [--receiver RE] [--exclude-receiver RE]
[--exclude-file RE] [--apply]. Dry run by default (lists file:line, receiver, call text). Skips comments and string
literals; splits arguments at top-level commas (nested (), [], {}); recognises bare, `.`/`->` member and `::` qualified
forms and reports the receiver expression for filtering. Limitation: it does not rewrite function-pointer / member-pointer
types that only name the parameter types (grep for those by hand, as above).

Other agent's TUs (cameratuning.cpp, entitymgr.cpp, eventrecords.cpp, sparks.cpp): none calls CFeTexDict::Free; no edits
needed.

Before/after per touched TU (python tools/progress.py; matched/attempted)
  cg1/render2d/render2d_006.cpp                 14/35 -> 15/35
  frontend/online/C_vt_003ABE34.cpp             6/14 -> 6/14
  frontend/online/C_vt_003ABE74.cpp             9/15 -> 9/15
  frontend/online/C_vt_003ABE7C.cpp             8/14 -> 8/14
  frontend/online/C_vt_003ABF34.cpp             24/47 -> 24/47
  frontend/online/C_vt_003ABF94.cpp             20/31 -> 20/31
  frontend/online/C_vt_003ABF9C.cpp             5/15 -> 5/15
  frontend/online/C_vt_003AC0C0.cpp             9/13 -> 9/13
  frontend/online/C_vt_003AC0F0.cpp             12/17 -> 12/17
  frontend/online/online_004.cpp                15/26 -> 15/26
  frontend/online/password.cpp                  1/2 -> 1/2
  frontend/online/xblserver.cpp                 3/6 -> 3/6
  frontend/widgets/C_vt_003AB480.cpp            3/7 -> 3/7
  frontend/widgets/C_vt_003AB490.cpp            5/13 -> 5/13
  frontend/widgets/C_vt_003AB498.cpp            2/5 -> 2/5
  frontend/widgets/C_vt_003AB4A0.cpp            4/5 -> 4/5
  frontend/widgets/C_vt_003AB4B0.cpp            3/4 -> 3/4
  frontend/widgets/C_vt_003AB4B8.cpp            2/6 -> 2/6
  frontend/widgets/C_vt_003AB4C0.cpp            6/13 -> 6/13
  frontend/widgets/C_vt_003AB4C8.cpp            7/12 -> 7/12
  frontend/widgets/C_vt_003AB4D0.cpp            11/42 -> 11/42
  frontend/widgets/C_vt_003AB4D8.cpp            4/4 -> 4/4
  frontend/widgets/C_vt_003AB4E0.cpp            23/29 -> 23/29
  frontend/widgets/C_vt_003AB4F0.cpp            2/8 -> 2/8
  frontend/widgets/C_vt_003AB4F8.cpp            2/2 -> 2/2
  frontend/widgets/C_vt_003AB500.cpp            25/61 -> 25/61
  frontend/widgets/C_vt_003AB508.cpp            1/2 -> 1/2
  frontend/widgets/C_vt_003AB510.cpp            2/4 -> 2/4
  frontend/widgets/C_vt_003AB528.cpp            0/1 -> 0/1
  frontend/widgets/C_vt_003AB530.cpp            2/5 -> 2/5
  frontend/widgets/C_vt_003AB538.cpp            5/13 -> 5/13
  frontend/widgets/C_vt_003AB540.cpp            2/6 -> 2/6
  frontend/widgets/C_vt_003AB548.cpp            0/1 -> 0/1
  frontend/widgets/C_vt_003AB560.cpp            3/7 -> 3/7
  frontend/widgets/C_vt_003AB568.cpp            2/5 -> 2/5
  frontend/widgets/C_vt_003AB570.cpp            3/5 -> 3/5
  frontend/widgets/C_vt_003AB578.cpp            5/7 -> 5/7
  frontend/widgets/C_vt_003AB580.cpp            0/3 -> 0/3
  frontend/widgets/C_vt_003AB598.cpp            2/4 -> 2/4
  frontend/widgets/C_vt_003AB5A0.cpp            4/9 -> 4/9
  frontend/widgets/C_vt_003AB5A8.cpp            14/30 -> 14/30
  frontend/widgets/C_vt_003AB5B0.cpp            1/2 -> 1/2
  frontend/widgets/C_vt_003AB5B8.cpp            0/3 -> 0/3
  frontend/widgets/C_vt_003AB5C0.cpp            3/5 -> 3/5
  frontend/widgets/C_vt_003AB5C8.cpp            3/7 -> 3/7
  frontend/widgets/C_vt_003AB5D8.cpp            1/4 -> 1/4
  frontend/widgets/carstats.cpp                 10/18 -> 10/18
  frontend/widgets/widgets_002.cpp              10/20 -> 10/20
  frontend/widgets/widgets_007.cpp              3/17 -> 3/17
  frontend/widgets/widgets_010.cpp              5/6 -> 5/6
  hud/hud_012.cpp                               5/8 -> 5/8
  hud/strikeout.cpp                             12/23 -> 12/23
(Plus the TUs that only include a touched header; all were rebuilt by the full after-run and none changed status.)

New matching rules
- None new; esc46_sib's R-A confirmed in place (0x1C68C0 MATCH in its real TU). Practical note: a parameter-order swap
  of a function with ~200 callers changed no caller's status; when callers already pass both arguments in registers the
  right-to-left evaluation difference does not show.

Split corrections: none.
Merge items for header owners: none outstanding (feheap.h and hudwidget.h done here).
Proposed config/symbols.csv rows: none (no new addresses).

Files changed (full list)
tools/swapargs.py
docs/research/ltcg-matching.md
docs/RULES.md
src/cg1/render2d/render2d_006.cpp
src/frontend/online/C_vt_003ABE34.cpp
src/frontend/online/C_vt_003ABE74.cpp
src/frontend/online/C_vt_003ABE7C.cpp
src/frontend/online/C_vt_003ABF34.cpp
src/frontend/online/C_vt_003ABF94.cpp
src/frontend/online/C_vt_003ABF9C.cpp
src/frontend/online/C_vt_003AC0C0.cpp
src/frontend/online/C_vt_003AC0F0.cpp
src/frontend/online/online_004.cpp
src/frontend/online/password.cpp
src/frontend/online/xblserver.cpp
src/frontend/widgets/C_vt_003AB480.cpp
src/frontend/widgets/C_vt_003AB490.cpp
src/frontend/widgets/C_vt_003AB498.cpp
src/frontend/widgets/C_vt_003AB4A0.cpp
src/frontend/widgets/C_vt_003AB4B0.cpp
src/frontend/widgets/C_vt_003AB4B8.cpp
src/frontend/widgets/C_vt_003AB4C0.cpp
src/frontend/widgets/C_vt_003AB4C8.cpp
src/frontend/widgets/C_vt_003AB4D0.cpp
src/frontend/widgets/C_vt_003AB4D8.cpp
src/frontend/widgets/C_vt_003AB4E0.cpp
src/frontend/widgets/C_vt_003AB4F0.cpp
src/frontend/widgets/C_vt_003AB4F8.cpp
src/frontend/widgets/C_vt_003AB500.cpp
src/frontend/widgets/C_vt_003AB508.cpp
src/frontend/widgets/C_vt_003AB510.cpp
src/frontend/widgets/C_vt_003AB528.cpp
src/frontend/widgets/C_vt_003AB530.cpp
src/frontend/widgets/C_vt_003AB538.cpp
src/frontend/widgets/C_vt_003AB540.cpp
src/frontend/widgets/C_vt_003AB548.cpp
src/frontend/widgets/C_vt_003AB560.cpp
src/frontend/widgets/C_vt_003AB568.cpp
src/frontend/widgets/C_vt_003AB570.cpp
src/frontend/widgets/C_vt_003AB578.cpp
src/frontend/widgets/C_vt_003AB580.cpp
src/frontend/widgets/C_vt_003AB598.cpp
src/frontend/widgets/C_vt_003AB5A0.cpp
src/frontend/widgets/C_vt_003AB5A8.cpp
src/frontend/widgets/C_vt_003AB5B0.cpp
src/frontend/widgets/C_vt_003AB5B8.cpp
src/frontend/widgets/C_vt_003AB5C0.cpp
src/frontend/widgets/C_vt_003AB5C8.cpp
src/frontend/widgets/C_vt_003AB5D8.cpp
src/frontend/widgets/carstats.cpp
src/frontend/widgets/widgets_002.cpp
src/frontend/widgets/widgets_007.cpp
src/frontend/widgets/widgets_010.cpp
src/hud/hud_012.cpp
src/hud/strikeout.cpp
include/frontend/feheap.h
include/frontend/textpanel.h
include/frontend/online/screens_C_vt_003ABF34.h
include/hud/hudwidget.h
harness/cg1/render2d/render2d_006.drv.cpp
harness/frontend/online/C_vt_003ABE34.enter.cpp
harness/frontend/online/C_vt_003ABE54.help.cpp
harness/frontend/online/C_vt_003ABF94.act.cpp
harness/frontend/online/C_vt_003AC0C0.drv.cpp
harness/frontend/online/online_standins.h
harness/frontend/online/xblserver.drv.cpp
harness/frontend/screens/C_vt_003AC03C.drv.cpp
harness/frontend/widgets/C_vt_003AB4B8.drv.cpp
harness/frontend/widgets/C_vt_003AB4D0.drv.cpp
harness/frontend/widgets/C_vt_003AB500.stubs.cpp
harness/frontend/widgets/C_vt_003AB530.drv.cpp
harness/frontend/widgets/C_vt_003AB538.drv.cpp
harness/frontend/widgets/C_vt_003AB558.drv.cpp
harness/frontend/widgets/C_vt_003AB568.drv.cpp
harness/frontend/widgets/C_vt_003AB5A0.drv.cpp
harness/frontend/widgets/C_vt_003AB5C8.drv.cpp
harness/frontend/widgets/C_vt_003AB5D8.drv.cpp
harness/frontend/widgets/feheap.standins.h
harness/frontend/widgets/w3b_feheap.h
harness/frontend/widgets/widget_standins.h
harness/frontend/widgets/widgets_002.drv.cpp
harness/frontend/widgets/widgets_007.drv.cpp
harness/hud/hud_012.standins.cpp
harness/hud/hud_standins.h
harness/hud/strikeout.drv.cpp

Scratch: build/agent_esc47_freeorder/ (dry_all.txt, apply.txt, files.txt, tucounts.txt); baselines build/esc47_before.{txt,json},
build/esc47_after.{txt,json}, build/esc47_after2.{txt,json}.
