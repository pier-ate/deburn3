// Stand-ins for the callees of 0xB1A70 CB3OnlineRecordsDisplayMenuPage::FillOwnRow (p462_fe): the profile and
// record readers, the icon box and cell draw callbacks, and the lobby's GetRankField.
#include "frontend/online/rankings.h"
#include "net/netsession_min.h"
#include "game/savegame.h"
#include "camera/cartables.h"
#include "frontend/fedraw.h"
#include "cg1/cgsid.h"
#include "cg1/lobbyclient.h"
#include "common/conv.h"

static void (*volatile g_b1aClob)();
static volatile int g_b1aSink[16];
static char g_b1aRec[0x300];
CgsID g_b1aCar;

SProfileRecord *g_profile;
SGameProgress g_progress;
#include "profile/calculateddata.h"
CB3ProfileCalculatedData g_calculatedData;   // 0x0044CFC8 (o5x: its address is taken in the game: a store through a pointer may change it)
void *volatile g_b1aEsc[] = { &g_profile, &g_progress, &g_calculatedData };

// 0x1BD10 GetFavouriteVehicleID: no arguments, returns the car id in EDX:EAX.
CgsID GetFavouriteVehicleID() { g_b1aClob(); return g_b1aCar; }
// 0x1BAB0 / 0x1BBA0 GetLongestOncomingVehicle / GetLongestDriftVehicle: profile=EAX.
CgsID GetLongestOncomingVehicle(const SProfileRecord *profile) { g_b1aSink[0] = (int)profile; g_b1aClob(); return g_b1aCar; }
CgsID GetLongestDriftVehicle(const SProfileRecord *profile) { g_b1aSink[1] = (int)profile; g_b1aClob(); g_b1aSink[2] = 1; return g_b1aCar; }
// 0x1EF80 / 0x1EFB0 TrackRecords / EventRecords: records and a 64-bit id on the stack, ret 0xC.
struct SRecords; struct STrackRecords; struct SEventRecords;
STrackRecords *__stdcall TrackRecords(SRecords *records, CgsID track)
{
    CONV_STACK(records); CONV_STACK(track);
    g_b1aSink[3] = (int)track + (int)(track >> 32);
    g_b1aClob();
    return (STrackRecords *)g_b1aRec;
}
SEventRecords *__stdcall EventRecords(SRecords *records, CgsID event)
{
    CONV_STACK(records); CONV_STACK(event);
    g_b1aSink[4] = (int)event - (int)(event >> 32);
    g_b1aClob();
    return (SEventRecords *)(g_b1aRec + 0x10);
}
// 0xED280 / 0xED6A0 and 0x1C3750 / 0x1C4750: callbacks stored by address only.
void DrawFeIconBox(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconBox *box) { g_b1aSink[5] = (int)pos + (int)size + a + b; }
CVec2 SizeFeIconBox(void *text, CFeIconBox *box) { g_b1aSink[6] = (int)text; return CVec2(0.0f, 0.0f); }
// (DrawFeCellFitB and FeGetCellTextSize already have stand-ins in the other harness files of this TU.)
// 0x158AA0 GetCarId: index=ECX, returns EDX:EAX.
CgsID GetCarId(int index) { g_b1aSink[9] <<= index; g_b1aClob(); return g_b1aCar; }   // shift count: ECX
// 0x1BD370 CLobbyClient::GetRankField: this=EDI, entry=ESI, column/buffer/size on the stack, ret 0xC.
int CLobbyClient::GetRankField(int column, int entry, char *buf, int size)
{
    CONV_STACK(column); CONV_STACK(buf); CONV_STACK(size);
    // Shaped like the real body (online/rankresults): entry is live across a call, so it arrives in ESI.
    if (entry >= 0 && entry < RankQueryCount(m_rankQuery))
        return RankQueryGetField(m_rankQuery, column, entry, buf, size) ? 2 : 1;
    return 1;
}
