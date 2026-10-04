p108_prof report
va | size | status | attempts | note
0x1B640 | 0xa2 | MATCH | 5 | FindVehicleIdByKey(int key) __stdcall -> CgsID (EDX:EAX); vehicle key at +0x28; per-vehicle index inside the loop (&vehicles[i]) puts the load after the test
0x1BDB0 | 0xa8 | MATCH | 2 | NextOpenCup: __fastcall(cup=ECX, unusedEdx, unusedStack) + CONV_STACK(unusedStack) keeps ret 4
0x1DFC0 | 0x89 | NONMATCHING | 6 | only ecx/edx swap (isEvent flag vs loaded level); tried char/int/bool flag, decl order, re-reading flag from record
0x1E820 | 0xa8 | MATCH | 4 | InsertRecord(table=EAX, value, player, mode) __stdcall; loop as `while (cmp != mode) if (++i>=5) return;`
0x1EB20 | 0xa4 | MATCH | 1 | InsertResult, same shape with 0x30-byte rows
0x1EDB0 | 0x96 | NONMATCHING | 6 | only register choice for racers[..] pointer / sum (edx/ecx vs ecx/edx); mode=ECX, player=EDI, ev=ESI reproduced
TU progress: profile_001 15->17/23, profile_002 6->8/9 (no regressions).

New rules
- Callee-pop stack param that LTCG would drop (unused): CONV_STACK(p) in the src keeps it (0x1BDB0), no pin needed.
- Stand-in for a custom-convention (EAX/ECX or EBX/ESI) callee: do NOT PIN_FUNC (forces stack convention); use __declspec(noinline) and use the params before the call (EAX/ECX) or 2+ times after (ESI/EBX); to get EBX+ESI, add a local with a middle use count (it takes EDI): 0x1E5F0 stand-in.
- Early loop exit via `while (cmp != x) { if (++i >= 5) return; }` removes the post-loop bound check and leaves the `&t->rows[i] != 0` test (0x1E820, 0x1EB20).
- Pointer-walk base choice: reading numVehicles into a local before the vehicles pointer and indexing &vehicles[i] inside the loop gave the original +0x10 base and lazy load (0x1B640).

Split corrections: none.
Merge items: none (no headers changed). Local view structs (SResultRowV, SClassTail, SSelectView) live in the src files; SResultRow in profile/records.h lacks the +0x18 value field.
Callees not decompiled (stand-ins in harness/profile/profile_002.drv.cpp): 0x1E5F0 (EBX=player, ESI=row, clobbers EBP), 0x1E6B0 (EAX=player, ECX=row).

Proposed symbols.csv rows
0x0001B640,FindVehicleIdByKey,func,stdcall,medium,p108_prof,id of the vehicle whose +0x28 key matches (0 = none)
0x0001BDB0,NextOpenCup,func,fastcall ecx + stack,medium,p108_prof,next cup with goals done and fewer than 5 car goals
0x0001DFC0,SelectEventOrVehicle,func,custom ebx=level esi=record,medium,p108_prof,store front-end selection into the profile record
0x0001E820,InsertRecord,func,custom eax=table + stdcall 3,medium,p108_prof,ranked insert into 0x1C-byte row table
0x0001EB20,InsertResult,func,custom eax=table + stdcall 3,medium,p108_prof,ranked insert into 0x30-byte row table
0x0001EDB0,SubmitEventResult,func,custom ecx=mode edi=player esi=events,medium,p108_prof,insert racer result and report whether it ranked
0x0001E5F0,FillRecordRow,func,custom ebx=player esi=row,low,p108_prof,fills a record row (not decompiled)
0x0001E6B0,FillResultRow,func,custom eax=player ecx=row,low,p108_prof,fills a result row (not decompiled)
0x0044D4FB,g_goalDoneCopy,data,bool[20],medium,p108_prof,inside g_profileCopyB (0x44D4B8)

Pack gaps: 0x1E5F0/0x1E6B0 listed "not yet decompiled" though they are in the TU range (expected); g_73B938 is racerPool[0]+0x1768 and 0x73bb8c = racerPool+0x19bc (pack gave it); FindEvent is overloaded (eventrequest.h) so PIN_FUNC(FindEvent) fails in profile_001 driver (cast used).
