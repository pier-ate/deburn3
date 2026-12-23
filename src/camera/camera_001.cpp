// Event and track tables, part 1 (provisional; config/tu_split.csv tu 430, 0x1585A0-0x1586F0,
// .CRT$XCU segment 411; header blocks H1 H2).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "cg1/cgsid.h"
#include "camera/tracktables.h"

// 0x0039E828: the bonus events, 0-terminated. The game folds g_bonusEvents[0] to immediates in IsBonusEvent
// (`mov esi,0x768040D4 / mov ecx,0x135D8070`), so the table needs its initialiser here (esc682, g2).
extern const CgsID g_bonusEvents[] = {
#include "bonusevents.inc"
};

// FUNCTION: 0x001585a0
bool IsBonusEvent(CgsID id)
{
    for (int i = 0; g_bonusEvents[i]; i++) {
        if (g_bonusEvents[i] == id)
            return true;
    }
    return false;
}

// FUNCTION: 0x001585f0
int GetEventTextId(int type, bool title)
{
    if (title)
        return g_eventTexts[type].title;
    return g_eventTexts[type].subtitle;
}

// FUNCTION: 0x00158610
// The index is stepped through a reference: LTCG then does not treat the call as pure, and the caller 0xDF960 keeps no
// register over it, as in the game (i2w: 0xDF960 99 -> 8 with this body).
bool IsSpecialEvent(CgsID id)
{
    int i;
    int &n = i;
    n = 0;
    for (; i < NUM_SPECIAL_EVENTS; i++) {
        if (id == g_specialEvents[i])
            return true;
    }
    return false;
}

// FUNCTION: 0x00158640
int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < NUM_TRACKS; i++) {
        if (g_trackVariants[i] == id)
            return i;
    }
    return -1;
}

// FUNCTION: 0x00158680
// The result is written through a pointer: LTCG then does not treat the call as pure (h17d: 0x81BB0 11 -> 0 in the link).
int GetTrackNameId(int index)
{
    int id;
    int *result = &id;
    if (index > -1)
        *result = g_trackNameIds[index];
    else
        *result = 0x4EA;
    return id;
}

// FUNCTION: 0x001586a0
// From the first letter of the track's id name.
int GetTrackRegion(int index)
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
