p183_prof report
va | size | status | attempts | note
0x1C1D0 | 0x16a | MATCH | 6 | Profile_1C1D0 (new-profile reset). bool/char loops (not memset, not int stores) for the 0x447 flags, 0x433 goalDone, 0x451 carOwned, eventLevel/vehicleLevel give the original's lea-edi-before-mov-ecx order
0x21EB0 | 0x187 | MATCH | 8 | C_vt_003AADF8::OnMessage (new class in include/gamemodes/savestate.h)
0x1D2C0 | 0x18f | MATCH | 2 | IsGoalMet; `v = c[i] > set->values[i] ? c[i] : set->values[i]` gives stat-in-ECX / record-in-EDX order
0x1B820 | 0x1df | MATCH | 3 | Profile_1B820(int amount, SProfileRecord*, CgsID car, CgsID track, bool flag) __stdcall; amount=EDI, record=ESI; goal-counter raise written as 15 explicit ifs (a loop gets unrolled/hoisted differently)
0x1C9D0 | 0x1ee | NONMATCHING | 8 | Profile_1C9D0: same logic; register allocation differs (i in EAX not EDX, cup hi half spills, frame 0x20 vs 0x18)

Counts: 4 matched / 5 attempted / 5 assigned. progress: profile_001 33/41, profiles 5/7; game_006 and profile_003 re-checked after adding stand-ins to harness/profile/profiles_deps.inc.

New rules
- Zero stores of bool/char arrays: write as `for (i<N) a[i] = false/0` loops, not memset/int stores: the compiler then emits lea edi / mov ecx / rep stos in the original's order and the right zero registers (0x1C1D0). May help NONMATCHING 0x1B2B0 (zero register issue).
- Switch lowering with an empty-looking case (`case SAVESTATE_FOUND: return;`) keeps the `sub eax,0xb; je end` step (0x21EB0); case blocks: put the last-in-chain case first in source.
- Shared tail between two paths (goto label inside an `if (!FindSave) {...}` arm) reproduces the backward jump (0x21EB0).

Split corrections: none. 0x1D2C0 is 0x18f bytes (ends 0x1D44F), not 0x1cc.

Merge items (include/): include/gamemodes/savestate.h: added class C_vt_003AADF8 (OnMessage 0x21EB0, int m_step at +0x18).
Harness: profile_001.cgsid.cpp added (includes src/cg1/valuedb/valuedb_001.cpp); profile_001.drv.cpp lost its Profile_1C9D0 stand-in (now real); profiles_deps.inc gained g_saveJob and CSaveDevice::FindSave stand-ins.

symbols.csv rows
0x0001C1D0,Profile_1C1D0,function,custom(EDX=record),medium,p183_prof,fresh profile record reset
0x0001B820,Profile_1B820,function,stdcall+EDI=amount ESI=record,medium,p183_prof,credit race result to record counters
0x00021EB0,C_vt_003AADF8::OnMessage,function,thiscall,medium,p183_prof,save-flow state walking profile slots
0x0039E2A8,g_eventSelectable,data,,low,p183_prof,byte per event
0x0044D164,g_trackOpenCount,data,,low,p183_prof,count of open tracks

Pack gaps: 0x1D2C0 size was wrong in the batch list; pack did not list that profiles.cpp is compiled by game_006/profile_003 harnesses (needs deps.inc stand-ins); no stand-in existed for CSaveDevice::FindSave or g_saveJob.
