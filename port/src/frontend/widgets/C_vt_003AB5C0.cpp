// PC port partial override of src/frontend/widgets/C_vt_003AB5C0.cpp (docs/research/pc-port.md "Port build";
// "60 Hz crash and takedown cameras").
//
// C_vt_003AB5C0::Slot0 0xCBA80 fades its text line and arrows by the frame time it is given and doubles it while the
// game is in its 30 Hz mode (g_race2E1EE = CB3Game::saverOn: a Swap is two 1/60 s steps there). With CRASH CAMERAS
// at 60 Hz (PortKeep60Hz) the mode's flag stays set but every Swap is one step, so the doubling must not happen.
// The TU's one read of the flag goes through PortWidget30Hz (the macro also turns racetask.h's declaration of the
// flag into a declaration of the function: `extern bool (PortWidget30Hz());`); port/render/interp.cpp defines it.
#define g_race2E1EE (PortWidget30Hz())
#include PORT_ORIGINAL_TU
#undef g_race2E1EE
