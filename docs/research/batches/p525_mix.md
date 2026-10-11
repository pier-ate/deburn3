p525_mix report

TU counts (python tools/progress.py <tu>): before my first edit, surfaces 15/36 (pack); after my last edit: surfaces 15/36, traffic_001 8/13,
crashprops 13/21, C_vt_003ABE7C 8/13 (untouched). Whole-tree matched 2573 before and after (no regression); attempted 4216 -> 4219.

va | size | status | attempts | note
0x00115130 CarMgrCall | 0xe74 (batch said 0xe8c) | NONMATCHING | 3 builds | real source in src/vehicle/surfaces.cpp (after Func_114F30). Frame 0x144 vs the game's 0x114
    (about three extra CVec4 slots from the forceinline BlastObject helper's pos/at/rv copies), so every [esp+N] differs and the loop
    register homes cascade (889 diff lines). The prologue, id scan, range/force selection, SSE maths, switch and call set-ups follow the game.
    tried: CONV_STACK on both flags (needed, else `wide` arrives in AL), volatile flags (the game rereads them; fixed the prologue),
    BlastObject helper shared by both pools (loops 2/3 are identical in the game). Not yet tried: BlastObject pos/at as scalar copies,
    pointer-walk driver loop (game compares edi with &g_trafficDrivers[254].m_174), casting the rv stores, permuter.
0x0009D580 (slot 0 of C_vt_003ABE7C, 0xbc2 bytes, ends 0x9e142) | not-attempted | 0 | out of tool budget: the function is a 6-state machine with ~35 callees
    (see "decode notes"); no stand-ins or source written, nothing in the tree references it.

New source/declaration facts (CarMgrCall)
- 0x115130 is the "shock wave" of a crash. Args: (g_carMgr, car, bool wide, bool narrow); both flags are bytes on the stack (pushes 0/1 in the callers).
  wide: range g_blastRangeA (0x3EBE88 = 30), force 0x3EBE90 (3), also calls car->Func_127180 (debris burst). narrow: 0x3EBE84 (20) / 0x3EBE8C (2).
  neither: range/force from the 8-byte table at 0x5A8D18 (force, range) indexed by FindCarIndex(car->racer+0x1970 id). A 4-slot id list at mgr+0xE9CA8 stops a
  kind-4 car from firing twice.
- It iterates: traffic drivers (254 x 0x180 from 0x625FB0, flag m_174 &1 && !&2, distance < range -> Func_111750(car, mgr, driver, 1));
  racers' cars (mgr+0xE6B80, count mgr+0xE6C8C: push via Func_125100(0x10,..) plus one of 6 axis pushes by i % 6 (0x3EBE94), damage m_mode=2, Func_1253C0(true),
  the 0x671E0800/0x77042838 traffic id test, sorted nearest-4 list for kind-1 cars); the manager's 64 objects (0x4E0 each at mgr+0xD3380, mask mgr+0xE9C98)
  and the crash pool (32 x 0x780 at mgr+0xC4380, mask mgr+0xE9CA0) via CCarEntity::ApplyForce with a random unit direction (CRandom at 0x64ACE8 inlined,
  scale g_breakerRandScale). Finally SetPartTarget(car pos, car) and the stamped nearest cars get dirty bits 0xF0/0x10 and their target/time (g_worldTime).
- Declaration changed: CarMgrCall(CCarMgr *, CCarView *, bool wide, bool narrow) (was int a, int b) in include/traffic/carview.h.

Files changed
- src/vehicle/surfaces.cpp (CarMgrCall + SBlast* view structs + externs g_blast*, g_40ADE0, g_trafficCarIds; four #includes added mid-file: core/random.h, audio/sound3d.h, camera/cartables.h, debug/entitymgr.h)
- include/traffic/carview.h (CarMgrCall prototype: bool, bool)
- harness/traffic/traffic_001.standins.cpp, harness/vehicle/crashprops.standins.cpp (CarMgrCall stand-in signature bool, bool)
- harness/vehicle/surfaces.drv.cpp (HarnessEntry525 for CarMgrCall)
- harness/vehicle/surfaces.p525.cpp (new: stand-ins FindCarIndex, CCarView::Func_127180, Func_1253C0, CSlotCar::Func_125100, SetPartTarget; data g_blast*, g_blastTable, g_40ADE0/F0, g_breakerRandScale, g_worldTime)
Check the stand-ins' conventions with --dump before trusting: SetPartTarget (ecx/edx) is a guess via a shift-count use, not verified.

New matching rules
- A bool/char stack param whose caller pushes a dword needs CONV_STACK else LTCG passes it in AL; `volatile bool` makes the game's per-use reread (CarMgrCall prologue then matched).
- The 0x4E0-byte manager objects and 0x780-byte crash-pool objects share one push routine; the game inlines it twice (identical code), so write one forceinline helper.

Merge items for header owners
- SBlastCar/SBlastObj/SMgrBlast in src/vehicle/surfaces.cpp are local views (TODO(merge)): car+0x1F0 mass, +0x215 kind, +0x2429/+0x242A ids,
  obj +0x1CC spin scale, +0x1F0 mass, +0x20E flag, mgr +0xE6B80 car list / +0xE9C98 masks / +0xE9CA8 id list belong in CCarView / the entity table (CMgrView in surfaces.cpp covers the +0xD3380 objects only).
- g_40ADE0 (CVec4 1,0,0,0) is declared in surfaces.cpp, not in include/gamemodes/modes007.h next to g_40ADF0.

Split corrections: none. CarMgrCall ends 0x115fa4 (jump table at 0x115fa4..0x115fbc), so the size is 0xe74 + 0x18 table, not 0xe8c.

Proposed symbols.csv rows (addresses not yet in the file)
0x003EBE84,g_blastRangeB,data,,medium,p525_mix,float 20: CarMgrCall range when the narrow flag is set
0x003EBE88,g_blastRangeA,data,,medium,p525_mix,float 30: CarMgrCall range when the wide flag is set
0x003EBE8C,g_blastForceB,data,,medium,p525_mix,float 2
0x003EBE90,g_blastForceA,data,,medium,p525_mix,float 3
0x003EBE94,g_blastDirs,data,,medium,p525_mix,int 6: CarMgrCall axis-push switch modulus
0x003EBE98,g_blastDebrisScale,data,,medium,p525_mix,float 35
0x003EBE9C,g_blastSpinScale,data,,medium,p525_mix,float 0.35
0x005A8D18,g_blastTable,data,,medium,p525_mix,struct {float force; float range;} per car index (FindCarIndex)
0x0040ADE0,g_40ADE0,data,,medium,p525_mix,CVec4 (1 0 0 0) alternative impulse axis

Decode notes for 0x9D580 (for whoever picks it up; C_vt_003ABE7C slot 0, thiscall this=ECX->EBX, frame `and esp,-16`, sub esp 0x94)
- Entry: if g_feScreenPhase (0x557A64) != 5 return. switch (char this+0x1B15 (m_state), 0..5) via table 0x9E144:
  0 -> 0x9D5B5, 1 -> 0x9DAD4, 2 -> 0x9DC78, 3 -> 0x9DB9D, 4 -> 0x9DD19, 5 -> 0x9DF36 (default -> return).
- State 0 (0x9D5B5): UpdateList(this); switch on g_netSession.m_lobby vcall slot 3 (0x57BCFC): 0 -> return; 1 -> (0x9D784) clear lobby flags
  0x57BD12/0x57BD10 = 0, 0x57BD11 = 1, ShowLobbyError(this, [0x57BD14]); 2 -> if m_count (+0x1B0C) > 0 && g_input.MenuAccept(0): index = u16 +0x1AF8,
  IsEntryJoinable -> if entry flags (+0x18B4 + idx*0x48) & 2: state 5, widget 0x550E70 Func_CDDD0(true,0)..., else JoinEntry; state 1, sfx Func_141440, release the
  four widgets 0x554900/0x554940/0x554960/0x555FA8 whose flags 0x55490A/0x55494A/0x55496A/0x555FB2 are set, build the title text (Utf8ToUnicode(this+0x10), FormatWithText),
  C_vt_003AB4C0::SetText at 0x550C38, then C_vt_003AB550::Func_EDA80 on 0x554960. Then (all states fall to the shared tail at 0x9D7A6) the input block:
  MenuBack -> g_fe_557A68 = 3 and the screen-exit tail 0x9DCAE; MenuPressed10 -> exit 0x24; MenuUp/MenuDown move the cursor with CFeListPos::Prev/Next (0x9D8xx)
  and scroll (+0x1B04) against CLobbyClient::CancelRequest (0x1BB020 = result count); then the row-highlight rebuild loop (5 columns, 0x190-byte labels, g_feFade 0x557880 /
  g_feColourHighlight 0x5578A0 / g_feColourSelected 0x557890 copied with CVec4::operator= 0x116A0, C_vt_003AB5D0::Func_D5DA0).
- State 1 (0x9DAD4): lobby state 0 -> return, 1 -> 0x9DC4F (error, as above), 2 -> if g_netSession active (0x572985) and FindFreeSlot (0x1B7E40) > -1: g_fe_557A6C = (char)g_race.input.m_b38 (0x4AED44), 557A68 = 1,
  55927F = 0, 557A5C = g_fe_557838, 557A64 = 3, sfx Play (0x141010) once (0x411571), PlayJoinedGame (0x141640).
- State 2 reads `m_pad1b10` (+0x1B10) and starts the join: Func_1B7AB0, the 0x20-byte request block on the stack (callbacks 0xFD710/0xFD720, 0x4A1EBC = 0, Func_1B81B0, Func_FDAC0, CLobbyClient::Join).
- State 3 (0x9DC78): UpdateList then MenuBack/MenuPressed10 as exit, State 4 (0x9DD19): C_vt_003AB5A0::Poll (0xCD2A0) then the "searching" text box (g_feTextBoxParams 0x571DA0,
  Alloc 0x1C6850 twice, SetupTextBox 0x1C2790, SetupPanelEx 0xFAD30), State 5 (0x9DF36): dialog input: MenuBack closes (Func_141480, HideDialog), Left/Right/Up/Down page the dialog
  widget (0xCE080/CE140/CE200/CE250 + PlayKbMove), Pressed12/13 select pages 2/3 (+PlayKbSelect), GetPads loops over the 4 pads testing word [pad+0xB8]/[pad+0xC4] to pick page 3/4,
  MenuAccept -> Func_CF2E0(g_widgetMgr+0xF50 type, +0xF54 index) + PlayKbSelect.
- Callee conventions are in the pack; exit tails: 0x9D854 pops the three saved registers and `ret` (no stack args).

Context pack gaps
- The pack lists the callee stand-in locations but not which TU-local globals the harness defines (p406/p483 supply g_trafficCarIds, drv supplies g_trafficDrivers[4] and g_64ACE8); I had to grep.
- harness.py --only does not filter the printed diff (the whole TU is printed); tryfn prints the whole TU too, so I sliced the section by the "0x... : differs" header lines.
- The pack's "callers" for CarMgrCall do not say the flags are bytes (callers push dwords but the body tests `byte [ebp+0x10]`).
