Batch p483_mix report

va | size | status | attempts | note
0x0017D1F0 | 0x596 | not-attempted | 0 | budget; shadow/debug quad setup (SetVertexShaderConstant4 x4 + 0x1D7D50 calls, ret 4, this=EDI, and esp,-16). No draft existed. No src written.
0x00121560 | 0x5E4 | NONMATCHING | 4 | CGearbox::Step in src/traffic/traffic_001.cpp (promoted from the B3_MVP draft Mvp_EngineStep_121560 in playercarrumble.cpp, draft removed, its 2 MVP call sites now call Step). ~350 diff lines: boost arrives on the stack (game EDI), XMM homes differ. Tried: call from noinline helper outside the aligned HarnessEntry frame, shiftUp hoisted, m_5C branch order as the game, rng re-derived per use (a CRandom& local took EDI).
0x00110AF0 | 0x631 | NONMATCHING | 2 | EntityBankUpdate_110AF0 in src/vehicle/surfaces.cpp, promoted out of #ifdef B3_MVP (draft logic unchanged). ~450 diff lines: ours has push ebp/and esp,-8 frame and bank from [ebp+8]; game is frameless sub esp,0x224. Tried: PIN_FUNC in driver, bounds reloaded from memory in the first loops. Suspect SpawnDebrisPiece stand-in's ALIGN_NEED making it an aligned provider.

TU counts (progress.py): traffic_001 8/13 (before: 8 of 12 annotated; new fn NONMATCHING), surfaces 15/35 (before 15/34), playercarrumble 24/55 unchanged, vehicle_001 8/19 unchanged. No matches lost.

Files changed
- include/traffic/carview.h: CGearbox pads replaced by fields m_idle(+0x24), m_down(+0x2C), m_torque(+0x3C), m_knee1/m_knee2(+0x44/+0x48), m_boost/m_boostRange(+0x4C/+0x50), m_70(+0x70); pad30[8] kept; added Step() declaration. Offsets unchanged (struct still ends m_90 at +0x90).
- src/traffic/traffic_001.cpp (core/random.h include, externs g_frameTime/g_breakerRandScale/g_engineIdleTune, Step)
- src/vehicle/playercarrumble.cpp (draft body and forward declaration removed, 2 call sites -> CGearbox::Step; all inside B3_MVP)
- src/vehicle/surfaces.cpp (B3_MVP guard removed around EntityBankUpdate_110AF0, FUNCTION line, loop bounds)
- harness/traffic/traffic_001.drv.cpp (globals g_frameTime, g_breakerRandScale, g_engineIdleTune; CallStep helper; old HarnessEntry body moved to AlignedPart)
- harness/traffic/traffic_001.standins.cpp (CRandom::Float stand-in)
- harness/vehicle/surfaces.drv.cpp (HarnessEntry50 + PIN_FUNC for EntityBankUpdate_110AF0)
- harness/vehicle/surfaces.p483.cpp (new: qsort and Func_10D1C0 stand-ins)

New matching rules
- The game's CGearbox::Step reads its random generator with g_breakerRandScale (0x54F46C), not kRandScale, and uses two .data floats 0x41A4F8 (16.0) / 0x41A4FC (0.1) for the idle jitter and margin; the MVP draft used literals/kRandScale (harness cannot see this).
- A CRandom& local for the generator at this+0x68 takes EDI; the game re-derives lea [esi+0x68] per use (macro).

Merge items
- include/traffic/carview.h CGearbox (above); new extern floats declared locally in traffic_001.cpp: g_engineIdleTune[2] 0x41A4F8 (should move to a header).

Split corrections: none.

Proposed symbols.csv rows
0x0041A4F8,g_engineIdleTune,data,float[2],medium,p483_mix,"16.0 idle rpm jitter, 0.1 idle margin (CGearbox::Step 0x121560)"
0x00121560,CGearbox_Step,function,thiscall-custom,medium,p483_mix,"this=ESI boost=EDI three stack dwords ret 0xC result ST0"
0x00110AF0,EntityBankUpdate_110AF0,function,stdcall,medium,p483_mix,"bank,dt on stack ret 8"

Context pack gaps
- 0x121560 pack listed 0x3b17b8 etc. but not that 0x54F46C g_breakerRandScale and 0x41A4F8/FC are variables.
- Pack did not say that drafts for 0x121560 (playercarrumble.cpp) and 0x110AF0 (surfaces.cpp) already existed; had to grep.
