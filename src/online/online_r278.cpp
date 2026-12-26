// online_r278: the game's source file of row 278 of config/xcu/header_profiles.csv. Part of statkeys.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 278 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants278(float r) { return r * krPopupHeight + r * krPopupWidth; }
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "net/netsession_min.h"
#include "online/statkeys.h"
#include <string.h>
#include "cg1/lobbyclient.h"
#include "cg1/unicode.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "assets/vehicledb.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "game/savegame.h"

// 0xB4B10: submit the finished race's ranking record.
#define g_fe_463B78 IN_OBJECT(g_eventRequest, 0x88, CgsID *)  // 0x00463B78
extern const char g_lobbyRequestData[];     // 0x003830E0 ""

// FUNCTION: 0x000b4b10 ?Func_B4B10@C_vt_003ABE64@@QAEXXZ
// esc576: MATCH (3 -> 0, permuter --gen mix) once the best lap is read from its field at each use instead of a
// `float lap` local (the local held the RSURVDIST value out of EBX); the three-mode sums are written in address
// order (the harness data check caught the game's load order). One CRASHEXTRA call after the mode-2/mode-4
// if/else-if fixed the shared tail (33 -> 3).
// i6p: the three counts of each sum are the `byLevel[3]` of m_medalsByKind's rows (they were separate ints here). In some
// whole-program links the first sum is `add eax,ecx; add eax,edi` for the game's `add ecx,eax; add ecx,edi`: it comes
// with the size of the link, not with one object, and no source form changed it (ltcgfull_i5: score 11).
// k1: it follows the symbol pad (tools/padscan.py: 0 at 42 of 64 pads); 22 more forms, none better (a helper on the row pointer 32).
void C_vt_003ABE64::Func_B4B10()
{
    char name[12];
    char *results = (char *)g_onlineAlloc(0x428, 0);
    char *record = (char *)g_onlineAlloc(0x47e, 0);
    memset(results, 0, 0x428);
    results[0] = 0;
    TagFieldSetString(results, 0x428, "SKU", "BURNOUT3");
    if (g_fe_463B00 != 0 && g_fe_463B00 != 1) {
        TagFieldSetNumber(results, 0x428, "POINTS", 0);
        int crash = 0;
        if (g_fe_463B00 == 3)
            crash = *(int *)((char *)&g_game + 0x2df38);
        else if (g_fe_463B00 == 2)
            crash = *(int *)((char *)&g_game + 0x2dec4);
        else if (g_fe_463B00 == 4)
            crash = *(int *)((char *)&g_game + 0x2dfb4);
        TagFieldSetNumber(results, 0x428, "CRASHDAMAGE", crash);
    } else {
        TagFieldSetNumber(results, 0x428, "POINTS", *(int *)((char *)this + 0x50));
        TagFieldSetNumber(results, 0x428, "CRASHDAMAGE", 0);
    }
    CgsID fav;
    if (g_calculatedData.m_favouriteCar == -1)
        fav = 0;
    else if (g_calculatedData.m_favouriteCar < 0x43)
        fav = g_carIds[g_calculatedData.m_favouriteCar];
    else
        fav = 0x5b55839b95eb4000ull;
    int idx = FindCarIndex(fav);
    if (idx == -1)
        idx = 0;
    TagFieldSetNumber(results, 0x428, "FAVVEH", idx);
    TagFieldSetNumber(results, 0x428, "ONLINETAKEDOWNS", *(int *)((char *)this + 0x6c));
    TagFieldSetNumber(results, 0x428, "ONCOMING", (int)*(float *)((char *)this + 0x60));
    idx = FindTrackIndex(g_tourTrack);
    if (idx == -1)
        idx = 0;
    TagFieldSetNumber(results, 0x428, "ONCOMINGTRACK", idx);
    TagFieldSetNumber(results, 0x428, "DRIFT", (int)*(float *)((char *)this + 0x68));
    idx = FindCarIndex(*(CgsID *)&g_fe_463B70);
    if (idx == -1)
        idx = 0;
    TagFieldSetNumber(results, 0x428, "DRIFTCAR", idx);
    TagFieldSetNumber(results, 0x428, "ONLINERACES", *(int *)((char *)g_profile + 0x334));
    TagFieldSetNumber(results, 0x428, "ONLINECRASHES", *(int *)((char *)g_profile + 0x338));
    TagFieldSetNumber(results, 0x428, "RACEEVENTSCOM", g_calculatedData.m_medalsByKind[0].byLevel[3] + g_calculatedData.m_medalsByKind[2].byLevel[3] + g_calculatedData.m_medalsByKind[4].byLevel[3]);
    TagFieldSetNumber(results, 0x428, "CRASHEVENTSCOM",
                      g_calculatedData.m_medalsByKind[1].byLevel[3] + g_calculatedData.m_medalsByKind[3].byLevel[3] + g_calculatedData.m_medalsByKind[5].byLevel[3]);
    TagFieldSetNumber(results, 0x428, "GOLDS", g_calculatedData.m_numGold);
    TagFieldSetNumber(results, 0x428, "SIGTDCOM", g_calculatedData.m_numSignatures);
    TagFieldSetNumber(results, 0x428, "TROPHIES", g_calculatedData.m_numTargetsMet);
    TagFieldSetNumber(results, 0x428, "COMPLETEN", g_calculatedData.m_medals[3].total);
    TagFieldSetNumber(results, 0x428, "COMPLETED", 0xad);
    TagFieldSetNumber(results, 0x428, "MISC", 0);
    TagFieldSetNumber(results, 0x428, "DISC", 0);
    if (g_fe_463B00 == 0 || g_fe_463B00 == 1) {
        TagFieldSetNumber(results, 0x428, "RTRACK", FindTrackIndex(g_tourTrack));
        // esc576: the best lap read from the field at each use (a `lap` local kept the RSURVDIST value out of EBX)
        if (*(float *)((char *)this + 0x40) != 3.40282347e+38f && *(float *)((char *)this + 0x40) != 0.0f) {
            TagFieldSetNumber(results, 0x428, "RLAPTIME", (int)(*(float *)((char *)this + 0x40) * 1000.0f));
            TagFieldSetNumber(results, 0x428, "RLAPVEH", FindCarIndex(*(CgsID *)&g_fe_463B70));
        }
        int dist;
        if ((dist = *(int *)((char *)this + 0x6c)) > 0) {
            TagFieldSetNumber(results, 0x428, "RSURVDIST", dist);
            TagFieldSetNumber(results, 0x428, "RSURVDISTVEH", FindCarIndex(*(CgsID *)&g_fe_463B70));
        }
        TagFieldSetNumber(results, 0x428, "RACEEXTRA", 0);
    } else if (g_fe_463B00 != 3) {
        TagFieldSetNumber(results, 0x428, "CTRACK", FindVehicleIndex(g_tourEvent));
        if (g_fe_463B00 == 2) {
            TagFieldSetNumber(results, 0x428, "CD", *(int *)((char *)this + 0x50));
            TagFieldSetNumber(results, 0x428, "CDVEH", FindCarIndex(*(CgsID *)&g_fe_463B70));
            TagFieldSetNumber(results, 0x428, "DCD", 0);
            TagFieldSetNumber(results, 0x428, "DCDP1VEH", 0);
            TagFieldSetNumber(results, 0x428, "DCDP2VEH", 0);
            TagFieldSetString(results, 0x428, "DCDP2NAME", g_lobbyRequestData);
        } else if (g_fe_463B00 == 4) {
            TagFieldSetNumber(results, 0x428, "CD", 0);
            TagFieldSetNumber(results, 0x428, "CDVEH", 0);
            TagFieldSetNumber(results, 0x428, "DCD", *(int *)((char *)this + 0x50));
            TagFieldSetNumber(results, 0x428, "DCDP1VEH", FindCarIndex(*(CgsID *)&g_fe_463B70));
            TagFieldSetNumber(results, 0x428, "DCDP2VEH", FindCarIndex(g_fe_463B78));
            UnicodeToUtf8((const UTF16 *)((char *)g_raceState.racers[1] + 0x1984), name, 9);
            TagFieldSetString(results, 0x428, "DCDP2NAME", name);
        }
        TagFieldSetNumber(results, 0x428, "CRASHEXTRA", 0);
    }
    g_netSession.m_lobby.SubmitRanking(record, results, 0x47e);
    g_onlineFree(results);
    if (record)
        g_onlineFree(record);
}
