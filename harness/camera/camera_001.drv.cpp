// Harness driver for src/camera/camera_001.cpp.
#include "cg1/cgsid.h"
#include "camera/tracktables.h"

const CgsID      g_bonusEvents[] = { 0x135D8070768040D4ui64, 0x135D807352EC3A95ui64, 0 };
const CEventText g_eventTexts[4] = { { -1, 0xABF, 0xF7 }, { 0xC0C, 0xC01, 0xC25 } };
const CgsID      g_specialEvents[NUM_SPECIAL_EVENTS] = { 1, 2 };
const CgsID      g_trackVariants[NUM_TRACKS] = { 3, 4 };
const int        g_trackNameIds[NUM_TRACKS] = { 0x4EB, 0x4EB, 0x4EC };
const CTrackInfo g_trackInfo[NUM_TRACKS] = { { 1 } };
const float      g_trackValues[NUM_TRACKS] = { 0.0f, 0.0f, 75.0f };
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

int g_sink;
CgsID g_id;
extern "C" __declspec(dllexport) void HarnessEntry(int k, char flag)
{
    if (IsBonusEvent(g_id))             // 0x5121D: push hi; push lo
        g_sink++;
    g_sink += GetEventTextId(k, flag != 0);     // 0x74865: mov cl,al; mov eax,...
    if (IsSpecialEvent(g_id))
        g_sink++;
    g_sink += FindTrackIndex(g_id);
    g_sink += GetTrackNameId(k);
    g_sink += GetTrackRegion(k);
}
