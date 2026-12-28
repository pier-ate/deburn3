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
#include "gamemodes/modec.h"
#include "vehicle/netsnapshot.h"
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/satnav.h"
#include "game/eventrequest.h"
#include "game/gameobj.h"
#include "game/savegame.h"
#include "cg1/cgsid.h"
#include "cg1/statemachine.h"
#include "assets/vehicledb.h"
#include "track/series.h"

bool OtherRegionHasNewEvent(SProfileRecord *record, int skip);     // 0x1E5C0 (profile.cpp)
extern int   g_profileResets;           // 0x0044CFC0 (game/gameobj.cpp) the profile serial the list was built for
// ONLY-MATCHING: CSoundMgr's m_musicMode and m_songChosen by their places: with audio/soundmgr.h included, two loads of
// 0x66C40 change places.
#define g_menuMusicMode IN_OBJECT(g_soundMgr, 0x68D4, int *)      // 0x00411BE4
#define g_menuSongChosen IN_OBJECT(g_soundMgr, 0x6905, bool *)    // 0x00411C15
#define g_viewSlot0 IN_OBJECT(g_game, 0x28930, CViewSlot *)  // 0x004CFAD0 (view slot 0)

// The car class (g_eventRequest.m_carClasses) from the class' id.
static __forceinline int EventKindOf(CgsID id)
{
    switch (id) {
    case 0x9616458830000000ui64: return 1;
    case 0x5C378F7891000000ui64: return 2;
    case 0x790796B24F000000ui64: return 5;
    case 0xB8A15D9FD0000000ui64: return 3;
    case 0xB959B894FE000000ui64: return 4;
    }
    return 0;
}

// CStateMachine::FindState (0x1B4260), written out; only the online arm below must use this one.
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
// The event-select state (g_menuFlow+0x1A8, screen g_screenMgr+0xCE0). ENTER: puts the profile name on view slot 0
// and shows the map (its page depends on the state it came from). No UPDATE arm. Results: 0 = an event was
// picked: find it in the event database (by the list's selected id), record it and its tracks in g_eventRequest
// and go to the car selection (a crash junction: straight to the videos before the event); 2 = show the map again;
// 3 = back to the main menu; 0x49 = remember the page and go to the driver details.
// Each arm must have its own whole state change, and the flags and pointers must be read again at each use.
void CB3CrashNavState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (b) {
        case 2:
            g_screenMgr.m_crashNav.Prepare(g_widgetMgr.m_satNav.m_region, g_widgetMgr.m_satNav.m_isCrashJunction ? 2 : 4, 2);
            return;
        case 0: {
            // result 0: the picked event
            g_eventRequest.m_region = g_screenMgr.m_crashNav.m_region;
            CgsID want = g_widgetMgr.m_satNav.SelectedId();
            // ONLY-MATCHING: the search reads CB3ProgressionDataStruct (sets, groups, challenges[].stages->id) and the found entry by offsets, and
            // the stage's two ids through one pointer; with the members, two loads of the outer loop change places.
            char *db = (char *)g_progressionData;
            int i, k, j;                        // k, j unset when the list is empty (the game reads i's slot)
            // The bounds of the two outer loops must stand in their conditions, without a local.
            for (i = 0; i < *(int *)(db + 8); i++) {
                for (k = 0; k < *(int *)(*(char **)(db + 4) + i * 8 + 4); k++) {
                    char *grp = *(char **)(*(char **)(db + 4) + i * 8) + 0x10 + k * 0x18;
                    int nitems = *(int *)(grp + 4);
                    for (j = 0; j < nitems; j++) {
                        char *rec = *(char **)(*(char **)grp + j * 0x40 + 0x34);
                        if (*(CgsID *)(rec + 8) == want)
                            goto found;
                    }
                }
            }
        found:
            db = (char *)g_progressionData;
            g_eventRequest.m_series = (CSeriesInfo *)(*(char **)(*(char **)(*(char **)(db + 4) + i * 8) + 0x10 + k * 0x18) + j * 0x40);
            for (int t = 0; t < g_eventRequest.m_series->numStages; t++)
                // m_stages[t] = &m_series->stages[t]
                *(char **)((char *)&g_eventRequest + 0x12C + t * 4) = *(char **)((char *)g_eventRequest.m_series + 0x34) + t * 0x20;
            const CSeriesStage *first = g_eventRequest.m_stages[0];
            const CgsID *key = &first->track;       // the stage's track, then its event
            g_eventRequest.m_track = key[0];
            g_eventRequest.m_firstEvent = key[1];
            if (!g_widgetMgr.m_satNav.m_isCrashJunction) {
                const CgsID *entry = (const CgsID *)FindEvent((const SEventKey *)first);
                CgsID id1 = entry[0], id2 = entry[1];
                if (id1 == 0) {
                    g_eventRequest.m_carClasses[0] = 9;
                    g_eventRequest.m_slot = 0;
                    ChangeState(&g_menuFlow, kMenuStateCarSelect, 0);
                    return;
                } else if (id2 == 0) {
                    g_eventRequest.m_slot = 0;
                    g_eventRequest.m_series->type = 1;
                    g_eventRequest.m_series->id = id1;
                    g_eventRequest.m_carClasses[0] = EventKindOf(id1);
                    ChangeState(&g_menuFlow, kMenuStateCarSelect, 0);
                    return;
                } else {
                    char buf[20];                   // must have 20 bytes
                    CgsIDToString(id1, buf);
                    CgsIDToString(id2, buf + 4);    // over the first name from its fifth character on
                    CgsID id = CgsIDFromString(buf);
                    g_eventRequest.m_series->type = 2;
                    g_eventRequest.m_series->id = id;
                    g_eventRequest.m_carClasses[0] = EventKindOf(id1);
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
        case 3:
            g_menuFlow.SetState(kMenuStateMainMenu, 0);
            return;
        case 0x49:
            m_page = g_screenMgr.m_crashNav.m_page;
            g_eventRequest.m_region = g_screenMgr.m_crashNav.m_region;
            g_profileResets = m_profileResets;
            if (g_menuMusicMode) {
                g_menuSongChosen = false;
                g_menuMusicMode = 0;
            }
            g_menuFlow.SetState(kMenuStateMyBurnout, 1);
            return;
        }
        return;
    case STATEMSG_ENTER: {
        SProfileRecord *profile = g_profile;
        g_viewSlot0.SetName((const UTF16 *)profile->name);
        if (b == (int)&g_menuFlow.m_carSelect) {
            int mode;
            if (g_widgetMgr.m_satNav.m_isCrashJunction)
                mode = 2;
            else
                mode = 4;
            g_screenMgr.m_crashNav.Prepare(g_eventRequest.m_region, mode, 2);
            return;
        }
        int sel = g_eventRequest.m_region;
        if (b == (int)&g_menuFlow.m_awardPresentation && !OtherRegionHasNewEvent(profile, sel)) {
            g_screenMgr.m_crashNav.Prepare(sel, 1, 0);
        } else if (b == (int)&g_menuFlow.m_myBurnout) {
            if (m_profileResets != g_profileResets) {
                sel = 0;
                m_page = 0;
                g_eventRequest.m_region = 0;
            }
            g_screenMgr.m_crashNav.Prepare(sel, m_page, 2);
        } else {
            g_screenMgr.m_crashNav.Prepare(sel, 0, 0);
        }
        return;
    }
    }
}
