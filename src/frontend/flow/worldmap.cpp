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

bool OtherRegionHasNewEvent(SProfileRecord *record, int skip);     // 0x1E5C0 (profile.cpp)
// Places in the big objects.
extern int   g_profileResets;           // 0x0044CFC0 (game/gameobj.cpp)
#define g_eventDb4D1FE8_ ((char *)&g_game + 0x2AE48)        // 0x004D1FE8 (pointer to the event database)
#define g_fe550886_      ((char *)&g_widgetMgr + 0x956)     // 0x00550886 (bool: online / link play)
#define g_fe5501F4_      ((char *)&g_widgetMgr + 0x2C4)     // 0x005501F4 (int)
#define g_fe44CFC0_      (&g_profileResets)                 // the profile serial the list was built for
#define g_sfx411BE4_     ((char *)&g_soundMgr + 0x68D4)     // 0x00411BE4 (int)
#define g_sfx411C15_     ((char *)&g_soundMgr + 0x6905)     // 0x00411C15 (bool)
#define g_viewSlot4CFAD0_ IN_OBJECT(g_game, 0x28930, CViewSlot *)  // 0x004CFAD0 (view slot 0)

#define ER_(T, off) (*(T *)((char *)&g_eventRequest + (off)))
#define SCR_(T, off) (*(T *)((char *)&g_screenMgr.m_crashNav + (off)))

// Event kind (g_eventRequest+0x3C) from the event-class id.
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
// and shows the event list (its mode depends on the state it came from). No UPDATE arm. Results: 0 = an event was
// picked: find it in the event database (by the list's selected id), record it and its tracks in g_eventRequest
// (+0x118 entry, +0x12C track pointers, +0xE8/+0x140 the first track key) and go to state 0x9441407ECBC88C0F (or
// 0x94414036C5AD5E97 when g_fe550886); 2 = refresh the list; 3 = back (state 0xC0); 0x49 = remember the list
// position and go to state 0x94413FD6EF6E02D9.
// Each arm must have its own whole state change, and the flags and pointers must be read again at each use.
void CB3CrashNavState::OnMessage(int msg, int a, int b, int c)
{
    char *self = (char *)this;
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (b) {
        case 2:
            g_screenMgr.m_crashNav.Prepare(*(int *)g_fe5501F4_, *(bool *)g_fe550886_ ? 2 : 4, 2);
            return;
        case 0: {
            // result 0: the picked event
            ER_(int, 0xE0) = SCR_(int, 8);
            CgsID want = g_widgetMgr.m_satNav.SelectedId();
            char *db = *(char **)g_eventDb4D1FE8_;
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
            db = *(char **)g_eventDb4D1FE8_;
            ER_(char *, 0x118) = *(char **)(*(char **)(*(char **)(db + 4) + i * 8) + 0x10 + k * 0x18) + j * 0x40;
            for (int t = 0; t < *(int *)(ER_(char *, 0x118) + 0x38); t++)
                ER_(char *, 0x12C + t * 4) = *(char **)(ER_(char *, 0x118) + 0x34) + t * 0x20;
            const CgsID *key = (const CgsID *)ER_(char *, 0x12C);
            ER_(CgsID, 0xE8) = key[0];
            ER_(CgsID, 0x140) = key[1];
            if (!*(bool *)g_fe550886_) {
                const CgsID *entry = (const CgsID *)FindEvent((const SEventKey *)key);
                CgsID id1 = entry[0], id2 = entry[1];
                if (id1 == 0) {
                    ER_(int, 0x3C) = 9;
                    ER_(int, 0x30) = 0;
                    ChangeState(&g_menuFlow, 0x9441407ECBC88C0Fui64, 0);
                    return;
                } else if (id2 == 0) {
                    ER_(int, 0x30) = 0;
                    *(int *)(ER_(char *, 0x118) + 8) = 1;
                    *(CgsID *)ER_(char *, 0x118) = id1;
                    ER_(int, 0x3C) = EventKindOf(id1);
                    ChangeState(&g_menuFlow, 0x9441407ECBC88C0Fui64, 0);
                    return;
                } else {
                    char buf[20];                   // must have 20 bytes
                    CgsIDToString(id1, buf);
                    CgsIDToString(id2, buf + 4);    // over the first name from its fifth character on
                    CgsID id = CgsIDFromString(buf);
                    *(int *)(ER_(char *, 0x118) + 8) = 2;
                    *(CgsID *)ER_(char *, 0x118) = id;
                    ER_(int, 0x3C) = EventKindOf(id1);
                    ER_(CgsID, 0x80) = id;
                    ER_(int, 0x30) = 0;
                    ChangeState(&g_menuFlow, 0x9441407ECBC88C0Fui64, 0);
                    return;
                }
            } else {
                ER_(int, 0x30) = 1;
                EnterState(&g_menuFlow, FindStateInline(&g_menuFlow, 0x94414036C5AD5E97ui64), 0);
                return;
            }
        }
        case 3:
            g_menuFlow.SetState(kMenuStateMainMenu, 0);
            return;
        case 0x49:
            *(int *)(self + 0x18) = SCR_(int, 4);
            ER_(int, 0xE0) = SCR_(int, 8);
            *(int *)g_fe44CFC0_ = *(int *)(self + 0x1C);
            if (*(int *)g_sfx411BE4_) {
                *(bool *)g_sfx411C15_ = false;
                *(int *)g_sfx411BE4_ = 0;
            }
            g_menuFlow.SetState(0x94413FD6EF6E02D9ui64, 1);
            return;
        }
        return;
    case STATEMSG_ENTER: {
        SProfileRecord *profile = g_profile;
        g_viewSlot4CFAD0_.SetName((const UTF16 *)profile->name);
        if (b == (int)((char *)&g_menuFlow + 0x120)) {
            int mode;
            if (*(bool *)g_fe550886_)
                mode = 2;
            else
                mode = 4;
            g_screenMgr.m_crashNav.Prepare(ER_(int, 0xE0), mode, 2);
            return;
        }
        int sel = ER_(int, 0xE0);
        if (b == (int)((char *)&g_menuFlow + 0x260) && !OtherRegionHasNewEvent(profile, sel)) {
            g_screenMgr.m_crashNav.Prepare(sel, 1, 0);
        } else if (b == (int)((char *)&g_menuFlow + 0x138)) {
            if (*(int *)(self + 0x1C) != *(int *)g_fe44CFC0_) {
                sel = 0;
                *(int *)(self + 0x18) = 0;
                ER_(int, 0xE0) = 0;
            }
            g_screenMgr.m_crashNav.Prepare(sel, *(int *)(self + 0x18), 2);
        } else {
            g_screenMgr.m_crashNav.Prepare(sel, 0, 0);
        }
        return;
    }
    }
}
#undef ER_
#undef SCR_
