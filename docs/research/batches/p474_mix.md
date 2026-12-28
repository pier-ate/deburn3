Batch p474_mix report

| va | size | status | attempts | note |
| 0x00096FE0 Func_96FE0 | 0x521 | NONMATCHING | 3 compiles (1 link fix, CONV_STACK, row-reference local) | Real source in src/frontend/online/C_vt_003ABF84.cpp (harness stand-in removed). Differs: register homes (game column=EBX, row offset=EDI, j=ESI with j/row offset spilled to [esp+0x14/0x18]; ours j=EBX, column=EDI, row=ESI), case-0 name arm and empty-record arm layout, store scheduling of the record/style arms. Structure (jump table 0..5, shared integer-format tail, style arm for row 0, record arm, empty arm, placeholder-text arm for an unused row 0) follows the disassembly. TU still 3/6 (Slot2, Slot3, Compare MATCH), nothing lost. |
| 0x0009AFE0 Func_9AFE0 | 0x547 | NONMATCHING | 4 compiles | Real source in src/frontend/online/C_vt_003ABECC.cpp (harness stand-in removed). The region loop (first ~100 instructions: IndexOf/variant checks, region by first letter, text id switch) matches the game exactly; differs from the header block on: game keeps constant 5 in ECX and re-reads the body style byte in BodyDisabled (ours forwards 5; same unresolved pattern as 0x9BBA0), header count if/else layout (`jb else; mov [edi],4; jmp; else: mov [edi],ax`), later bodies' store order. TU still 3/12 matching. |
| 0x001659A0 CFlowPartState::Func_1659A0 | 0x54a | NONMATCHING (under #ifdef B3_MVP) | 4 compiles | Written in full in src/race/race_001.cpp under B3_MVP: harness-visible it moves `this` to EBX (game ESI) and costs Update 0x165940 its MATCH (19/40 -> 18/41). Frame (and esp,-16; sub esp,0x118), prologue, g_race notes, the three shot arms, FlowFastestEntry/Func_1655A0/Build/Build2/StartShot calls, the section lookup, Cast call and both timer-start arms follow the disassembly; 257 diff lines are mostly the EBX/ESI swap cascading. Harness keeps the old stand-in; race_001.timer.cpp holds the callee stand-ins for when the body is made harness-visible. TU 19/41 matched after the change (Update MATCH kept). |

Counts: matched 0, attempted 3, assigned 3. No regressions (race_001 19 matched incl. Update; ABF84 3; ABECC 3).

NEW MATCHING RULES / OBSERVATIONS
- 0x96FE0: the board cell text is one 3-D array g_feBoardTexts[9][5][35] (row, column, 35 wchar; stride 0x46); records g_feBoardRecords[9][5] (0x50), steps g_feBoardCells[9][5] (12), name-cell styles g_feBoardStyles[5] (0x40 apart). Stack arg is the column (1 or 3), EAX the board row.
- 0x9AFE0: a switch on j with the compiler folding j into each case (add eax, const per case) and a post-switch `if (j == 0) style else if (show) record else clear` reproduces the jump-threaded layout (`ja default: test esi,esi; jne record`).
- 0x1659A0: the game's `jp` after `ucomiss; lahf; test ah,0x44` is `m_18 == 0.0f` taken when NOT equal; `comiss 0, x; jb` is `!(0.0f >= x)`.
- 0x1659A0: inlined FlowTimerStart (already in race_001.cpp) covers both timer arms; i180 = 0 / 1 distinguishes them.

SPLIT CORRECTIONS
- None. 0x96FE0 is 0x521 bytes (ends 0x97501), not 0x53c (the batch size included the jump table).

MERGE ITEMS (shared headers, additions only)
- include/frontend/online/screens_C_vt_003ABF84.h: added struct SBoardStyle (0x40 bytes, CheckSize) and `void __stdcall Func_96FE0(int row, int column);`.

FILES CHANGED
- src/frontend/online/C_vt_003ABF84.cpp (Func_96FE0 real source; stdio.h/core/conv.h includes; local prototype of Func_96FE0 removed)
- src/frontend/online/C_vt_003ABECC.cpp (Func_9AFE0 real source)
- src/race/race_001.cpp (Func_1659A0 under B3_MVP, helper structs, extra includes)
- include/frontend/online/screens_C_vt_003ABF84.h
- harness/frontend/online/C_vt_003ABF84.refresh.cpp (96FE0 stand-in replaced by data/callee stand-ins: g_feBoardTexts, g_feBoardStyles, g_feBoardStyleTemplate, Utf8ToUnicode, CFeTextRecord::operator=, DrawPromptText, FeTextBoxSize)
- harness/frontend/online/C_vt_003ABF84.snprintf.nogl.cpp (new: _snprintf)
- harness/frontend/online/C_vt_003ABECC.drv.cpp (Func_9AFE0 stand-in removed)
- harness/race/race_001.standins.cpp (stand-in unchanged in effect, comment added)
- harness/race/race_001.timer.cpp (new: Progress, WorldSectionAt, CShotTree::Cast, g_worldStreams, g_fe_5A3759, g_session, g_crashSetup2P, g_app for the B3_MVP body; unused while B3_MVP is off)

PROPOSED config/symbols.csv ROWS
0x00467A28,g_feBoardTexts,data,none,medium,p474_mix,board cell text UTF16[9][5][35] (row column 35 wchar)
0x0056D6B0,g_feBoardStyles,data,none,medium,p474_mix,per-column SBoardStyle[5] 0x40 apart
0x0044D0CC,g_trackOpen,data,none,medium,p474_mix,per track variant open flag (already declared in C_vt_003ABECC.cpp)

CONTEXT PACK GAPS
- 0x96FE0 listed callee CFeTextRecord::operator= (0x75950) but its pack stand-in list pointed at other TUs' drivers; no stand-in existed for this TU.
- Pack gave size 0x53c for 0x96FE0 (true 0x521) and listed the callee table 0x97504 as code.
- CWorldStream: defined in a header chain not visible from the pack; redefining it in a harness file is a C2011 error.
- Update 0x165940's match depends on Func_1659A0's convention (callee this=ESI): the pack's "callers" section shows only the call site, not that a real body changes Update.
