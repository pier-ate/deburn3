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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const CEventText g_eventTexts[73] = {             // 0x0039E348
    { -1, 2751, 247 }, { 3084, 3073, 3109 }, { -1, 2752, 249 }, { -1, 2753, 278 }, { 2694, 2755, 270 }, { 3085, 2754, 2473 },
    { 2695, 2756, 251 }, { 3086, 3074, 2473 }, { 2696, 2757, 251 }, { 2697, 2758, 2857 }, { 2698, 2759, 272 },
    { 2699, 2760, 271 }, { 2700, 2761, 252 }, { 2701, 3075, 2473 }, { 2702, 2763, 279 }, { 3087, 3076, 3112 },
    { 2703, 2765, 247 }, { 3088, 2764, 2473 }, { 2704, 2766, 247 }, { 2705, 2767, 272 }, { 2706, 2768, 250 }, { 2707, 2769, 273 },
    { 2708, 2770, 2858 }, { 2709, 2771, 273 }, { 2710, 2772, 247 }, { 2711, 2773, 278 }, { 2713, 2775, 250 }, { 2712, 2774, 247 },
    { 3089, 3077, 2473 }, { 2714, 2777, 247 }, { 3090, 2776, 2473 }, { 2715, 2778, 278 }, { 3091, 3078, 2473 },
    { 2716, 2780, 251 }, { 2717, 2781, 272 }, { 2718, 2783, 252 }, { 2719, 2784, 2859 }, { 2720, 2785, 272 }, { 2721, 2786, 249 },
    { 2722, 2787, 279 }, { 2723, 2788, 247 }, { 2724, 2789, 252 }, { 3092, 3079, 3112 }, { 2725, 2790, 252 }, { 2726, 2791, 270 },
    { 2727, 2792, 279 }, { 2729, 2795, 251 }, { 2730, 2796, 278 }, { 2728, 2793, 279 }, { 3093, 2794, 2473 }, { 2731, 2797, 271 },
    { 3094, 3080, 2473 }, { 2732, 2799, 273 }, { 2733, 2800, 2860 }, { 2734, 2801, 273 }, { 2735, 2802, 250 },
    { 3095, 3081, 3110 }, { 2736, 2803, 252 }, { 2737, 2804, 247 }, { 2738, 2805, 247 }, { 2739, 2806, 278 }, { 2740, 2807, 251 },
    { 2741, 2808, 251 }, { 2742, 2809, 252 }, { 2743, 2810, 270 }, { 2744, 2811, 271 }, { 2745, 2812, 250 }, { 2746, 2813, 251 },
    { 2747, 2814, 279 }, { 3096, 2815, 3112 }, { 2748, 2816, 2861 }, { 2749, 3082, 2473 }, { 2750, 2818, 2862 },
};
extern const int g_trackNameIds[NUM_TRACKS] = {          // 0x0039EE00
    1259, 1259, 1260, 1260, 1261, 1261, 1263, 1263, 1264, 1264, 1265, 1265, 1266, 1266, 1267, 1267, 1268, 1268, 1269,
    1269, 1270, 1270, 1271, 1271, 1272, 1272, 1273, 1273, 1274, 1274, 1275, 1275, 1276, 1276, 1277, 1277,
};
// ==== end of data ====
