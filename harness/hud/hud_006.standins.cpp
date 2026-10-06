// Stand-in callees for src/hud/hud_006.cpp (shared definitions in hud_standins.h).
#include "hud_standins.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)

// 0x4FCA0 lives in src/hud/hud_003.cpp; only its address is used here.
void HudDrawBoostIcon(CHudSprite *spr, void *ctx)
{ ASM_OPAQUE();
    spr->v = 4.0f;
}
