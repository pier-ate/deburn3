// h5v: the whole real module rigidbody.cpp (0x106500-0x10AA00) as the callees of entitytable.cpp: ContactImpulseBox
// (carB=EDI, carA=ESI; the stand-in took them in ECX / EAX), CPlayerCar::VelocityAt 0x1066A0, BoxVsBox, BodiesTouch,
// BindMgrObj 0x1069C0, SetCarMatrix 0x10A440, PrepareCollidingBody, ConstructBodyPart, CVehicle::SetRealisticMomentsOfInertia. 0x1135E0 matches only
// with them.
#include "../../src/vehicle/rigidbody.cpp"
