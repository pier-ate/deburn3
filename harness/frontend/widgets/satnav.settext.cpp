// C_vt_003AB4D0 extra (k1t): the REAL CFeSprite::SetText 0xF68E0 with the other bodies of textsprites.cpp. The old stand-in
// called opaque code and clobbered XMM0-7; the real body leaves the caller's XMM homes of 0xDC3E0 as in the
// whole-program link (0xDC3E0 40 -> 21, the link's score; nothing else in the TU changes).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "../../../src/frontend/render/textsprites.cpp"
