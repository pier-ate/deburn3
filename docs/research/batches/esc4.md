esc4 (Opus escalation): argument set-up order, gamemodes_007 volatile, header name clashes
==========================================================================================
Full progress before: 1511 matched / 2013 attempted (build/esc4_before.json)
Full progress after:  1534 matched / 2036 attempted (build/esc4_after.json)
Per-function compare: no function lost a MATCH. This task gained 9. The other new entries (flow_004,
screens_024, C_vt_003ABF1C, widgets_002, C_vt_003AB4C8, traffic_001) come from concurrent batches.

va | size | status | attempts | note
0x000589E0 | 0x5A  | MATCH | 1 | hud_012 FormatInt: Utf8ToUnicode declared (src, dst, size) (R9)
0x00058A40 | 0x84  | MATCH | 1 | hud_012 FormatIntUnit: same fix
0x000D2A90 | 0xF7  | MATCH | 3 | C_vt_003AB538 FormatThreeNumbers: R9, plus a harness fix. The aligned HarnessEntry put WStrFormat's arg4 on the stack (R7a); the aligned calls moved into CallWidget()
0x000D2B90 | 0xA7  | MATCH | 3 | FormatTwoNumbers: same fixes
0x0017A720 | 0x185 | MATCH | 2 | score_003 GetScoreMessageText: R9 (Utf8ToUnicode, FormatStrUnit(str,dst,fmt,unit)), plus WStrCpy now returns UTF16* (R10)
0x001AE200 | 0x91  | MATCH | 2 | entitymgr EntityMgr_RenderStream: 0x19B1B0 is CMeshRenderer::RenderList(list); the pushed renderer is `this`, which is evaluated last (R9)
0x001B2DF0 | 0x24  | MATCH | 1 | string_001 WStrCpy: returns the end of the copy (R10)
0x0002C080 | 0x45  | MATCH | 0 | gamemodes_015 FormatWithText: side gain of the Utf8ToUnicode fix (CWideText ctor in gamemodes/modetext.h)
0x0018DFD0 | 0x24  | MATCH | 1 | vehiclemodel C_vt_003B1204::Slot5: a CVec4-returning virtual (aidriver.h)
0x00025850 | 0xDD  | MATCH (unchanged) | 2 | gamemodes_007 V19: volatile removed. Root cause: the AI drivers are a member of g_raceState (aggregate aliasing)
0x0019B1B0 | 0x30  | MATCH (unchanged) | 1 | world_005: now CMeshRenderer::RenderList and still matches

Counts: 9 new matches (8 assigned items plus the 0x2C080 side gain), 0x25850 now matches without
volatile, 0 regressions.

Root causes
-----------
1. Argument set-up order. All six items share one cause: a call site evaluates its arguments right
   to left in declaration order, register arguments included, and evaluates the object of a member
   call (`this`) last.
   - cg1/unicode.h: Utf8ToUnicode and Utf8ToUnicodeChecked are (const char *src, UTF16 *dst,
     int size). The registers are unchanged (dst=EAX, src=EDX). A script swapped every caller: src,
     harness stand-ins, modetext.h and the unicode.drv.cpp macros. The unicode.cpp definitions are
     updated too.
   - score/scoremessage.h: FormatStrUnit(str, dst, fmt, unit), with unit=EAX and str=ECX. fx_001
     0x17C0A0 still matches.
   - world/staticworld.h: 0x19B1B0 is CMeshRenderer::RenderList(CMeshGroupList *list), with `this` on
     the stack and list=EDI. CMeshGroupList::Render is removed.
   - cg1/wstring.h: WStrCpy returns UTF16* (the end of the copy). That return is why dst is in EAX.
   - harness/frontend/widgets/C_vt_003AB538.drv.cpp: the aligned CVec2 in HarnessEntry put the whole
     call chain in alignment mode, which re-homed WStrFormat's EBX arg4 on the stack (R7a). A noinline
     helper under the aligned entry was not enough. The aligned calls moved into CallWidget().
2. gamemodes_007 0x25850: the loop stores go to 0x73F190 + i*0x2470 + 0x23F8, which are the AI
   drivers. These sit inside the race state, at 0x73A184 + 0x500C right after racerPool[2].
   entitymgr reaches them as 0x60EA00+0x130790, counted by +0x12B7C4 (= numRemote). Declared as a
   separate global (g_feShowCars), the compiler proves the stores can't alias numRemote and hoists the
   load out of the loop. Fix in game/racers.h:
   - CRaceState::racerPool[8] becomes racerPool[2] (0x4C + 2*0x27E0 = 0x500C);
   - add CAIDriverSlot aiDrivers[5], raw 0x2470-byte storage with no vptr.
   The loop is now `for (i < g_raceState.numRemote) g_raceState.aiDrivers[i].m_23F8 = 2;`.
3. Header clashes:
   - CListener: NOT unified, because the two are different objects.
     - trackaudio.h's CListener is a 0x40-byte pose at CTrackAudio+0x270, and nothing uses it.
     - audioengine.h's CAudioListener is the polymorphic listener at CSoundMgr+0x520.
     - harness/audio/audio_001.engine.cpp defines its own local `struct CListener { virtual void
       Update() = 0; }`. That is the audioengine object, with slot 0 = Update.
     Renaming CAudioListener back to CListener would clash with that harness and with trackaudio's.
     Suggestion: once audio_001.engine.cpp includes cg1/audioengine.h, rename trackaudio's unused
     struct to CTrackListenerPose and audioengine's to CListener (slot0 -> Update).
   - 0x1C4A00: the two online headers named the same callbacks differently, and reused one pair of
     names across different addresses:
     - screens_C_vt_003ABE7C.h declared FeDrawIcon()/FeDrawIconText() for 0x1C4320/0x1C4A00;
     - screens_C_vt_003ABF34.h declared FeDrawRowCell/FeDrawRowText for the same two addresses,
       and FeDrawIcon/FeDrawIconText for 0xED280/0xED6A0.
     Unified on the existing definitions:
     - DrawFeIcon (0x1C4320, frontend/fedraw.h);
     - FeDrawIconTextAt (0x1C4A00, cg1/fenode.h);
     - SizeFeIconBox (0xED6A0, widgets_009, fedraw.h);
     - DrawFeIconBox (0xED280), newly declared in fedraw.h.
     Both headers now include cg1/fenode.h, and call sites cast to the cell pointer types. The
     stand-ins in the two drivers are renamed and have distinct bodies. 0x1C3750/0x1C4750 still have
     two names each (FeDrawCell/FeDrawCellText in ABE74/ABE7C, FeDrawBlank/FeDrawBlankText in ABF34).
     The signatures are the same and nothing clashes, so they are left (merge item).
   - aidriver.h Slot5: now `virtual CVec4 Slot5()`, which matched 0x18DFD0 (see the table).
   - CTrafficNode/CRoadNode: merged into world/roadnet.h's CRoadNode, with the full layout, the
     methods and a 0x118 size check.
     - CNodeLinks moved into roadnet.h.
     - CRoadSpline is gone: its +4 int* is CNodeLinks::point, so world_013 now reads
       g_roadNodes[node].m_links->point[point] (same code).
     - trafficnode.h includes roadnet.h; trafficmodels.cpp and its harness are renamed.
     - Unchanged counts: trafficmodels 18/25, world_013 5/7, ai_016 8/9.

New matching rules. Each has a line in docs/RULES.md; the long form is in ltcg-conventions.md
(R9, R10 and an R7a addendum) and ltcg-matching.md ("Argument order, returned pointers and aggregate
aliasing (esc4)").
- R9: a call site sets up arguments right to left in declaration order (register arguments too), and
  evaluates `this` last.
- R10: a leaf's pointer parameter in EAX, against R3's order, is often the return value (WStrCpy).
- A loop bound that is reloaded after each store means the stored array is a member of the bound's
  aggregate (0x25850).
- A noinline helper under an aligned HarnessEntry is still aligned: split the aligned part into its
  own helper.

Split corrections: none.

Merge items for header owners
- include/frontend/C_vt_003AB4E8.h g_feShowCars (0x73F190) is the same storage as
  g_raceState.aiDrivers[5] (game/racers.h), but frontend carstats.cpp still uses the separate global.
  Long term, keep one definition (the race state member) and make CFeShowCar a view of CAIDriverSlot.
- include/ai/aicar.h CAIDriver (0x2470 bytes, with vptr) is the polymorphic view of CAIDriverSlot,
  i.e. C_vt_003B1204.
- include/hud/awardswidget.h WStrCpyEnd is now redundant with cg1/wstring.h WStrCpy (which returns
  UTF16*). Replace it when awards.cpp 0x5A010 is reworked; its stand-in is in
  harness/hud/hud_text_standins.h.
- 0x1C3750/0x1C4750: pick one name each (FeDrawCell/FeDrawCellText or FeDrawBlank/FeDrawBlankText).
- CListener vs CAudioListener: see item 3 above.
- Running batches: new code that calls Utf8ToUnicode or FormatStrUnit, or uses
  CMeshGroupList::Render, CTrafficNode or g_raceState.racerPool[>1], must use the new declarations.
  None of the six excluded files used them when the change was made.

Corrections to existing config/symbols.csv rows. Not edited here, to avoid clashing with concurrent
batches:
0x001B2C60 Utf8ToUnicode: declaration (src, dst, size), convention "src=edx dst=eax size=stack"
0x001B2CE0 Utf8ToUnicodeChecked: declaration (src, dst, size)
0x001B2DF0 WStrCpy: returns UTF16* (the end of the copy); confidence matched
0x0019B1B0 CMeshGroupList::Render -> CMeshRenderer::RenderList, "this=stack list=edi ret 4"
0x0017C0A0 FormatStrUnit: declaration (str, dst, fmt, unit), unit=eax str=ecx

Proposed config/symbols.csv rows (new addresses)
0x0018DFD0,C_vt_003B1204::Slot5,func,"this=ecx hidden CVec4 result on stack ret 4",matched,src/vehicle/vehiclemodel.cpp,"returns the position at +0x40 (esc4)"
0x001C4320,DrawFeIcon,func,"cdecl 5 stack args",likely,include/frontend/fedraw.h,"icon draw callback; pairs with FeDrawIconTextAt 0x1C4A00"
0x000ED280,DrawFeIconBox,func,"cdecl 5 stack args",guess,include/frontend/fedraw.h,"inline box draw callback (widgets_007); pairs with SizeFeIconBox 0xED6A0"
0x000ED6A0,SizeFeIconBox,func,"cdecl hidden CVec2 result",matched,src/frontend/widgets/widgets_009.cpp,"size callback paired with 0xED280"
0x0073A184,g_raceState,data,,likely,include/game/racers.h,"CRaceState; 0x60EA00+0x12B784"
0x0073F190,g_raceState.aiDrivers,data,,likely,include/game/racers.h,"5 x 0x2470 AI drivers (vtable 0x3B1204) = 0x73A184+0x500C = 0x60EA00+0x130790; frontend g_feShowCars"
