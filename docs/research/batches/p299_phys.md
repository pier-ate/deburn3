p299_phys report
va | size | status | attempts | note
0x00134AC0 | 0x2dc | MATCH | 1 | CVehicleStats::Register; CgsIDToTrimmedString inlined by hand (loop `*p == ' ' && p >= name`); RegisterFloat(name,group,&field,m_cfg,0,0,0,0)
0x00134710 | 0x3a6 | NONMATCHING | 5 | CopyTuning; everything matches except the wheel loop (0x894 + i*0xC0): game has pointer=ESI, value temp/limit=EDI, ours swapped. tried: index form, pointer walk (hoists lea before the test, worse), value local in/out of loop, typed wheel pointer. Candidate for permuter.

New rules: none (CopyTuning copies are dword-indexed int copies through a cast CVehicle*; float copies written as int give mov edx; cos uses core/maths.h Cos).
Split corrections: none.
Merge items:
- src/physics/vehiclephysics.cpp now includes vehicle/vehiclesim.h, core/maths.h, cg1/cgsid.h, <stdio.h>.
- harness/vehicle/unregister_standin.inc (shared by playercarrumble/vehicle_001 stand-ins, includes vehiclephysics.cpp): added #define CopyTuning CopyTuning_realBody around the include (those harnesses define their own CopyTuning stand-in), plus stand-ins CgsIDToString, CValueRegistry::RegisterFloat, sprintf. progress: playercarrumble 20/39, vehicle_001 7/17 unchanged vs build/progress.json.
- New harness files: harness/physics/vehiclephysics.{standins,sprintf.nogl,cgsid}.cpp; driver extended (Register, CopyTuning calls).
symbols.csv rows: none (both already known).
Pack gaps: none significant; CVehicle has no field names for 0x894.. (view in CopyTuning uses dword indices).
