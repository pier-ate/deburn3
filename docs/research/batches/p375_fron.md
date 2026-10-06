Batch p375_fron report

va | size | status | attempts | note
0x000A7410 | 0x2b7 | MATCH | 1 | COnlineScreen3ABDF4::Func_A7410; same shape as Func_A9120 (back = rep[6] -> RestoreState(); rep[14] CE000, rep[15] CE040; Pressed10 = the PollDone start-cue block with g_fe_557A68 = 0x24)
0x000B2B90 | 0x2b3 | MATCH | 4 | COnlineScreen3ABE84::Func_B2B90; match needed (a) no cached count local (m_170 reloaded each time), (b) region switch(name[0]) {case 'A'; case 'E'; default: 'U'?0:3} rather than if-chain
0x00099E20 | 0x2ad | NONMATCHING | 7 | accept path only: pair lo/hi load order vs sink pointer, g_fe_557838 hoist; best variant 11 diff lines
0x0009A0D0 | 0x2ce | NONMATCHING | 8 | accept path only: register choice (idx EDX/ECX/EDX), lang OR through ESI, 0x1a store arms; same family as 0x99B90

Progress: C_vt_003ABECC 3/7, C_vt_003ABE84 2/3, online_004 13/23 (no regressions; online_004 +1).

New matching rules
- Stack buffers in different scopes (GetPads CPad *[4] and a char name[13]) are overlapped by the game; ours overlaps them too when the loop body has no CgsID local spilled: reading g_trackList.ids[i] into a CgsID local is fine, but caching `n = m_170` across the FindTrackIndex call spills id and grows the frame (0xB2B90).
- A 3-way char dispatch 'A'->2, 'E'->1, else 'U'?0:3 laid out as je/je/else + mov eax,1 / mov eax,2 tails = switch with two cases and a default (an if-chain lays the A arm first).
- The accept path of the ECC option screens (0x99B90, 0x99E20, 0x9A0D0) shares one unsolved schedule: game loads g_fe_557838 (xmm0) after the first sink stores and uses ECX/EDX for the pair; ours hoists/interleaves.

Split corrections: none.

Merge items (header edits, additions only)
- include/frontend/online/screens_C_vt_003ABECC.h: added struct COptionPair {int a,b;}; COptionSink gained m_24 (COptionPair, +0x24) and OrMid18(int); COnlineScreen3ABECC: replaced char m_pad6f8[0x701-0x6f8] by int m_6f8, int m_6fc, char m_pad700 (m_701 stays at 0x701).
- harness: removed the stand-ins of 0xA7410 (online_004.drv.cpp), 0xB2B90 (C_vt_003ABE84.drv.cpp), 0x99E20/0x9A0D0 (C_vt_003ABECC.drv.cpp); added GetEventTrack stand-in to C_vt_003ABECC.drv.cpp; new harness/frontend/online/C_vt_003ABE84.input.cpp and C_vt_003ABE84.cgsid.cpp; ABE84 driver got FE_STANDIN_PLAY, g_trackList, g_optionTextIds, FindTrackIndex and SetItemEnabled stand-ins.
- src/frontend/online/C_vt_003ABE84.cpp: new includes (sfxplayer, raceobj, idlist, events, cgsid) and extern g_optionTextIds.

symbols.csv rows: none new (all addresses already named; fields: sink +0x24/+0x28 pair of the 0x99E20 option block, screen +0x218 table of event ids, +0x6f8/+0x6fc selection indices).

Pack notes
- tools/tryfn.py prints the diffs of every function in the TU (hundreds of lines); status for the target is a single line `0x...: MATCH/differs`, diff lines precede each status line. A --only filter on the printed diff would help.
- Pack said ABE84 "0 matching" but Slot0 matches once Func_B2B90 is real.
- tools/variants.py failed once with FileNotFoundError on os.remove of its temp file (second run fine), probably a concurrent run in the same src directory.
