// Widget C_vt_003AB568 (g_widgetMgr+0x6EF0): the "< name >" track / vehicle selector
// (config/tu_split.csv tu 300, 0xCAE70-0xCB37F, .CRT$XCU segment 285: headers H1 H2 H3 H5 H4 H6,
// then this file's two floats).
#include <float.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "assets/idlist.h"
#include "assets/vehicledb.h"
#include "assets/events.h"
#include "assets/trackregion.h"         // TrackIndexOf (FindTrackIndex 0x158640 expanded)
#include "track/texdict.h"

static float s_arrowX = kLayoutRight;   // 0x00570980 (610)
static float s_arrowY = 96.0f;          // 0x00570938

// The "CarArrow" texture's two halves and the arrow size (.data).
extern CVec2 g_carArrowSize;            // 0x004073C0 (12, 24)
extern CVec2 g_carArrowLeftUV0;         // 0x004073C8
extern CVec2 g_carArrowRightUV0;        // 0x004073D0
extern CVec2 g_carArrowRightUV1;        // 0x004073D8
extern CVec2 g_carArrowLeftUV1;         // 0x004073E0

// FUNCTION: 0x000cae70
// (formerly not matching: : annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py)
// Called by 0x80790 with the selector's mode and region and the entry to show first.
bool C_vt_003AB568::Init(int mode, int region, int index)
{
    m_active = true;
    m_0B = false;
    int root = g_feTexDict.m_textureId;
    m_mode = mode;
    m_region = region;
    m_count = BuildList();
    m_index = index;
    m_left = (CFeSprite *)g_feTexDict.Alloc(root, m_layer + 1);
    m_right = (CFeSprite *)g_feTexDict.Alloc(root, m_layer + 1);
    m_name = (CFeSprite *)g_feTexDict.Alloc(root, m_layer + 1);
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
            g_feTexDict.FreeInline(p[i], m_layer + 1);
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

// FUNCTION: 0x000cb040 (NONMATCHING: 9 lines left, only the XMM numbers of the hoisted constants (game 1.0=xmm2 0.5=xmm3 X=xmm1 Y=xmm4, ours 1.0=xmm3 0.5=xmm4 Y=xmm2); m40: this=EBX now direct (driver calls Refresh from an unaligned helper), mode!=0 outer arm, pivot-then-pos in sibling blocks fixed frame 0x38->0x20 and slots; sv46_10 tried: namePos before namePivot, pos before pivot, x/y float locals at top + function-scope pivot, namePos member stores y-first, permuter 1000 variants: all 9 or worse; suspect: interference-graph tie of hoisted 1.0/0.5 vs s_arrowY, not source order; best score 9; esc325 class: XMM register tie, skipped;
// esc689: this source MATCHES in the whole-program link (fullscore FULL-MATCH), so the residue is the harness, not
// the code: do not tune the source. Harness changes that kept 9: _stricmp in a non-/GL file, every driver global
// escaped (tools/escadd.py), -inlT56/64, the driver object first, 1.0f/0.5f literals created before the statics;
// sublinks with screens_020 + render2d_005 + render_004 + track_006 give 134 (this=EBX lost), so no callee TU is
// isolated yet. Next: the real CFeSprite::SetText body in the driver.)
// Places the right arrow at (610, 96), the name to its left and the left arrow before the
// name; returns the id shown.
CgsID C_vt_003AB568::Refresh()
{
    CTexture *tex = g_feTextures->Find("CarArrow");
    {
        CVec2 pivot(1.0f, 0.5f);
        CVec2 pos(s_arrowX, s_arrowY);
        m_right->SetImage(&pos, &pivot, &g_carArrowSize, &g_feWhite, tex, &g_carArrowRightUV0,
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
        CVec2 namePos(s_arrowX - (g_carArrowSize.x + 8.0f), s_arrowY);
        m_name->SetText(&namePos, &g_feTextColour, &g_feTextColour2, 26.0f, 1.5f, 0x21, FLT_MAX,
                        &namePivot, text);
    }

    {
        CVec2 leftPivot(1.0f, 0.5f);
        CVec2 leftPos(m_name->pos.x - 8.0f, s_arrowY);
        m_left->SetImage(&leftPos, &leftPivot, &g_carArrowSize, &g_feWhite, tex, &g_carArrowLeftUV0,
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
CVec2 g_carArrowSize;                                    // 0x004073c0  TODO: initialised data at 0x004073c0 (type CVec2); add its initialiser
CVec2 g_carArrowLeftUV0;                                 // 0x004073c8  TODO: initialised data at 0x004073c8 (type CVec2); add its initialiser
CVec2 g_carArrowRightUV0;                                // 0x004073d0  TODO: initialised data at 0x004073d0 (type CVec2); add its initialiser
CVec2 g_carArrowRightUV1;                                // 0x004073d8  TODO: initialised data at 0x004073d8 (type CVec2); add its initialiser
// ==== end datadefs ====
