p138_tiny report: 15/15 MATCH (harness evidence only), 1 attempt each.
va | size | status | attempts | note
0x249B0 | 3 | MATCH | 1 | CModeStubsB::Nop4(int) ret 4
0x24B90 | 3 | MATCH | 1 | CModeStubsB::RetZero
0x24BA0 | 3 | MATCH | 1 | CModeStubsB::Nop8(int,int) ret 8
0x249C0 | 5 | MATCH | 1 | CModeStubsB::False16(4 ints)
0x26B40 | 4 | MATCH | 1 | CModeStubsB::Get51
0x15560 | 5 | MATCH | 1 | CStateMachineThunk::InitThunk (jmp 0x1B4170); driver stand-in for CStateMachine::Init added
0x15590,0x155B0,0x155C0,0x15670,0x15680,0x156C0,0x156E0,0x15710,0x15720 | 4-5 | MATCH | 1 | CModeStubsA methods
progress: gameobj 25/30, gamemodes_007 45/53 (no regressions; previously 15/20 + 40/48 matched counts + my additions).

New rules: shared vtable stubs used by many classes = non-virtual members of a field-offset-only stub struct (include/game/vtstubs_p138.h) pinned with PIN_METHOD; no class edits needed. A tail-jmp thunk = derived struct calling Base::Method(args) qualified.
Split corrections: none.
Merge items: new header include/game/vtstubs_p138.h (new file, owned by this batch). Real vtable slots still point at the stub-struct symbols' addresses only via the final link; when classes get decompiled, replace with real virtuals.
symbols.csv rows: none proposed (addresses likely already named; stub names are placeholders).
Pack issues: none; the pack's "IFile::Cancel" name for 0x24B90 is just one of many sharing slots.
