# sb5: vehicles, physics headers, drawing (round 5)

**15 files recorded** (`build/coord/reviews_sb5.json`); 15 more read or partly read, not recorded. Only comments changed (commentcheck.py
names none of these files); progress.py was not run. Recorded: render/blurview.h, vehicle/debugdisplay.*, collidingbody.h, carentity.h, vehiclemodel.*, vehiclebank.h, crashdirector.cpp
(second reader), networkcar.cpp, fx/headerconstants.cpp, render/carmeshrelocate, debugtristrip, debugvertexformat, unreadconstants.

## Read, not recorded

| File | Needs |
|---|---|
| vehicle/carfields.h | m_boost (below); about 25 thin comments filled in |
| vehicle/playercar.h | CPlayerInput and m_ai (below); its members explained |
| vehicle/entitytable.h, entitycontacts.h | the names below. Read; not every claim checked |
| vehicle/snapshotbuffer.h | f60..f74 as a CMemStream member (rv10) |
| vehicle/vehiclesim.h | CGearboxGears is a second view of CGearbox (rvu); DoPhysicalEffects |
| vehicle/entitytable.cpp | read to line 1330 of 2772, and the head comments after it; names below |
| render/water.cpp, water.h | file name: they are the passes of a view, not water |
| render/graphicsmgr.h, .cpp; viewsetup.cpp | the names below, four RwEngineFunc_ names; krBlurTime0..4 (sa4) |
| physics/physicsdebug.h | CDebugVertex::nx, ny, nz |
| physics/partfx.h, carphyscallees.h | read, not compared. The second is a list of registers with three declarations that belong in crashdirector.h |

Not read: partdamage.cpp, cardamage.h (only its head), shaderdata.inc, and what sa4 lists as waiting for names.

## Names wished

| Where | Old | New | Why |
|---|---|---|---|
| CCarFields +0x1530 | m_boost | m_crashTime | 0 when a crash begins, then counts its seconds (0x11BE50); never the boost |
| playercar.h | CPlayerInput; its m_ai +0x1A98, m_hornFlash | CNetCarState; m_player, m_hornOn | a view of the racer CB3NetworkCar; the pointer is a CNetPlayer (`disabled` = m_dropped) |
| racers.h | CRacerAI, `ai` +0x9C8 | CNetPlayer, netPlayer | the same pointer |
| crashdirector.cpp:164, 974 | local CPlayerInput; CrashStartPart | CNetPlayer; ExplodeTrafficCall | what they are; the second only calls ExplodeVehicle |
| entitytable.cpp:266, 975 | NetClockSinceBaseInline; CHitResult, `depth` | PhysicsMonitorId; CSlotContact, strength | performance monitors, no clock; a second view |
| entitytable.h | CDebugShape; CEntitySlot::IsCar, IsPlainCar | CHull; IsBody, IsCar | IsCar is true for props and loose parts |
| CSlotContact +0x2D; EDriveStage | pad2D[0]; 3 | hitKind; DRIVESTAGE_OUT | never read; set by CB3NetworkCar::OnSetActive |
| graphicsmgr.h; water.cpp | m_trafficLodFar / Near, m_blurTextures; SetViewTransforms | exchanged, m_targetTextures; EndReflectView | what they hold; it ends ReflectView |
| CDebugVertex | nx, ny, nz | pad0C, u, v | by the vertex declaration |

## False comments corrected

SetCarMatrix stores the inverse, not a copy (+0x70). The debug display's flags are never set in the retail game. Track mode 1 also
leaves out attribute 0x1000. m_carContactPoint is where another racer's car touched. vehiclemodel.cpp starts at 0x18C470, and
StopImmediately is in collidingbody.cpp (b3aicar.cpp:484 still says rigidbody.cpp; not my file). The bloom, blur and reflection
comments of water.* and blurview.h; what nothing sets or reads in graphicsmgr.h.

## Possible original mistake (new, only read in code)

- **0x3E520 RenderBloom** always uses the threshold 0.75 (0x3A55F8) and never the track's own ("Threshold", 0x7397C0, in
  SBlurView::bloom[0]). A track with another value would glow from the wrong brightness; whether one has was not looked up.
- Not followed up: netsession.cpp:355 counts dropped frames from CGraphicsManager::m_netClock, which nothing found advances.
