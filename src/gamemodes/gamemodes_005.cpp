// Game-mode rules: race reset and goals (provisional; config/tu_split.csv tu 37, 0x241E0-0x243A0,
// .CRT$XCU segment 31; header blocks H1 H2 H3 H5 H4).
#include "core/inobject.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "game/raceobj.h"
#include "core/rdataconst.h"
#include "gamemodes/gamemode.h"
#include "gamemodes/racestats.h"
#include "game/savegame.h"              // g_profile
#include "profile/calculateddata.h"

// Game-mode rule objects inside g_game whose races don't count towards the goals.
#define g_teamRules2 IN_OBJECT(g_game, 0x2db54, CB3GameMode *)  // 0x004D4CF4 (g_game+0x2DB54)
#define g_modeNoGoalsB IN_OBJECT(g_game, 0x2dbac, CB3GameMode *)  // 0x004D4D4C (g_game+0x2DBAC)
#define g_teamRules3 IN_OBJECT(g_game, 0x2dc5c, CB3GameMode *)  // 0x004D4DFC (g_game+0x2DC5C)

// FUNCTION: 0x000241e0
void CB3GameMode::ResetForRace()
{
    for (int i = 0; i < g_raceState.numLocal; i++) {
        m_timerA[i] = 0.0f;
        m_timerB[i] = 10.0f;     // the game loads 0x3A7F34 (g_k3A7F34); referencing it breaks the harness match (p576)
        m_timerC[i] = 4.0f;
    }
    if (g_profile)
        g_raceStats.Reset(g_calculatedData.m_targetMet);
}

// FUNCTION: 0x000242d0
int CB3GameMode::Slot60(int value)
{
    return value;
}

// FUNCTION: 0x000242e0
// (f8b: 25 -> MATCH with the function pinned in the driver, no source change; see the note under this one.
// History: esc599: racer read through `CRacer *const *pr = &racer`, `CRacer *&`, `CRacer *const &` (to make it a non-enregistered param whose loads CSE late): all 25; permuter 600 s 25; push ebp/load of racer at entry instead of just before first use - lazy save; tried: early-return mode checks, forceinline helper for the racer block, progress pointer local, racer early returns, virtual caller using racer after the call; suspect: shrink-wrapping of a stack param's EBP home, see rules esc23 Lazy saves; best score 25; f7b: all 25: racer tests in a nested if, the mode test / the goal loop / the message stores as `static __forceinline` helpers, `if (set) {..}`, `CRacer *const racer`, a `shown` copy for the message, a second call site in the driver; our code is the game's except that `push ebp; mov ebp,[racer]` sits at entry, not in the block after the mode tests)
// f8b lab (build/agent_f8b/gm, 11 builds): the entry `push ebp; mov ebp,[racer]` stays when any one part is
// removed (the `!set` return, Slot44, Record, three of the mode tests, one racer test, the loop, the flag local).
// Without the two message stores racer becomes an ESI register parameter (ret 4): unpinned, racer is a
// register-candidate parameter that LTCG leaves on the stack, and such a parameter is loaded into its register in
// the entry block. With the convention fixed (PIN_METHOD in harness/gamemodes/gamemodes_005.drv.cpp) the load and
// the EBP save sink to the block that dominates racer's uses, as in the game. The game's 0x242E0 is in no vtable
// and both callers (the slot-23 overrides 0x278B0 / 0x29DF0; the base slot holds NopArg 0x249B0) push both
// arguments. Why the game keeps the convention fixed is open, so the whole-program link may still differ
// (follow-up in docs/research/batches/f8b.md).
void CB3GameMode::RecordGoals(const CRaceEvent *event, CRacer *racer)
{
    const CGoalSet *set = reinterpret_cast<const CGoalSet *>(g_profile);
    if (!set)
        return;
    g_raceStats.Record(event, Slot44());
    CB3GameMode *mode = g_game.current->mode;
    if (g_game.current != &g_special && mode != &g_teamRules2 && mode != &g_modeNoGoalsB &&
        mode != &g_teamRules3 && racer->progress.kind == 0 && racer->progress.playerIndex == 0) {
        bool any = false;
        for (int i = 0; i < kNumGoals; i++) {
            if (!g_raceStats.goalMet[i] && IsGoalMet(set, i)) {
                g_raceStats.goalMet[i] = true;
                any = true;
            }
        }
        if (any) {
            racer->progress.message = 0x91;
            racer->progress.messageTime = 1.0f;
        }
    }
}

#ifdef B3_WHOLE_PROGRAM
// Link-only (g17; the form of g9's LinkOnly_MusicStreamUpdate / g11's LinkOnly_FxMemberPins): this function is NOT
// in the image; nothing references it and /OPT:REF drops it. RecordGoals 0x242E0 keeps its DECLARED convention
// in the game (this=ECX, event and racer pushed, ret 8) and, with it, the `push ebp; mov ebp,[racer]` sunk to the
// block that uses racer. No image function explains that: both callers (0x278B0, 0x29DF0) are direct calls that
// push both arguments, 0x242E0 is in no vtable and a raw dword scan of the image finds no pointer to it (g4), and
// f8b's 11 builds show that an unpinned RecordGoals loads racer in the entry block whatever the body looks like,
// while a function whose address is taken (R1) gets the game's code with no source change. So the original
// took its address somewhere the linker removed (a virtual slot of a class that is never constructed is the
// likely form). Whole-program link only: the harness driver pins it with PIN_METHOD.
void LinkOnly_RecordGoalsPin(void (CB3GameMode::**record)(const CRaceEvent *, CRacer *))
{
    *record = &CB3GameMode::RecordGoals;
}
#endif

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CRaceStats g_raceStats;                                  // 0x0044D620
// ==== end of data ====
