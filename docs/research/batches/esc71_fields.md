esc71_fields report

Summary: items 1-3 done (g_feTextureId, g_feHeapLayers, 18 widget-field globals + 3 lobby globals -> member
accesses, ~690 uses) with tools/fieldify.py. No harness MATCH lost (2615 -> 2617). Final link: 18 functions
differs -> masked-equal, harness-MATCH-differs 344 -> 329; 2 layout-only worse. MVP link closes (0 unresolved,
216 traps). Item 4 not attempted. About 100 tool calls.

Baseline
- build/esc71_before.json = build/progress.json at HEAD b6be3fdf (before any edit).
- Final link before: build/finallink_esc71a (HEAD): identical 924 / masked-equal 1344 / differs 1947 / not emitted 31;
  harness MATCH x differs = 344 (111104 bytes); finalclass B 329 (B0 3), A 15.

Conversions
1. g_feTextureId (0x557A34) -> g_feTexDict.m_textureId: tools/fieldify.py build/agent_esc71/texid.json --apply:
   146 uses, 42 declaration lines (extern in fecommon.h, extern in src/frontend/widgets/C_vt_003AB5D8.cpp,
   40 harness definitions). The tool's first pass also put `CFeTexDict g_feTexDict;` into 20 harness files
   that had no definition in the file itself; all 20 duplicated a definition from another file of the same
   case (C2086/LNK1169), so they were removed again (fieldify --drop-objdef). Only online_005.drv.cpp really
   lacked one (it includes C_vt_003ABE7C.enter.cpp, which had defined g_feTextureId): added by hand.
   Progress (full incremental): LOST 0, GAINED 2 (0xD0610 C_vt_003AB498, 0xCAE70 C_vt_003AB568): 2615 -> 2617.
2. g_feHeapLayers (0x557A4C) -> g_feTexDict.m_layers: fieldify build/agent_esc71/layers.json --apply:
   129 uses (38 src files), 26 declaration lines (extern in feheap.h, harness definitions).
   flow_007.drv.cpp and screens_010.activate.cpp defined only g_feHeapLayers: a `CFeTexDict g_feTexDict;` added.
   Progress (full incremental, 235 TUs rebuilt): LOST 0 (vs esc71_before), 2617 kept.
3. Widget fields of g_widgetMgr (0x54FF30) -> members: fieldify build/agent_esc71/widgets.json --apply
   (407 uses, 127 declaration lines; src/include/harness), plus lobby.json (8 uses, 5 lines) and hand edits:
     g_fe_554968 -> g_widgetMgr.m_w4A30.m_layer          g_fe_55496A -> g_widgetMgr.m_w4A30.m_active
     g_fe_554990 -> g_widgetMgr.m_w4A30.Raw<void *>(0x30) g_fe_554994 -> g_widgetMgr.m_w4A30.Raw<void *>(0x34)
     g_fe_55490A -> g_widgetMgr.m_w49D0.m_active
     g_fe_554948 -> g_widgetMgr.m_w4A10.m_layer          g_fe_55494A -> .m_active   g_fe_55494B -> .m_0B
     g_fe_55494C -> g_widgetMgr.m_w4A10.Raw<CFeListPos *>(0x0C)  g_fe_554950 -> .Raw<void *>(0x10)
     g_fe_554954 -> .Raw<void *>(0x14)   g_fe_554958 -> .Raw<int>(0x18)   g_fe_55495C -> .Raw<int>(0x1C)
     g_fe_550E8C -> g_widgetMgr.m_w0F40.Raw<bool>(0x1C)  g_fe_553F44 -> g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4)
     g_fe_555994 -> g_widgetMgr.m_w4BF0.Raw<int>(0xE74)  g_fe_55599C -> .Raw<struct CFeSpriteDef *>(0xE7C)
     g_fe_5559A4 -> .Raw<bool>(0xE84)
     g_feLobbyCursor (0x55609E) -> g_widgetMgr.m_w60C0.m_slotB   g_feLobbyBusy (0x556094) -> g_widgetMgr.m_w60C0.m_a4
     g_feLobbyPairs (0x556000, CFeLobbyPair[]) -> g_widgetMgr.m_w60C0.m_phys[cur][0/1] (C_vt_003AB578 0xBF4C0, by hand)
   Containing objects from the CWidgetMgr layout (widgetmgr.h) and existing comments (m_w4A10 +0x14 noted in
   screens_online_004.h; m_slotB +0xAE from mvploop11). Fields inside a widget's private m_data go through
   CFeWidget::Raw<T>(offset) (the W4B accessor; MERGE ITEM below: name them).
   The widgetmgr.cpp datadefs block lost its 15 definitions of these globals (no reference is left; a
   tools/datadefs.py rerun would drop them too). felobby.h: the MVP #define of g_feLobbyCursor is gone (the
   member is what the MVP needed). The first apply mangled 3 `extern struct X *name;` lines (tool regex
   lacked `struct`; fixed in fieldify, lines removed by hand).
   Not converted: g_feLobby (0x5560F0 = m_w61C0 itself, typed CFeLobby; needs the class merged with
   C_vt_003AB4E0), g_feWidget550C38, g_fe550886_, the colour/UV tables (not widget fields).
   Progress (full incremental): LOST 0 vs esc71_before and vs the after-item-2 snapshot; 2617.
4. Not attempted (budget): 0x557A54.. (g_feNextLayer, g_feWidgets, g_feScreenTimer, g_fe_557A60, g_feScreenPhase,
   g_fe_557A68, g_feCurrentScreen). Evidence so far: Alloc 0x1C6850 uses only this+0x2C; no caller uses a register
   holding 0x557A20 as a base (build/agent_esc71/scan.py: zero sites). Membership unproven: sublink one caller first.

Per-function harness compare (build/agent_esc70/cmp.py build/esc71_before.json build/progress.json)
  LOST 0, GAINED 2: 0x000D0610 C_vt_003AB498::PlaceCursor, 0x000CAE70 C_vt_003AB568::Init.
  Whole tree 2615 -> 2617 matched; 4246 -> 4247 attempted (online_005's harness compiles again).
  Snapshots: build/agent_esc71/progress_after12.json (items 1+2), progress_after3.json (all).

Final link (finallink.py --data-at-orig --data-redirect --blob-libs; finaldiff; finalclass)
                    before (finallink_esc71a, HEAD)   after (finallink_esc71b)
  identical          924                               922
  masked-equal      1344                              1364
  differs           1947                              1929
  not emitted         31                                31
  harness MATCH x differs   344 (111104 B)             329 (104320 B)
  finalclass B       329 (B0 3)                        315 (B0 6)
  Per function (build/agent_esc68/fdcmp.py): 18 better, 2 worse.
  Better (differs -> masked-equal): 0x5F4A0 SetupMultiRace, 0x7CB90, 0x816D0, 0x89950 ChoiceViewShow,
    0x8E0C0, 0x99130/0x9C790/0xA98E0 ShowLobbyError x3, 0x9ED10, 0xBF5F0 C_vt_003AB578::Update, 0xCAE70,
    0xCB470 (harness differs), 0xD0610, 0xD06F0, 0xD3AF0, 0xD42E0/0xD43D0/0xD44D0 BuildPromptLabel*.
  Worse: 0x194400 GetLapProgress / 0x194430 LapFraction (CRaceProgress): identical -> masked-equal; the only
    difference is the call target address (0x194380 moved with the .text layout); not codegen, nothing edited near.
  Links: build/finallink_esc71a, build/finallink_esc71b; logs build/agent_esc71/{link,fd,fc}{0,1}.log.

MVP link (python tools/mvplink.py --out build/mvp_esc71): pass 2 rc=0, unresolved 0, traps 216, zero-data 15.
  The converted code now reads the widgets' own fields in the MVP too (it read separate src-defined copies before,
  the mvploop11 bug class).

New rule / tool
- RULES.md (esc71): never add a standalone global inside a known object's extent; convert with tools/fieldify.py.
- tools/fieldify.py <spec.json> [--apply] [--drop-objdef]: whole-word use -> member expression (outside // comments),
  removes declaration/definition lines of the field globals (multi-declarator, extern, struct-typed).
  Spec "objdef" is not recommended (harness cases define objects in another file or a stand-in header).

Split corrections: none.
Proposed config/symbols.csv rows: none (no new addresses; the converted names stay as data symbols there).

Merge items
- Name the Raw<T>(off) fields as members: C_vt_003AB550 +0x30/+0x34 (text / panel sprite), C_vt_003AB590 +0x0C..+0x1C
  (list view, blocks, two ints), C_vt_003AB5A8 +0x1C (bool) / +0x30D4 (typed text), C_vt_003AB560 +0xE74/+0xE7C/+0xE84.
- g_feLobby (CFeLobby at 0x5560F0) is g_widgetMgr.m_w61C0 (C_vt_003AB4E0): merge the layouts, then drop the global.
- Item 4 (0x557A54..0x557A70) with a sublink test first.
- config/symbols.csv still lists g_feTextureId / g_feHeapLayers / g_fe_5549xx etc. as data names; consider noting
  "field of g_feTexDict / g_widgetMgr.m_wXXXX" in their notes.
- tools/datadefs.py: widgetmgr.cpp's datadefs block was edited by hand (definitions removed, comment added inside
  the markers); a rerun should produce the same (no references left), check once.

Files changed (git status):
docs/RULES.md
docs/images/progress.svg
docs/progress-history/README.md
docs/progress-history/history.json
docs/progress-history/2026-10-13_103152.svg
docs/progress-history/2026-10-13_103232.svg
docs/research/final-link.md
tools/fieldify.py
harness/app/feloadtask.drv.cpp
harness/cg1/render2d/render2d_006.drv.cpp
harness/frontend/flow/flow_007.drv.cpp
harness/frontend/online/C_vt_003ABE04.activate.cpp
harness/frontend/online/C_vt_003ABE34.enter.cpp
harness/frontend/online/C_vt_003ABE54.help.cpp
harness/frontend/online/C_vt_003ABE74.drv.cpp
harness/frontend/online/C_vt_003ABE74.join.cpp
harness/frontend/online/C_vt_003ABE74.results.cpp
harness/frontend/online/C_vt_003ABE7C.drv.cpp
harness/frontend/online/C_vt_003ABE7C.enter.cpp
harness/frontend/online/C_vt_003ABECC.drv.cpp
harness/frontend/online/C_vt_003ABF34.a01f0.cpp
harness/frontend/online/C_vt_003ABF34.stubs.cpp
harness/frontend/online/C_vt_003ABF84.refresh.cpp
harness/frontend/online/C_vt_003ABF94.drv.cpp
harness/frontend/online/C_vt_003ABF94.roster.cpp
harness/frontend/online/C_vt_003ABF9C.drv.cpp
harness/frontend/online/C_vt_003ABFAC.activate.cpp
harness/frontend/online/C_vt_003AC094.drv.cpp
harness/frontend/online/C_vt_003AC0C0.drv.cpp
harness/frontend/online/C_vt_003AC0F0.drv.cpp
harness/frontend/online/eatos.dob.cpp
harness/frontend/online/eatos.drv.cpp
harness/frontend/online/online_002.drv.cpp
harness/frontend/online/online_004.a8330.cpp
harness/frontend/online/online_004.drv.cpp
harness/frontend/online/online_005.drv.cpp
harness/frontend/online/online_standins.h
harness/frontend/online/xblserver.activate.cpp
harness/frontend/screens/C_vt_003ABEFC.drv.cpp
harness/frontend/screens/C_vt_003ABF04.drv.cpp
harness/frontend/screens/C_vt_003AC014.drv.cpp
harness/frontend/screens/C_vt_003AC03C.drv.cpp
harness/frontend/screens/screen_standins.h
harness/frontend/screens/screens_004.drv.cpp
harness/frontend/screens/screens_008.drv.cpp
harness/frontend/screens/screens_010.activate.cpp
harness/frontend/screens/screens_014.drv.cpp
harness/frontend/screens/screens_019.drv.cpp
harness/frontend/screens/screens_026.a4slot2.cpp
harness/frontend/screens/screens_026.drv.cpp
harness/frontend/widgets/C_vt_003AB488.drv.cpp
harness/frontend/widgets/C_vt_003AB490.drv.cpp
harness/frontend/widgets/C_vt_003AB4A0.drv.cpp
harness/frontend/widgets/C_vt_003AB4B8.drv.cpp
harness/frontend/widgets/C_vt_003AB4C0.drv.cpp
harness/frontend/widgets/C_vt_003AB4C8.drv.cpp
harness/frontend/widgets/C_vt_003AB4D0.drv.cpp
harness/frontend/widgets/C_vt_003AB4D0.e0740.cpp
harness/frontend/widgets/C_vt_003AB4D8.drv.cpp
harness/frontend/widgets/C_vt_003AB4E0.drv.cpp
harness/frontend/widgets/C_vt_003AB4F0.drv.cpp
harness/frontend/widgets/C_vt_003AB500.drv.cpp
harness/frontend/widgets/C_vt_003AB508.drv.cpp
harness/frontend/widgets/C_vt_003AB518.drv.cpp
harness/frontend/widgets/C_vt_003AB530.drv.cpp
harness/frontend/widgets/C_vt_003AB538.drv.cpp
harness/frontend/widgets/C_vt_003AB558.drv.cpp
harness/frontend/widgets/C_vt_003AB570.d6320.cpp
harness/frontend/widgets/C_vt_003AB578.drv.cpp
harness/frontend/widgets/C_vt_003AB580.setup.cpp
harness/frontend/widgets/C_vt_003AB588.drv.cpp
harness/frontend/widgets/C_vt_003AB588.setup.cpp
harness/frontend/widgets/C_vt_003AB598.drv.cpp
harness/frontend/widgets/C_vt_003AB5A0.drv.cpp
harness/frontend/widgets/C_vt_003AB5B0.drv.cpp
harness/frontend/widgets/C_vt_003AB5C0.drv.cpp
harness/frontend/widgets/C_vt_003AB5C8.drv.cpp
harness/frontend/widgets/C_vt_003AB5D0.drv.cpp
harness/frontend/widgets/C_vt_003AB5D8.drv.cpp
harness/frontend/widgets/carstats.drv.cpp
harness/frontend/widgets/feheap.standins.h
harness/frontend/widgets/w3b_feheap.h
harness/frontend/widgets/widget_standins.h
harness/frontend/widgets/widgets_002.drv.cpp
harness/frontend/widgets/widgets_006.drv.cpp
harness/frontend/widgets/widgets_007.drv.cpp
harness/frontend/widgets/widgets_010.drv.cpp
harness/frontend/widgets/widgets_011.drv.cpp
harness/online/online_003.drv.cpp
include/frontend/fecommon.h
include/frontend/feheap.h
include/frontend/felobby.h
include/frontend/online/onlinefe.h
include/frontend/online/screens_C_vt_003ABE74.h
include/frontend/online/screens_C_vt_003ABE7C.h
include/frontend/online/screens_C_vt_003ABF94.h
include/frontend/online/screens_eatos.h
include/frontend/online/screens_online_004.h
include/frontend/textpanel.h
src/app/feloadtask.cpp
src/frontend/flow/flow_003.cpp
src/frontend/flow/flow_007.cpp
src/frontend/online/C_vt_003ABE34.cpp
src/frontend/online/C_vt_003ABE74.cpp
src/frontend/online/C_vt_003ABE7C.cpp
src/frontend/online/C_vt_003ABECC.cpp
src/frontend/online/C_vt_003ABF34.cpp
src/frontend/online/C_vt_003ABF84.cpp
src/frontend/online/C_vt_003ABF94.cpp
src/frontend/online/C_vt_003ABF9C.cpp
src/frontend/online/C_vt_003ABFAC.cpp
src/frontend/online/C_vt_003AC094.cpp
src/frontend/online/C_vt_003AC0F0.cpp
src/frontend/online/eatos.cpp
src/frontend/online/online_002.cpp
src/frontend/online/online_004.cpp
src/frontend/online/online_005.cpp
src/frontend/online/password.cpp
src/frontend/online/xblserver.cpp
src/frontend/screens/C_vt_003ABE6C.cpp
src/frontend/screens/C_vt_003ABED4.cpp
src/frontend/screens/C_vt_003ABEEC.cpp
src/frontend/screens/C_vt_003ABEFC.cpp
src/frontend/screens/C_vt_003ABF04.cpp
src/frontend/screens/C_vt_003ABF14.cpp
src/frontend/screens/C_vt_003ABFB4.cpp
src/frontend/screens/C_vt_003ABFD4.cpp
src/frontend/screens/C_vt_003ABFEC.cpp
src/frontend/screens/C_vt_003AC014.cpp
src/frontend/screens/C_vt_003AC044.cpp
src/frontend/screens/C_vt_003AC06C.cpp
src/frontend/screens/C_vt_003AC0D8.cpp
src/frontend/screens/headdu.cpp
src/frontend/screens/moviegains.cpp
src/frontend/screens/screens_004.cpp
src/frontend/screens/screens_005.cpp
src/frontend/screens/screens_008.cpp
src/frontend/screens/screens_010.cpp
src/frontend/screens/screens_014.cpp
src/frontend/screens/screens_019.cpp
src/frontend/screens/screens_022.cpp
src/frontend/screens/screens_026.cpp
src/frontend/screens/screens_027.cpp
src/frontend/widgetmgr.cpp
src/frontend/widgets/C_vt_003AB478.cpp
src/frontend/widgets/C_vt_003AB480.cpp
src/frontend/widgets/C_vt_003AB488.cpp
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
src/frontend/widgets/C_vt_003AB500.cpp
src/frontend/widgets/C_vt_003AB508.cpp
src/frontend/widgets/C_vt_003AB510.cpp
src/frontend/widgets/C_vt_003AB518.cpp
src/frontend/widgets/C_vt_003AB530.cpp
src/frontend/widgets/C_vt_003AB538.cpp
src/frontend/widgets/C_vt_003AB540.cpp
src/frontend/widgets/C_vt_003AB558.cpp
src/frontend/widgets/C_vt_003AB560.cpp
src/frontend/widgets/C_vt_003AB568.cpp
src/frontend/widgets/C_vt_003AB570.cpp
src/frontend/widgets/C_vt_003AB578.cpp
src/frontend/widgets/C_vt_003AB580.cpp
src/frontend/widgets/C_vt_003AB588.cpp
src/frontend/widgets/C_vt_003AB598.cpp
src/frontend/widgets/C_vt_003AB5A0.cpp
src/frontend/widgets/C_vt_003AB5A8.cpp
src/frontend/widgets/C_vt_003AB5B0.cpp
src/frontend/widgets/C_vt_003AB5C0.cpp
src/frontend/widgets/C_vt_003AB5C8.cpp
src/frontend/widgets/C_vt_003AB5D0.cpp
src/frontend/widgets/C_vt_003AB5D8.cpp
src/frontend/widgets/carstats.cpp
src/frontend/widgets/widgets_002.cpp
src/frontend/widgets/widgets_007.cpp
src/frontend/widgets/widgets_010.cpp
src/frontend/widgets/widgets_011.cpp
src/online/online_003.cpp
(docs/progress-history/* and docs/images/progress.svg: written by progress.py's map on three single-TU reruns.)
