// The icon of the aftertouch prompt (the texture "Aftertouch"; kBoostUV has nothing to do with the boost).
// One function: the custom draw callback that hud/buttonprompt installs on its icon sprite. The icon is
// four polygons (the up, down, left and right arrow) that light up as the player moves the stick, pulsing
// twice a second; the lit ones are then drawn a second time, added to the picture, from the other half of the texture: their glow.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/screen.h"
#include "core/consts/fifty.h"
#include "hud/hudwidget.h"
#include "hud/racestate.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename
// or move them alone. The ones with U and V in their names are places in the icon's 128x128 texture.
const float krAftertouchIconTexels      = 64.0f;
const float krAftertouchIconLines       = 64.0f;
const float krAftertouchMiddle          = 0.45f;
const unsigned char kDPadPolys[4][5] = { { 4, 0, 1, 3, 2 }, { 4, 4, 5, 3, 6 }, { 3, 0, 3, 4, 7 }, { 3, 2, 3, 6, 7 } };
const float krAftertouchPulsesPerSecond = 2.0f;

const CVec2 kDPadIconSize(krAftertouchIconTexels, krAftertouchIconLines);        // 0x003FCF30
const float krIconU0 = (krAftertouchIconTexels + 1.0f) / (krAftertouchIconTexels * 2.0f); // 0x0054F6D4 0.507812
const float krAftertouchIconU1 = (krAftertouchIconTexels * 2.0f - 1.0f) / (krAftertouchIconTexels * 2.0f); // 0x0054F678 0.992188
const float krAftertouchIconV0 = 1.0f / (krAftertouchIconLines * 2.0f);           // 0x0054F664 0.0078125
const float krAftertouchIconV1 = (krAftertouchIconLines * 2.0f - 1.0f) / (krAftertouchIconLines * 2.0f); // 0x0054F6E0 0.992188
const float krIconVMid = (krAftertouchIconV1 - krAftertouchIconV0) * krAftertouchMiddle + krAftertouchIconV0; // 0x0054F6BC 0.450781
const CVec2 kBoostUV[7] = {                                             // 0x0054F680
    CVec2(krAftertouchIconU1, krAftertouchIconV0), CVec2(krIconU0, krAftertouchIconV0), CVec2(krAftertouchIconU1, krAftertouchIconV0), CVec2(krIconU0, krIconVMid),
    CVec2(krAftertouchIconU1, krAftertouchIconV1), CVec2(krIconU0, krAftertouchIconV1), CVec2(krAftertouchIconU1, krAftertouchIconV1),
};

// The icon's vertices as fractions of the sprite size (the polygons, kDPadPolys: vertex count, then up to four vertex indices).
static CVec2 s_aftertouchVerts[7] =          // 0x003FCF38
{
    CVec2(0.0f, 0.0f), CVec2(0.5f, 0.0f), CVec2(1.0f, 0.0f), CVec2(0.5f, 0.45f),     // 0.45f must stay a number: krAftertouchMiddle would make this start-up code
    CVec2(0.0f, 1.0f), CVec2(0.5f, 1.0f), CVec2(1.0f, 1.0f),
};
#include "core/vec4init.h"
static CVec4F s_aftertouchTint(0.2764706f, 0.3627451f, 0.5f, 1.0f);      // 0x003FCF70 (the class with a constructor must stay)
static CVec4F s_aftertouchGlow(0.8f, 0.7f, 0.6f, 1.0f);                  // 0x003FCF80

// FUNCTION: 0x0004fca0
// First the four arrows, brighter the further the stick is moved that way, then once more mirrored in the texture for the glow
// of the lit ones. One `colour` and one `k` for both loops must stay.
void HudDrawAftertouchDPad(CHudSprite *spr, void *ctx)
{
    CVec2 pos[4][4];
    CVec2 uv[4][4];
    float right = GetPlayerCar(0)->m_steer;
    float down = 0.0f - GetPlayerCar(0)->m_stickY;
    float t = g_padTime * krAftertouchPulsesPerSecond;
    float f = t - (float)(int)t;
    float pulse = 1.0f - f * f;
    float fade[4];
    fade[0] = MaxF(0.0f - down, 0.0f);
    fade[1] = MaxF(down, 0.0f);
    fade[2] = MaxF(0.0f - right, 0.0f);
    fade[3] = MaxF(right, 0.0f);

    CVec4 dim, lit;
    dim.v = _mm_mul_ps(s_aftertouchTint.v, spr->colour.v);
    lit.v = _mm_mul_ps(g_hudManager.yellow.v, spr->colour.v);
    CVec2 verts[7];
    const CVec2 *vp = s_aftertouchVerts;
    for (int i = 0; i < 7; i++)
        verts[i] = vp[i] * spr->size;      // must go through a pointer into the table

    Set2DTexture(g_aftertouchTexture);

    CVec4 colour;
    int k;
    for (k = 0; k < 4; k++) {
        // The last uses of [k] in this body must stay in this order (rows, polygon, fade): it decides the code at the end.
        int n = kDPadPolys[k][0];
        CVec2 *corners = pos[k];
        CVec2 *p = corners;
        CVec2 *uvs = uv[k];
        CVec2 *q = uvs;
        int j = n;
        do {
            unsigned at = kDPadPolys[k][j] * sizeof(CVec2);   // must stay a byte offset into both tables
            *p++ = *reinterpret_cast<const CVec2 *>(reinterpret_cast<const char *>(verts) + at);
            *q++ = *reinterpret_cast<const CVec2 *>(reinterpret_cast<const char *>(kBoostUV) + at);
        } while (--j);
        fade[k] *= pulse;                   // must be kept in the array each time
        fade[k] = fade[k] * 2.0f - fade[k] * fade[k];
        colour = Lerp(dim, lit, fade[k]);
        Draw2DTexturedStrip(&colour, &spr->pos, corners, n, uvs);
    }
    HudFlush(1);

    colour.v = _mm_mul_ps(s_aftertouchGlow.v, spr->colour.v);
    for (k = 0; k < 4; k++) {
        if (fade[k] > 0.01f) {
            const CVec2 *corners = pos[k];
            int n = kDPadPolys[k][0];
            CVec2 *uvs = uv[k];             // must stay a local, for the order of the last uses as above
            CVec2 *q = uvs;
            int j = n;
            do {
                q->x = 1.0f - q->x;
                q++;
            } while (--j);
            colour.w = fade[k] * fade[k];
            Draw2DTexturedStrip(&colour, &spr->pos, corners, n, uvs);
        }
    }
    HudFlush(0);
}
