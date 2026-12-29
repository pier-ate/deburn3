// corona extra (h15b): the REAL SFxFireSys::Spawn (0x189D50) and its neighbours from world/vehiclefire.cpp, so that
// DoVehicleFire 0x181780 treats Spawn as the whole-program link does (pos on the stack and only read: a stand-in that
// keeps the pointer lets the caller's `pos` escape, 21; one that only reads it takes it in a register, 9).
#include "../../src/world/vehiclefire.cpp"
