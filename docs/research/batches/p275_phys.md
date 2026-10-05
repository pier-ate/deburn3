Batch p275_phys report

va         | size  | status         | attempts | note
0x00181780 | 0x172 | NONMATCHING    | 7  | DoVehicleFire (SFxCrashCarEx member, this=ECX via PIN_METHOD in driver). Frame, matrix copy, TransformPoint asm and call set-up match; allocation differs: game keeps bit mask in BL (set before the count test, count tested as AL), spills point ptr/mask/count to [esp+0x1b..0x20], damage in EDX; ours keeps point ptr in EBX and spills the bit.
0x00181900 | 0x173 | NONMATCHING    | 5  | FxUpdatePoints (UpdateCrashingVehicleEffectsPoints). Body/flow/constants as game; convention differs: game car=EAX(->ESI), pts=EDI direct, fx stack, ret 4; ours pts also on the stack (ret 8), car in EDI. Decl order of params changed to (fx, pts, car) (callers in src updated); no effect.
0x00182920 | 0x389 | not-attempted | 0  | FxSpawnImpact: out of call budget. Real extent 0x182920-0x182ca9 (see split correction). Needs 0x183140 stand-in, inlined CRandom steps (x2 per loop, fild/_ftol-style float conv, g_breakerRandScale), CTrail::AddPoint (xmm5 float), PointInRange x2. The driver still holds its old stand-in FxSpawnImpact (flag=AL, 7 stack dwords) used by FxSub188600.
0x00128680 | 0x1af | NONMATCHING    | 8  | CPartFx::ModelPartMatrix(CMatrix *out, int part). Body, case order, constants, rep movsd copy match; only the out pointer: game has it direct in EBX (caller-pop, frame 0x58), ours loads it from [ebp+8] (ret 4, frame 0x54). Tried struct return, out/part decl orders, caller helper with CMatrix locals vs global out matrices vs calls inline in HarnessEntry.

Counts: 0 matched / 3 attempted / 4 assigned. progress.py: physics/corona 12/26 (unchanged), physics_002 13/28 (unchanged).

New matching rules / observations
- A src function that must call CVec4::Normalise out of line (inline_depth(0)) must expand every other CVec4 helper by hand with intrinsics in the body: __forceinline static helpers calling Vec4Sub/Dot/operator*= are NOT expanded under inline_depth(0), and CMatrix operator= becomes a call (use memcpy for the 64-byte copy: gives mov ecx,0x10 / rep movsd).
- Adding direct calls of a new target into a driver's HarnessEntry flipped 4 matched functions (0x12AC70, 0x12ACC0, 0x12AD10, 0x131780 in physics_002): call new targets only from a noinline helper.
- Struct return with the slot in EBX (caller-pop) is written as an out-pointer param returned (AxisAngleBetween precedent), but the pointer then stays a stack param here (unsolved).
- 0x181900 car record is the same object as SFxCrashCarEx (def +0xCC0, damage +0xCC4); 0x1015 = pending-effect bits (1 glass, 2/4 sub 0x184BE0, 8 0x18A170, 0x10 sparks), 0x1016 = point bits (low nibble steam, high nibble fire).
- 0x181780 pos.y is replaced by (matrix row3.y - damage->heat) after TransformPoint, the point is spawned via g_fxFireSys (0x60E200).

Split corrections
- 0x182920 FxSpawnImpact: real extent 0x182920-0x182CA9; 0x182AB0 is a false start (config/function_starts_vtable_agent.csv).

Merge items (include/)
- include/physics/corona.h: ADDED SFxFirePts, SFxFireDef, SFxFireDmg, SFxFireSys (+ extern g_fxFireSys 0x60E200), SFxUpdCar, SFxCarRows (Func18A170), FxDoVehicleGlass decl; members SFxCrashCarEx::DoVehicleFire and DoVehicleSub184BE0 (0x184BE0, declared only). CHANGED an existing declaration: FxUpdatePoints parameter order is now (CCoronaFx *fx, SFxPoints *pts, SFxCrashCar *car) (was car, pts, fx); both callers in src/physics/corona.cpp updated, the driver stand-in removed (real function now in src). 
- include/physics/partfx.h: ADDED CPartFx::ModelPartMatrix(CMatrix *out, int part).
- harness/physics/corona.drv.cpp: added stand-ins SFxFireSys::Spawn (0x189D50), SFxCrashCarEx::DoVehicleSub184BE0 (0x184BE0), SFxCarRows::Func18A170 (0x18A170), FxDoVehicleGlass (0x181130), CTrackAudio::Func_14D580 (0x14D580, car=ESI); PIN_METHOD for DoVehicleFire; call in HarnessEntry. harness/physics/physics_002.drv.cpp: CallModelPart helper + g_partMatA/B.
- Any other harness that includes src/physics/corona.cpp now needs stand-ins for the five callees above (none found by grep besides corona.drv.cpp).

Proposed symbols.csv rows
0x00181900,CB3EffectsManager::UpdateCrashingVehicleEffectsPoints,func,custom,likely,p275_phys,car=EAX pts=EDI fx on stack ret 4
0x00128680,CPartFx::ModelPartMatrix,func,custom,likely,p275_phys,this=EAX part=ECX out=EBX returns out; types 2/3 built from model points
0x00189D50,FxFireSys::Spawn,func,custom,low,p275_phys,this=EAX (g_fxFireSys 0x60E200); pos intensity dt on stack ret 0xC
0x0060E200,g_fxFireSys,data,,low,p275_phys,fire spawner object (this of 0x189D50)
0x00184BE0,CB3EffectsManager::DoVehicleSub184BE0,func,thiscall,low,p275_phys,this=ECX; fx + SFxPoints by value ret 0xC
0x0018A170,SFxCarRows::Func18A170,func,thiscall,low,p275_phys,this=ECX (car+0x1D0 rows); sys vecs v on stack ret 0xC

Context pack gaps
- The pack gave no declaration for 0x181130/0x184BE0/0x18A170/0x189D50 and no hint that 0x181900 is already declared as FxUpdatePoints with a driver stand-in that must be removed.
- "FxSpawnImpact" (0x182920) already has a stand-in in corona.drv.cpp that the pack did not flag as a duplicate-to-remove.
- tools/harness.py --only still prints the whole TU; tryfn output order (heading after body in the raw harness) made reading diffs slow.
- symbols.csv already has 0x181780/0x181130 with ps2 signatures DoVehicleFire(CB3VehiclePhysics*, float, const CLighting&) / DoVehicleGlass(CB3VehiclePhysics*, const CLighting&): the pack did not print them. They suggest the original 'this' is the effects manager (the car = CB3VehiclePhysics) and pts = CLighting; our views treat the car record as this.
