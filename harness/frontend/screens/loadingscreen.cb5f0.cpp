// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness: the real 0xCB5F0 (CB3LoadingBarComponent::Func_CB5F0) for src/frontend/screens/loadingscreen.cpp. A stand-in took `this`
// in ESI, the game's body takes it in EBX, which decides the registers of Activate (0x778D0).
#include "../../../src/frontend/widgets/loadingstrip.cpp"
#include "../../../src/frontend/widgets/gradientbar.cpp"    // CFeBarSprite::Setup
#include "../../../src/frontend/render/textsprites.cpp"     // CFeSprite::SetText (the rest of the file stays unresolved)

// What the body needs beyond the driver's globals.
static volatile float s_kHalfPivot[2]; extern const CVec2 kHalfPivot(s_kHalfPivot[0], s_kHalfPivot[1]);  // 0x004075D0
void *volatile g_cb5f0Escape[] = { (void *)&kHalfPivot };
