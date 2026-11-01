// Stand-in callees for src/hud/awards.cpp (shared definitions in hud_standins.h).
#include "hud_standins.h"
#define HUD_FONTTEXT_GAMEBODY
#include "hud_text_standins.h"

// ---- 0x1B2DF0 WStrCopy (dst=EAX, src=ECX), returning the end of the copy (real body, string_001.cpp).
unsigned short *WStrCopy(unsigned short *dst, const unsigned short *src)
{
    *dst = *src;
    while (*src != 0) {
        src++;
        dst++;
        *dst = *src;
    }
    return dst;
}
