// 0xF91D0 GetFeIcon (id=EAX, kind=ECX), 0xF9240 CFeSpriteDef::SetupIcon (id=EAX, kind=ECX, size=ESI,
// pivot=EDI) and 0xF9320 SetupVehicleIcon (this=ESI, id=EBX, size=EDI): the real bodies, so 0xBCBA0's
// calls (and through them 0xBDD90's register homes) get the game's conventions. Own file: render/iconsprite's
// headers clash with the driver's. (esc265, from ddc's harness.)
#include "../../../src/frontend/render/iconsprite.cpp"
