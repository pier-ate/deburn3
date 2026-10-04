p141_tiny: 15/15 MATCH (1 attempt each)
va | size | status | attempts | note
0x26B90 | 5 | MATCH | 1 | C_vt_003A9048::OnV23(a,b){OnRaceEvent(a,b);} tail jmp (new non-virtual decl in modes007.h)
0x26BA0 | 5 | MATCH | 1 | CModeStubsB::True16(4 ints)
0x18C3B0 | 5 | MATCH | 1 | C_vt_003B11C8::Slot1 -> ((CModelSlot1*)this)->Func_18D790()
0x18C3C0 | 5 | MATCH | 1 | C_vt_003B11C8::Slot2 -> Func_18DD20
0x155E0,15600,15630,15640,15660,15690,156A0,156B0,156D0,15700,17740 | 6 | MATCH | 1 | CModeStubsA::RetN() constants 7,6,13,15,8,16,17,18,19,20,3
Rules: tail-jmp thunk = one-line forward of same args to the callee-pop member. Real Slot1/Slot2 of C_vt_003B11C8 replaced harness stand-ins (removed from vehiclemodel.drv.cpp).
Merge items: include/game/vtstubs_p138.h (Ret* + True16 added), include/gamemodes/modes007.h (OnV23 added to C_vt_003A9048).
Split corrections: none. symbols.csv rows: none proposed.
Pack gaps: none.
progress: gameobj 36/41, gamemodes_007 47/55, vehiclemodel 15/22.
