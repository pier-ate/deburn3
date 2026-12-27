// Front-end widget TU (config/tu_split.csv tu 330, 0xEEFD0-0xEF060, .CRT$XCU segment 311; header
// blocks H1 H2 H3 H5 H4 H6).
// CB3VOptionsSelectComponent::Init (0xEF060) heads C_vt_003AB4C8.cpp (tu 331); consolidation4 moved it there.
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "frontend/C_vt_003AB528.h"
#include "frontend/C_vt_003AB4C8.h"
#include "frontend/feheaploop.h"        // FreeInLoop

// The file's own constants, in the game's order (row 325 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const float g_k398CC0 = 240.0f;                   // 0x00398CC0 (q37x: the copy all code reads; from C_vt_003AC0F8.cpp)
#define krListCentreY g_k398CC0
const float krListTextSize = 30.0f;

const float krRowRise = krTilePixels * 2.0f;                            // 0x00571FD4 32

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants325(float r) { return r * krListCentreY + r * krListTextSize + r * krMenuIndent; }

// FUNCTION: 0x000eefd0  (h13w 14 -> 0 with FreeInLoop, f38n's body, which f38n had not applied; the notes below are older. w21d: twin 0xCB560 (MATCH, FreeInline with m_layer read inside the loop, nothing hoisted, `lea esi,[edx+esi+4]`) and its sibling 0xCD560 both differ from this one only in that the game hoists layer<<4; porting the twin's per-iteration m_layer read gives the 35 row below; nothing to port: with FeFree as the inline CFeTexDict::Free as the inline CFeTexDict::Free (harness/frontend/widgets/feheap.standins.h) only the per-iteration `lea esi,[esi+edx+4]` (&layer.blocks) differs: here the block list is addressed from &layer; tried: FreeInline/w3b_feheap list-shaped Free (16: (layer<<4)+4 hoisted whole, game hoists only layer<<4 and adds +4 in the lea), m_layer read in the loop (35: nothing hoisted), short local (35); suspect: LICM/reassociation of the +4 depends on something outside the body; best score 14; esc377: the list
// as `(CFeBlockList *)((char *)&m_layers->blocks + layer * 16)` in the feheap.standins.h Free (base+4 grouped first)
// still hoists (layer<<4)+4 (16); the same family as 0xE3980/0xF0910/0xEE490)
// f38n (still 14; docs/research/batches/f38n.md): with a two-pointer Free in the driver (`slot = &m_layers[layer];
// list = &slot->blocks;`, the used-list store through list, the heap accesses through slot->blocks.heap) this scores 0
// (build/agent_f38n/x_b.py); not applied: the same body breaks the straight-line expansions (0x1C68C0 0 -> 45), so it
// is not the original's one body. See 0xCD560's note.
// Slot 1: free every block.
void C_vt_003AB528::Release()
{
    int layer = m_layer;
    m_active = false;
    for (int i = 0; i < m_count; i++) {
        FreeInLoop(layer, m_items[i]);
        m_items[i] = 0;
    }
}

