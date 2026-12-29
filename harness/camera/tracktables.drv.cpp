// Harness driver for src/camera/tracktables.cpp.
#include "camera/tracktables.h"

const CgsID      g_beginnerEvents[] = { 0x135D8070768040D4ui64, 0x135D807352EC3A95ui64, 0 };
const CEventText g_eventTexts[4] = { { -1, 0xABF, 0xF7 }, { 0xC0C, 0xC01, 0xC25 } };
const CgsID      g_specialEvents[NUM_SPECIAL_EVENTS] = { 1, 2 };
// The track tables are in the source (q7x).

// The real FindTrackIndex (0x158640, camera/tracklookup): cdecl with the id on the stack.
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
CTrackMapMarks g_out[4];
extern "C" __declspec(dllexport) void HarnessEntry(int k)
{
    GetTrackMapMarks(g_id, &g_out[k]);      // 0xDB2EE: lea esi,[ebx+0x2D8]
    g_fsink += GetStartFlagAngle(g_id);
    g_fsink += GetTrackPoint(g_id)->y;
}
