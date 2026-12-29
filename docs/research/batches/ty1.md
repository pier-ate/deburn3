# ty1: one class per object in crashprops, partdamage, corona, crashrecorder, the gearbox and FindLink

**Views gone**
- crashprops and its users: IMvpCrashCar, IMvpCrashFlow, SMvpCrashRec, CRecordTable, SCrashTableInit, SCrashModeObj, CCrashRecords,
  CCrashRecord, SMvpCrashTable, CCrashSlotRec, ICrashSlotOwner, SCrashHit, SCrashPartRef -> CB3CrashActionDirector, SCrashRecord;
  the kinds 0 to 12 are ECrashKind, the ends ECrashEnds.
- crashrecorder: CFxSlot, CFxList -> SFxObj (`CFxRecord m_records[16]`); DAMAGEFX_BURNT for 0x10.
- partdamage: CPartFx, CPartDyn, CPartFxEnd, CPartProbe, CPartBoxProbe, CPartEffects, CPhysicsDebug -> SCarPartFx; CPhysicsBody,
  CCarDamage, CCarDamageView -> SCarDamage; CCarDef -> SCarDefinition; CPartLayout -> SCarPartModel.
- corona: SCarBody, SFxCrashCarEx -> CVehicle; SCarWheel, SFxWheelRec -> CWheelRec; SFxHitCar -> CCollidingBody; SFxCarEffRacer ->
  CRacer; SFxHitTraffic -> CB3TrafficVehicle; SFxPhysicsFlag, SFxCarSurfaceByte -> members of the car.
- CLanePoint stood in two files, now in world/distancetable.h with ELaneLink.

**Findings.** SCarBody mixed two objects: +0x290..+0x2BB are a loose part's (CLooseBodyPart), the rest a car's. Its names for the four
force vectors were wrong: m_force, m_torque, m_impulse, m_angImpulse is the order. CRaceResult, CAwardTracker and CMvpWallCrash are
one record (not merged). FindLink on the last point itself goes back 4 points, because i - cur - 1 is -1 there.

**Types corrected.** FxScrapeSparks and FxLoosePartSmoke take a CLooseBodyPart; SCarPartFx::car is a CCarEntity; NearestParts takes
`signed char *`; ImpactVehicleDeform and MovePartsWithBones an SCarPartFx; CFxRecord::car an SFxCar; CDistanceTable::lanePoints was
an int; CGearbox::m_random is a CRandom (was two words); Step's last argument is `onGrid` (true before the start), not an automatic box.

**Views and casts that stay**
- SFxCar (crashrecorder) is a view of CCarEntity. CCollidingBody -> CVehicle / CLooseBodyPart: the entity's kind decides which it is.
- VelocityAt is a member of CPlayerCar, so other bodies are cast for it. WorkInHit keeps `#define fx this`.
- `(CSkidTrail *)w->m_skidTrail`: the trail's last two words are members of the wheel that other files use.
- BindModel(const void *, const void *) and the racer record in vehiclemodel.cpp and carviewer.cpp: not in this job.

**Forms that failed**, both put right at the next try: `bool x = car->m_crashed` (a char) adds a test (seen in 0x1803C0), so `(bool &)` stands
there, at three more reads of it and two of the wheel's m_onGround (those five not tried without); `(unsigned char)m_surface` gives movzx, `m_surface & 0xFF` the game's code.

**To watch in the full link**: FxBeginResult 0x17ABB0 (one copy of its parameter less), 0x1807C0 FxWheelEffect, 0x187E40
SpawnBodyScrapeSparks, 0x121560 CGearbox::Step, 0x1A0750 FindLink; the mangled names of the corona functions changed (PAUCVehicle,
PAUCLooseBodyPart).
