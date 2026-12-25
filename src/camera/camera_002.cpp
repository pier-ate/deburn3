// Event and track tables, part 2 (provisional; config/tu_split.csv tu 431, 0x1586F0-0x1587E0,
// .CRT$XCU segment 412; header blocks H1 H2).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "camera/tracktables.h"
#include "camera/trackpointslot.h"

// FUNCTION: 0x001586f0
void GetTrackInfo(CgsID id, CTrackInfo *out)
{
    int i = FindTrackIndex(id);
    out->data[0] = g_trackInfo[i].data[0];
    out->data[1] = g_trackInfo[i].data[1];
    out->data[2] = g_trackInfo[i].data[2];
    out->data[3] = g_trackInfo[i].data[3];
    out->data[4] = g_trackInfo[i].data[4];
    out->data[5] = g_trackInfo[i].data[5];
    out->data[6] = g_trackInfo[i].data[6];
    out->data[7] = g_trackInfo[i].data[7];
    out->data[8] = g_trackInfo[i].data[8];
    out->data[9] = g_trackInfo[i].data[9];
}

// FUNCTION: 0x00158770
// m33x: written through a pointer, as GetTrackNameId 0x158680: LTCG then does not treat the call as pure. Its only caller
// 0xDB4E0 159 -> 89 (the game calls it in front of the argument pushes, 0xDC059); same bytes here.
float GetTrackValue(CgsID id)
{
    float value;
    float *result = &value;
    *result = g_trackValues[FindTrackIndex(id)];
    return value;
}

// FUNCTION: 0x00158790
const CVec2 *GetTrackPoint(CgsID id)
{
    int i = FindTrackIndex(id);
    CVec2 &s_point = TrackPointSlot();  // 0x007547F0 (guard 0x007547F8)
    s_point.x = g_trackPoints[i].x;
    s_point.y = g_trackPoints[i].y;
    return &s_point;
}
