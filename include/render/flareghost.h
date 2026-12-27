// The lens flare's ghosts (q37x: from render_006.cpp, whose DrawFlare reads the table; the table itself lies among the constants of row 65,
// src/render/render_r065.cpp).
#ifndef RENDER_FLAREGHOST_H
#define RENDER_FLAREGHOST_H

// One ghost of the flare (0x18 bytes at 0x386A70): position along the sun axis, size, rgb scale, uv set.
struct SFlareGhost { float pos, size, r, g, b; int uvSet; };
extern const SFlareGhost g_flareGhostTab[12];       // 0x00386A70

#endif
