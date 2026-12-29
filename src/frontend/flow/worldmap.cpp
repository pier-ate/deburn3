// The menu flow's world tour map state (CB3CrashNavState, g_menuFlow+0x1A8): opens the map screen and turns the event picked
// there into the event request.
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
#include "core/consts/highlightfade.h"

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants135(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/flow.h"
#include "gamemodes/onlinemodeglobals.h"
#include "vehicle/snapshotbuffer.h"
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/satnav.h"
#include "game/eventrequest.h"
#include "game/gameobj.h"
#include "game/savegame.h"
#include "cg1/cgsid.h"
#include "cg1/statemachine.h"
#include "assets/progressiondata.h"
#include "assets/idlist.h"              // VCLASS_
#include "track/series.h"

bool OtherRegionHasNewEvent(SProfileRecord *record, int skip);     // 0x1E5C0 (profile.cpp)
extern int   g_profileResets;           // 0x0044CFC0 (game/gameobj.cpp) counts the calls of ResetProfile: a profile is loaded or made, save slots are emptied
// ONLY-MATCHING: CSoundMgr's m_musicMode and m_songChosen by their places: with audio/soundmgr.h included, two loads of
// 0x66C40 change places.
#define g_menuMusicMode IN_OBJECT(g_soundMgr, 0x68D4, int *)      // 0x00411BE4
#define g_menuSongChosen IN_OBJECT(g_soundMgr, 0x6905, bool *)    // 0x00411C15
#define g_viewSlot0 IN_OBJECT(g_game, 0x28930, CViewSlot *)  // 0x004CFAD0 (view slot 0)

// The car class (g_eventRequest.m_carClasses) from the class' id, which is its name: "MSCL", "CUPE", "HSPC", "SPRT", "SUPR"
// (cg1/cgsid.h).
static __forceinline int CarClassOf(CgsID id)
{
    switch (id) {
    case 0x9616458830000000ui64: return VCLASS_MSCL;
    case 0x5C378F7891000000ui64: return VCLASS_CUPE;
    case 0x790796B24F000000ui64: return VCLASS_HSPC;
    case 0xB8A15D9FD0000000ui64: return VCLASS_SPRT;
    case 0xB959B894FE000000ui64: return VCLASS_SUPR;
    }
    return VCLASS_COMP;
}

// CStateMachine::FindState (0x1B4260), written out; only the arm for crash junctions below must use this one.
static __forceinline CState *FindStateInline(CStateMachine *sm, CgsID id)
{
    for (const CStateEntry *e = sm->m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(sm) + e->m_offset);
    }
    return 0;
}

// ChangeState (cg1/statemachine.h) after the search.
static __forceinline void EnterState(CStateMachine *sm, CState *next, int arg)
{
    if (sm->m_current != next) {
        sm->OnLeave(next, arg);
        CState *prev = sm->m_current;
        sm->m_current = next;
        if (sm->m_clock) {
            sm->m_enterTime = sm->m_clock->m_time;
            if (next)
                next->m_enterTime = sm->m_clock->m_time;
        }
        sm->OnEnter(prev, arg);
    }
}

// FUNCTION: 0x00066c40 ?OnMessage@CB3CrashNavState@@UAEXHHHH@Z
// The World Tour's choice of an event (g_menuFlow+0x1A8, screen g_screenMgr+0xCE0). Entering puts the profile's name on view
// slot 0 and shows the map; its page depends on the state the player came from. A picked event goes with its tracks into
// g_eventRequest, and then on to the car selection, or from a crash junction straight to the videos before the event.
// Each arm must have its own whole state change, and the flags and pointers must be read again at each use.
void CB3CrashNavState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_2:        // the map page gives no such result (screens/worldmap.cpp)
            g_screenMgr.m_crashNav.Prepare(g_widgetMgr.m_satNav.m_region,
                                           g_widgetMgr.m_satNav.m_isCrashJunction ? CB3CrashNavPage::PAGE_JUNCTION
                                                                                 : CB3CrashNavPage::PAGE_TRACK,
                                           CB3SatNavComponent::START_KEEP_LOCATION);
            return;
        case CFrontEndShared::RESULT_DONE_0: {
            // An event was picked: look for it in the event database, by the list's selected id.
            g_eventRequest.m_region = g_screenMgr.m_crashNav.m_region;
            CgsID want = g_widgetMgr.m_satNav.SelectedId();
            // ONLY-MATCHING: the search reads CB3ProgressionDataStruct (sets, groups, challenges[].stages->event) and the found entry by offsets, and
            // the stage's two ids through one pointer; with the members, two loads of the outer loop change places.
            char *db = (char *)g_progressionData;
            int i, k, j;                        // k, j unset when the list is empty (the game reads i's slot)
            // The bounds of the two outer loops must stand in their conditions, without a local.
            for (i = 0; i < *(int *)(db + 8); i++) {
                for (k = 0; k < *(int *)(*(char **)(db + 4) + i * 8 + 4); k++) {
                    char *grp = *(char **)(*(char **)(db + 4) + i * 8) + 0x10 + k * 0x18;
                    int nitems = *(int *)(grp + 4);
                    for (j = 0; j < nitems; j++) {
                        char *stage = *(char **)(*(char **)grp + j * 0x40 + 0x34);
                        if (*(CgsID *)(stage + 8) == want)
                            goto found;
                    }
                }
            }
        found:
            // The request gets the event with all its races.
            db = (char *)g_progressionData;
            g_eventRequest.m_series = (CChallengeInfo *)(*(char **)(*(char **)(*(char **)(db + 4) + i * 8) + 0x10 + k * 0x18) + j * 0x40);
            for (int t = 0; t < g_eventRequest.m_series->numStages; t++)
                // m_stages[t] = &m_series->stages[t]
                *(char **)((char *)&g_eventRequest + 0x12C + t * 4) = *(char **)((char *)g_eventRequest.m_series + 0x34) + t * 0x20;
            const CChallengeStage *first = g_eventRequest.m_stages[0];
            const CgsID *key = &first->track;       // the stage's track, then its event
            g_eventRequest.m_track = key[0];
            g_eventRequest.m_firstEvent = key[1];
            if (!g_widgetMgr.m_satNav.m_isCrashJunction) {
                // Which cars may take part: the event names no class (any car), a class, or a class and a car's number.
                const CgsID *entry = (const CgsID *)FindEvent((const SEventKey *)first);
                CgsID classId = entry[0], carId = entry[1];
                if (classId == 0) {
                    g_eventRequest.m_carClasses[0] = VCLASS_NONE;
                    g_eventRequest.m_slot = 0;
                    ChangeState(&g_menuFlow, kMenuStateCarSelect, 0);
                    return;
                } else if (carId == 0) {
                    g_eventRequest.m_slot = 0;
                    g_eventRequest.m_series->type = 1;
                    g_eventRequest.m_series->id = classId;
                    g_eventRequest.m_carClasses[0] = CarClassOf(classId);
                    ChangeState(&g_menuFlow, kMenuStateCarSelect, 0);
                    return;
                } else {
                    char buf[20];                   // must have 20 bytes
                    CgsIDToString(classId, buf);
                    CgsIDToString(carId, buf + 4);  // over the first name from its fifth character on
                    CgsID id = CgsIDFromString(buf);
                    g_eventRequest.m_series->type = 2;
                    g_eventRequest.m_series->id = id;
                    g_eventRequest.m_carClasses[0] = CarClassOf(classId);
                    *(CgsID *)&g_eventRequest.m_cars[0] = id;
                    g_eventRequest.m_slot = 0;
                    ChangeState(&g_menuFlow, kMenuStateCarSelect, 0);
                    return;
                }
            } else {
                g_eventRequest.m_slot = 1;
                EnterState(&g_menuFlow, FindStateInline(&g_menuFlow, kMenuStatePreEventVideos), 0);
                return;
            }
        }
        case CFrontEndShared::RESULT_BACK:
            g_menuFlow.SetState(kMenuStateMainMenu, 0);
            return;
        case CFrontEndShared::RESULT_DRIVER_DETAILS:
            // Remembers the page for the way back.
            m_page = g_screenMgr.m_crashNav.m_page;
            g_eventRequest.m_region = g_screenMgr.m_crashNav.m_region;
            // The counter takes the member's value, not the other way round. Nothing writes the member, so both are 0 now and
            // differ on the way back if ResetProfile ran meanwhile: a profile was loaded or made, or saved from the PROFILE menu.
            g_profileResets = m_profileResets;
            if (g_menuMusicMode) {
                g_menuSongChosen = false;
                g_menuMusicMode = 0;
            }
            g_menuFlow.SetState(kMenuStateMyBurnout, CB3MyBurnoutState::FROM_WORLD_TOUR);
            return;
        }
        return;
    case STATEMSG_ENTER: {
        SProfileRecord *profile = g_profile;
        g_viewSlot0.SetName((const UTF16 *)profile->name);
        if (b == (int)&g_menuFlow.m_carSelect) {
            // Back from the choice of a car: the list of events that was open.
            int page;
            if (g_widgetMgr.m_satNav.m_isCrashJunction)
                page = CB3CrashNavPage::PAGE_JUNCTION;
            else
                page = CB3CrashNavPage::PAGE_TRACK;
            g_screenMgr.m_crashNav.Prepare(g_eventRequest.m_region, page, CB3SatNavComponent::START_KEEP_LOCATION);
            return;
        }
        int region = g_eventRequest.m_region;
        if (b == (int)&g_menuFlow.m_awardPresentation && !OtherRegionHasNewEvent(profile, region)) {
            // After an event: the map of its region, unless another region has something new.
            g_screenMgr.m_crashNav.Prepare(region, CB3CrashNavPage::PAGE_REGION_MAP, CB3SatNavComponent::START_NEW);
        } else if (b == (int)&g_menuFlow.m_myBurnout) {
            // Back from the driver details: the page that was open, or the globe if a profile was loaded, made or saved there.
            if (m_profileResets != g_profileResets) {
                region = 0;
                m_page = CB3CrashNavPage::PAGE_GLOBE;
                g_eventRequest.m_region = 0;
            }
            g_screenMgr.m_crashNav.Prepare(region, m_page, CB3SatNavComponent::START_KEEP_LOCATION);
        } else {
            g_screenMgr.m_crashNav.Prepare(region, CB3CrashNavPage::PAGE_GLOBE, CB3SatNavComponent::START_NEW);
        }
        return;
    }
    }
}
