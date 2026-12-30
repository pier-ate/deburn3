// The shadows of the HUD's texts: three styles (.bss 0x0054F510), set by HudResetSigns 0x4DA90 (hud/hudcomponent.cpp, which defines the
// table). The boost messages (render/hudboostbar.cpp) use entry 0; the countdown (0x4FC8D) takes entry 1 and keeps a pointer to it in
// its sprite at +0x2C. No user of entry 2 was found.
#ifndef HUD_SIGNSTYLE_H
#define HUD_SIGNSTYLE_H

#include "core/vec4.h"
#include "core/vec2.h"

struct SHudSignStyle
{
    CVec4 colour;               // +0x00 of the shadow: black, a quarter opaque
    CVec2 shadowOffset;         // +0x10 of the shadow from the text (2.2 / 3.0 / 4.0)
    CVec2 shadowSpread;         // +0x18 how far the copies of the shadow and the outline spread (1.2)
};
extern SHudSignStyle g_signStyle[3];            // 0x0054F510

#endif
