// The HUD's three text styles (.bss 0x0054F510), set by HudResetSigns 0x4DA90 (hud/hudsigns.cpp, which defines the table). A text
// sprite keeps a pointer to its style at +0x2C: the countdown (0x4FC8D) takes entry 1. (b4x: the countdown's entry was a second global,
// g_hudFontStyle, that nobody filled in the whole-program link.)
#ifndef HUD_SIGNSTYLE_H
#define HUD_SIGNSTYLE_H

#include "core/vec4.h"
#include "core/vec2.h"

struct SHudSignStyle
{
    CVec4 colour;       // +0x00
    CVec2 size;         // +0x10 (2.2 / 3.0 / 4.0)
    CVec2 pad;          // +0x18 (1.2)
};
extern SHudSignStyle g_signStyle[3];            // 0x0054F510

#endif
