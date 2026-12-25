b3x: addrcheck.py (what the address masks hide) as a tool, all rows read, difftest repaired

RESULT
17 source changes in 17 TUs (all functions below were and are MATCH; 0 lost by tuscore --cmp in every TU). One is a real
behaviour bug a player meets (0x68D00). Two are wrong callees without a visible effect today (0x157300, 0x40820). The rest are
wrong objects, names, slots or operand orders that only the final image sees.
Tools: addrcheck.py + test + allowlist, undefobj.py + relink.py --name-undefined, difftest.py repair.
Harness and ltcgfull MATCHes are evidence only; nothing here is proven for the final image.

va       | size  | status   | attempts | note
0x68D00  | -     | MATCH    | 1 | BUG. C_vt_003AC1EC.cpp: 0x68DC4 `mov esi, 0x55AB74` is the name-entry page (g_screenMgr.m_s17E4); ours used
         |       |          |   | 0x55AB68 = m_s17D8, the delete-save page (24 places). Player: creating a profile drove the wrong menu page.
0x157300 | -     | MATCH    | 1 | vehiclelist.cpp GetVehicleClass: nine calls 0x157321..0x157425 reach 0x244BB1 = _strnicmp, ours strncmp.
         |       |          |   | Nothing visible as long as the ids are upper case.
0x40820  | -     | MATCH    | 1 | water.cpp LoadWaterTextures: 0x40979/0x40A50 call 0x243872 = operator new, 0x409B8/0x40A8F call 0x24386D =
         |       |          |   | operator delete; ours malloc/free (0x24419D/0x2440A5). Nothing visible.
0x1BA679 | -     | MATCH    | 1 | C_vt_003AC6F8.cpp: pushes 0x1BA500 = LobbyLoginCallback; ours named LobbyStateCallback, defined nowhere.
         |       |          |   | Nothing visible (the port had an alias). (place, not a function start)
0x6FDA0  | -     | MATCH    | 1 | C_vt_003ABE4C::Slot1 -> Slot0 (vtable 0x3ABE4C slot 0). The PC build already works around it.
0x7A1C0  | -     | MATCH    | 1 | C_vt_003ABE2C::Slot1 -> Slot0 (vtable 0x3ABE2C slot 0); slot 1 is the empty 0x20CD0.
0x23870  | -     | MATCH    | 1 | environment.cpp: its short C_vt_003AAE48 now declares all overrides (vtable slots 2 and 4 were the base's).
0xA812B  | -     | MATCH    | 1 | online_004.cpp: operand order of m_19 ^ m_18. Nothing visible. (place)
0x7CEAE  | -     | MATCH    | 1 | screens_016.cpp: the same. (place)
0x72FE0  | -     | MATCH    | 1 | C_vt_003AC0A4.cpp: sum operand order at 0x72FEB. Nothing visible.
0x71867  | -     | MATCH    | 1 | C_vt_003AC044.cpp OpenCarShow: m_fade stored before m_fadeTime. Nothing visible. (place)
0xB1002  | -     | MATCH    | 1 | C_vt_003ABF9C.cpp: m_failed stored before m_busy. Nothing visible. (place)
hud_009  | -     | MATCH    | 1 | g_hudViewWidth/Height are this TU's own copies 0x54FA88/0x54F8F0, not a second pair of globals.
0x571610 | data  | MATCH    | 1 | C_vt_003AB4D0.cpp: g_fe571610 is kPickRootX (two names, two objects before).
render_026| -    | MATCH    | 1 | kBarTop/kBarBottom are g_hudGridLeft/Right (0x54F394/0x54F374).
0x54F46C | data  | MATCH    | 1 | C_vt_003AB368.cpp kRandScale and audio_015.cpp Jitter (0x14A6F0, 0x151602) read g_breakerRandScale. Nothing
         |       |          |   | visible unless the value is tuned.
0x57284C | data  | MATCH    | 1 | net_005.cpp: address comment on g_feBarUV; its second name in a disabled draft is now a #define. No effect.
0xFB94A  | -     | (kept)   | 2 | net_005.cpp: the game reads object 0x409880 (12.5), we a literal; by name 0xFB900 goes 0 -> 14, reverted.

1. tools/addrcheck.py
  DIR = a finished ltcgfull or relink folder; writes build/reports/addrcheck.tsv, exit 1 while an unexplained row is left; ~2.5 min.
  config/addrcheck_ignore.txt: rows read and right, with reasons, plus LIB rows (game address of ~95 library functions; the names
  were checked against libcmt/xapilib/dsound/xmv/xonline with libmatch, or through the function they call).
  tools/test_addrcheck.py passes on build/ltcgfull_i21: b2x's four fixes (0x6E547/58/69/7A, 0x6DCAC, 0xAAAA9, 0x80297) and 0x68DC4 are
  reported, and no other WRONG row in those functions. It skips when the folder is gone.
  ltcgfull links with undefined symbols at the image base, so 5886 sites were not comparable. `relink.py NAME --dir DIR
  --name-undefined --score` links the snapshot again with one stub per undefined symbol (tools/undefobj.py): 0 sites left over.
  0x157300 and 0x40820 showed only there. Such a link is for addrcheck, not for scores (see 0xBA6A0 below).
  Last run, on build/relink/b3x2 (i21 + my TUs, before the water.cpp edit): 18 rows left. 4 WRONG-CALLEE = the malloc/free sites
  above, fixed in src afterwards and checked in the harness only; 5 LITERAL and 9 SPLIT = leads below.
  Not compared: 10 functions whose name has two map symbols (0x157E60 0x162A90 0x6B7A0 0x6B830 0x6C8B0 0xF0CB0 0xEF600 0x5EBE0 0x2C080
  0x485F0), every NONMATCHING function, and 1391 CONST rows (literal for a read-only object of the same value; counted, not read).
  UNLISTED rows of function-local statics (0x7546F0-0x754C78) and of D3D's globals are explained as address RANGES, not one by one: a
  mix-up of two zero-start statics inside one range would not be seen.
2. src/eaonline (449 matching functions) is in no whole-program link; I ran the same check on its harness builds (scratch script
  build/agent_b3x/ea.py, --no-statics mode; UNLISTED and CONST rows not read). No wrong callee: the rows are names spelled another way,
  stand-ins with equal bodies folded by the harness link, and malloc/free, which are right there.
3. Tables: every vtable our links emit compared slot by slot: the two slot-0 names above, 0x3AAE48 (above), and the entitymgr.h
  placement classes (below). Vtables no matching code stores and no class name spells are not covered. Jump tables: switchcheck
  483 SAME, 1 CASES 0x1BDE00 (explained). Strings: 0x17F055 only (a loop end, right). Const tables against .rdata: only what
  xcuvals/portdatacheck cover, see 4.
4. Data only the XBE supplies
  g_netWorldMargin 0x40A200 (50,50,50,0), g_unitX 0x408F10 (1,0,0,0), g_unitY 0x408F20 (0,1,0,0) are static .data in the game. Our
  CVec4 has a constructor, so it has no constant initialiser, and tools/datadefs.py wrote bare definitions = zero. The PC build takes
  the bytes from the XBE by address and is right; the final link is not. NOT FIXED: merge item 1.
  portdatacheck.tsv in the main checkout (2026-12-24, not re-run): BUG g_iEaThreadRun 0x3C5E24, DIFFERS g_carDescIds 0x3A0508,
  DIFFERS kPlayMovie4 0x38FEE8 (the port has it as kPlayMovie2), four DIFFERS? (s_boxPos x2, kRowChoices0, s_boostVerts). I
  listed them but did not trace them. xcuvals: 0 DIFF; kBarWidth 0x4D60EC is 1 unit off (game computes it at 0x25E0F0).
5. difftest.py
  0x1834E0 WEAK: when the game's side of a trial does not end, learn() ran BETWEEN the two sides; it marked 0x3C0D0 as returning a
  pointer, so the callee ran for the game and was stubbed for ours (trial 8, writes by 0x3C28B only on the game's side). The marks are
  now fixed at the start of a trial. 0x1834E0 is SAME, 60/60 trials.
  I took b2x's loosening out of test_difftest.py (WEAK fails again, at least 4 must be caught). The stricter test then failed on a
  second function the skip had hidden, 0x1318F0 (WEAK at trial 8): a 16-byte store to the null page was cleaned for its first dword
  only, so ours read the game's leftovers at 0xC4. All of the store is cleaned now; 0x1318F0 is SAME, 60/60.
  The skipped WEAK functions are why the self-test caught 3. Now: SAME on 6, 5 caught, not seen 0x15D170 (as before). Verdicts of other
  functions from before these two repairs (WEAK rows most of all) are worth running again.

RELINKS (2, on i21, folder untouched): b3x2 4160 -> 4160, gained 0x5F4A0 (known load-order tie), LOST 0xBA6A0
  (C_vt_003AB4F0.cpp, `xorps xmm1,xmm1` against `movaps xmm1,xmm0`). I did not touch that TU and it is a MATCH in the harness. Both my
  relinks used the stub object, so I cannot say whether the stubs or one of my edits causes it. Check it in the next full run.

MERGE ITEMS
1 g_netWorldMargin / g_unitX / g_unitY: a small data TU that declares `class CVec4 { public: float x, y, z, w; };` and defines
  `__declspec(align(16)) CVec4 g_netWorldMargin = { 50.0f, 50.0f, 50.0f, 0.0f };` gives the same decorated name with static data; the bare
  definitions in C_vt_003AC6E8.cpp and fe3d.cpp go, and datadefs.py must leave them out. Not built, no scores.
2 D3D globals under a second name, each an own object in the link: g_pD3DDevice = D3D__pDevice 0x35FB48 (radialblur.cpp,
  render_006.cpp), g_d3dDirtyFlags 0x35D6A8 = _D3D__Device+8, g_heapSize3609FC = ?m_PushSegmentSize@CDevice@D3D@@2KA (assets_001.cpp). Not tried.
3 hudsigns.cpp `static SHudSignStyle s_signStyle[3]` 0x54F510 contains hud_002's g_hudFontStyle 0x54F530 (= s_signStyle[1]): one global.
4 s_captionIds 0x3EB058 (C_vt_003ABE04, C_vt_003AC094) and the static point 0x7547F0 (camera_002, C_vt_003AB4D0): one inline function's
  local static each in the game, two objects in ours.
5 entitymgr.h placement classes (SEnt*, CEntType*): vtables 0x3B1108..0x3B1240 hold V0 stand-ins; CEntTypeB stands for both 0x3B11A0
  and 0x3B1188 (0x1A9946, 0x1A9A13). The PC build fills them by address.
6 LITERAL rows: 0x154703, 0x1549E5 (0x3EC95C/960), 0xFB94A, 0x12064B, 0x12077D (0x3EBF68/64) read writable objects nothing writes.
7 include/audio/audiogame.h:69-70: add `// 0x003EC24C` and `// 0x003EC970` to g_audio3EC24C / g_audio3EC970.
8 port/online/eagaps.cpp:148 and port/web/online/eaaliases.cpp:57: the LobbyStateCallback alias is no longer needed. The port and web
  builds were not built with any of these changes.
9 Undefined names whose function has a body under another one: C_vt_003AC0F0 / online_004 call CB3TableComponent::Release (= Func_ED140);
  C_vt_003ABF84 ApplyIncrease (= 0x8A2F0); NetSessionLobbyCallbackA/B (= Func_FD710 / NotifyLobbyEvent).

NEW RULES (proposed lines)
- After each whole-program link: relink.py --name-undefined --score, then addrcheck.py on that folder; exit 0 is the goal.
- A CRT or library callee is masked like any other: strncmp/_strnicmp and malloc/operator new have the same call shape.
- Operand order of ^, + and chained stores is masked when both operands are globals or members at absolute addresses.

CHECKS: progress.py --no-map and tuscore --cmp per changed TU, 0 lost; argroles on six of the TUs: no rows; switchcheck: 0x1BDE00 only;
  annbind: no output; test_addrcheck and test_difftest OK. No xemu or PC run.
  gate b3x: 1 ERROR, merge item: include/frontend/screenmgr.h changes two existing lines. Only their comments and nothing else differ
  (0x7A1C0 is slot 0, 0x20CD0 slot 1 of C_vt_003ABE2C). It needs --force-gate, or drop that hunk; nothing depends on it.
  C_vt_003AB4D0.cpp already went in with the coordinator's m35x commit 91b087dd2.

FILES (mine): src/assets/vehiclelist.cpp src/audio/audio_015.cpp src/cg1/online/C_vt_003AC6F8.cpp src/frontend/flow/C_vt_003AC1EC.cpp
  src/frontend/online/{C_vt_003ABF9C,online_004}.cpp src/frontend/screens/{C_vt_003ABE2C,C_vt_003ABE4C,C_vt_003AC044,C_vt_003AC0A4,
  screens_016}.cpp src/frontend/widgets/C_vt_003AB4D0.cpp src/hud/hud_009.cpp src/net/net_005.cpp src/render/{C_vt_003AB368,render_026,
  water}.cpp src/world/environment.cpp include/frontend/screenmgr.h (comments) harness/assets/{crtstr.h,vehiclelist.crt.cpp}
  harness/frontend/screens/{C_vt_003ABE2C,C_vt_003ABE4C}.drv.cpp harness/render/water.crt.nogl.cpp config/symbols.csv (two names)
  config/addrcheck_ignore.txt tools/{addrcheck,test_addrcheck,undefobj,relink,difftest,test_difftest}.py
  Not mine: C_vt_003AB500.cpp, widgets_001.cpp, widgets_011.cpp, tools/slotorder.py, tools/reloadorder.py.
SPLIT CORRECTIONS: none.   SYMBOLS: none new (0x24419D malloc, 0x2440A5 free, 0x243872 operator new, 0x24386D operator delete are LIB rows).
