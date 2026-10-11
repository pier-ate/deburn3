// WStrFormat (0x1B2FF0, arg4 in EBX) as a stand-in for Start 0x73CE0: the real body gives the real convention.
// The driver keeps its own IntToWStr stand-in (FormatVehicleSlotText), so the real one is renamed here.
#define IntToWStr IntToWStr_realbody
#include "../../../src/cg1/string/string_001.cpp"
