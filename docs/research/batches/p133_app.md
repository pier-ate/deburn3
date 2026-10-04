p133_app report
va | size | status | attempts | note
0x00012040 | 0x8e | MATCH | 1 | OnlinePadAxis1Latch(char*obj): Value(1), latch obj+0x230
0x000120D0 | 0x91 | MATCH | 1 | OnlinePadAxis15Latch: Value(15), latch obj+0x231
0x00012170 | 0x8e | MATCH | 1 | OnlinePadAxis12Latch: Value(12), latch obj+0x232
0x000125E0 | 0xb5 | MATCH | 1 | OnlinePadClamped24: Value(24), <0.3 -> 0, else ClampF(-1,1)
0x000126A0 | 0xb5 | MATCH | 1 | OnlinePadClamped25: Value(25)
0x00014C80 | 0x97 | NONMATCHING | 8 | CFeLoader::Slot2 (vslot 2 of 0x3A9E7C). Only the FadeOutStream (0x1CBA10, voice=EAX, flag=DL) stand-in convention differs; the function's own body structure agrees up to that call. Stand-in shapes tried: flag-first, after ECX shift, real-body shape, unused read: flag lands in CL or the stack.

New rules: pad axis offset in CPad device = 0x44 + 4*index (Value(i) reads [edx+0x44+4i]).
Split corrections: none.
Merge items: include/app/boottask.h: added 5 decls; include/app/feloader.h: added CFeLoader::Slot2().
Symbols rows:
0x00012040,OnlinePadAxis1Latch,function,thiscall-ecx,medium,p133_app,Value(1) edge latch obj+0x230
0x000120D0,OnlinePadAxis15Latch,function,thiscall-ecx,medium,p133_app,Value(15) edge latch obj+0x231
0x00012170,OnlinePadAxis12Latch,function,thiscall-ecx,medium,p133_app,Value(12) edge latch obj+0x232
0x000125E0,OnlinePadClamped24,function,cdecl,medium,p133_app,Value(24) dead zone 0.3 clamp +-1
0x000126A0,OnlinePadClamped25,function,cdecl,medium,p133_app,Value(25) dead zone 0.3 clamp +-1
0x00014C80,CFeLoader::Slot2,function,thiscall,medium,p133_app,vslot2 of 0x3A9E7C
Pack gaps: none significant.
