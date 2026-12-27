// h8a: the real CB3PlayerCameraManager members (SetActiveBehaviour, LeaveSubState) and callers of race/playerflow.cpp. The stand-ins they
// replace gave 0x168380 another register homing (385 with them, 102 with the real bodies; the whole-program link 88).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/race/playerflow.cpp"
