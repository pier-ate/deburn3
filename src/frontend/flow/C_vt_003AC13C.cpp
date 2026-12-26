// C_vt_003AC13C: the game's source file of row 135 of config/xcu/header_profiles.csv. Part of flow_004.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 135 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants135(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/flow.h"
#include "gamemodes/modec.h"
#include "vehicle/netsnapshot.h"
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
// q17x: places in the big objects (they were objects of their own, which nothing else wrote or read).
extern int   g_profileResets;           // 0x0044CFC0 (game/gameobj.cpp)
#define g_eventDb4D1FE8_ ((char *)&g_game + 0x2AE48)        // 0x004D1FE8 (pointer to the event database)
#define g_fe550886_      ((char *)&g_widgetMgr + 0x956)     // 0x00550886 (bool: online / link play)
#define g_fe5501F4_      ((char *)&g_widgetMgr + 0x2C4)     // 0x005501F4 (int)
#define g_fe44CFC0_      (&g_profileResets)                 // the profile serial the list was built for
#define g_sfx411BE4_     ((char *)&g_soundMgr + 0x68D4)     // 0x00411BE4 (int)
#define g_sfx411C15_     ((char *)&g_soundMgr + 0x6905)     // 0x00411C15 (bool)
#define g_viewSlot4CFAD0_ IN_OBJECT(g_game, 0x28930, CViewSlot *)  // 0x004CFAD0 (view slot 0)

#define ER_(T, off) (*(T *)((char *)&g_eventRequest + (off)))
#define SCR_(T, off) (*(T *)((char *)&g_screenMgr.m_s0CE0 + (off)))

// Event kind (g_eventRequest+0x3C) from the event-class id. esc480: a 64-bit switch (the game's binary
// compare tree at 0x66E38 / 0x66F3B, expanded in both callers).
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

// CStateMachine::FindState (0x1B4260) expanded: the online arm of 0x66C40 has the search inline (0x67087).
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

// FUNCTION: 0x00066c40 ?OnMessage@C_vt_003AC13C@@UAEXHHHH@Z
// h10c 34 -> 0: storage for the harness globals (34 -> 20), the state change written whole in every arm (VC merges the
// tails: 20 -> 10), the ENTER mode set by if / else instead of a conditional expression (10 -> 0).
// Older history (esc606 53 -> 34: the Func_1E3D0 stand-in in
// flow_004.callees.cpp now has the game's convention (flag=EAX, record=EBX, region on the stack), so Func_1E5C0 takes
// record in EAX copied to EBX (R3f) and ENTER's profile/sel land in EBX/EDI as in the game; left: 12 scratch-register
// rows (EAX/ECX/EDX picks after CgsIDToString and in the ENTER arms' Func_74940 set-ups; permuter 700 s: none);
// w30b (read only, 34): all 12 rows are EAX/ECX/EDX picks and in two of the three groups ours is shifted one register
// against the game (game ECX,EDX where ours EAX,ECX after the second CgsIDToString; game ecx=global/eax=sete where ours
// edx/ecx in the ENTER arm's Func_74940 set-up: ours never uses EAX there although nothing of ours lives in it);
// f5d (read only, 34): the three sites are not one rotation (id2's halves game ECX,EDX / ours EAX,ECX; the online
// arm's sel + mode game ECX,EAX / ours EDX,ECX; the +0x1C compare and +0x18 reload game EDX,EAX / ours EAX,ECX);
// f42a (read only, 34): fullscore's FULL-BETTER 20 is the same 12 rows scored by the whole-program scorer
// (dllcmp --game --mask on build/ltcgfull_f41 lists the identical register rows): not a harness-context gap.
// older: draft from the disassembly (mvploop14b); harness-visible since p563; esc480: arms in jump-table order (NOTIFY first, ENTER last; table 0x67254: 2, 0, 3, 0x49), the online flag re-read per use, g_eventRequest+0x118 re-read in the track loop, EventKindOf a 64-bit switch, FindState called in the id1==0 / id2==0 arms and inline in the online arm with ONE shared EnterState tail, while the both-ids arm has its own full ChangeState (the game's duplicate tail with `mov ecx,ebx`, 0x67026), callee stand-ins with the game's conventions (harness/frontend/flow/flow_004.callees.cpp): 1232 -> 53; left: ENTER has profile/sel in EDI/EBX vs the game's EBX/EDI (the Func_1E5C0 stand-in takes record in EBX, the game's in EAX copied to EBX: R3f, needs a Func_1E3D0 stand-in with record=EBX), the ER_(0x3C)=2 store reuses the 2 of `+8 = 2`, CgsIDToString arg regs; best score 53)
// The event-select state (g_menuFlow+0x1A8, screen g_screenMgr+0xCE0). ENTER: puts the profile name on view slot 0
// and shows the event list (its mode depends on the state it came from). No UPDATE arm. Results: 0 = an event was
// picked: find it in the event database (by the list's selected id), record it and its tracks in g_eventRequest
// (+0x118 entry, +0x12C track pointers, +0xE8/+0x140 the first track key) and go to state 0x9441407ECBC88C0F (or
// 0x94414036C5AD5E97 when g_fe550886); 2 = refresh the list; 3 = back (state 0xC0); 0x49 = remember the list
// position and go to state 0x94413FD6EF6E02D9.
void C_vt_003AC13C::OnMessage(int msg, int a, int b, int c)
{
    char *self = (char *)this;
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (b) {
        case 2:
            g_screenMgr.m_s0CE0.Func_74940(*(int *)g_fe5501F4_, *(bool *)g_fe550886_ ? 2 : 4, 2);
            return;
        case 0: {
            // result 0: the picked event
            ER_(int, 0xE0) = SCR_(int, 8);
            CgsID want = g_widgetMgr.m_w0070.SelectedId();
            char *db = *(char **)g_eventDb4D1FE8_;
            int i, k, j;                        // k, j unset when the list is empty (the game reads i's slot)
            // k2x: the bound in the condition here too. As a named local it is numbered beside i, and the two reloads at the
            // latch then follow the symbols in front of the file (tools/padscan.py: right at 41 of 64 pads, now at 58)
            for (i = 0; i < *(int *)(db + 8); i++) {
                // matching (i3s): the bound in the condition, no local: the outer latch's two reloads then keep the
                // game's order in the whole-program link too (`mov edi,[esp+0x14]; mov edx,[esp+0x38]` 0x66D38)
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
                    char buf[20];                   // the game's frame is 0x24 (buf at esp+0x20)
                    CgsIDToString(id1, buf);
                    CgsIDToString(id2, buf + 4);    // the game writes the second id 4 bytes in (its buffers overlap)
                    CgsID id = CgsIDFromString(buf);
                    *(int *)(ER_(char *, 0x118) + 8) = 2;
                    *(CgsID *)ER_(char *, 0x118) = id;
                    ER_(int, 0x3C) = EventKindOf(id1);
                    ER_(CgsID, 0x80) = id;
                    ER_(int, 0x30) = 0;
                    ChangeState(&g_menuFlow, 0x9441407ECBC88C0Fui64, 0);   // own copy of the tail (0x67026)
                    return;
                }
            } else {
                ER_(int, 0x30) = 1;
                EnterState(&g_menuFlow, FindStateInline(&g_menuFlow, 0x94414036C5AD5E97ui64), 0);
                return;
            }
        }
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
            g_screenMgr.m_s0CE0.Func_74940(ER_(int, 0xE0), mode, 2);
            return;
        }
        int sel = ER_(int, 0xE0);
        if (b == (int)((char *)&g_menuFlow + 0x260) && !Func_1E5C0(profile, sel)) {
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
    }
}
#undef ER_
#undef SCR_
