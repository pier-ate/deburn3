// HARNESS-LINK: /FORCE:UNRESOLVED
// i5v: the second debug pass (0x1171F0), real, next to the one under test: see vehicle_007.line3d.cpp. The link order matters
// (this file before the caller's object, 0 against 60), so its name must sort before line3d.
#include "../../src/vehicle/vehicle_008.cpp"
