p142_tiny report: 15/15 matched (harness MATCH, per-function evidence only)
va | size | status | attempts | note
0x24B80 | 6 | MATCH | 1 | CModeStubsB::Ret14
0x269C0 | 6 | MATCH | 1 | Ret10
0x271E0 | 6 | MATCH | 1 | Ret2
0x155A0 | 7 | MATCH | 1 | CModeStubsA::Ret1f (fld 1.0)
0x15740 | 7 | MATCH | 1 | CModeStubsC::Get11e
0x1AF30 | 7 | MATCH | 1 | CNetRaceLapView::GetLapCount (view struct, not the real CNetRaceTask: its pad1c4 spans +0x1CC)
0x24B50 | 7 | MATCH | 1 | Ret3f (fld 3.0)
0x26C10 | 8 | MATCH | 2 | Is40Eq4: `return m_40==4` gives mov edx/xor/cmp; `if (m_40==4) return true; return false;` gives cmp mem; sete
0x25FC0 | 9 | MATCH | 1 | Clear51_40
0x155D0 | 0xC | MATCH | 1 | CModeStubsC::Is40Eq2 (plain `return m_40==2` gives the mov edx form here)
0x155F0 | 0xC | MATCH | 1 | Is40Eq3
0x247C0 | 0xC | MATCH | 1 | Clear04_40_05
0x26890 | 0xC | MATCH | 1 | Clear51_40_05
0x25040 | 0xD | MATCH | 1 | Set4c4dThen26CC0 (cast this to C_vt_003A9B18, tail jmp)
0x278A0 | 0xE | MATCH | 1 | Get2E(int) ret 4

New rules: same bool compare returns either shape (cmp mem/sete vs mov edx/xor/cmp/sete); `if(c) return true; return false;` yields the cmp-mem form (0x26C10), plain `return c;` the edx form (0x155D0).
Split corrections: none.
Merge items: include/game/vtstubs_p138.h (p138's header): CModeStubsB layout restructured (pad -> m_04,m_05,m_40,m_4c,m_4d,m_51, same offsets); added CModeStubsC, CNetRaceLapView, CModeStubsA::Ret1f and the CModeStubsB methods. Consolidation: these stub structs should become real vtable class methods.
symbols.csv rows: none proposed (names are placeholders).
Pack gaps: none.
