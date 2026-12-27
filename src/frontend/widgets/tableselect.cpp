// The bar behind the chosen entry of a table (g_widgetMgr+0x4A10). +0x0C points to the number of the chosen entry, +0x10 to
// the table, +0x14 to the bar; +0x18 is the entry the bar is on, +0x1C the cell of the first entry.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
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
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"
#include "frontend/fetextpos.h"
#include "net/fesprites.h"
#include "hud/hudwidget.h"
#include "core/textbank.h"
#include "frontend/online/terms.h"
#include <float.h>
#include "render/graphicsmgr.h"

const float krWidgetPair = 2.0f;                                        // no reader is known

// Never called: it only keeps the constant in the file, as the game's file has it.
inline float UnplacedConstants321(float r) { return r * krWidgetPair; }

// FUNCTION: 0x000ed960 ?UpdateFrame@CB3TableSelectComponent@@
// Slot 0: once the screen is open, puts the bar on the chosen entry whenever that has changed. FeTextCharPos (0x1C3380) and
// FeTextCharSize (0x1C34A0) give the place and the size of a cell; the bar is 2 pixels wider at each side.
void CB3TableSelectComponent::UpdateFrame(int arg)
{
    if (g_feFade.m_phase == 5) {
        unsigned index = *Raw<unsigned short *>(0x0C);
        if (Raw<int>(0x18) != (int)index) {
            int root = g_feFade.m_texDict.m_textureId;
            Raw<int>(0x18) = index;
            // The offset must be a local: written directly it changes the order of the sum below.
            int indexField = 0x18;
            CVec2 pivot, tmp2;
            CVec2 pos = *FeTextCharPos(Raw<CFeSpriteDef *>(0x10), &pivot, Raw<int>(0x1C) + index);
            pos.x -= 2.0f;
            CVec2 sz = *FeTextCharSize(Raw<CFeSpriteDef *>(0x10), &tmp2, Raw<int>(0x1C) + Raw<int>(indexField));
            sz.x += 4.0f;
            if (!Raw<CFeSpriteDef *>(0x14))
                Raw<CFeSpriteDef *>(0x14) = g_feFade.m_texDict.Alloc(root, m_layer);
            pivot.x = 0.0f;
            pivot.y = 0.0f;
            Raw<CFeSpriteDef *>(0x14)->SetupText(&pos, &pivot, &sz, 0x20, 0.0f);
        }
    }
}

// FUNCTION: 0x000eda50
void CB3TableSelectComponent::Release()
{
    void *block = Raw<void *>(0x14);
    m_active = false;
    if (block) {
        g_feFade.m_texDict.Free(m_layer, block);
        Raw<void *>(0x14) = 0;
    }
}
