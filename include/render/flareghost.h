// The lens flare's ghosts: the row of spots across the screen. DrawSunFlare in lensflare.cpp reads the table, which stands in
// src/render/flareghosts.cpp.
#ifndef RENDER_FLAREGHOST_H
#define RENDER_FLAREGHOST_H

// One ghost of the flare (0x18 bytes). All of them lie on the line from the sun through the middle of the screen.
struct SFlareGhost
{
    float pos;                          // +0x00 1 = at the sun, 0 = in the middle of the screen, -1 = opposite the sun
    float size;                         // +0x04 1 = half as wide and high as the flare round the sun
    float r, g, b;                      // +0x08 factors on the flare's colour
    int   uvSet;                        // +0x14 which of the pictures in the flare's texture (g_flareGhostUV, lensflare.cpp)
};
extern const SFlareGhost g_flareGhostTab[12];       // 0x00386A70

#endif
