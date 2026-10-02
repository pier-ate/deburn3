// render_016 (config/tu_split.csv tu 77, 0x42B00-0x42EC0, .CRT$XCU segment 71).
// Glow sprites (include/render/glowpool.h). Not attempted: 0x42BC0 (DrawGlowPool, 0x460 bytes,
// builds camera-facing quads and draws them through RW's 0x1D7D50); render_017 (0x42EC0) is a
// loop inside it, not a TU.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "render/glowpool.h"

// FUNCTION: 0x00042b00
void CGlowPool::Add(const RwV3d &pos, const CVec4 &dir, float range, float size, float m14)
{
    if (count != max) {
        CGlowSprite *s = &sprites[count];
        CVec4 d = dir * 64.0f;
        s->pos.x = pos.x;
        s->pos.y = pos.y;
        s->pos.z = pos.z;
        s->range = range;
        s->halfSize = size * 0.5f;
        s->m_14 = m14;
        s->dir.x = d.x;
        s->dir.y = d.y;
        s->dir.z = d.z;
        s->m_2C = 0;
        count++;
    }
}
