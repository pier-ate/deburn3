// w49g experiment: the REAL camera/cameratuning.cpp bodies (CChaseState::Setup 0x15EF20 matches there at score 3), so
// OnMessage's callers see Setup's real convention (this=EBX, slot=EAX, mode=EDX) and register clobbers.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../src/camera/cameratuning.cpp"
