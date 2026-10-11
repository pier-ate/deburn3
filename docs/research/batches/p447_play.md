Batch p447_play (unwritten traps from the MVP play run). 0 of 3 match; all three are real source (out of B3_MVP) with TARGETs, NONMATCHING.

va | size | status | attempts | note
0x0018EA50 | 0x3B4 | NONMATCHING | 4 | src/vehicle/vehicle_012.cpp DrawResultTags(CRaceResults *results, int view) (view=EAX). Logic complete (sort by camera distance, rank via session mode Slot44 or racer rank, DrawTagSprite per rival). 278 diff lines: game keeps camPos in a stack slot (subps with memory operand), n spilled to [esp+0x1c], frame 0x84 vs ours 0x74 (arrays at +0x60/+0x78 vs +0x50/+0x68). Tried _mm_sub_ps vs Vec4Sub, diff hoisted (256 lines), n before camPos.
0x000CB5F0 | 0x3D2 | NONMATCHING | 1 | src/frontend/widgets/C_vt_003AB5C0.cpp C_vt_003AB5C0::Func_CB5F0, now returns bool (mov al,1). First draft compiles and runs in the harness; 126 diff lines (frame 0x78 vs 0x48: the game shares vector slots between the two bar set-ups / two images; g_feTextureId load placement). Not iterated further (budget).
0x0001EFE0 | 0x46E | NONMATCHING | 4 | src/profile/profile_002.cpp ResetEventRecords (stand-in removed from the driver). Five-row loops are unrolled in the game (explicit rows), integer base `(int)records + e*0x17C`: 16 diff lines left, ebx/ebp temp swap in the result rows and records loaded into EDI not EDX.

Progress after: C_vt_003AB5C0 3/4, vehicle_012 0/3 (was 0/2 before + new), profile_002 11/19 (was 11/18; the new function is the 19th), C_vt_003AC014 1/3, C_vt_003AC06C 0/2 (ran only after my stand-in fix; I did not see its baseline: please compare with the previous progress.json).

Header/signature changes (all stand-ins updated):
- include/frontend/widgetmgr.h: C_vt_003AB5C0::Func_CB5F0 void -> bool; fields m_28[0x38-0x28] replaced by float m_28, float m_2c, uchar m_30, uchar m_31, char m_32[6] (size unchanged, 0x38). Stand-ins updated: harness/frontend/screens/C_vt_003AC014.drv.cpp, harness/frontend/screens/C_vt_003AC06C.drv.cpp (both return true).
- src/debug/entitymgr.cpp: Mvp_DrawResults_18EA50 (undefined trap decl) replaced by DrawResultTags(CRaceResults *, int) (declaration at ~1805, call at ~1949, inside the B3_MVP block). entitymgr harnesses unaffected (B3_MVP only). The MVP link must now resolve DrawResultTags by its // FUNCTION: 0x0018ea50 annotation; run mvplink and check traps.csv (old row Mvp_DrawResults_18EA50 disappears).
- harness: vehicle_012.drv.cpp (HarnessEntry now (arg, view), globals g_raceState, g_slotCars, g_currentView, RaceProgressAhead stand-in), vehicle_012.standins.cpp (Set2DState8F), C_vt_003AB5C0.drv.cpp (includes widgets_001.cpp for 0xB52A0, fe_setimage.h, SetText/Draw2DSprite/DrawFe* stand-ins, globals), profile_002.drv.cpp (ResetEventRecords stand-in removed).

New matching rules / findings:
- 0x1EFE0: unrolled five-row loops need explicit rows via static __forceinline helpers (a counted int loop with a body this size is not unrolled); an integer base `int ev = (int)records + e*0x17C;` + constant offsets cut the diff from 246 to 12 lines (pointer ev: 344, events[e] direct: 246).
- 0x1EFE0 event layout: SEventRecords = 5 time rows (0x1C each) then 5 result rows (0x30 each: name, car/colour/player/date at +0x12..+0x15, value +0x18, second name +0x1C, car2/colour2 +0x2E/+0x2F).
- 0xCB5F0 data: TU-local statics 0x570AE8=90, 0x570B18=438, 0x570B20=640, 0x570B3C=413 (xcu_snapshot.bin; file value is 0). Scratch reader: build/agent_p447_play/snap.py (run with PYTHONPATH=tools).
- 0x18EA50: object at g_session+0x1B8 is a CGameMode (virtual Slot44 -> bool); VC7.1 has no __thiscall keyword in function-pointer casts (C4234), call the virtual through the class.

Split corrections: none.

Merge items:
- widgetmgr.h change above (owner of frontend/widgetmgr.h).
- include/vehicle/raceresults.h RaceProgressAhead is declared __fastcall; DrawResultTags relies on it.

Proposed symbols.csv rows (only addresses not already present; check first):
0x0018EA50,DrawResultTags,func,stdcall(results;view=eax) ret 4,likely,p447_play,"name tags above rival cars: sorts by camera distance, ranks via CGameMode::Slot44 or racer rank, DrawTagSprite"
0x0001EFE0,ResetEventRecords,func,stdcall(records) ret 4,likely,p447_play,"resets the 100 event leaderboards (5 time rows + 5 result rows each)"
0x004075D0,g_fePivotHalf,data,CVec2 (0.5;0.5),likely,p447_play,"shared pivot passed to SetImage/SetText by C_vt_003AB5C0::Func_CB5F0"
0x00570AE8,s_cb5f0_iconX,data,float 90,likely,p447_play,"C_vt_003AB5C0 TU-local initialised static"
0x00570B18,s_cb5f0_barY,data,float 438,likely,p447_play,"C_vt_003AB5C0 TU-local initialised static"
0x00570B20,s_cb5f0_barW,data,float 640,likely,p447_play,"C_vt_003AB5C0 TU-local initialised static"
0x00570B3C,s_cb5f0_textY,data,float 413,likely,p447_play,"C_vt_003AB5C0 TU-local initialised static"

Context pack gaps:
- Pack did not say that 0x18EA50's stack arg is a CRaceResults (needed raceresults.h) nor that session+0x1B8 is a CGameMode.
- Pack listed 0x570xxx unnamed .data floats as "?" with value 0; the real values come only from build/mvp/xcu_snapshot.bin (suggest ctxpack print them).
- Callers of Func_CB5F0 have their own stand-ins in two other drivers (C_vt_003AC014, C_vt_003AC06C); the pack's stand-in list for the TU did not show them.
- tools/xbedata.py --xcu takes an index, not a VA, which is easy to misuse.
