// Sending the result of an online game to the server's ranking.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants278(float r) { return r * krPopupHeight + r * krPopupWidth; }
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "net/netsession_min.h"
#include "online/lobbyerrorbox.h"
#include <string.h>
#include "cg1/lobbyclient.h"
#include "cg1/unicode.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "assets/progressiondata.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/gameoptions.h"    // the game's modes
#include "game/racers.h"
#include "game/b3game.h"
#include "game/savegame.h"
#include "gamemodes/gamemode.h"

#define g_onlinePartnerCarId IN_OBJECT(g_eventRequest, 0x88, CgsID *)  // 0x00463B78
#define g_onlineCoOpCrash IN_OBJECT(g_game, 0x2de5c, CB3OnlineCoOpCrashLogic *)         // 0x004D4FFC
#define g_onlineCompCrash IN_OBJECT(g_game, 0x2ded0, CB3OnlineCompCrashLogic *)         // 0x004D5070
#define g_onlineTurnCrash IN_OBJECT(g_game, 0x2df44, CB3OnlineTurnBasedCrashLogic *)    // 0x004D50E4

// FUNCTION: 0x000b4b10 ?SubmitRanking@CB3OnlineUploadResultsPage@@QAEXXZ
// Collects the result of the finished game and the player's career into a record of named fields and submits it. Which
// fields it has depends on the game's mode: the two kinds of races have a track record, double impact has none, and
// team crush and party crash count for the crash event. "DCD", the damage of two with both cars and the partner's name, is sent
// for party crash and not for team crush, where two crash together: probably mixed up in the original.
void CB3OnlineUploadResultsPage::SubmitRanking()
{
    char name[12];
    char *results = (char *)g_onlineAlloc(0x428, 0);
    char *record = (char *)g_onlineAlloc(0x47e, 0);
    memset(results, 0, 0x428);
    results[0] = 0;
    TagFieldSetString(results, 0x428, "SKU", "BURNOUT3");
    // The points of this game: a race's own, or the damage of a crash event.
    if (g_onlineRaceType != CB3OnlineGameOptionsPage::MODE_RACE && g_onlineRaceType != CB3OnlineGameOptionsPage::MODE_ROAD_RAGE) {
        TagFieldSetNumber(results, 0x428, "POINTS", 0);
        int crash = 0;
        if (g_onlineRaceType == CB3OnlineGameOptionsPage::MODE_DOUBLE_IMPACT)
            crash = g_onlineCompCrash.m_totalScore;
        else if (g_onlineRaceType == CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH)
            crash = g_onlineCoOpCrash.m_totalScore;
        else if (g_onlineRaceType == CB3OnlineGameOptionsPage::MODE_PARTY_CRASH)
            crash = g_onlineTurnCrash.m_totalScore;
        TagFieldSetNumber(results, 0x428, "CRASHDAMAGE", crash);
    } else {
        TagFieldSetNumber(results, 0x428, "POINTS", Result().points);
        TagFieldSetNumber(results, 0x428, "CRASHDAMAGE", 0);
    }
    // The player's favourite car and the best runs of this game.
    CgsID favourite;
    if (g_calculatedData.m_favouriteCar == -1)
        favourite = 0;
    else if (g_calculatedData.m_favouriteCar < NUM_CARS)
        favourite = g_carIds[g_calculatedData.m_favouriteCar];
    else
        favourite = 0x5b55839b95eb4000ull;
    int idx = FindCarIndex(favourite);
    if (idx == -1)
        idx = 0;
    TagFieldSetNumber(results, 0x428, "FAVVEH", idx);
    TagFieldSetNumber(results, 0x428, "ONLINETAKEDOWNS", Result().takedowns);
    TagFieldSetNumber(results, 0x428, "ONCOMING", (int)Result().oncomingBest);
    idx = FindTrackIndex(g_tourTrack);
    if (idx == -1)
        idx = 0;
    TagFieldSetNumber(results, 0x428, "ONCOMINGTRACK", idx);
    TagFieldSetNumber(results, 0x428, "DRIFT", (int)Result().driftBest);
    idx = FindCarIndex(*(CgsID *)&g_onlineCarId);
    if (idx == -1)
        idx = 0;
    TagFieldSetNumber(results, 0x428, "DRIFTCAR", idx);
    // The career.
    TagFieldSetNumber(results, 0x428, "ONLINERACES", g_profile->onlineRaces);
    TagFieldSetNumber(results, 0x428, "ONLINECRASHES", g_profile->onlineCrashes);
    TagFieldSetNumber(results, 0x428, "RACEEVENTSCOM",
                      g_calculatedData.m_medalsByKind[MEDALKIND_US_RACE].byLevel[PROFILEMEDAL_GOLD] +
                      g_calculatedData.m_medalsByKind[MEDALKIND_EU_RACE].byLevel[PROFILEMEDAL_GOLD] +
                      g_calculatedData.m_medalsByKind[MEDALKIND_AS_RACE].byLevel[PROFILEMEDAL_GOLD]);
    TagFieldSetNumber(results, 0x428, "CRASHEVENTSCOM",
                      g_calculatedData.m_medalsByKind[MEDALKIND_US_CRASH].byLevel[PROFILEMEDAL_GOLD] +
                      g_calculatedData.m_medalsByKind[MEDALKIND_EU_CRASH].byLevel[PROFILEMEDAL_GOLD] +
                      g_calculatedData.m_medalsByKind[MEDALKIND_AS_CRASH].byLevel[PROFILEMEDAL_GOLD]);
    TagFieldSetNumber(results, 0x428, "GOLDS", g_calculatedData.m_numGold);
    TagFieldSetNumber(results, 0x428, "SIGTDCOM", g_calculatedData.m_numSignatures);
    TagFieldSetNumber(results, 0x428, "TROPHIES", g_calculatedData.m_numTargetsMet);
    TagFieldSetNumber(results, 0x428, "COMPLETEN", g_calculatedData.m_medals[MEDALROW_WORLD].total);
    TagFieldSetNumber(results, 0x428, "COMPLETED", 0xad);
    TagFieldSetNumber(results, 0x428, "MISC", 0);
    TagFieldSetNumber(results, 0x428, "DISC", 0);
    // The track or crash event of this game and the player's record on it.
    if (g_onlineRaceType == CB3OnlineGameOptionsPage::MODE_RACE || g_onlineRaceType == CB3OnlineGameOptionsPage::MODE_ROAD_RAGE) {
        TagFieldSetNumber(results, 0x428, "RTRACK", FindTrackIndex(g_tourTrack));
        // the best lap; must be read from its field at each use, without a local
        if (Result().bestLapTime != 3.40282347e+38f && Result().bestLapTime != 0.0f) {
            TagFieldSetNumber(results, 0x428, "RLAPTIME", (int)(Result().bestLapTime * 1000.0f));
            TagFieldSetNumber(results, 0x428, "RLAPVEH", FindCarIndex(*(CgsID *)&g_onlineCarId));
        }
        int takedowns;                  // the server's name says a distance, but the game sends the takedowns
        if ((takedowns = Result().takedowns) > 0) {
            TagFieldSetNumber(results, 0x428, "RSURVDIST", takedowns);
            TagFieldSetNumber(results, 0x428, "RSURVDISTVEH", FindCarIndex(*(CgsID *)&g_onlineCarId));
        }
        TagFieldSetNumber(results, 0x428, "RACEEXTRA", 0);
    } else if (g_onlineRaceType != CB3OnlineGameOptionsPage::MODE_DOUBLE_IMPACT) {
        TagFieldSetNumber(results, 0x428, "CTRACK", FindCrashEventIndex(g_tourEvent));
        if (g_onlineRaceType == CB3OnlineGameOptionsPage::MODE_TEAM_CRUSH) {
            TagFieldSetNumber(results, 0x428, "CD", Result().points);
            TagFieldSetNumber(results, 0x428, "CDVEH", FindCarIndex(*(CgsID *)&g_onlineCarId));
            TagFieldSetNumber(results, 0x428, "DCD", 0);
            TagFieldSetNumber(results, 0x428, "DCDP1VEH", 0);
            TagFieldSetNumber(results, 0x428, "DCDP2VEH", 0);
            TagFieldSetString(results, 0x428, "DCDP2NAME", "");
        } else if (g_onlineRaceType == CB3OnlineGameOptionsPage::MODE_PARTY_CRASH) {
            TagFieldSetNumber(results, 0x428, "CD", 0);
            TagFieldSetNumber(results, 0x428, "CDVEH", 0);
            TagFieldSetNumber(results, 0x428, "DCD", Result().points);
            TagFieldSetNumber(results, 0x428, "DCDP1VEH", FindCarIndex(*(CgsID *)&g_onlineCarId));
            TagFieldSetNumber(results, 0x428, "DCDP2VEH", FindCarIndex(g_onlinePartnerCarId));
            UnicodeToUtf8((const UTF16 *)g_raceState.racers[1]->progress.name, name, 9);
            TagFieldSetString(results, 0x428, "DCDP2NAME", name);
        }
        TagFieldSetNumber(results, 0x428, "CRASHEXTRA", 0);
    }
    g_netSession.m_lobby.SubmitRanking(record, results, 0x47e);
    g_onlineFree(results);
    if (record)
        g_onlineFree(record);
}
