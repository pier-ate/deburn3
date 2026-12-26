// Front-end widget C_vt_003AB5B0 (config/tu_split.csv tu 302, 0xCB470-0xCB5F0, .CRT$XCU segment
// 287: headers H1 H2 H3 H5 H4 H6).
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
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "frontend/C_vt_003AB5B0.h"
#include "core/conv.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"

// FUNCTION: 0x000cb470
// (esc154: matched by the driver: two call sites with different pointer arguments, as the game has three;
// one site let LTCG propagate the constant stack arguments and moved the prologue schedule, score 28.)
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
    int parent = g_feFade.m_texDict.m_textureId;
    const CVec2 *pos = (const CVec2 *)a, *pivot = (const CVec2 *)b, *size = (const CVec2 *)c;
    const CVec2 *uv0 = (const CVec2 *)d, *uv1 = (const CVec2 *)e;
    const CVec4 *colour = (const CVec4 *)colours;
    for (int i = 0; i < m_count; i++) {
        CFeSprite *sprite = (CFeSprite *)g_feFade.m_texDict.Alloc(parent, m_layer);
        m_sprites[i] = sprite;
        sprite->SetImage(&pos[i], &pivot[i], &size[i], &colour[i], (CTexture *)g_feIconTextures[ids[i]],
                         &uv0[i], &uv1[i], 0);
    }
    return true;
}

// FUNCTION: 0x000cb560
// Slot 1: free the icon sprites. FeFree is expanded in the loop (FreeInline, W4D): with
// g_feFade.m_texDict.Free the harness's inline stand-in expanded it, but the final link called 0x1C68C0 (esc227).
void C_vt_003AB5B0::Release()
{
    m_active = false;
    for (int i = 0; i < m_count; i++) {
        if (m_sprites[i]) {
            g_feFade.m_texDict.FreeInline(m_sprites[i], m_layer);
            m_sprites[i] = 0;
        }
    }
}
