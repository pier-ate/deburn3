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
#include "track/texdict.h"

static float s_arrowX = kLayoutRight;   // 0x00570980 (610)
static float s_arrowY = 96.0f;          // 0x00570938

// The "CarArrow" texture's two halves and the arrow size (.data).
extern CVec2 g_carArrowSize;            // 0x004073C0 (12, 24)
extern CVec2 g_carArrowLeftUV0;         // 0x004073C8
extern CVec2 g_carArrowRightUV0;        // 0x004073D0
extern CVec2 g_carArrowRightUV1;        // 0x004073D8
extern CVec2 g_carArrowLeftUV1;         // 0x004073E0

// FUNCTION: 0x000cae70 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// Called by 0x80790 with the selector's mode and region and the entry to show first.
bool C_vt_003AB568::Init(int mode, int region, int index)
{
    m_active = true;
    m_0B = false;
    int root = g_feTextureId;
    m_mode = mode;
    m_region = region;
    m_count = BuildList();
    m_index = index;
    m_left = (CFeSprite *)g_feTexDict.Alloc(m_layer + 1, root);
    m_right = (CFeSprite *)g_feTexDict.Alloc(m_layer + 1, root);
    m_name = (CFeSprite *)g_feTexDict.Alloc(m_layer + 1, root);
    Refresh();
    return true;
}

// FUNCTION: 0x000caef0 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// Slot 1: free the three sprites (FeFree inlined).
void C_vt_003AB568::Release()
{
    m_active = false;
    if (m_left) {
        g_feTexDict.Free(m_left, m_layer + 1);
        m_left = 0;
    }
    if (m_right) {
        g_feTexDict.Free(m_right, m_layer + 1);
        m_right = 0;
    }
    if (m_name) {
        g_feTexDict.Free(m_name, m_layer + 1);
        m_name = 0;
    }
}

// FUNCTION: 0x000cb010 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
void C_vt_003AB568::Next()
{
    if (++m_index >= m_count)
        m_index = 0;
    Refresh();
}

// FUNCTION: 0x000cb040 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// Places the right arrow at (610, 96), the name to its left and the left arrow before the
// name; returns the id shown.
CgsID C_vt_003AB568::Refresh()
{
    CTexture *tex = g_feTextures->Find("CarArrow");
    CVec2 pivot(1.0f, 0.5f);
    CVec2 pos(s_arrowX, s_arrowY);
    m_right->SetImage(&pos, &pivot, &g_carArrowSize, &g_feWhite, tex, &g_carArrowRightUV0,
                      &g_carArrowRightUV1, 0);

    const unsigned short *text;
    CgsID id;
    if (m_mode == 0) {
        text = g_textBank->strings[m_trackText[m_index]];
        id = m_tracks[m_index];
    } else if (m_mode > 0 && m_mode <= 2) {
        text = g_textBank->strings[m_vehicleText[m_index]];
        id = m_vehicles[m_index];
    }
    CVec2 namePivot(1.0f, 0.5f);
    CVec2 namePos(s_arrowX - (g_carArrowSize.x + 8.0f), s_arrowY);
    m_name->SetText(&namePos, &g_feTextColour, &g_feTextColour2, 26.0f, 1.5f, 0x21, FLT_MAX,
                    &namePivot, text);

    CVec2 leftPivot(1.0f, 0.5f);
    CVec2 leftPos(m_name->pos.x - 8.0f, s_arrowY);
    m_left->SetImage(&leftPos, &leftPivot, &g_carArrowSize, &g_feWhite, tex, &g_carArrowLeftUV0,
                     &g_carArrowLeftUV1, 0);
    return id;
}

// FUNCTION: 0x000cb1f0 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// Mode 0: the tracks of the region, named by variant; modes 1 and 2: the vehicles of the
// region.
int C_vt_003AB568::BuildList()
{
    int n = 0;
    if (m_mode == 0) {
        for (int i = 0; i < g_trackList.count; i++) {
            CgsID id = g_trackList.ids[i];
            if (g_trackList.GetRegion(id) == m_region) {
                m_tracks[n] = id;
                m_trackText[n] = GetTrackVariantNameId(FindTrackIndex(id));
                n++;
            }
        }
    } else if (m_mode > 0 && m_mode <= 2) {
        for (int i = 0; i < kNumVehicleIds; i++) {
            if (IsInRegion(i, m_region)) {
                m_vehicles[n] = g_vehicleIds[i];
                m_vehicleText[n] = VehicleNameText(i);
                n++;
            }
        }
    }
    return n;
}
