// camera/tracklookup's tables and CgsIDToString stand-in, plus its real code, linked as in the game.
#include "cg1/cgsid.h"
#include "camera/tracktables.h"

const CgsID      g_beginnerEvents[] = { 0x135D8070768040D4ui64, 0x135D807352EC3A95ui64, 0 };
const CEventText g_eventTexts[4] = { { -1, 0xABF, 0xF7 }, { 0xC0C, 0xC01, 0xC25 } };
const CgsID      g_specialEvents[NUM_SPECIAL_EVENTS] = { 1, 2 };
const CgsID      g_trackVariants[NUM_TRACKS] = { 3, 4 };
const int        g_trackNameIds[NUM_TRACKS] = { 0x4EB, 0x4EB, 0x4EC };
const CTrackMapMarks g_trackInfo[NUM_TRACKS] = { { 1 } };
const float      g_startFlagAngle[NUM_TRACKS] = { 0.0f, 0.0f, 75.0f };
const CVec2      g_trackPoints[NUM_TRACKS] = { CVec2(1.0f, 2.0f) };

// 0x1AECC0 stand-in: buf=EDI (used after a call, twice), id on the stack; cdecl.
static void (*volatile g_fp)();
volatile int g_idSink;
void CgsIDToString(CgsID id, char *buf)
{
    const void *pin = &id;
    (void)pin;
    for (int i = 0; i < 12; i++) {
        g_fp();
        buf[i] = (char)(id >> i);
    }
    buf[12] = 0;
}

// FindTrackIndex (0x158640) and GetTrackRegion (0x1586A0) are expanded inside IsRegionAvailable's loop
// in the game: they were header inlines (esc9), called out of line elsewhere because the whole program
// exhausts LTCG's inlining budget. src/camera/tracklookup.cpp still defines them as plain functions, so
// this harness carries `inline` copies (as trackselector.drv.cpp does) instead of including that file.
inline int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < NUM_TRACKS; i++) {
        if (g_trackVariants[i] == id)
            return i;
    }
    return -1;
}

inline int GetTrackRegion(int index)
{
    char name[16];
    CgsIDToString(g_trackVariants[index], name);
    switch (name[0]) {
    case 'A':
        return REGION_A;
    case 'E':
        return REGION_E;
    }
    return name[0] == 'U' ? REGION_U : REGION_OTHER;
}
int (*volatile g_keepFindTrackIndex)(CgsID) = &FindTrackIndex;
int (*volatile g_keepGetTrackRegion)(int) = &GetTrackRegion;
