// Menu-flow state C_vt_003AC110 (g_menuFlow+0x1E0) (config/tu_split.csv tu 128,
// 0x66C00-0x672C0, .CRT$XCU segment 121: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "gamemodes/modec.h"
#include "vehicle/netsnapshot.h"

// FUNCTION: 0x00066c00
// Shows the vehicle-name screen (g_screenMgr+0xC14) on enter; its result 2 is forwarded to the
// session mode (slot 6).
void C_vt_003AC110::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_ENTER:
        g_screenMgr.m_s0C14.Activate();
        break;

    case STATEMSG_NOTIFY:
        switch (b) {
        case 2: {
            CModeIface *mode = *(CModeIface **)((char *)g_session + 0x1B8);
            mode->Slot06();
            break;
        }
        }
        break;
    }
}

#ifdef B3_MVP   // MVP draft: no harness driver yet
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4D0.h"
#include "game/eventrequest.h"
#include "game/gameobj.h"
#include "game/savegame.h"
#include "cg1/cgsid.h"
#include "cg1/statemachine.h"

bool Func_1E5C0(SProfileRecord *record, int skip);     // 0x1E5C0 (profile_001.cpp)
extern char  g_eventDb4D1FE8_[];        // 0x004D1FE8 (pointer to the event database)
extern char  g_fe550886_[];             // 0x00550886 (bool: online / link play)
extern char  g_fe5501F4_[];             // 0x005501F4 (int)
extern char  g_fe44CFC0_[];             // 0x0044CFC0 (int: profile serial the list was built for)
extern char  g_sfx411BE4_[];            // 0x00411BE4 (int)
extern char  g_sfx411C15_[];            // 0x00411C15 (bool)
extern CViewSlot g_viewSlot4CFAD0_;     // 0x004CFAD0 (view slot 0)

#define ER_(T, off) (*(T *)((char *)&g_eventRequest + (off)))
#define SCR_(T, off) (*(T *)((char *)&g_screenMgr.m_s0CE0 + (off)))

// Event kind (g_eventRequest+0x3C) from the event-class id.
static int EventKindOf(CgsID id)
{
    if (id == 0x9616458830000000ui64) return 1;
    if (id == 0x5C378F7891000000ui64) return 2;
    if (id == 0x790796B24F000000ui64) return 5;
    if (id == 0xB8A15D9FD0000000ui64) return 3;
    if (id == 0xB959B894FE000000ui64) return 4;
    return 0;
}

// FUNCTION: 0x00066c40 ?OnMessage@C_vt_003AC13C@@UAEXHHHH@Z (NONMATCHING MVP draft from the disassembly (mvploop14b))
// The event-select state (g_menuFlow+0x1A8, screen g_screenMgr+0xCE0). ENTER: puts the profile name on view slot 0
// and shows the event list (its mode depends on the state it came from). No UPDATE arm. Results: 0 = an event was
// picked: find it in the event database (by the list's selected id), record it and its tracks in g_eventRequest
// (+0x118 entry, +0x12C track pointers, +0xE8/+0x140 the first track key) and go to state 0x9441407ECBC88C0F (or
// 0x94414036C5AD5E97 when g_fe550886); 2 = refresh the list; 3 = back (state 0xC0); 0x49 = remember the list
// position and go to state 0x94413FD6EF6E02D9.
void C_vt_003AC13C::OnMessage(int msg, int a, int b, int c)
{
    char *self = (char *)this;
    bool online = *(bool *)g_fe550886_;
    if (msg == STATEMSG_ENTER) {
        g_viewSlot4CFAD0_.SetName((const UTF16 *)g_profile->name);
        if (b == (int)((char *)&g_menuFlow + 0x120)) {
            g_screenMgr.m_s0CE0.Func_74940(ER_(int, 0xE0), online ? 2 : 4, 2);
            return;
        }
        int sel = ER_(int, 0xE0);
        if (b == (int)((char *)&g_menuFlow + 0x260) && !Func_1E5C0(g_profile, sel)) {
            g_screenMgr.m_s0CE0.Func_74940(sel, 1, 0);
        } else if (b == (int)((char *)&g_menuFlow + 0x138)) {
            if (*(int *)(self + 0x1C) != *(int *)g_fe44CFC0_) {
                sel = 0;
                *(int *)(self + 0x18) = 0;
                ER_(int, 0xE0) = 0;
            }
            g_screenMgr.m_s0CE0.Func_74940(sel, *(int *)(self + 0x18), 2);
        } else {
            g_screenMgr.m_s0CE0.Func_74940(sel, 0, 0);
        }
        return;
    }
    if (msg != STATEMSG_NOTIFY)
        return;
    switch (b) {
    case 2:
        g_screenMgr.m_s0CE0.Func_74940(*(int *)g_fe5501F4_, online ? 2 : 4, 2);
        return;
    case 3:
        g_menuFlow.SetState(kState_0C0, 0);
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
    case 0:
        break;
    default:
        return;
    }

    // result 0: the picked event
    ER_(int, 0xE0) = SCR_(int, 8);
    CgsID want = g_widgetMgr.m_w0070.SelectedId();
    char *db = *(char **)g_eventDb4D1FE8_;
    int n = *(int *)(db + 8);
    int i = 0, k = 0, j = 0;
    for (i = 0; i < n; i++) {
        char *sec = *(char **)(*(char **)(db + 4) + i * 8);
        int ngroups = *(int *)(*(char **)(db + 4) + i * 8 + 4);
        for (k = 0; k < ngroups; k++) {
            char *grp = sec + 0x10 + k * 0x18;
            int nitems = *(int *)(grp + 4);
            for (j = 0; j < nitems; j++) {
                char *rec = *(char **)(*(char **)grp + j * 0x40 + 0x34);
                if (*(CgsID *)(rec + 8) == want)
                    goto found;
            }
        }
    }
found:
    {
        char *sec = *(char **)(*(char **)(db + 4) + i * 8);
        char *ev = *(char **)(sec + 0x10 + k * 0x18) + j * 0x40;
        ER_(char *, 0x118) = ev;
        for (int t = 0; t < *(int *)(ev + 0x38); t++)
            ER_(char *, 0x12C + t * 4) = *(char **)(ev + 0x34) + t * 0x20;
        const CgsID *key = (const CgsID *)ER_(char *, 0x12C);
        ER_(CgsID, 0xE8) = key[0];
        ER_(CgsID, 0x140) = key[1];
        CgsID next = 0x9441407ECBC88C0Fui64;
        if (online) {
            ER_(int, 0x30) = 1;
            next = 0x94414036C5AD5E97ui64;
        } else {
            const CgsID *entry = (const CgsID *)FindEvent((const SEventKey *)key);
            CgsID id1 = entry[0], id2 = entry[1];
            if (id1 == 0) {
                ER_(int, 0x3C) = 9;
                ER_(int, 0x30) = 0;
            } else if (id2 == 0) {
                ER_(int, 0x30) = 0;
                *(int *)(ev + 8) = 1;
                *(CgsID *)ev = id1;
                ER_(int, 0x3C) = EventKindOf(id1);
            } else {
                char buf[0x20];
                CgsIDToString(id1, buf);
                CgsIDToString(id2, buf + 4);    // the game writes the second id 4 bytes in (its buffers overlap)
                CgsID id = CgsIDFromString(buf);
                *(int *)(ev + 8) = 2;
                *(CgsID *)ev = id;
                ER_(int, 0x3C) = EventKindOf(id1);
                ER_(CgsID, 0x80) = id;
                ER_(int, 0x30) = 0;
            }
        }
        ChangeState(&g_menuFlow, next, 0);
    }
}
#undef ER_
#undef SCR_
#endif // B3_MVP
