// What src/frontend/raceresults.cpp, carslots.cpp and newtarget.cpp offer: filling in the results of a race (g_frontEndRequest,
// 0x00463C78) and walking through what it has won, and the shared pictures of the menus and the race displays (g_carSlots,
// 0x00464018). In spite of the name it is not the loading screen; that is screens/loadingscreen.cpp.
#ifndef FRONTEND_RACERESULTS_H
#define FRONTEND_RACERESULTS_H

#include "core/defs.h"
#include "cg1/wstring.h"
#include "track/texdict.h"
#include "game/savegame.h"

#include "frontend/frontendrequest.h"            // CFrontEndRequest, g_frontEndRequest

// Texture name tables (.rdata 0x0038A280 / 0x0038A4C0) and the slots' texture pointer tables.
enum { kNumFeSlotTextures = 143, kNumHudSlotTextures = 30 };
extern const char *const g_feSlotTexNames[kNumFeSlotTextures];     // 0x0038A280
extern const char *const g_hudSlotTexNames[kNumHudSlotTextures];   // 0x0038A4C0

// The pictures of the menus and of the race displays: the start of g_carSlots.
struct SCarSlotTextures
{
    char      pad[0x400];
    CTexture *m_fe[kNumFeSlotTextures];     // +0x400
    CTexture *m_hud[kNumHudSlotTextures];   // +0x63C
};

// 0x1B760 (profile=ESI, delta=EDI, two stack args, ret 8). The last two are the two halves of the track's id.
void __stdcall AddCrashDamage(int delta, SProfileRecord *profile, int trackLow, int trackHigh);
// 0x62470 (ret 4): lists in the request what the race just won.
void __stdcall FindNewAwards(CFrontEndRequest *req);

void __stdcall ApplyPendingProfile(CFrontEndRequest *req, int delta, int trackLow, int trackHigh);   // 0x61E00
// A text argument of FormatWithText, built in the argument list (the callers pass its address in EAX).
struct CUniText
{
    const UTF16 *text;
    CUniText(const UTF16 *t) { text = t; }
};
void FormatWithText(UTF16 *dst, const UTF16 *fmt, const CUniText &text);   // 0x62B00
void LoadFeSlotTextures(SCarSlotTextures *slots);                  // 0x62D60 (slots=EAX)
void __stdcall LoadHudSlotTextures(SCarSlotTextures *slots);       // 0x62DA0
// The next thing of a kind that the race has won, after `cur` (-1: the first); -1 at the end. `plain`: every one there is.
int NextNewTargetGroup(CFrontEndRequest *req, int cur, bool plain);         // 0x62830
int NextNewSignature(CFrontEndRequest *req, int cur, bool plain);         // 0x62880
int NextNewSpecialEvent(CFrontEndRequest *req, int cur, bool plain);         // 0x628D0
int NextNewSpecialGold(CFrontEndRequest *req, int cur, bool plain);         // 0x62920
int NextNewVideo(CFrontEndRequest *req, int cur, bool plain);         // 0x62970
int NextNewHeadline(CFrontEndRequest *req, int cur, bool plain);         // 0x629C0
int NextNewSeries(CFrontEndRequest *req, int cur, bool plain);         // 0x62A10

#include <stddef.h>
// The result layouts OnRaceFinished picks from: each fills g_frontEndRequest for one kind of race.
void FillTwoPlayerCrashResults(CFrontEndRequest *block);                           // 0x60F60 (block=EAX)
void FillGrandPrixResults(CFrontEndRequest *block);                           // 0x611F0 (block=EAX)
void FillCrashResults(CFrontEndRequest *block);                           // 0x60EE0 (block=EAX)
void *FindWinnerName();                                                        // 0x61570
void FillRaceResults(CFrontEndRequest *block);                           // 0x61420 (block=EAX)
void FillOnlineRoadRageResults(CFrontEndRequest *block);                           // 0x615D0 (block=ESI)
void FillRoadRageResults(CFrontEndRequest *block);                           // 0x617D0 (block=ESI)
void FillLapResults(CFrontEndRequest *block);                           // 0x610D0 (block=ESI)
void FillCrashPartyResults(CFrontEndRequest *block);                           // 0x60DC0 (block=ESI)
void UpdateResultTotals(bool isCrashEvent, CFrontEndRequest *block);               // 0x61CF0 (isCrashEvent=AL, block=ECX)
void FillEliminatorResults(CFrontEndRequest *block);                           // 0x61930 (block=EAX)
void FillTwoPlayerRaceResults(CFrontEndRequest *block);                           // 0x61A20 (block=EAX)
void FillTwoPlayerRoadRageResults(CFrontEndRequest *block);                           // 0x61AA0 (block=EAX)
extern const int g_targetGroup[20];                                // 0x0039FB00 (.rdata): the group, 0 to 3, of each takedown target
// The next takedown target the race has met, of group `key` (4 = any). 0x627B0 (allTargets=AL, key=EDI, req and cur on the stack, ret 8).
int __stdcall NextNewTarget(CFrontEndRequest *req, int cur, int key, bool allTargets);
struct CFrontEndShared;
void FeStartScreenForward(CFrontEndShared *fade, int result, bool flag);       // 0x63A80 (fade=EAX, result=ECX, flag=DL)

class CCarSlots;
void ResetCarSlots(CCarSlots *slots);                  // 0x62B40 (slots=EAX)
void FillOnlineTeamResult(CFrontEndRequest *request);                // 0x61F20 (request=EBX)
int __stdcall FindCarOfClass(CFrontEndRequest *req, bool plain, int cls, int cur);   // 0x62A60 (plain=AL, req=EBX, cls=EDI, cur on the stack)

void FillFaceOffResults(CFrontEndRequest *block);                          // 0x61370 (block=EAX)
void ResetAwardState(CFrontEndRequest *request);                        // 0x61BF0 (request=EAX)
void ResetFrontEndRequest(CFrontEndRequest *request);              // 0x61B20 (request=EAX)

#endif
