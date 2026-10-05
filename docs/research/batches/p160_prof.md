p160_prof report

va | size | status | attempts | note
0x0001B4A0 | 0xF2 (batch said 0x117) | NONMATCHING | 5 | CRaceStats::Record; only the switch dispatch differs: game has an 11-entry byte-index table (types 1..11, 2/3/6/7/10/11 -> end), we get a 9-entry dword table; the compiler drops empty case labels (tried before/after, with default)
0x0001E2B0 | 0x11E | NONMATCHING | 11 (variants) | Func_1E2B0; head matches (split first ifs fixed it); remaining: flags&1 false-epilogue placement and the key loop (game: pointer + -(veh+0x24) offset reg, lea eax,[edi+esi]; cmp eax,4)
0x0001E050 | 0x125 | NONMATCHING | 7 | Func_1E050; only `add eax,edx` vs `add edx,eax` (quotient*13 + table value) differs
0x0001D090 | 0x133 | MATCH | 1 | Profile_1D090 (record=EAX)
0x00021D60 | 0x121 (batch said 0x148) | NONMATCHING | 6 | C_vt_003AADFC::OnMessage; the two inlined-Notify vcall arms are tail calls in the game (patch incoming arg slots, jmp [edx]), push+call+ret here; layout/table/Notify calls match
0x0001DE50 | 0x167 | MATCH | 2 | Profile_1DE50 (record=ESI); needs g_44D14C escaped in the driver (record may alias profile globals) and float (not double) casts

Counts: 2 matched / 6 attempted / 6 assigned.

New matching rules
- A byte-index jump table (types 1..11 with several types sharing one target) cannot be reproduced by writing empty `case` labels: VC drops labels that fall to the end (0x1B4A0). Unsolved.
- Early `return false` epilogues placed inline right after the test (0x1E2B0 head): write the two conditions as SEPARATE ifs (`if (!a) return false; if (b > 0) return false;`), not `||`; fixes the layout (98 -> 56 differing lines).
- Float math with unsigned->float through fild+fadd 2^32 and a dword `fmul 100.0f`: `(int)((float)u1 / (float)(u1+u2) * 100.0f)` (0x1DE50), not double.
- Global sums stored step by step (`g = 0; g = a; g += b; ...` kept as separate stores): escape the global in the driver (harness_escape) so it can alias the record loads (0x1DE50).

Split corrections
- 0x1B4A0 size is 0xF2 (ends 0x1B592; its jump table 0x1B594..0x1B5B7 follows), not 0x117. 0x21D60 size is 0x121 (ends 0x21E81, table at 0x21E84), not 0x148.

Merge items for header owners
- include/gamemodes/savestate.h: ADDED class C_vt_003AADFC : public CState (OnMessage, 0x21D60). 
- include/gamemodes/racestats.h: CRaceStats::counts should be [15] (offset +0x4C is read by Record; counts[14] is out of bounds in the current declaration; Record uses (&counts[0])[14]). CRaceEvent also lacks fields at +0x13D8 (byte), +0x13D9 (byte), +0x13E0 (ptr whose +0x173 is a signed char type id); Record reads them through char casts.
- include/game/savegame.h SProfileRecord: bytes +0x3CF+n (per-vehicle flag), +0x447..+0x450, +0x495, +0x497, +0x499 and ints +0x154..+0x16C, +0x200, +0x204, +0x208 are accessed by casts in profile_001.cpp.
- src/profile/profile_001.cpp: new externs (local) g_rankTable (0x39DD20, signed char[20]), g_profilePctA/B (0x44D140/0x44D144), g_numGoalsDoneB (0x44D148), g_goalExtraCount (0x44D23C), g_goalExtraCopy (0x44D118, bool[10]); g_44D14C already existed. Anyone defining them elsewhere should match these names.
- Harness: profiles_deps.inc gained g_saveFlow / CStateMachine base / CSaveDevice::Poll stand-ins (game_006 6/6 and profile_003 1/3 re-checked); profile_001.drv.cpp lost its Func_1E050/Func_1E2B0/Profile_1DE50/Profile_1D090 stand-ins (now real) and gained g_raceState, g_unlocked, g_rankTable, FindVehicle, FindVehicleClass stand-ins. harness/gamemodes/gamemodes_005.drv.cpp still has its own CRaceStats::Record stand-in (separate TU, unaffected; it was guessed against an older reading and also declares counts[] indices consistent with mine).

Proposed symbols.csv rows (only addresses not already in the file; verify)
0x0039DD20,g_rankTable,data,,likely,p160_prof,signed char[20] rank within a block of 20 unlockables
0x0044D140,g_profilePctA,data,,guess,p160_prof,set by 0x1DE50 (percentage)
0x0044D144,g_profilePctB,data,,guess,p160_prof,set by 0x1DE50 (percentage)
0x0044D148,g_numGoalsDoneB,data,,guess,p160_prof,count of goalDone flags set by 0x1DE50
0x0044D14C,g_44D14C,data,,guess,p160_prof,sum of +0x154..+0x16C minus +0x200 (0x1DE50)
0x0044D23C,g_goalExtraCount,data,,guess,p160_prof,count of set flags at record+0x447..+0x450 (0x1D090)
0x0044D118,g_goalExtraCopy,data,,guess,p160_prof,bool[10] copy of record+0x447 (0x1D090)

Context pack errors/gaps
- Record's pack said 0x117 bytes and 21D60 0x148: both include the following jump table/padding; the pack did flag it in a note.
- Pack listed 0x44D067 as g_eventUnlocked[72]; it is really g_unlocked[0] reached through a strength-reduced pointer (g_unlocked is declared in include/frontend/randomunlock.h).
- No decl was listed for FindVehicle/FindVehicleClass (cdecl, defined in assets_008/009) or the 0x39DD20 table; the pack could name the existing profile_001.cpp/driver stand-ins for Func_1E050/1E2B0/1DE50/1D090 (they had to be removed once the real bodies existed).
- CRaceStats has 15 counters (+0x14..+0x4C), the pack/header said 14.
