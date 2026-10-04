Batch p114_prof report
progress.py: profile_001 26/30 (was 19/25), profile_002 11/13 (was 10/12). No regressions.

va | size | status | attempts | note
0x0001CF50 | 0xbc | MATCH | 3 | Profile_1CF50; needed __declspec(noinline) (else inlined into ApplyProfile) and the vehicle search as a static inline returning -1 at loop end
0x0001ECE0 | 0xc2 | MATCH | 2 | SubmitTrackResult (__stdcall, tracks=EAX; player and flags need CONV_STACK or flags goes to a register)
0x0001D1D0 | 0xa5 | MATCH | 2 | IsGoalDone; `bool done=false; ... if (v>=target) done=true; return done` keeps the shared tail
0x0001B2B0 | 0xe5 | NONMATCHING | 2 | Profile_1B2B0; only zero register: game stores through EAX/ECX re-zeroed after each rep stosd, we hoist one zero into EBX (extra push/pop ebx). Tried loops vs explicit int stores.
0x0001E3D0 | 0xe7 | MATCH | 2 | Func_1E3D0 __stdcall(flag=EAX, record=EBX, region stack); needed `region == GetTrackRegion(..)` operand order
0x0001B3A0 | 0xfe | MATCH | 2 | Profile_1B3A0; the 4x5 table stores must be written in the original order (explicit t[r][c] lines)
Side effects: 0x1D490 UpdateGoals, 0x1BE60 ApplyProfile, 0x1E5C0 Func_1E5C0 now MATCH (NONMATCHING annotations removed) because the real callees replace the old stand-ins.

New rules
- A `// FUNCTION:` annotation must be directly followed by the definition line: an `extern` between it makes tools/harness skip the function silently (no status line at all).
- A single-caller out-of-line function in the same TU gets inlined by LTCG; `__declspec(noinline)` on the definition reproduces the game's out-of-line copy (0x1CF50).
- Convention params ECX/EAX reported as "first reads" by convprobe can be `or ecx,-1` / `or edi,-1` writes (0x1E050, 0x1E3D0): not inputs.
- Counter global updated with `inc [mem]` in the game (0x1D490 UpdateGoals g_numGoalsDone): add it to harness_escape; otherwise LTCG keeps the count in a register.
- Zero-store runs: LTCG hoists one zero into EBX when >~30 zero stores surround rep stosd (0x1B2B0), the game rematerialises (unsolved).

Split corrections: none. 0x1D1D0 is 0xa5 bytes (pack already noted); 0x1E5C0 caller passes skip in EDI, record in EAX.

Merge items: none (no include/ changes).
Harness changes: harness/profile/profile_001.drv.cpp (removed stand-ins IsGoalDone/Touch/Profile_1B2B0/1B3A0/1CF50/CSlotCheck; added Func_1E1A0, Func_1E2B0, IsInRegion, GetEventTrack, GetTrackRegion stand-ins + globals g_goalTypes, g_goalTargets, g_vehicleIds, g_eventRank, g_44D127..9, g_44D14C; g_numGoalsDone escaped). harness/profile/profile_002.drv.cpp (SubmitTrackResult call).
src changes: profile_001.cpp: Profile_1B2B0/1B3A0 now return bool; new SProfileState (packed) view of the live profile block at 0x44CFC8; Func_1E3D0 replaces the CSlotCheck guess (1E3D0 args are (flag=AL, record=EBX, region stack), not (slot, flag, skip, record)).

Proposed symbols.csv rows (only new addresses)
0x0001CF50,Profile_1CF50,func,record=esi,likely,p114_prof,sets g_44D127..9 cup/milestone flags from best levels
0x0001B2B0,Profile_1B2B0,func,dst=edx ret al=1,likely,p114_prof,clears first 0x162 bytes of profile block
0x0001B3A0,Profile_1B3A0,func,list=edx ret al=1,likely,p114_prof,clears whole profile block (0x278 bytes)
0x0001E3D0,Func_1E3D0,func,flag=eax record=ebx region=stack(ret 4),likely,p114_prof,vehicle(flag)/event in region search
0x0001ECE0,SubmitTrackResult,func,tracks=eax player+flags stack(ret 8),likely,p114_prof,submit racer results to the 4 track tables
0x0001E2B0,Func_1E2B0,func,stdcall record entry x,low,p114_prof,not decompiled; stand-in only
0x0001E1A0,Func_1E1A0,func,best=ecx stack record event(ret 8),low,p114_prof,not decompiled; stand-in only
(0x39FBB0 g_goalTypes, 0x39FC00 g_goalTargets as data rows if the file takes them; 0x44D127/8/9 profile flags, 0x44D14C int added into goal type 14.)

Pack errors: convprobe "first reads" for 0x1E3D0 edi and ecx(fwd 1e050) were false (or-writes); the 1E3D0 pack row listed no stand-ins for 0x1E1A0/0x1E2B0 in profile_001's harness (they came from assets_010/011 standins); the ctxpack names 0x1B3A0 "ProfileFn_1B3A0" but tryfn needs the mangled name, so no name in the annotation.
