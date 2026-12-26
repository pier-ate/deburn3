// Widget C_vt_003AB568 (g_widgetMgr+0x6EF0): the "< name >" track / vehicle selector
// (config/tu_split.csv tu 300, 0xCAE70-0xCB37F, .CRT$XCU segment 285: headers H1 H2 H3 H5 H4 H6,
// then this file's two floats).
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
#include <float.h>
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "assets/idlist.h"
#include "assets/vehicledb.h"
#include "assets/events.h"
#include "assets/trackregion.h"         // TrackIndexOf (FindTrackIndex 0x158640 expanded)
#include "track/texdict.h"

// The file's own constants, in the game's order (row 299 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krNameGap      = 8.0f;
const float krNameTextSize = 26.0f;

const float krArrowsLastX = krMenuPageRightEdge;                        // 0x00570980 610
const float krRightArrowMiddleY = krTilePixels * 6.0f;                  // 0x00570938 96


// The "CarArrow" texture's two halves and the arrow size (.data).
extern CVec2 g_carArrowSize;            // 0x004073C0 (12, 24)
extern CVec2 g_carArrowLeftUV0;         // 0x004073C8
extern CVec2 g_carArrowRightUV0;        // 0x004073D0
extern CVec2 g_carArrowRightUV1;        // 0x004073D8
#include "core/vec2init.h"
extern SVec2Init g_carArrowLeftUV1Data;  // 0x004073E0
#define g_carArrowLeftUV1 ((CVec2 &)g_carArrowLeftUV1Data)

// FUNCTION: 0x000cae70
// (formerly not matching: : annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py)
// Called by 0x80790 with the selector's mode and region and the entry to show first.
bool C_vt_003AB568::Init(int mode, int region, int index)
{
    m_active = true;
    m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;
    m_mode = mode;
    m_region = region;
    m_count = BuildList();
    m_index = index;
    m_left = (CFeSprite *)g_feFade.m_texDict.Alloc(root, m_layer + 1);
    m_right = (CFeSprite *)g_feFade.m_texDict.Alloc(root, m_layer + 1);
    m_name = (CFeSprite *)g_feFade.m_texDict.Alloc(root, m_layer + 1);
    Refresh();
    return true;
}

// FUNCTION: 0x000caef0
// Slot 1: free the three sprites (FeFree inlined). A loop over the three sprite pointers (fully
// unrolled) puts the m_active store before the first load; three open-coded ifs sank it.
void C_vt_003AB568::Release()
{
    m_active = false;
    CFeSprite **p = &m_left;
    for (int i = 0; i < 3; i++) {
        if (p[i]) {
            g_feFade.m_texDict.FreeInline(p[i], m_layer + 1);
            p[i] = 0;
        }
    }
}

// FUNCTION: 0x000cb010
CgsID C_vt_003AB568::Next()
{
    if (++m_index >= m_count)
        m_index = 0;
    return Refresh();
}

// FUNCTION: 0x000cb040
// esc690: the old residue (score 9: the XMM numbers of the hoisted 1.0 / 0.5 / X / Y constants, insensitive to
// ~1000 source variants) was the harness: its CFeSprite::SetText stand-in wrote three fields and called opaque
// code; with the real body linked in (harness/frontend/widgets/C_vt_003AB568.settext.cpp) this source matches,
// as it did in the whole-program link (esc689 FULL-MATCH).
// Places the right arrow at (610, 96), the name to its left and the left arrow before the
// name; returns the id shown.
CgsID C_vt_003AB568::Refresh()
{
    CTexture *tex = g_feTextures->Find("CarArrow");
    {
        CVec2 pivot(1.0f, 0.5f);
        CVec2 pos(krArrowsLastX, krRightArrowMiddleY);
        m_right->SetImage(&pos, &pivot, &g_carArrowSize, &g_feFade.m_white, tex, &g_carArrowRightUV0,
                          &g_carArrowRightUV1, 0);
    }

    const unsigned short *text;     // esc635: text/id unset for m_mode < 0 or > 2; the game (jg 0xCB112) too
    CgsID id;
    if (m_mode != 0) {
        if (m_mode > 0 && m_mode <= 2) {
            text = g_textBank->strings[m_vehicleText[m_index]];
            id = m_vehicles[m_index];
        }
    } else {
        text = g_textBank->strings[m_trackText[m_index]];
        id = m_tracks[m_index];
    }
    {
        CVec2 namePivot(1.0f, 0.5f);
        CVec2 namePos(krArrowsLastX - (g_carArrowSize.x + krNameGap), krRightArrowMiddleY);
        m_name->SetText(&namePos, &namePivot, &g_feFade.m_text, &g_feFade.m_text2, krNameTextSize, 1.5f, text, 0x21, FLT_MAX);
    }

    {
        CVec2 leftPivot(1.0f, 0.5f);
        CVec2 leftPos(m_name->pos.x - krNameGap, krRightArrowMiddleY);
        m_left->SetImage(&leftPos, &leftPivot, &g_carArrowSize, &g_feFade.m_white, tex, &g_carArrowLeftUV0,
                         &g_carArrowLeftUV1, 0);
    }
    return id;
}

// CIdList::GetRegion (0x157630) as the game expands it here (the harness's inline stand-in shape).
// esc227: called through g_game.trackList.GetRegion / FindTrackIndex the final link called both out of
// line (assets_007, camera_001 define them as plain functions), while the game expands both (the harness
// had them inline, so it MATCHed): use the expanded twins.
static __forceinline int IdRegionInline(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    switch (name[0]) {
    case 'A':
        return REGION_AS;
    case 'E':
        return REGION_EU;
    case 'U':
        return REGION_US;
    }
    return REGION_NONE;
}

// FUNCTION: 0x000cb1f0
// Mode 0: the tracks of the region, named by variant; modes 1 and 2: the vehicles of the
// region.
int C_vt_003AB568::BuildList()
{
    int n = 0;
    if (m_mode != 0) {
        if (m_mode > 0) {
            if (m_mode > 0 && m_mode <= 2) {
                for (int i = 0; i < kNumVehicleIds; i++) {
                    if (IsInRegion(i, m_region)) {
                        m_vehicles[n] = g_vehicleIds[i];
                        m_vehicleText[n] = VehicleNameText(i);
                        n++;
                    }
                }
            }
        }
    } else {
        {
            int i = 0;
            while (i < g_game.trackList.count) {
                CgsID id = g_game.trackList.ids[i];
                if (IdRegionInline(id) == m_region) {
                    m_tracks[n] = id;
                    m_trackText[n] = GetTrackVariantNameId(TrackIndexOf(id));
                    n++;
                }
                i++;
            }
        }
    }
    return n;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
CVec2 g_carArrowSize(12.0f, 24.0f);                      // 0x004073c0
CVec2 g_carArrowLeftUV0(0.3125f, 0.0f);                  // 0x004073c8
CVec2 g_carArrowRightUV0(0.5f, 0.0f);                    // 0x004073d0
CVec2 g_carArrowRightUV1(0.3125f, 0.65625f);             // 0x004073d8
// ==== end datadefs ====

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec2init.h"
SVec2Init g_carArrowLeftUV1Data = { 0.5f, 0.65625f };    // 0x004073E0
// ==== end of data ====
