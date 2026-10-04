Batch p116_prof report

va | size | status | attempts | note
0x1E4C0 | 0xfe | MATCH | 1 | Func_1E4C0(flag=EAX, record=EBX, region stack): Func_1E3D0 plus '!g_44D558[i]' (vehicles) / '!g_44D50F[i]' (events)
0x1E1A0 | 0x10d | NONMATCHING | 4 | logic complete; only block layout differs: game keeps first 'return false' epilogue (edi popped) inline after the flags&1 test, later exits jump back to it
0x1E8D0 | 0x104 | NONMATCHING | 5 | MergeScores (int rows). game keeps compare result in EAX through a join: 'mov eax,3; cmp eax,2; je; cmp eax,mode' (3/0 not threaded); ours threads them
0x1E9E0 | 0x115 | NONMATCHING | (shared with 1E8D0) | MergeTimes (float rows, comiss); same issue
0x1EBD0 | 0x107 | NONMATCHING | (shared) | MergeResults (0x30-byte rows, 12-dword copy); same issue
0x1EE80 | 0x100 | NONMATCHING | 4 | SubmitRaceRecords(records=EAX, flags=EBX, twoPlayers stack byte). Game stores the result to one stack byte [esp+7] after each SubmitEventResult call (dead store) before returning al; ours returns directly. Prologue/convention/callee set-up match.
(attempts for the three mergers counted together: 5 variants of the compare helper; all call MergeRecords still MATCH)

New rules / findings
- Merge routines: rows compared (value gt=3, lt=0, eq=1, identical entry=2); dispatch 'r==2 skip; r==mode insert at j (shift rows down, copy row)'. Empty-row skip tests byte +0x15 (date) == 0xFF, not player +0x14 (as in the asm).
- tryfn.py: the diff block of a function is printed BEFORE its status line ('  0x... name: differs'); easy to misattribute.
- A '// FUNCTION: 0x... ' line without a symbol takes the symbol from the following comment text (got '?done@@'); give the symbol explicitly ('// FUNCTION: 0x0001e4c0 Func_1E4C0').
- Single-caller target functions get inlined into HarnessEntry: call a target 3x with different args in the driver.

Split corrections: none.

Merge items / harness changes
- harness/profile/profile_002.drv.cpp: removed the MergeTimes/MergeScores/MergeResults stand-ins (now real in src); added SubmitRaceRecords call + decl.
- harness/profile/profile_001.drv.cpp: removed the Func_1E1A0 stand-in (real now); added stand-ins FindEventVehicle, FindEventClass, globals g_44D558, g_44D50F, calls to Func_1E1A0 / Func_1E4C0.
- No include/ changes. New externs in src/profile/profile_001.cpp: g_44D558[kNumVehicleIds], g_44D50F[kNumEvents]; any harness that includes profile_001.cpp as callee needs them (none found).
- progress: profile_001 27/32 (was 26/30); profile_002 11/17 (was 11/13); no regressions.

Proposed config/symbols.csv rows
0x0001E1A0,Func_1E1A0,function,stdcall(ecx=best),medium,p116_prof,event open to profile/pick check
0x0001E4C0,Func_1E4C0,function,stdcall(eax=flag;ebx=record),medium,p116_prof,Func_1E3D0 variant skipping done flags
0x0001E8D0,MergeScores,function,stdcall(edx=src),medium,p116_prof,merge ranked table
0x0001E9E0,MergeTimes,function,stdcall(edx=src),medium,p116_prof,merge float time table
0x0001EBD0,MergeResults,function,stdcall(edx=src),medium,p116_prof,merge event result table
0x0001EE80,SubmitRaceRecords,function,stdcall(eax=records;ebx=flags),medium,p116_prof,submit finished race to records
0x0044D558,g_44D558,data,,low,p116_prof,bool[100] vehicle done flags
0x0044D50F,g_44D50F,data,,low,p116_prof,bool[73] event done flags (g_goalDoneCopy+0x14)

ctxpack gaps
- 0x1EE80: pack omitted EBX (flags) as a register input and the stack byte's type; had to read the caller.
- 0x1E8D0/0x1E9E0/0x1EBD0 pack labels did not say which is the float/int/wide variant (1E9E0 is float).
- pack lists callees of 0x1E1A0 only as FindEvent etc.; FindEventVehicle/FindEventClass had no stand-in in the driver.
