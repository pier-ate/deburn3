Batch p534_mid report
va | size | status | attempts | note
0x001A99F0 | 0x241 | MATCH | 4 | CEntTypeE::CEntTypeE (this=EBX): real member arrays (SEntCarA..D, SEntSimple20/40) in include/debug/entitymgr.h with an empty ctor body in src/debug/entitymgr.cpp. Placement-new forms (EntityMgr_InitBuffers with new(at) T[n], throw() operator new, block struct) all kept a null check or an out-of-line ctor; a real class ctor with array members matched at once. entitymgr TU 23/39 -> 24/39.
0x00162A90 | 0x2DB | NONMATCHING (kept disabled, B3_MVP) | 3 | PlaceAt: enabled for real in the harness the body is close but pos (ECX->EDI in the game) goes to the stack and Place 0x162A30 regresses (differs); variants: no CONV_STACK, named delta local: 172 diff lines both. Reverted to the disabled state, stand-in kept; cameratuning stays 20/42.
0x0005EC40 | 0x457 | NONMATCHING (kept disabled, B3_MVP) | 0 | PickEventCar: not re-run (p239/p463 already show the SetupMultiRace regression); only added the frame arithmetic (note in src).
0x000453F0 | 0x4C5 | NONMATCHING (kept disabled, B3_MVP) | 1 | DrawScrapes: real body enabled in the harness (stub removed, added g_scrapeVerts/g_2dBoundTexture/RwXbDrawWithState driver defs): 164 diff lines (count ECX, constant 1 in EDI, vertex pointer in EDX, homes rotated), Render 0x44E70 and AddPoint 0x450E0 also differ. Reverted; sparks stays 9/10.

New rules:
- A class whose constructor the game calls out of line (this in a register) and which contains polymorphic array members: declare the real members in the header and give the ctor an empty body (CEntTypeE 0x1A99F0 MATCH first try). Placement-new on raw memory in MSVC 7.1 always emits `test eax,eax; je` (null check), even with a throw() overload, and array-new/blocks get an out-of-line ctor.
- Gaps in a record (0x40 after wheels[6], 0x10 after wheelsB, 0x20 after pairs[2]) matter: the base size 0x1350 came from adding those pads; check with the vtable stores' strides (0x4AD0/0x1580/0x1560/0x2430).

Split corrections: none.

Merge items:
- include/debug/entitymgr.h: CEntTypeE changed from `char data[]` + inline ctor calling EntityMgr_InitBuffers to real members + `CEntTypeE();` (size still 0xEE950; new structs SEntRec, SEntRecC0/20/40, SEntCarBase/A/B/C/D, SEntSimple20/40 added). EntityMgr_InitBuffers declaration kept, now unused (no definition; the harness stand-in was removed).
- New harness/debug/entitymgr.vctor.nogl.cpp (stdcall ??_H recipe); removed EntityMgr_InitBuffers stand-in from harness/debug/entitymgr.standins.cpp.
- Pre-existing, not mine: game\eventrecords.cpp 0x5F4A0 SetupMultiRace shows DRIFT (annotated matching, harness differs) with or without my header change (checked by compiling with the old CEntTypeE: still differs).

symbols.csv rows:
0x001A99F0,CEntTypeE::CEntTypeE,function,custom(this=ebx),high,p534_mid,ctor of the 0xEE950 vehicle-record block at manager+0x3C910

Pack issues: none found; ctxpack did not say the DISABLED drafts exist in src under B3_MVP (found by grep).
