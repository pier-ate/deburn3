// The lens flare's ghosts: the row of spots across the screen. FlushFlareC in lensflare.cpp reads the table, which stands in
// src/render/flareghosts.cpp.
#ifndef RENDER_FLAREGHOST_H
#define RENDER_FLAREGHOST_H

// One ghost of the flare (0x18 bytes at 0x386A70): position along the sun axis, size, rgb scale, uv set.
struct SFlareGhost { float pos, size, r, g, b; int uvSet; };
extern const SFlareGhost g_flareGhostTab[12];       // 0x00386A70

#endif
