p227_veh report

va | size | status | attempts | note
0x0011A490 | 0x282 | NONMATCHING | 6 | CVehicle::Func_11A490 (slot 4 of C_vt_003B1120). Everything but ESI/EDI roles (saved list vs lookup position) and the hoisted row-3 pointer matches in structure.
0x0011C490 | 0x286 | NONMATCHING | 4 | CPlayerCar::Func_11C490 (this=EDI, dt as float bits in the int `a`). Only the loop counter home ([esp+0xc] stack slot + entry spill) and the racer-load hoist differ.
0x001135E0 | 0x2a1 | NONMATCHING | 8 | HandleCarContact. Frame size/block layout/hull switch/force branch match; lazy EDI/ESI pushes, VelocityAt result read through EAX and `mov edi,ecx` before 0x10A490 differ (43 diff lines).
0x0011A8F0 | 0x2b5 | NONMATCHING | 8 | CPlayerCar::Func_11A8F0 (now returns bool true). Prologue, calls and field stores match; id test chain jump-threaded, [+0x1440] store position differs.

Counts: 0 matched / 4 attempted / 4 assigned. No previously matching function regressed (progress.py playercarrumble 20/34, surfaces 15/23; vehicle_001 7/15, vehicle_005 6/12 re-run after stand-in edits, not compared to a before-run).

New matching rules / observations
- `and esp,-16` + `push ecx` prologue (0x11A8F0) without limiting callees' conventions: put the CVec4 row temporary (`CVec4 row; row = g_vecX; *(CVec4*)dst = row; ...`) inside a `static __forceinline` helper. A temporary written directly in the body re-homed Func_1203A0's this=EBX onto the stack (0x1203A0 regressed to "differs"); in the helper it stays MATCH.
- Two stack slots shared by lifetime (VelocityAt return slot reused as the force out-buffer) only happen with ONE variable: `CVec4 force = VelocityAt(..); ... Func_10A490(..,&force)`; braces/scopes did not share slots (0x1135E0 frame 0x244 -> 0x234).
- `CVec4 f; f = G();` (assign form) allocates a second return-slot temp; `CVec4 f = G();` shares the return slot.
- Float arg pushed in two arms `push ecx; movss [esp],xmm0` / `mov ecx,[ebp+8]; push ecx`: write the call in each arm (two calls), not a ternary argument (0x11C490).
- Else-if chains of 64-bit id compares are jump-threaded by the optimiser (miss on the high word of the first id skips the later ids' tests); the game does not thread. Unsolved (0x11A8F0: goto form, IdIs helper tried).
- Inline `if (A) {...} else if (B||C) {...} store` tail sharing: not reproduced by goto-into-block either.

Split corrections: none.

Merge items (shared headers, additions only; all in-tree already)
- include/vehicle/vehiclesim.h: added CVehicle members Func_11A490(), Func_109560(float) (float overload of the existing int one: the real 0x109560 takes a float dt; unify when 0x109560 is decompiled and update Func_11A330's caller), Func_11AEF0() (int), Func_126D40(int), Func_11FFA0(), Func_122830(const void*, const void*); free functions Func_11D460, Func_126520, Func_18DA00; externs g_rumbleAnchorPad (0x3EBF5C), g_3EBF60.
- include/vehicle/playercar.h: CPlayerCar::Func_11A8F0 changed void -> bool (original returns AL=1). Stand-ins updated: harness/vehicle/vehicle_001.standins.cpp, harness/vehicle/vehicle_005.standins.cpp (return true; PFN typedef bool).
- src/vehicle/playercarrumble.cpp now includes vehicle/playercar.h and game/eventrequest.h; hud/racestate.h is wrapped in `#define CPlayerCar CPlayerCarRaceView` / `#undef` (its CPlayerCar clashes with playercar.h). Same trick in harness/vehicle/playercarrumble.drv.cpp.
- GenerateContacts (0x10ABC0, vehicle_004.cpp) takes collisionhull.h's CCollisionPair whose name clashes with surfaces.h's CCollisionPair (slot pair). surfaces.cpp reaches it through GenerateContactsFor(CHullPairBlock*) + `#pragma comment(linker,"/alternatename:...")`. Needs checking in ltcgfull; a cleaner fix is renaming one of the two structs (header owners).
- Func_11C490 keeps the (int a, int b) declaration because vehicle_005.cpp's FUN_10F200 passes the float as raw dword (`arg`); the body type-puns a to float. Proper fix: make FUN_10F200's `arg` a float and Func_11C490(float dt, int steps).
- New externals needing real definitions in ltcgfull: Func_11D460, Func_126520, Func_18DA00, CVehicle::Func_11AEF0/126D40/11FFA0/122830, CVehicle::Func_109560(float), g_rumbleAnchorPad, g_3EBF60, g_netClockTick (0x4A1D9C), Func_10A490 (stdcall carB=EDI carA=ESI), CPlayerCar::VelocityAt/CCarEntity::ApplyForce already exist.

Harness changes
- harness/vehicle/playercarrumble.drv.cpp: globals g_rumbleAnchorPad, g_3EBF60, g_vehicleTuning[6], g_crashSetup2P, g_vec*; HarnessEntry11 (Func_11A8F0, pinned), HarnessEntry12 (Func_11C490), PIN_METHOD for Func_11A490.
- harness/vehicle/playercarrumble.standins.cpp: stand-ins for CVtCar::CollectSurfaces, CVtCar::Func_109EA0, CVehicle::Func_109560(float), Func_11D460, Func_11AEF0, Func_126D40, Func_126520, Func_18DA00, Func_11FFA0, Func_122830, CGearbox::Init.
- harness/vehicle/surfaces.drv.cpp: HarnessEntry14 (HandleCarContact), stand-ins GenerateContactsFor, Func_10A490, CCarEntity::ApplyForce, CPlayerCar::VelocityAt, g_netClockTick.

Proposed config/symbols.csv rows
0x0011A490,CVehicle::Func_11A490,function,thiscall,medium,p227_veh,slot 4 of C_vt_003B1120; re-gathers contact triangles when the car leaves its anchor radius
0x0011A8F0,CPlayerCar::Func_11A8F0,function,thiscall,medium,p227_veh,attaches the car to its input record; returns true
0x0011C490,CPlayerCar::Func_11C490,function,custom(this=EDI; ret 8),medium,p227_veh,multi-step physics update (dt float bits, steps)
0x001135E0,HandleCarContact,function,stdcall,medium,p227_veh,contact response of two cars (world pair)
0x0011D460,Func_11D460,function,stdcall,low,p227_veh,car and dt on stack; called by 0x11C490
0x0011AEF0,CVehicle::Func_11AEF0,function,thiscall,low,p227_veh,returns int; called by 0x11C490
0x00126D40,CVehicle::Func_126D40,function,custom(this=ESI; ret 4),low,p227_veh,per-part update; called by 0x11C490
0x00126520,Func_126520,function,stdcall,low,p227_veh,car part dt; called by 0x11C490
0x0018DA00,Func_18DA00,function,custom(racer=ESI),low,p227_veh,vehiclemodel.cpp; called by 0x11C490
0x0011FFA0,CVehicle::Func_11FFA0,function,custom(this=ESI),low,p227_veh,called by 0x11C490
0x00122830,CVehicle::Func_122830,function,custom(this=ESI; ret 8),low,p227_veh,copies two input matrices; called by 0x11A8F0
0x0010A490,Func_10A490,function,custom(EDI=carB ESI=carA; ret 0x14),low,p227_veh,impulse response; returns strength
0x003EBF5C,g_rumbleAnchorPad,data,,medium,p227_veh,float 0.5 radius padding of the contact anchor
0x003EBF60,g_3EBF60,data,,low,p227_veh,int init -1; cleared to 0 by 0x11A8F0
0x004A1D9C,g_netClockTick,data,,low,p227_veh,int; passed to 0x10A490

Context pack gaps
- Pack lists CPlayerCar from hud/racestate.h as 'this' type for Func_11C490/Func_11A8F0 although the real class is vehicle/playercar.h's (clashes in playercarrumble.cpp); mention the clash and the `#define CPlayerCar` trick.
- Pack did not say that 0x11A490's +0x200 list is a CContactList and g_rumbleHead is the scratch CContactList (vtcar.h), nor that +0x230 is CRumbleBufA::m_head.
- No note that the first stack param of 0x11C490 is a float while the existing decl is int.
- Pack's "0x11bc60: symbol not found" for the real Func_11BC60 (NONMATCHING) was not flagged as pre-existing.
