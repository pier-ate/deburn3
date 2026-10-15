// Front-end widget C_vt_003AB5B0 (config/tu_split.csv tu 302, 0xCB470-0xCB5F0, .CRT$XCU segment
// 287: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB5B0.h"
#include "core/conv.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"

// FUNCTION: 0x000cb560
// Slot 1: free the icon sprites.
void C_vt_003AB5B0::Release()
{
    m_active = false;
    for (int i = 0; i < m_count; i++) {
        if (m_sprites[i]) {
            g_feTexDict.Free(m_layer, m_sprites[i]);
            m_sprites[i] = 0;
        }
    }
}

// FUNCTION: 0x000cb470 (NONMATCHING convention matches (this stack, count EAX, colours EDX, ret 0x1C); prologue schedule differs: the game loads d (ESI) before the three widget stores and pushes edi after them; tried: m_count loop bound, d pinned, loop pointers, cast order, uv0 first, CONV_STACK_ASM, do-while, locals before stores, walked uv0; suspect: d stays on the stack by R11 (game callers 0x7CB90/0x816D0 hold a CVec4 local `lea eax,[esp+0x14]`): drop CONV_STACK(d) and call Setup from a driver helper with an escaping CVec4 local - unpinned, d goes to ECX and the entry `push esi; mov esi,d` schedule = game; best score 28)
// Builds `count` icon sprites: icon i is texture g_feIconTextures[ids[i]] placed at a[i] (CVec2)
// with pivot b[i], size c[i] and the UV rectangle d[i]..e[i], tinted colours[i] (CVec4).
bool C_vt_003AB5B0::Setup(const float *colours, int count, const int *ids, const float *a,
                          const float *b, const float *c, const float *d, const float *e)
{
    CONV_STACK_THIS();
    CONV_STACK(d);
    m_active = true;
    m_0B = false;
    m_count = count;
    int parent = g_feTexDict.m_textureId;
    const CVec2 *pos = (const CVec2 *)a, *pivot = (const CVec2 *)b, *size = (const CVec2 *)c;
    const CVec2 *uv0 = (const CVec2 *)d, *uv1 = (const CVec2 *)e;
    const CVec4 *colour = (const CVec4 *)colours;
    for (int i = 0; i < m_count; i++) {
        CFeSprite *sprite = (CFeSprite *)g_feTexDict.Alloc(parent, m_layer);
        m_sprites[i] = sprite;
        sprite->SetImage(&pos[i], &pivot[i], &size[i], &colour[i], (CTexture *)g_feIconTextures[ids[i]],
                         &uv0[i], &uv1[i], 0);
    }
    return true;
}
