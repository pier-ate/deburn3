// A few pictures anywhere on the screen (g_widgetMgr+0x6ED0).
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
#include "frontend/pictures.h"
#include "core/conv.h"
#include "frontend/scrollbar.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"

// FUNCTION: 0x000cb470
// Shows `count` pictures. Picture i is the part uvFrom[i] to uvTo[i] of texture g_feIconTextures[ids[i]] (FEICON_), with a
// place, a pivot and a size (all CVec2), in colour colours[i] (CVec4).
bool CB3ImageRowComponent::Setup(const float *colours, int count, const int *ids, const float *places,
                          const float *pivots, const float *sizes, const float *uvFrom, const float *uvTo)
{
    CONV_STACK_THIS();
    CONV_STACK(uvFrom);
    m_active = true;
    m_0B = false;
    m_count = count;
    int parent = g_frontEndShared.m_spritePool.m_rootNode;
    const CVec2 *pos = (const CVec2 *)places, *pivot = (const CVec2 *)pivots, *size = (const CVec2 *)sizes;
    const CVec2 *uv0 = (const CVec2 *)uvFrom, *uv1 = (const CVec2 *)uvTo;
    const CVec4 *colour = (const CVec4 *)colours;
    for (int i = 0; i < m_count; i++) {
        CFeSprite *sprite = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(parent, m_layer);
        m_sprites[i] = sprite;
        sprite->SetImage(&pos[i], &pivot[i], &size[i], &colour[i], (CTexture *)g_feIconTextures[ids[i]],
                         &uv0[i], &uv1[i], 0);
    }
    return true;
}

// FUNCTION: 0x000cb560
// Slot 1: takes the pictures off the screen. Must use FreeInline, not Free (0x1C68C0).
void CB3ImageRowComponent::Release()
{
    m_active = false;
    for (int i = 0; i < m_count; i++) {
        if (m_sprites[i]) {
            g_frontEndShared.m_spritePool.FreeInline(m_sprites[i], m_layer);
            m_sprites[i] = 0;
        }
    }
}
