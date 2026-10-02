// Front-end icon helpers (config/tu_split.csv tu 340, 0xF9170-0xF9650, .CRT$XCU segment 321:
// headers H1 H2 H3 H5 H4). 0xF9170, 0xF9320 (sprite set-up) and 0xF9410 (draw callback) are
// not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "frontend/feicons.h"

// FUNCTION: 0x000f91d0
// The default case reads `index` uninitialised (`mov eax,[esp]` from the push ecx slot); the
// game has no kind above 3.
C2DTexture *GetFeIcon(int id, int kind)
{
    if (id == -1)
        return g_feIconTextures[FEICON_MISSING];
    int index;
    switch (kind) {
    case 0: index = id + 0x15; break;
    case 1: index = id + 0x25; break;
    case 2: index = g_feIconRemap[id]; break;
    case 3: index = id + 0x20; break;
    }
    return g_feIconTextures[index];
}

// FUNCTION: 0x000f9240  (NONMATCHING: scheduling only: the game stores pos.x and the draw pointer earlier; convention and instructions match)
// Callers 0xBCE89, 0xD659C.
void CFeSpriteDef::SetupIcon(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int id,
                             int kind, const CVec4 *colour, bool flag)
{
    this->kind = (unsigned char)kind;
    this->id = (unsigned char)id;
    mode = kind == 1 ? 0xF : 0;
    m_28 = (int)GetFeIcon(id, kind);
    m_31 = flag;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    this->colour = *colour;
    draw = DrawFeIconSprite;
    invSize = CVec2(1.0f / this->size.x, 1.0f / this->size.y);
}
