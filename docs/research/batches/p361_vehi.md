Batch p361_vehi report (budget of about 70 tool calls was spent on the two functions that already had harness drivers)

va | size | status | attempts | note
0x00112E70 | 0x76d | not-attempted | 0 | budget; pseudo-C in build/decomp/vehicle/surfaces.c:2392 is readable. It is the car-vs-wall sibling of HandleCarContact 0x1135E0: same CHullPairBlock set-up (hullA = car+0x220 inline shape here, hullB = slot->GetShape()), table lookup g_collideTable[Cat(a)][Cat(b)] open-coded, SegmentSegmentDistance 0x10FCE0 (P=&l2a0,Q=&l2b0,tA,tB pushed, R=ECX,S=EDX,outA=EDI,outB=ESI), ApplyImpulseCapped 0x1205E0, session vtable slot 0x54 call, Func_10DCA0/10E580/114910 then Func_113960. Needs harness work: stand-ins for ApplyImpulseCapped, NormaliseLook (exists in drv), CVec4 operator*/=/Dot/Length, IsShowingReplay, Func_10DCA0, and the existing Func_113960 stand-in (drv.cpp:102) must be removed if 0x113960 gets a real body.
0x00113960 | 0x907 | not-attempted | 0 | budget. Callees: CollideKind x2, Func_108EF0, SetupPair, 0x114F30 (undecompiled, same TU, ret 8, EAX), VelocityAt, Func_10F8D0, ApplyForce, 0x10C550 (crashprops, EAX, keeps ECX/EDX), CanCollide, Func_10DCA0. Needs the drv stand-in at surfaces.drv.cpp:102 removed when a real body is added.
0x0010B500 | 0x7bf | NONMATCHING | 4 compile+compare runs | BuildContactManifold(pair, work) written in src/vehicle/vehicle_004.cpp (placed before 0x10BCC0, whose neighbours in the file are not in address order). Frame now 0x3f8 vs 0x3e8, ~570 differing lines (register/slot assignment, the matrix copy, and the min/max accumulator set-up from data globals 0x40A740/0x40A750). Semantics decoded; the tail (angle > 60 block and fixedAxis branch) is approximate. Return type changed void -> bool (game returns AL=1/0; its single caller ignores it). Harness: stand-in for it removed from vehicle_004.drv.cpp; added AngleBetween (0xFF160) and ClipPolyToPlanes (0x1B2A90, ALIGN_NEED) stand-ins and the two bounds globals to the driver. The 4 previously matching functions of the TU still match (progress: vehicle_004 4/13).
0x00118410 | 0x9f6 | NONMATCHING | 3 compile+compare runs | UpdatePlayerControls(CCtlCarView *car) __stdcall, ret 4, in src/vehicle/playercarrumble.cpp (before 0x118E10). Full logic written (pad -> CCarControls, replay record/read of the 8-byte packet through the stream at g_snapshot+0x60, boost/music hooks, steer-assist rotation). Content of the first ~100 lines agrees; the game keeps car in ESI / pad in EBX (ours reversed) and its frame is 0x124 vs 0xd8. AddAward slot argument is a guess (racer+0x27D0). Harness: HarnessEntry61 added to playercarrumble.drv.cpp, new stand-in file harness/vehicle/playercarrumble.p361.cpp (includes src app_004, net_018, app_001, copies of PackFull/Unpack, memstream stand-in, AddAward stand-in, g_hudShowIcon/g_fe_5A3759/g_raceState). progress: playercarrumble 22/43, no regression.

Counts: matched 0 / attempted 2 / assigned 4.

New matching rules / findings
- A class with virtuals plus an `__declspec(align(16))` member (CVec4) in a hand-made "view" class shifts every later field by 0x10 (offset 0xB0 CVec4 landed at 0xC0); use four plain floats for such a field in a view.
- 0x118410 reads the pad analogue values as inlined CPad::Value(n)+clamp (Accelerate=Value(23), Brake=Value(22), Button17/18/16 = 17/18/16 at device+0x88/0x8C/0x84): the car's CCarControls lives at car+0x13FC (buttons +0, shift +0x08 (brake), steer +0x0C, aux +0x10, value +0x14 (PackQuat of the flow's CQuatPos), pedal +0x18).
- 0x118410's record/replay block is the open-coded CCarControls::Receive(full) body on the CMemStream at g_snapshot+0x60.
- CQuatPos for 0x118410 is g_playerFlows[racer+0x27D0] + 0x270 (0x4CFD90 = g_playerFlows[0]+0x270; stride 0xC50).
- 0x10B500: hand-written inline-asm style code (TRANSFORM_POINTS_ASM pattern at 0x10B62F-0x10B677; direction transform with the TransformDirection asm; negation via CVec4::operator-()); the face hull layout is count@+0, faces (3 corners + plane, 0x40 each)@+4, info words@+8; the work struct at g_contactScratch (0x5A62D0) is at least 0x1388 bytes (defined as a 16-byte CVec4 by datadefs; MERGE ITEM: its definition should be a larger array; harmless for the harness).

Split corrections: none found. (vehicle_004.cpp function order in the file is not address order: 0x10BCC0 follows 0x10C220.)

Merge items for header owners: none (no shared header was edited).
Note for src owners: src/vehicle/vehicle_004.cpp now declares `bool BuildContactManifold(CCollisionPair*, CVec4*)` and `float AngleBetween(const CVec4*, const CVec4*)` locally (AngleBetween's real declaration is include/fx/fxtypes.h; same signature) and `extern CVec4 g_hullBoundsInitMax/Min` (new, defined only in the harness: they are .data globals at 0x40A740/0x40A750 owned by another TU; need a real definition when the owner TU is known: initial values -1000 x4 and 1000 x4).

Proposed config/symbols.csv rows
0x0040A740,g_hullBoundsInitMax,data,,medium,p361_vehi,CVec4 -1000 x4: max accumulator init of BuildContactManifold 0x10B500
0x0040A750,g_hullBoundsInitMin,data,,medium,p361_vehi,CVec4 1000 x4: min accumulator init of BuildContactManifold 0x10B500
0x00118410,UpdatePlayerControls,function,stdcall,medium,p361_vehi,per-frame pad/replay control update of a player car; car on the stack ret 4

Context pack corrections / gaps
- 0x10B500's pack declares the callee as BuildContactManifold(pair, CVec4 *scratch); the second argument is a >0x1388 byte work struct (g_contactScratch is defined as one CVec4).
- Pack for 0x118410 did not name CCarControls at car+0x13FC, nor that the replay block is the open-coded CCarControls::Receive; the hidden register arguments of 0x13E50 (this = flow+0x270) and AddAward (slot in EAX) were not shown (only a disassembly read finds them).
- tryfn prints diff bodies in an order where the header line of a function can precede the previous function's body; find the body by the prologue (`sub esp, <frame>`).
- The pack's "stand-in" listing for 0x113960 (surfaces.drv.cpp:101) should warn that defining the real body requires deleting that stand-in.
