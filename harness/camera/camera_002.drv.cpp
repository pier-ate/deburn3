// Harness driver for src/camera/camera_002.cpp.
#include "camera/tracktables.h"

const CgsID      g_bonusEvents[] = { 0x135D8070768040D4ui64, 0x135D807352EC3A95ui64, 0 };
const CEventText g_eventTexts[4] = { { -1, 0xABF, 0xF7 }, { 0xC0C, 0xC01, 0xC25 } };
const CgsID      g_specialEvents[NUM_SPECIAL_EVENTS] = { 1, 2 };
const CgsID      g_trackVariants[NUM_TRACKS] = { 3, 4 };
const int        g_trackNameIds[NUM_TRACKS] = { 0x4EB, 0x4EB, 0x4EC };
const CTrackInfo g_trackInfo[NUM_TRACKS] = { { 1 } };
const float      g_trackValues[NUM_TRACKS] = { 0.0f, 0.0f, 75.0f };
const CVec2      g_trackPoints[NUM_TRACKS] = { CVec2(1.0f, 2.0f) };

// The real FindTrackIndex (0x158640, camera_001): cdecl with the id on the stack.
int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < NUM_TRACKS; i++) {
        if (g_trackVariants[i] == id)
            return i;
    }
    return -1;
}

int        g_sink;
float      g_fsink;
CgsID      g_id;
CTrackInfo g_out[4];
extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
    GetTrackInfo(g_id, &g_out[k]);      // 0xDB2EE: lea esi,[ebx+0x2D8]
    g_fsink += GetTrackValue(g_id);
    g_fsink += GetTrackPoint(g_id)->y;
}
