// Starting an event from the front end's request: one race set-up per game mode
// (config/tu_split.csv tu 114, 0x5E8C0-0x5FFD0, .CRT$XCU segment 108). Placeholder names.
#define OWN_g_crashSetup1P            // (b6x) config/inobject_keep.txt
#define OWN_g_eventList
#define OWN_g_onlineSetup
#include "core/inobject.h"
#include <string.h>
#include <stdio.h>
#include "game/eventrequest.h"
#include "core/conv.h"
#include "cg1/statemachine.h"
#include "game/raceobj.h"
#include "frontend/menuflow.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "gamemodes/gamemode.h"
#include "core/maths.h"
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "world/worldenv.h"
#include "core/random.h"
#include "frontend/randomunlock.h"      // g_feRandom

// The online session's player table (CNetSession +0x08, one entry per player) and player count (+0x28).
#define g_netCars IN_OBJECT(g_netSession, 0x8, int (*)[])  // 0x00572988
#define g_netNumPlayers IN_OBJECT(g_netSession, 0x28, int *)  // 0x005729A8

struct CFrontEndRequest;
extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
void ResetFrontEndRequest(CFrontEndRequest *request);   // 0x61B20 (request=EAX)

// The mode handlers (this=the request; the large set-up builders of this module).
CRaceSetup *__stdcall SetupSingleRace(CEventRequest *request, int player);  // 0x5F0A0 (request=EBX)
CRaceSetup *SetupMultiRace(CEventRequest *request);    // 0x5F4A0
CRaceSetup *SetupTeamRace(CEventRequest *request);     // 0x5F7B0

#define g_735540 IN_OBJECT(g_world, 0x126b40, int *)  // 0x00735540
#define g_73553C IN_OBJECT(g_world, 0x126b3c, int *)  // 0x0073553C
#define g_73554B IN_OBJECT(g_world, 0x126b4b, bool *)  // 0x0073554B
#define g_raceOver IN_OBJECT(g_world, 0x144332, bool *)  // 0x00752D32 (m56x: a place, as in app/racetask.h)
#define g_raceSetupPlayer IN_OBJECT(g_game, 0x2d0cb, char *)  // 0x004D426B

// The team-crash rules objects for one and two players (F01 game modes inside g_game).
class CB3GameMode;
#define g_modeNoGoalsB IN_OBJECT(g_game, 0x2dbac, CB3GameMode *)  // 0x004D4D4C
#define g_crashRules2P IN_OBJECT(g_game, 0x2dc04, CB3GameMode *)  // 0x004D4DA4

// The race rules objects (F01 game modes inside g_game) of the multi-car and team races, by the
// request's rule (m_rules[0] for the first, m_rules[1] for the second); placeholder names.
extern CB3GameMode g_multiRules0;         // 0x004D4B40
extern CB3GameMode g_multiRules1;         // 0x004D4B8C
#define g_multiRules2 IN_OBJECT(g_game, 0x2da88, CB3GameMode *)  // 0x004D4C28
#define g_multiRules3 IN_OBJECT(g_game, 0x2dafc, CB3GameMode *)  // 0x004D4C9C
#define g_mode4D4BD8 IN_OBJECT(g_game, 0x2da38, CB3GameMode *)  // 0x004D4BD8 the single race's second rules object
#define g_teamRules0 IN_OBJECT(g_game, 0x2dcb4, CB3GameMode *)  // 0x004D4E54
#define g_teamRules1 IN_OBJECT(g_game, 0x2dd00, CB3GameMode *)  // 0x004D4EA0
#define g_teamRules2 IN_OBJECT(g_game, 0x2db54, CB3GameMode *)  // 0x004D4CF4
#define g_teamRules3 IN_OBJECT(g_game, 0x2dc5c, CB3GameMode *)  // 0x004D4DFC
#define g_gameData IN_OBJECT(g_world, 0x1265c0, CB3GameData *)  // 0x00734FC0 (the same address as g_vehicleModelSet)

// The online rules objects, by the request's online rule (m_rules[2]).
extern CB3GameMode g_onlineRules0;        // 0x004D4F14
#define g_onlineRules1 IN_OBJECT(g_game, 0x2ddd8, CB3GameMode *)  // 0x004D4F78
#define g_onlineRules2 IN_OBJECT(g_game, 0x2de5c, CB3GameMode *)  // 0x004D4FFC
#define g_onlineRules3 IN_OBJECT(g_game, 0x2ded0, CB3GameMode *)  // 0x004D5070
#define g_onlineRules4 IN_OBJECT(g_game, 0x2df44, CB3GameMode *)  // 0x004D50E4
extern char      g_onlineOwner[];       // 0x004D5208 (g_game+0x2E068) the online set-up's owner
extern CgsID     g_tourEvent;           // 0x00463C30 (frontend/online/screens_C_vt_003ABF34.h)
char g_onlineRaceEvent[] = "OnSgRcF";   // 0x003EC9F8

// The lap counter's event list (g_game.lapCounter, 0x004D5270). TODO(header): fields of
// track/lapcounter.h's CLapCounter, whose numLaps[0] counts the events and numLaps[1] takes the
// request's car count here.
struct CLapEvents
{
    char  pad00[0x08];
    CgsID events[5];                    // +0x08 (0x004D5278)
    CgsID tracks[5];                    // +0x30 (0x004D52A0)
};

// g_game.trackList.Find (0x1575F0), inlined here: the index of a track id, or -1.
static __forceinline int FindTrackIndexInList(CgsID id)
{
    for (int i = 0; i < g_game.trackList.count; i++) {
        if (g_game.trackList.ids[i] == id)
            return i;
    }
    return -1;
}

const CgsID kStateLoading = 0x94413FA737AAA797ui64;    // "MFS_LOADINGS"

// FUNCTION: 0x0005e8c0 ?Start@CEventRequest@@
// Build the race set-up for the requested mode, give it the cars, and start loading.
void CEventRequest::Start()
{
    g_73553C = 9;
    g_735540 = 3;
    g_73554B = false;
    CRaceSetup *setup;
    switch (m_mode) {
    case 0:
        setup = SetupSingleRace(this, g_raceSetupPlayer);
        break;
    case 1:
        setup = SetupMultiRace(this);
        break;
    case 2:
        if (m_rules[1] != 4)
            setup = SetupTeamRace(this);
        else
            setup = SetupTeamCrash(this);
        break;
    case 3:
        setup = SetupOnlineRace(this);
        break;
    case 4:
        setup = SetupTracker(this);
        break;
    default:
        setup = 0;
        break;
    }
    setup->ApplyCars(this);
    g_raceOver = false;
    m_state = 2;
    ChangeState(&g_menuFlow, kStateLoading, 0);
    ResetFrontEndRequest(&g_frontEndRequest);
    if (g_game.mode == 5) {
        g_game.thing = reinterpret_cast<CB3FrontEnd *>(setup);
        g_game.state = 6;
    }
}

// FUNCTION: 0x0005ea00 ?ApplyCars@CRaceSetup@@
// (history: was NONMATCHING: the online arms load each car/colour as a memory operand in the game (mov eax,[ebx-4]) while ours takes addresses (lea) for the pointer select; the null-player arm loads [ebp+0xc0]/[ebp+0x80] directly in the game; tried: pointer select, value locals (int lo/hi/colour, SCarId copy), three Set calls, null arm first, hoisted bound; suspect: the game's select is three separate value loads feeding one shared Set call, which C pointer/value forms don't reproduce; best score 66)
// Hand the chosen cars to the car slots: the request's own list for team crashes and online
// races, otherwise the set-up's two teams.
void CRaceSetup::ApplyCars(CEventRequest *request)
{
    CONV_STACK(request);
    if (4 != request->m_mode) {
        if ((2 == request->m_mode) && request->m_rules[1] == 4) {
            for (int slot = 0; slot < request->m_numCars; slot++) {
                g_carSlots.Set(slot, request->m_cars[slot], request->m_colours[slot]);
            }
        } else if (request->m_mode == 3) {
            int numPlayers = g_netNumPlayers;
            bool pastLocalPlayer = false;
            for (int slot = 0; slot < numPlayers; slot++) {
                if (g_netCars[slot] != 0) {
                    if (pastLocalPlayer)
                        g_carSlots.Set(slot, request->m_cars[slot], request->m_colours[slot]);
                    else
                        g_carSlots.Set(slot, request->m_cars[slot + 1], request->m_colours[slot + 1]);
                } else {
                    pastLocalPlayer = true;
                    g_carSlots.Set(slot, request->m_cars[0], request->m_colours[0]);
                }
            }
        } else {
            {
                int slot = 0;
                while (slot < m_numA) {
                    g_carSlots.Set(slot, m_cars[slot], m_colours[slot]);
                    slot++;
                }
            }
            for (int slot = 0; slot < m_numB; slot++) {
                g_carSlots.Set(m_numA + slot, m_cars[2 + slot], m_colours[2 + slot]);
            }
        }
    }
}

// FUNCTION: 0x0005eb90
// Whether the requested event is a team event (rule 3 for the race modes, 2-4 otherwise).
bool IsTeamEvent()
{
    if (g_eventRequest.m_mode == 0) {
        if (g_eventRequest.m_rules[0] == 3)
            return true;
    } else if (g_eventRequest.m_mode == 1) {
        if (g_eventRequest.m_rules[0] == 3)
            return true;
    } else if (g_eventRequest.m_mode == 2) {
        if (g_eventRequest.m_rules[1] == 2 || g_eventRequest.m_rules[1] == 3 || g_eventRequest.m_rules[1] == 4)
            return true;
    } else if (g_eventRequest.m_mode == 3) {
        if (g_eventRequest.m_rules[2] == 2 || g_eventRequest.m_rules[2] == 3 || g_eventRequest.m_rules[2] == 4)
            return true;
    } else if (g_eventRequest.m_mode == 4) {
        return true;
    }
    return false;
}

// FUNCTION: 0x0005ebe0
// The lobby's entry for an event on a track, or 0.
SEventEntry *FindEvent(const SEventKey *key)
{
    SEventEntry *e = g_eventList->m_entries;
    for (int i = 0; i < g_eventList->m_count; e++, i++) {
        if (e->m_track == key->m_track && e->m_event == key->m_event)
            return e;
    }
    return 0;
}

// The request's per-stage table (+0x118: pointers to a stage record; +0x12C is the tail of the
// same table, indexed by series stage). TODO(header): CEventRequest pad.
struct SStageRec
{
    CgsID id;                           // +0x00 the stage's event id (an SEventKey with track)
    CgsID track;                        // +0x08
    char  pad10[0x14 - 0x10];
    int   kind;                         // +0x14
    char  pad18[0x30 - 0x18];
    int   f30;                          // +0x30
};

// One record of an event's car list (stride 0x98): a car id and, if set, the class prefix.
struct SCarPick
{
    CgsID car;                          // +0x00
    CgsID prefix;                       // +0x08
    char  pad10[0x94 - 0x10];
    signed char colour;                 // +0x94 (-1: pick one)
    char  pad95[0x98 - 0x95];
};

static inline const SStageRec **StageTable(CEventRequest *request)
{
    return (const SStageRec **)((char *)request + 0x118);
}

// The scan of g_vehicleList (CIdList::Contains) and of g_carIds (FindCarIndex), written out by the game.
static __forceinline bool InVehicleList(CgsID id)
{
    for (int i = 0; i < g_vehicleList.count; i++) {
        if (g_vehicleList.ids[i] == id)
            return true;
    }
    return false;
}

static inline int CarIndexOf(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

static inline SCarId AsCarId(CgsID id)
{
    SCarId car = { (unsigned)id, (unsigned)(id >> 32) };
    return car;
}

static inline CgsID CarIdAt(int index)
{
    if (index == -1 || index >= NUM_CARS)
        return g_carIds[0];
    return g_carIds[index];
}

// How many more of the first `slot` slots may use the car (three at most).
static __forceinline int UsesLeft(const CEventRequest *request, int slot, CgsID id)
{
    int left = 3;
    for (int k = 0; k < slot; k++) {
        if (*(const CgsID *)&request->m_cars[k] == id)
            left--;
    }
    return left;
}

// A car that is not in the table counts as unlocked.
static __forceinline bool IsUnlocked(CgsID id)
{
    int car = CarIndexOf(id);
    if (car == -1)
        return true;
    return g_vehicleUnlocked[car];
}

// h14c: PickEventCar is on in every build now. Until then it was B3_MVP-only, because its real body changed the load
// order of data->track in its caller 0x5F4A0 SetupMultiRace; the driver's stand-in for CgsIDFromString was the cause
// (it called opaque code; the real one 0x1AEAA0 is a leaf that writes no memory). The older notes below predate that.
// esc28 bisect: the trigger is CarIdAt() (the 64-bit `index == -1 || index >= NUM_CARS ? g_carIds[0] : g_carIds[index]`
// select) inside a loop in PickEventCar: that alone flips SetupMultiRace's `data->track = request->m_track` copy from
// the game's lo=EBP (store lo, then load hi=EDI) to lo=EDI/hi=EBP with both loads hoisted. The same select in a driver
// function (even over g_carIds), plain g_carIds[i] loops, and one select without a loop do not flip it; a struct
// copy of the halves and dropping the driver's direct Setup* calls do not fix it. 0x5F7B0 has the same lo/hi symptom.
// esc481 (drafts build): SetupMultiRace 0x5F4A0 differs only by the order of the two loads of data->track
// (0x4D45D8 lo -> ESI first in the game, hi -> EDX first here, +0x272); not fixed by moving PickEventCar to the end of
// the file, and splitting the track into lo/hi locals in SetupMultiRace costs 65.
// p534: frame arithmetic (all locals): result.lo/n share [esp+0x10], hi [esp+0x14], name 0x18, prefix 0x28, joined 0x38..0x58, list 0x58..0xF8, list2 0xF8..0x310 = 0x300; not re-run in the harness (p239/p463 already show the 0x5F4A0 regression).
// esc487 (drafts build, annotation temporarily FUNCTION to score it): 285 -> 264 with `base = car` after the cls
// arm (the game's `jne` to the car/cls block, the base copy on the fall-through); loop-local `i` neutral. Still
// costs SetupMultiRace (2): the lo/hi load order there sits in the preheader of the inlined FindTrackIndexInList
// loop (0x5F712 lo, 0x5F718 hi), which no PickEventCar-side change moved: CarIdAt as two dword reads (559, no
// change), a two-dword FindTrackIndexInList copy for SetupMultiRace alone (24 in both builds).
// FUNCTION: 0x0005ec40 ?PickEventCar@@ (h14c 264 -> MATCH: car and cls set in all three arms (no pick, no own car, own car), then
// one test of cls; the unlock test and the slot count as inlines; the three texts in one struct. Older: w58a re-measure as an enabled FUNCTION with the driver stub removed: PickEventCar 264, SetupSingleRace 0x5F0A0 122 -> 119, SetupMultiRace 0x5F4A0 MATCH -> 2 (the lo/hi load order of data->track in the FindTrackIndexInList preheader, the game loads lo first); CarIdAt as an index clamp (`index = 0`) 524 and the same loss; whole-program link: 0x5F4A0 and 0x5F0A0 already differ in build/ltcgfull_w55 (PickEventCar is undefined there), so a `|| defined(B3_WHOLE_PROGRAM)` guard (invisible to the harness) is the lead to try with the next ltcgfull run; frame is 0x2F0 here, 0x300 in the game (the game keeps name/prefix/joined apart, loop index in EBP, candidate hi in EBX); register homes differ throughout; tried: joined[16]/[32], local declaration orders, car/cls locals, out-of-line Contains)
// A random car for slot `slot`: the event's own car (a car and a class prefix make one id), else a
// random unlocked car of the stage's class that fewer than three slots use, then any car of the
// class, then any unlocked car, then any car outside categories 5 and 6.
SCarId __stdcall PickEventCar(const SCarPick *picks, int stage, CEventRequest *request, int slot)
{
    // One struct: as three separate arrays the compiler lets `joined` and `prefix` share a slot, the game does not.
    struct { char name[16]; char prefix[16]; char joined[32]; } text;
    CgsID base = StageTable(request)[stage]->id;
    CgsID list[20];
    CgsID list2[NUM_CARS];
    int n;
    CgsID result;
    CgsID car;
    CgsID cls;
    if (picks != 0) {
        car = picks[slot].car;
        cls = picks[slot].prefix;
        if (car == 0) {
            car = base;
            cls = 0;
        }
    } else {
        car = base;
        cls = 0;
    }
    if (cls != 0) {
        CgsIDToString(car, text.joined);
        CgsIDToString(cls, text.joined + 4);
        result = CgsIDFromString(text.joined);
        goto picked;
    }
    CgsIDToString(car, text.prefix);
    n = 0;
    for (int i = 0; i < NUM_CARS; i++) {
        CgsID id = CarIdAt(i);
        if (!g_vehicleList.Contains(id))
            continue;
        if (!IsUnlocked(id))
            continue;
        CgsIDToString(id, text.name);
        if (_strnicmp(text.name, text.prefix, 4) != 0)
            continue;
        if (UsesLeft(request, slot, id) <= 0)
            continue;
        list[n++] = id;
        if (n >= 20)
            break;
    }
    if (n == 0) {
        for (int i = 0; i < NUM_CARS; i++) {
            CgsID id = CarIdAt(i);
            CgsIDToString(id, text.name);
            if (_strnicmp(text.name, text.prefix, 4) != 0)
                continue;
            if (UsesLeft(request, slot, id) <= 0)
                continue;
            list[n++] = id;
            if (n >= 20)
                break;
        }
    }
    result = list[g_feRandom.Int() % n];
picked:
    if (result != 0)
        return *(const SCarId *)&result;

    n = 0;
    for (int i = 0; i < NUM_CARS; i++) {
        int cat = g_vehicleCategory[i];
        if (cat == 5 || cat == 6)
            continue;
        CgsID id = CarIdAt(i);
        if (!InVehicleList(id))
            continue;
        if (!IsUnlocked(id))
            continue;
        list2[n++] = CarIdAt(i);
    }
    if (n > 0) {
        result = list2[g_feRandom.Int() % n];
        if (result != 0)
            return *(const SCarId *)&result;
    }
    n = 0;
    for (int i = 0; i < NUM_CARS; i++) {
        int cat = g_vehicleCategory[i];
        if (cat == 5 || cat == 6)
            continue;
        list2[n++] = CarIdAt(i);
    }
    if (n > 0)
        return AsCarId(list2[g_feRandom.Int() % n]);
    return *(const SCarId *)&result;
}

// m49x (59 unchanged, 53 builds): plain colour searches, the car first, nothing exposed. The slot's car on the RIGHT of the compare: its lo
// half is hoisted into a stack slot the game does not have (113 with a member operator==, 119 by halves, 164 as one 64-bit compare). On the
// LEFT, or as a value: nothing is hoisted and the loop's shape, count and base are the game's, but the slot's side is loaded (143). Webs
// (tools/regorder.py): `i` is coloured before the slot (keys 76 / 68), so i takes EDI; the game has the slot in EDI and i in EBP with a home.
// n9x (59 unchanged): `uses` is a memory object in the game: exposed and with the car first, a build without /GL gives the game's inner loop (nothing hoisted, the
// slot's halves compared in memory, i's home); here the exposure does not stop the hoisting (113-119; colour, best, bestUses and i exposed as well 78 with the game's 257 instructions).
// FUNCTION: 0x0005f0a0 (NONMATCHING 59; m18r unchanged, 32 forms on m16r's 24: the slots of colour / uses turn right with one reference more
// to colour (volatile read in `best = colour`, 38) or one less to uses (one `uses++` behind both arms, 82: the arms then stay); equal arms
// elsewhere, swapped or volatile halves 24-172; m16r unchanged, 60 forms: 24 in scratch with the game's 257 instructions and frame: the car
// tested first (lo, hi, then the colour), that test in equal arms on `i`, `const SCarId &c = request->m_cars[j]`, no CONV_EXPOSE(colour), a
// volatile read of i in front of `uses < bestUses`. Left: EAX / ECX exchanged in the j loop, the lo compare's sides, slots of uses / colour. 58 until include/game/input.h read g_k384148 / g_k384150 by name: either of the two alone gives
// 59, both as literals 58 (m5c): an accident of numbering, not a cause to look for here. m9h unchanged, 69 forms: closest 55, not kept (volatile + equal
// arms, not 0): no CONV_EXPOSE, the car first, both halves and the colours read as volatile, `i ? hi : hi` on the slot's hi, and a dropped volatile read of i
// after the j loop, which gives the spill of i to [esp+0x20], every other slot and the 0x1c frame; left there: the j loop's registers only (game EDX for the
// loaded half and EAX for the counter; ours ECX and ESI) and the hi compare's operand order. m4c unchanged, 51 forms: closest `c.lo == *(volatile int *)&slot.lo && c.hi == slot.hi` with CONV_EXPOSE, same score but fewer edits, not kept; m1c unchanged, ~100 forms. Best structure (63, not kept): no CONV_EXPOSE, the car first as in the
// game, `const SCarId &c = request->m_cars[j]; if (c.lo == slot.lo && c.hi == (i ? slot.hi : slot.hi) && colours[j] == colour)`: every
// slot, i / slot in EBP / EDI and the order of the tests are then the game's; left: the inner loop loads the slot's side into
// ECX (game: the j side into EDX), and i is not spilled to [esp+0x20] (frame 0x18 for 0x1c). Without the equal arms the slot's lo is
// hoisted out of the inner loop (119). i3p 69 -> 58: i not exposed, the colour compared
// before the car's two halves (the game tests the car first: that order costs 119, open), 1,900 climbed forms. h8d 77 -> 68: the car compare on whole 64-bit ids (168 before the pins); a climb over
// 575 forms of the colour search gives nothing lower. h5h: 77 holds; without either CONV_EXPOSE 93-112, seven forms of the car compare and three of the
// colour step 77-141. Older: h2k 122 -> 77: PickEventCar's stand-in takes picks in EAX and stage in ECX as the game's (118), the opponent index and the colour live in stack slots (CONV_EXPOSE: the game stores both at every write; stage EDI and index EBP now agree, 98 -> 82) and the picked car is compared through a reference (77); left: extra re-reads of the index, slot numbering (game colour 0xc, uses 0x10, bestUses 0x14, k 0x18, best 0x1c, i 0x20), the inner compare's registers; no gain: index copies, nested compares, exposing slot too (141), permuter 600 s 72 (`short best`: not applied); earlier: structure and instruction shapes agree; only the register homes of stage/picks/loop index differ (game EDI/ESI/EBP with picks and the index spilled around the colour loop, here rotated); tried: slot local vs recomputed m_used+i, PickEventCar as SCarId __stdcall; esc411: the PickEventCar stand-in took request in EDX (game: on the stack): CONV_STACK(request) in the driver (172 -> 160, picks now ESI as in the game); the j-loop bound written `request->m_used + i` (the game recomputes it for the down-counter) while `slot` stays for the cars/colour indexing (160 -> 122); left: stage/slot EBP vs the game's EDI and i EDI vs EBP (one swap), which also makes ours hoist cars[slot].lo into a stack temp where the game keeps i's spill slot; class: regalloc, permuter; best score 122)
// w50g (122 kept): regwebs.py shows the cause of the EDI/EBP swap: the game's stage web is EDI and STARTS AFTER the
// memset (`mov edi,[esp+0x2c]` follows the rep stosd, which owns EDI), ours starts at the prologue (`mov ebp,[esp+0x24]`
// between push ebp and push esi), so EDI conflicts with the stosd and stage takes EBP and i EDI; the game's 8th "use"
// is `mov edi,edi` padding. Tried: no CONV_STACK(stage) (same code), `int stage = stageArg;` declared after the
// memset (VC sees through it, same code). Lead: something that makes the param load start after the memset in the IL.
// f12b (122, nothing kept): by the w16a count the game's stage has 8 uses (EDI, loaded after the memset that
// clobbers EDI) and i 7 (EBP, with a memory home [esp+0x20] reloaded after the j loop); ours 7 and 8. The game
// compares the j car's lo/hi (EDX) with [request + slot*8 + 0x80/0x84] in memory; ours hoists the slot's lo
// into a stack temp. The game calls PickEventCar with picks=EAX, stage=ECX (ours ECX/EAX: the driver stub).
// Tried: CONV_STACK_ASM(stage) (same code); the car compare as one 64-bit CgsID compare (168: both halves
// hoisted to the stack); the stub reading stage first (same); PickEventCar(request, slot, stage, picks) (142).
// f19a (122, nothing kept): the car compare through a `SameCar(const SCarId &, const SCarId &)` forceinline helper
// scores 117 but costs SetupMultiRace 0x5F4A0 its MATCH (the layout flipper); by value 130, pointers 117, slot
// first 147. The colour search as a forceinline helper taking (request, i) by value / const / reference, one
// shared `int i` for the three loops, the nested-if compare: all exactly 122. `slot` computed before the random
// colour 138, the j bound as `slot` 160. Extra stage uses do not flip the EDI/EBP pair (diagnostic stores of
// stage at the end 126 / 130, after m_used 129): not a plain use-count tie. Passing `stage` instead of 0 to the
// loop's PickEventCar compiles to the same code (stage == 0 is known there).
// The single-event set-up (mode 0) for stage `stage` of the request: the event's own cars first
// (a car without its own car takes the first record's), random colours for the opponents.
CRaceSetup *__stdcall SetupSingleRace(CEventRequest *request, int stage)
{
    CONV_STACK(stage);
    SRaceSetupData *data = g_crashSetup1P.Data();
    memset(data, 0, sizeof(*data));
    g_crashSetup1P.m_owner = &g_game.series;
    g_game.series.stage = stage;
    SCarPick *picks = (SCarPick *)FindEvent((const SEventKey *)StageTable(request)[5 + stage]);
    data->flag = true;
    switch (StageTable(request)[5 + stage]->kind) {
    case 0:
        g_crashSetup1P.m_mode = &g_multiRules0;
        data->numB = (StageTable(request)[0]->f30 != 8) ? 5 : 1;
        break;
    case 1:
        g_crashSetup1P.m_mode = &g_mode4D4BD8;
        data->numB = 5;
        break;
    case 3:
        g_crashSetup1P.m_mode = &g_multiRules2;
        data->numB = 3;
        break;
    case 4:
        g_crashSetup1P.m_mode = &g_multiRules1;
        data->numB = 0;
        break;
    case 6:
        g_crashSetup1P.m_mode = &g_multiRules3;
        data->numB = 0;
        break;
    }
    for (int i = 0; i < data->numB; i++) {
        if (picks[i + 1].car == 0)
            picks[i + 1].car = picks[0].car;
    }
    request->m_used = 1;
    data->numA = 1;
    request->m_track = StageTable(request)[5 + stage]->id;
    data->track = StageTable(request)[5 + stage]->id;
    if (StageTable(request)[5 + stage]->kind == 6)
        data->cars[0] = PickEventCar(picks, 0, request, 0);
    else
        data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    if (stage == 0) {
        for (int i = 0; i < data->numB; i++) {
            request->m_cars[request->m_used + i] = PickEventCar(picks, 0, request, request->m_used + i);
            request->m_colours[request->m_used + i] = picks[request->m_used + i].colour;
            if (request->m_colours[request->m_used + i] < 0) {
                int colour = g_feRandom.Int() % 3;
                CONV_EXPOSE(colour);        // h2k: and colour (game [esp+0xc], stored 0x5F2D5 / 0x5F34E / 0x5F356)
                int best = colour;
                int bestUses = 8;
                int slot = request->m_used + i;
                for (int k = 3; k > 0; k--) {
                    int uses = 0;
                    for (int j = 0; j < request->m_used + i; j++) {
                        if (request->m_colours[j] == colour && request->m_cars[j].lo == request->m_cars[slot].lo
                            && request->m_cars[j].hi == request->m_cars[slot].hi)
                            uses++;
                    }
                    if (uses < bestUses) {
                        bestUses = uses;
                        best = colour;
                    }
                    colour++;
                    if (colour >= 3)
                        colour = 0;
                }
                request->m_colours[slot] = best;
            }
        }
    }
    for (int i = 0; i < data->numB; i++) {
        data->cars[2 + i] = request->m_cars[request->m_used + i];
        data->colours[2 + i] = request->m_colours[request->m_used + i];
    }
    g_game.trackList.GetTrackPath(data->trackPath,
        g_game.trackList.ids[FindTrackIndexInList(StageTable(request)[5 + stage]->id)]);
    sprintf(data->trackPath + strlen(data->trackPath), "%s", g_gameDataFile);
    data->event = StageTable(request)[5 + stage]->track;
    return &g_crashSetup1P;
}

// FUNCTION: 0x0005f4a0
// l1s: the word-by-word copy of SetupOnlineRace 0x5FD30 keeps the match here but leaves the 2 in the whole-program link.
// h14c: in the whole-program link the two loads of data->track at 0x5F712 / 0x5F718 are exchanged (2). The harness shows
// the same with the real PickEventCar 0x5EC40 and a stand-in CgsIDFromString; with that one's real body too it matches.
// ~40 forms of the track copies, the finder and PickEventCar's helpers leave the 2.
// k1: a symbol-pad tie (tools/padscan.py: 0 at 3 of 8 pads); 8 more forms of the finder, none better.
// k2x: the two halves of data->track are numbered side by side (#1cc, #1cd) and need numbers in falling order, which only the
// crossing of two constant chains gives (23 of 64 pads; tools/symbucket.py). 77 forms: none turns the halves round.
// m56x: about 110 more forms, none settles it. The word that is read first gets the first register (EDX), the game reads the low word
// first and has the high one in EDX: every form with a fixed order has the order (2) or the registers (4) wrong at every pad, also
// with volatile words or the search written out here; in a helper such words also take the count's ECX (5). Only the hoisted pair
// with falling numbers is right: pads 1-12, 24-33, 55, 56 and 63 of 64. The harness stands on one of them through its link order
// (HARNESS-ORDER in the driver), the whole-program link does not (2).
// The multi-car race set-up (mode 1): the local car, then the request's other cars as team B.
CRaceSetup *SetupMultiRace(CEventRequest *request)
{
    SRaceSetupData *data = g_crashSetup1P.Data();
    memset(data, 0, sizeof(*data));
    g_crashSetup1P.m_owner = g_onlineOwner;
    request->m_used = 1;
    data->numA = 1;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    data->flag = request->m_171 != false;
    switch (request->m_rules[0]) {
    case 0:
        g_crashSetup1P.m_mode = &g_multiRules0;
        data->numB = request->NumOpponents();
        data->track = request->m_track;
        for (int i = 0; i < data->numB; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        data->event = CgsIDFromString("OffSgRcF");
        g_gameData.Configure(g_vehicleCategory[FindCarIndex(*(CgsID *)&data->cars[0])],
                             request->WorldEnvValue(), true);
        break;
    case 1:
        g_crashSetup1P.m_mode = &g_multiRules1;
        data->numB = 0;
        data->track = request->m_track;
        data->event = CgsIDFromString("OffBrLpF");
        break;
    case 2:
        g_crashSetup1P.m_mode = &g_multiRules2;
        data->numB = Min(request->NumOpponents(), 3);
        data->track = request->m_track;
        for (int i = 0; i < data->numB; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        data->event = CgsIDFromString("OffRRgeF");
        break;
    case 3:
        g_crashSetup1P.m_mode = &g_multiRules3;
        data->numB = 0;
        data->flag = true;
        data->track = request->m_track;
        data->event = request->m_firstEvent;
        break;
    }
    g_game.trackList.GetTrackPath(data->trackPath, g_game.trackList.ids[FindTrackIndexInList(data->track)]);
    strcat(data->trackPath, g_gameDataFile);
    return &g_crashSetup1P;
}

// The two words of a 64-bit id (a macro: an inline function here costs SetupMultiRace 0x5F4A0 its match).
#define ID_WORDS(id) (*(SCarId *)&(id))

// FUNCTION: 0x0005f7b0
// h8d 32 -> MATCH: the track id copied word by word, low first in the arms (-> 22), high first in the default arm.
// Before (all __int64 copies): w20a (twin 0x5F4A0, lookalike 0.843): the twin has no track local (`data->track = request->m_track` per arm, tail reads data->track) = 103 here; the game keeps the pair in registers and reloads it from data in the default arm (hi first: edi=[0x4d47a4], ebp=[0x4d47a0]); w20a also tried `data->track = request->m_track; track = data->track;` per arm (34) and `track = data->track = request->m_track;` (34); only the track id local lives in EDI:EBP here, EBP:EDI in the game (lo=EBP), game stores each half right after its load; tried: tail local copy, default arm reload, local declared at top / after memset / initialised from data->track (68), chained assignment, no local (103), data store before local copy (118), const& in FindTrackIndexInList, swapped compare (58), index local; suspect: __int64 pair allocation order, maybe a different track-copy shape; best score 32)
// The two-player race set-up (mode 2, rules other than the team crash): two local cars as team A.
CRaceSetup *SetupTeamRace(CEventRequest *request)
{
    SRaceSetupData *data = g_game.crashSetup2P.Data();
    memset(data, 0, sizeof(*data));
    g_game.crashSetup2P.m_owner = g_onlineOwner;
    request->m_used = 2;
    data->numA = 2;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    data->cars[1] = request->m_cars[1];
    data->colours[1] = request->m_colours[1];
    data->flag = request->m_171 != false;
    SCarId track;                       // the id as two words: the game copies and stores them one at a time
    switch (request->m_rules[1]) {
    case 0:
        g_game.crashSetup2P.m_mode = &g_teamRules0;
        data->numB = request->NumOpponents();
        if (data->numB > 4)
            data->numB = 4;
        for (int i = 0; i < data->numB; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        track.lo = ID_WORDS(request->m_track).lo;
        ID_WORDS(data->track).lo = track.lo;
        track.hi = ID_WORDS(request->m_track).hi;
        ID_WORDS(data->track).hi = track.hi;
        data->event = CgsIDFromString("OffSgRcF");
        g_gameData.Configure(g_vehicleCategory[FindCarIndex(*(CgsID *)&data->cars[0])],
                             request->WorldEnvValue(), true);
        break;
    case 1:
        g_game.crashSetup2P.m_mode = &g_teamRules1;
        data->numB = Min(request->NumOpponents(), 4);
        for (int i = 0; i < data->numB; i++) {
            data->cars[2 + i] = request->m_cars[request->m_used + i];
            data->colours[2 + i] = request->m_colours[request->m_used + i];
        }
        track.lo = ID_WORDS(request->m_track).lo;
        ID_WORDS(data->track).lo = track.lo;
        track.hi = ID_WORDS(request->m_track).hi;
        ID_WORDS(data->track).hi = track.hi;
        data->event = CgsIDFromString("OffRRgeF");
        break;
    case 2:
        g_game.crashSetup2P.m_mode = &g_teamRules2;
        data->numB = 0;
        data->flag = true;
        track.lo = ID_WORDS(request->m_track).lo;
        ID_WORDS(data->track).lo = track.lo;
        track.hi = ID_WORDS(request->m_track).hi;
        ID_WORDS(data->track).hi = track.hi;
        data->event = request->m_firstEvent;
        break;
    case 3:
        g_game.crashSetup2P.m_mode = &g_teamRules3;
        data->numB = 0;
        data->flag = true;
        track.lo = ID_WORDS(request->m_track).lo;
        ID_WORDS(data->track).lo = track.lo;
        track.hi = ID_WORDS(request->m_track).hi;
        ID_WORDS(data->track).hi = track.hi;
        data->event = request->m_firstEvent;
        break;
    default:
        track.hi = ID_WORDS(data->track).hi;
        track.lo = ID_WORDS(data->track).lo;
        break;
    }
    g_game.trackList.GetTrackPath(data->trackPath, g_game.trackList.ids[FindTrackIndexInList(*(CgsID *)&track)]);
    strcat(data->trackPath, g_gameDataFile);
    return &g_game.crashSetup2P;
}

// FUNCTION: 0x0005fb20
// esc131: matches with the track list and the two-player set-up as members of g_game
// (g_game.trackList, g_game.crashSetup2P), as in the game. As separate globals g_trackList.count
// was loaded between the two halves of the data->event store (score 8; esc129 found the alias
// cause, esc130 the member recipe). g_crashSetup1P must stay its own symbol for 0x5F4A0.
// The team crash set-up (mode 2, rule 4): the request's events become the lap counter's list,
// the first one's track is loaded.
CRaceSetup *SetupTeamCrash(CEventRequest *request)
{
    CRaceSetup *setup;
    if (request->m_twoPlayers) {
        setup = &g_game.crashSetup2P;
        g_game.crashSetup2P.m_mode = &g_crashRules2P;
        request->m_used = 2;
    } else {
        setup = &g_crashSetup1P;
        g_crashSetup1P.m_mode = &g_modeNoGoalsB;
        request->m_used = 1;
    }
    SRaceSetupData *data = setup->Data();
    memset(data, 0, sizeof(*data));
    CLapCounter *laps = &g_game.lapCounter;
    CLapEvents *list = (CLapEvents *)laps;
    for (int i = 0; i < request->NumEvents(); i++) {
        CgsID event = request->m_events[i];
        CgsID track = GetEventTrack(event);
        list->events[laps->numLaps[0]] = event;
        list->tracks[laps->numLaps[0]] = track;
        laps->numLaps[0]++;
        if (i == 0) {
            request->m_firstEvent = event;
            request->m_track = track;
        }
    }
    laps->numLaps[1] = (unsigned char)request->m_numCars;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    if (request->m_twoPlayers) {
        data->cars[1] = request->m_cars[1];
        data->colours[1] = request->m_colours[1];
    }
    setup->m_owner = laps;
    data->numA = request->m_used;
    data->flag = true;
    data->numB = 0;
    data->track = request->m_track;
    data->event = request->m_firstEvent;
    g_game.trackList.GetTrackPath(data->trackPath, g_game.trackList.ids[FindTrackIndexInList(data->track)]);
    strcat(data->trackPath, g_gameDataFile);
    return setup;
}

// The case 0/1 arms go through an inlined helper: written out twice the tail merge keeps case 1's copy.
static __forceinline void SetupOnlineRaceArm(SRaceSetupData *data, CEventRequest *request)
{
    data->numOpponents = request->NumPlayers() - 1;
    data->track = request->m_track;
    data->event = CgsIDFromString(g_onlineRaceEvent);
}

// The rules object of the event's mode and what it needs of the set-up. An inlined helper in which case 0 leaves by
// `return` and the other cases by `break`: the game keeps the tail that cases 0 and 1 share in case 0 (0x5FE06), with
// `break` in both VC keeps case 1's copy.
static __forceinline void SetupOnlineRaceMode(SRaceSetupData *data, CEventRequest *request)
{
    switch ((unsigned)request->m_rules[2]) {
    case 0:
        g_onlineSetup.m_mode = &g_onlineRules0;
        SetupOnlineRaceArm(data, request);
        return;
    case 1:
        g_onlineSetup.m_mode = &g_onlineRules1;
        SetupOnlineRaceArm(data, request);
        break;
    case 4:
        g_onlineSetup.m_mode = &g_onlineRules4;
        request->m_numCars = request->NumPlayers();
        data->numOpponents = 0;
        data->track = request->m_track;
        data->flag = true;
        data->event = g_tourEvent;
        break;
    case 3:
        g_onlineSetup.m_mode = &g_onlineRules3;
        data->numOpponents = request->NumPlayers() - 1;
        data->track = request->m_track;
        data->flag = true;
        data->event = g_tourEvent;
        break;
    case 2:
        g_onlineSetup.m_mode = &g_onlineRules2;
        data->numOpponents = request->NumPlayers() - 1;
        data->track = request->m_track;
        data->flag = true;
        data->event = g_tourEvent;
        break;
    }
}

// FUNCTION: 0x0005fd30  (l1s 2 -> MATCH: the track id copied word by word, low word first, into a local before the search; VC loads
// the two words of a CgsID argument high first. k1p 18 -> 2: the mode switch in an inlined helper that case 0 leaves by
// `return`. Older: h19c: 18 after 31 forms with an empty trace helper in the arms. only the case 0/1 arms: the game keeps the shared tail in case 0 and case 1 jumps back to it, this build the reverse; tried: case order 0/1 1/0, goto label in case 0 from case 1 either order, default arm, case 0+1 with if/else/ternary/two ifs on the mode = 38, count/event/track copy locals, &arr[0], g_onlineSetup.Data direct, numOpponents-- = worse; suspect: source-different arms merged late per esc33; esc580: one/both arms written out, different-but-equal arm expressions (`-1 + n`, an `int n` block), goto into case 0's tail, an `if (0) { case 0: }` fall-through, case orders 1,0,4,3,2 (all 16; non-adjacent 0/1 orders 55-96: VC merges adjacent identical cases before layout), mode stored after the arm (74); best score 16)
// f38h (16, 19 more forms, docs/research/batches/f38h.md): the game merges its 3 / 2 arms as ours (case 3 jumps
// forward into case 2's copy); only the 0 / 1 pair keeps the earlier copy. The mode as a helper parameter (pointer
// or bool), `default:` first, `switch (int)`, and one arm written out with a different IL type (unsigned
// subtraction, unsigned lvalue or read, the track as __int64, the event through a local; either arm): all 16.
// Both arms written out with different signedness 18; the mode stored last 71; one arm's stores reordered 60-64.
// f42a (16, 5 forms, build/agent_f42a/gen_5fd30.py): a backward `goto` from case 1 into case 0's arm, a
// `for (;;) { arm; break; case 1: mode = ..; }` loop-back, case 0 leaving through a `goto done` past the switch:
// all 16 (VC lays the shared arm after the later case every time); case 1 as the LAST case (goto or its own
// copy) 74-84.
// The online set-up (mode 3): the local car first, the other players' cars from slot 7.
CRaceSetup *SetupOnlineRace(CEventRequest *request)
{
    SRaceSetupData *data = g_onlineSetup.Data();
    memset(data, 0, sizeof(*data));
    g_onlineSetup.m_owner = g_onlineOwner;
    request->m_used = 1;
    data->numA = 1;
    data->numB = 0;
    data->cars[0] = request->m_cars[0];
    data->colours[0] = request->m_colours[0];
    if (request->m_rules[2] != 4) {
        for (int i = 1; i < request->NumPlayers(); i++) {
            data->cars[6 + i] = request->m_cars[i];
            data->colours[6 + i] = request->m_colours[i];
        }
    }
    data->flag = request->m_171 != false;
    SetupOnlineRaceMode(data, request);
    if (request->m_177) {
        request->m_177 = false;
        g_onlineSetup.m_mode->V51();
    }
    SCarId track;                       // word by word: the game loads the low word first
    track.lo = ID_WORDS(data->track).lo;
    track.hi = ID_WORDS(data->track).hi;
    g_game.trackList.GetTrackPath(data->trackPath, g_game.trackList.ids[FindTrackIndexInList(*(CgsID *)&track)]);
    strcat(data->trackPath, g_gameDataFile);
    return &g_onlineSetup;
}

// FUNCTION: 0x0005ff80
// The tracker set-up (mode 4): one car, the request's first.
CRaceSetup *SetupTracker(CEventRequest *request)
{
    memset(&g_tracker.m_08, 0, 0x1B0);
    request->m_used = 1;
    g_tracker.m_numA = 1;
    g_tracker.m_cars[0] = request->m_cars[0];
    g_tracker.m_colours[0] = 0;
    g_tracker.m_08 = 0;
    g_tracker.m_0C = 0;
    return &g_tracker;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
const char *g_gameDataFile = "Gamedata.bgd";             // 0x003EAF30
// ==== end of data ====
