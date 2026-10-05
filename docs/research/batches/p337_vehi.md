p337_vehi report
va | size | status | attempts | note
0x0011BE50 | 0x63a | not-attempted | 0 | CPlayerCar::Func_11BE50 (playercarrumble.cpp); large, 14 aligned callees; ran out of tool budget
0x00109560 | 0x64a | NONMATCHING | 2 | CVehicle::Func_109560(float) in C_vt_003B1108.cpp; whole body written (rigid-body integrate: gravity->force, clamp 120, angular vel, row rotation, Orthonormalise, R*I*R^T via Mat3Mul x2, NormaliseLook, SetVelocity); shape/callees agree, game keeps this in EBX (ours EDI), splat/point scheduling and frame 0xE4 vs 0xD8 differ
0x00110420 | 0x6aa | NONMATCHING | 4 | ResetEntityTable(CVehicleBank*) in surfaces.cpp; table in EBX + and esp,-16 reproduced (dead CVec4); differs in prologue allocation (-1 in EAX/0 in EDX in the game vs ESI/EAX ours) and loop-pointer copies (game zero-loops use EDI/ESI copies)
0x00117870 | 0x713 | not-attempted | 0 | C_vt_003B1160 slot 0 (playercarrumble.cpp); jump-threaded inlined CInput::Jolt switch blocks (cfg type at 0x3C8414/0x41A4E8/0x7547C8 select small/large/hold), needs a Jolt inline helper family; ran out of budget
Counts: 0 matched / 2 attempted / 4 assigned. progress.py surfaces 15/28 (no drift), C_vt_003B1108 12/29 (no drift).

New rules / findings
- A harness escape of a global the original does NOT treat as escaped (harness_escape[] = {&g_netStampLead8,...}) reorders the cmp/store schedule of an unrelated matching function (0x110280 flipped to differs); remove the escape and it recovers. Check progress.py DRIFT after adding escapes to a shared driver.
- Dead `CVec4 align;` in a function that has no vector code reproduces `and esp,-16` AND makes an EBX table param arrive directly (without it the param stayed on the stack: R2 first-use rule). Calling from ALIGN_PROVIDER made it worse.
- 0x109560 recipe: gravity g_gravity4 (0,-20,0,0 at 0x40A8A0, .data) * (1,mass,1); force point = row3 + row1*m_1F4 through CCarEntity::ApplyImpulse (header inline, TorqueAt 0x106590); R*I*R^T as in 0x10A490 (rt elementwise transpose, Mat3Mul(local, rt), Mat3Mul(r, world)).

Split corrections: none.

Merge items (header owners): none (no shared header changed). New externs are local to the .cpp files:
- src/vehicle/surfaces.cpp: extern int *g_netPlayers[] (0x00572988 = g_netSession.m_players), g_cueRows (0x737686 uchar), g_cueCounts (0x737688), g_cueRecs (0x73768C), g_cueMatrices (0x737678), Func_122710(CVehicle*) (0x122710, car=ESI), struct CPeerView (vtable slots 36 Mode, 37 SubMode, 44 Active of the session peer at g_session+0x1B8), CSessionView.
- src/vehicle/C_vt_003B1108.cpp: extern CVec4 g_gravity4 (0x40A8A0), Orthonormalise(CMatrix*) decl (0xFF270, defined in src/net/C_vt_003AC6E8.cpp).
- harness additions: surfaces.drv.cpp (Func_122710 stand-in, cue/stream/local-slot globals, HarnessEntry20), C_vt_003B1108.drv.cpp (g_gravity4, Orthonormalise stand-in, HarnessEntry40).
- g_localSlotA/g_localCountA/g_worldStreams/g_streamIndex are now defined in surfaces.drv.cpp (check other TUs linking that driver: none).

Proposed symbols.csv rows
0x00110420,ResetEntityTable,func,custom(ebx=table),low,p337_vehi,resets the 0x1CB70-count entity table: net stamps, car records, slot pools, racer slots, crash-cue slots; caller CB3World::Prepare 0x1AA54E
0x00109560,CVehicle::Func_109560,func,thiscall(ret 4),low,p337_vehi,rigid-body integrate step (float dt on the stack)
0x0040A8A0,g_gravity4,data,CVec4,medium,p337_vehi,(0,-20,0,0) gravity vector copied by 0x109560
0x00122710,Func_122710,func,custom(esi=car),low,p337_vehi,clears the 0x220.. blocks of an extra car record (called x0x40 by 0x110420)

Context pack gaps
- 0x110420/0x109560 callee list lacked the stand-in/ALIGN info for 0x122710 (no stand-in) and Orthonormalise (0xFF270 shown "no decl").
- Pack did not say 0x110420 sits 0x1380 bytes into CEntityTable-like bank layout equal to CVehicleBank (src/vehicle/surfaces.cpp:110); had to find Func_110280's struct myself.
- ctxpack printed CVehicle struct for 0x109560 but the real layout is CCarEntity/CVtCar-like (+0x10 CMat3, +0x40 CMat3, +0x70 CMatrix); a field-offset-to-struct match across CVtCar/CCarEntity/CImpulseBody would have saved time.
