p111_prof report
va | size | status | attempts | note
0x0001BBE0 | 0xaa | MATCH | 4 | Profile_1BBE0 (record=EAX). Needed a `char zero = 0` used for the compare and the stores (dl constant reg); prev level read from eventLevel[] before the branch in BOTH arms (original does that).
0x0001B760 | 0xb3 | MATCH | 4 | ProfileAdd (existing decl in loadscreen.h kept). CONV_STACK(a), CONV_STACK(b) needed, else b goes to EDX and ret shrinks to 4. CgsID built by a union {CgsID q; struct{int lo,hi;}}.
0x0001E5F0 | 0xb3 | NONMATCHING | 6 | FillRecordRow; only the colour read differs: game keeps session+8 in EDI (add edi,8 after the car-id loads) and reads [edi+player*4+0x70]; ours folds to [edi+player*4+0x78].
0x0001E6B0 | 0xad | MATCH | 3 | FillResultRow, declared (row, player): EAX=player ECX=row needs the declaration swapped.
0x0001E760 | 0xb3 | MATCH | 2 | InsertTime(table=ECX, mode=EAX, float value, int player), __stdcall (ret 8). Float compare must read *rowValue through a pointer twice (no CSE).
0x00021C20 | 0xb4 | NONMATCHING | 4 | CSaveJob::Setup; same instructions, 11 lines of store/lea scheduling differ. Permuter candidate.
Totals: matched 4 / attempted 6 / assigned 6. Regressions: none (profile_001 17->19/25, profile_002 8->10/12, profiles 3/4, game_006 6/6, profile_003 1/3, loadscreen 11/12 unchanged).

New rules
- Partially inlined helper: WStrNCpy(dst,src,9) is expanded inline (static __forceinline CopyName) in 0x1E5F0/0x1E6B0 but called in the first branch of 0x1E5F0.
- A stack-passed second dword of a CgsID split into two int params: CONV_STACK both, else the second goes to EDX.
- Two register params both first used as args of one callee: LTCG assigns EAX to the last-pushed arg; swap the declaration to flip EAX/ECX (FillResultRow).
- Real .data tables (g_slotNames) must not be declared const in src/harness: const + harness initialiser gets folded; declare non-const.

Split corrections: none.

Merge items (include/): include/game/savegame.h: added `void Setup();` to CSaveJob (0x21C20, this=EAX). src/profile/profiles.cpp: `g_slotNames` declaration changed from `const char *const[]` to `const char *[]` (harness profiles.drv.cpp and profiles_deps.inc updated).
Harness: new harness/profile/profile_002.string.cpp (WStrNCpy stand-in). profiles_deps.inc gained g_saveDevice, XGetDiskClusterSizeA, CSaveJob::Init stand-ins.

Proposed symbols.csv rows (not already present)
0x0001E760,InsertTime,func,stdcall table=ecx mode=eax float+player on stack ret 8,likely,p111_prof,float-table flavour of InsertRecord
0x00021C20,CSaveJob::Setup,func,this=eax,likely,p111_prof,lays out 3 slot blocks + cluster sizes
(0x1B760 ProfileAdd, 0x1E5F0 FillRecordRow, 0x1E6B0 FillResultRow: check existing rows; none found by grep for these addresses)
0x0001B760,ProfileAdd,func,esi=profile edi=delta stack a b ret 8,likely,p111_prof,adds to profile total at +0x44; milestone flags +0x447
0x0001E5F0,FillRecordRow,func,ebx=player esi=row,likely,p111_prof,fills a leaderboard row
0x0001E6B0,FillResultRow,func,eax=player ecx=row,likely,p111_prof,fills a result row
0x0039DE40,g_milestoneTrack,data,,likely,p111_prof,10 signed bytes track index per milestone
0x0039DE4C,g_milestoneNeed,data,,likely,p111_prof,10 dwords total needed per milestone
0x004CFAD4,g_playerNames,data,,likely,p111_prof,g_race+0x28934 UTF16[18] per player

Pack issues: 0x1E760 had no name; 0x1E5F0 call to WStrNCpy pack said "can be included as real callee" but the inline copy loop elsewhere is the same function expanded (not flagged); the pack did not say ProfileAdd/FillRecord* params are stack/regs split for CgsID.
