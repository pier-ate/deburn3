q4x (Opus): the final link: EA SDK from source, XDK libraries in the game's order, extra functions (2026-12-26)

RESULT, i31 snapshot (4,252 of 4,257 in ltcgfull), link build/finallink_q4b (kept), --data-at-orig --data-redirect --blob-libs --fill-missing
  code bytes equal 2,253 | equal but for addresses 1,996 | differ 5 (the symbol-count ties 0x2AEA0 0x303D0 0x5C380 0x66C40 0xB4B10) | not emitted 3 (0xFC3D0 0x1A9930 0x1A99F0,
  the constructors of g_world / g_netSession that our start-up code does not call: q3x) | at the original address 937, the other 3,317 in one run at -0x10
  Before (p6x, on i30): 1,786 / 2,461 / 3 / 7 and 666 at the address; with fillers 3,006 / 1,241 / 3 / 7 and 4,149.
  So the "equal" count is LOWER than p6h's 3,006: everything behind 0x68980 is 0x10 early. That one step comes first (merge item 1).
  The snapshot linked is i31 plus three changes: physics_002 (tree), playercarrumble (i31's copy with the WheelDot change), p6x items 1 and 2.
  GetQuatOf and hud_006 were changed AFTER this link: harness only.

item | result
1 EA SDK        26 objects from src/eaonline as b3ea.lib in the blob's place; 0x1B35F0 DvdFTell identical, _LobbyListTotal folded into it; 0 functions changed convention; EA code itself
                was not compared function by function in this link
2 libraries     tools/libplace.py + config/library_order.txt (458 files, one order for all sections). Name runs in .text 176 -> 48; XONLINE size +0xFC -> 0, XNET -0x118 -> -8,
                XPP 0 -> -4, DSOUND -0x44 -> -0xE8 (worse: SetMixBinHeadroom and what hangs on it), D3D +8. Ten QFE object files as blobs (qfe_*). Not looked into: the D3D data gap (-0x28 before)
3 merge items   both kept: one relink of i31 with both, 0 gained / 0 lost (its "lost 0xB8850" is a name-mapping artefact: dllcmp 0, fullwhy 0)
4 extra funcs   RunHitStep gone (relink q4x_c, link q4b). CallFixupLoadedModel stays: the direct call lost 0x18D0E0 0x1A4260 0x31010 0x310F0; reverted.
                GetQuatOf (accessors as in 0x11B10) and CUVRect::CUVRect (start-up calls MakeUVRect): changed, harness 0 lost, NOT yet seen in a whole-program link.
                CXNetLink::Vfn09: generated stand-in object. The full list for q4b: those four, tools/extrafuncs.py; 0 wrong callees in 3,852 functions
5 finaldiff     above; build/agent_q4x/fd_q4b_full.txt
6 MVP link      FAILED, twice (this tree, and the sources of 6f9998ce5): pass 1 LNK2005, no image, so finalising was never reached. C_vt_003ABF1C::Slot1 is defined in
                src/frontend/screenmgr.cpp:256 and again under #ifdef B3_MVP in src/frontend/screens/C_vt_003ABF1C.cpp:544. Not caused by q4x (none of its files; mvplink.py's change
                is in the blob builder), but mvplink.py's change is therefore UNTESTED in an MVP link. Merge item 6

va | size | status | attempts | note
0x12FA40 | - | MATCH | 1 | direct Func_12E4D0 call; harness 58/58, MATCH in relink q4x_c
0x18D0E0 | - | MATCH | 1 | direct call tried, reverted (comment in the source); harness 34/34 before and after
0x11FFA0 | - | MATCH | 1 | WheelDot no longer static; harness 50/50; 0x13C60 at its address in q4b
0x11B10 | 640 | MATCH | 1 | GetQuatOf rewritten in include/core/matrix.h; 15 user files, 0 lost
0x511C0 | - | MATCH | 1 | hud_006 start-up object; harness 2/2

NEW RULES (docs/research/final-link.md "q4x", one line in docs/RULES.md)
- Library load order = order of the first references; one never-referenced COMDAT object that names one symbol per member sets it.
- /ORDER cannot place a folded function whose kept copy is static.
- extrafuncs.py: what the game calls where we call a function it does not have.

MERGE ITEMS
1. Repeat the final link on the next whole-program snapshot. The 0x10 step at 0x68980 came from 0x68620 (src/frontend/flow/C_vt_003AC1C0.cpp): two jump tables one entry short
   (case 0x19; case 2/6/14 of the inner switch, both empty). Repaired, harness 1/1, index tables equal the game's bytes; NOT yet seen in a link. Expected, not measured: the
   functions behind it at their addresses.
6. Delete the B3_MVP Slot1 in src/frontend/screens/C_vt_003ABF1C.cpp:542-, then run the MVP link test again.
2. CVoiceChatMode (xvoice voicechatmode.obj, 0x24E30D-0x24EE87) and the WMA voice decoder behind it are dropped from our image: nothing names _xhv_voicechat_mode. Find the game's
   reference (a pointer in data or the XHV wrapper blob) and give it the name. _IDirectSound_SetMixBinHeadroom@12 (0x2F55C8, called at 0x24E7E8) comes with it.
3. The three-argument CUVRect constructor (include/hud/hudwidget.h, src/render/C_vt_003AB368.cpp, harness/hud/hud_standins.h) has no user in src/ any more: delete it when those files are free.
4. CLAUDE.md, command list:
   python tools/libplace.py [--sections XPP,.text -v] [--qfe] [--write] [--link LINKDIR -v]   # (q4x) every XDK library object file placed in the XBE, section by section (6 s, no link); --write = config/library_order.txt, read by finallink.py; --link compares a finished final link
   python tools/extrafuncs.py --dir LINKDIR [--all]   # (q4x) functions our link has and the game does not, with what the game calls there; CALLEE = a call to another function than the game's (exit 1); ~10 s, no link
5. The next full ltcgfull run must confirm GetQuatOf (folds with 0x11B10), hud_006 and WheelDot: 0 lost expected, none of the three has been through a whole-program score.

SPLIT CORRECTIONS none
PROPOSED symbols.csv ROWS none (library names: build/reports/libplace.tsv)

FILES CHANGED BY q4x
new: tools/libplace.py tools/extrafuncs.py config/library_order.txt docs section "q4x"
changed: tools/finallink.py tools/mvplink.py tools/nativerefs.py config/ltcgfull_native_refs.txt config/ltcgfull_lib_members.txt include/core/matrix.h src/physics/physics_002.cpp
  src/frontend/flow/C_vt_003AC1C0.cpp src/vehicle/vehiclemodel.cpp (comment only) src/vehicle/playercarrumble.cpp src/hud/hud_006.cpp harness/hud/hud_006.drv.cpp docs/research/final-link.md docs/RULES.md

CHECKS
harness (progress.py --no-map + tuscore --cmp), 0 lost: physics_002, playercarrumble, hud_006, and the 15 files that use GetQuatOf / QuatPos (app_001 cameratuning C_vt_003A9384
  C_vt_003A93BC C_vt_003A93D0 C_vt_003AA118 players carstats C_vt_003B122C render_009 render_016 trafficmodels corona vec4). vehiclemodel: built again after the revert.
py_compile of the five tools; tools/test_libmembers.py 7 OK (before the last tool edits)
gate.py q4x: FAILS. All errors but one are "tracked file deleted" (another agent's file merges in progress); the one of q4x: "merge item: include/core/matrix.h modifies/deletes 24
  existing lines" (GetQuatOf's body), needs a review and --force-gate
NOT run: full progress.py, a full ltcgfull run, the emulator, tests for libplace.py / extrafuncs.py (none written), --no-lib-order as a separate measurement, matrix.h in files that include it without
  using GetQuatOf
