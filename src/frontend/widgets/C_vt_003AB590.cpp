// C_vt_003AB590: the game's source file of row 321 of config/xcu/header_profiles.csv. Part of widgets_010.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"
#include "frontend/fetextpos.h"
#include "net/fesprites.h"
#include "hud/hudwidget.h"
#include "core/textbank.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include <float.h>
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 321 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krWidgetPair = 2.0f;                                        // no reader is known

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants321(float r) { return r * krWidgetPair; }

// FUNCTION: 0x000ed960 ?Slot0@C_vt_003AB590@@ (esc561 MATCH 2 -> 0: the second sum's field offset through an int local `indexField = 0x18` (perm2 dp found `Raw<int>(var)`); history: esc285: 14 -> 2 with the real FeTextCharSize 0x1C34A0 body in widgets_010.textpos.cpp (was an opaque g_tpSink stand-in); left: only the second index sum's loads, game edi=[+0x1c] early and edx=[+0x18] late, ours the other way; tried (all 2): operand order, unsigned/int index local, ((int *)this)[6]/[7] access, a local for either field, index+0x1C in the first call, `pos = ..; pos.x = pos.x - 2` (build/agent_esc285/v_ed960*.txt); earlier esc36: frame now right (harness: ALIGN_NEED in the 0x1C3380/0x1C34A0 stand-ins, called from a non-aligned HarnessEntry); left: the second index sum is loaded as edi=[+0x1c], edx=[+0x18] and the first result's x-2.0 is computed before the sprite/index loads; ours loads [+0x18] into edi; tried: shared/separate out temps, pivot reusing the first out buffer (fixes the frame), operand order, locals for index/sprite; sv51_07: `pos = *f()` vs init, y-first copy, pos.x -= 2 after the second call, Raw(0x18) for the first index, 200 s permuter: all 14 or worse; suspect: the opaque FeTextCharPos/FeTextCharSize stand-ins in widgets_010.textpos.cpp (try the real render2d_005 bodies); best score 14; esc300 (all 2): one index local reused for both sums, `ci = base; ci += ..`, a local struct view of +0x0C..+0x1C (int and unsigned, either operand order); worse: `int &` reference to either field 15/17, `index = Raw(0x18)` re-read 14; the add's operands are canonicalised, no source order reaches the game's; best score 2)
// Per-frame update: while the screen is in phase 5 and the tracked character index changed,
// re-places the highlight sprite under that character.
void C_vt_003AB590::Slot0(int arg)
{
    if (g_feFade.m_phase == 5) {
        unsigned index = *Raw<unsigned short *>(0x0C);
        if (Raw<int>(0x18) != (int)index) {
            int root = g_feFade.m_texDict.m_textureId;
            Raw<int>(0x18) = index;
            // esc561: the offset through a local (folded only after the add's operands are ordered)
            // gives the game's operand order for the second sum; Raw<int>(0x18) directly swaps them.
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
void C_vt_003AB590::Release()
{
    void *block = Raw<void *>(0x14);
    m_active = false;
    if (block) {
        g_feFade.m_texDict.Free(m_layer, block);
        Raw<void *>(0x14) = 0;
    }
}
