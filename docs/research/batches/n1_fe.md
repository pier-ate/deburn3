Batch n1_fe (continuation run; prior run's files verified, harness re-run)
va | size | status | attempts | note
0x000AFBE0 | 0x1e | MATCH | - | CancelWait (switch on m_state, case 1)
0x0006B110 | 0x20 | MATCH | - | FlowStartStep
0x0006ADB0 | 0x2b | MATCH | - | AdvanceMode
0x0006B200 | 0x3f | MATCH | - | FlowLobbyMask
0x000AFB60 | 0x75 | MATCH | - | PollPrompt
0x0006A8F0 | 0x79 | MATCH | - | UpdateSessionScreen
0x000B01F0 | 0x79 | NONMATCHING | 8 (prior run) | game has push ecx/pop ecx slot and hoists g_promptButtons[2] load above text-bank branch
0x000AF960 | 0x7c | MATCH | - | Slot0 (jump table)
0x000B0160 | 0x86 | MATCH | - | PollAccept
0x0006B240 | 0x8d | NONMATCHING | 8 (prior run) | uninitialised-result default block placed last in game, right after dispatch in ours; shared return-0 tail differs
0x0006ADE0 | 0xa0 | MATCH | - | Tick
0x0006B2D0 | 0xa8 | NONMATCHING | 8 (prior run) | same default-block placement as 0x6B240
Totals: 9 MATCH / 12 assigned (all attempted). Online TU 4/5, flow TU 5/7 in harness.
Note: 0x6B200 body keeps only IsGameOwner call (harness MATCH, per-function evidence only).
New rules: none.
Split corrections: none. (ctxpack listed 0xAF960 as 0x63 and 0x6ADE0 as 0x90; task sizes 0x7c/0xa0 include jump tables.)
Merge items: new headers include/frontend/C_vt_003AC150.h and include/frontend/online/screens_C_vt_003ABE14.h (untracked, added).
symbols.csv rows: none proposed.
Pack gaps: none significant.
