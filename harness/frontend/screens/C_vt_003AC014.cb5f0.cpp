// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness: the real 0xCB5F0 (C_vt_003AB5C0::Func_CB5F0) for src/frontend/screens/C_vt_003AC014.cpp. A stand-in took `this`
// in ESI, the game's body takes it in EBX, which decides the registers of Activate (0x778D0).
#include "../../../src/frontend/widgets/C_vt_003AB5C0.cpp"
#include "../../../src/frontend/widgets/widgets_001.cpp"    // CFeBarSprite::Setup
#include "../../../src/frontend/render/render_004.cpp"      // CFeSprite::SetText (the rest of the file stays unresolved)

// What the body needs beyond the driver's globals.
CVec4 g_feTextColour, g_feTextColour2;  // 0x005578C0, 0x005578D0
CVec2 g_fePivotHalf;                    // 0x004075D0
void *volatile g_cb5f0Escape[] = { &g_fePivotHalf };
