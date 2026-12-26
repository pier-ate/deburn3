// C_vt_003A9B18: the game's source file of row 37 of config/xcu/header_profiles.csv. Part of gamemodes_007.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
// Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).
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
#include "core/inobject.h"
#include "gamemodes/modes007.h"
#include "core/rdataconst.h"
#include "gamemodes/racestats.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modec.h"
#include "race/playerflow.h"
#include "vehicle/netsnapshot.h"
#include "audio/soundmgr.h"
#include "game/savegame.h"
#include "audio/sound3d.h"
#include "hud/hudplayer_min.h"
#include "debug/entitymgr.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "game/input.h"
#include "hud/racestate.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/C_vt_003AB4E8.h"
#include "app/racetask.h"
#include "score/boostbar.h"
#include "score/combo.h"
#include "score/scoreprogress.h"
#include "vehicle/vehiclemodel.h"
#include "ai/aidriver.h"
#include "game/gameobj.h"
#include "audio/musicplayer.h"
#include "audio/musicplayerdata.h"
#include "input/options.h"
#include "fx/fxtypes.h"
#include "core/conv.h"
#include <string.h>

// Boost tables by their original addresses (the game's references name them so).

// FUNCTION: 0x000243d0
bool C_vt_003A9B18::V01()
{
    m_4c = true;
    m_4d = true;
    if (!Func_26CC0())
        return false;
    m_4c = true;
    m_4d = false;
    return true;
}

// Raw field access for CRacer / CPlayerCar offsets that have no name yet.
template <class T>
static inline T &RawField(void *base, int off)
{
    return *(T *)((char *)base + off);
}

#define g_64B30C IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C
void ProgressReplayHook(CRaceProgress *p);      // 0x198390 (this=EAX)

#define g_463C60 IN_OBJECT(g_eventRequest, 0x170, unsigned char *)  // 0x00463C60

// The racer `r` is done for the local player: tell the mode, remember its position/car, mark its
// progress as finished (state 3) and, outside replays, copy the progress block to +0x16D0.
static __forceinline void FinishLocalRacer(CRacer *r, int kind)
{
    ((CB3GameMode *)*(void **)((char *)g_session + 0x1B8))->V31(r, kind);
    RawField<int>(r, 0x18F0) = RawField<int>(r, 0x18D0);
    RawField<int>(r, 0x18F4) = RawField<signed char>(g_slotCars[r->progress.slot].car, 0x216);
    CRaceProgress *p = &r->progress;
    RawField<int>(p, 8) = kind;
    RawField<int>(p, 0x27C) = 3;
    if (g_game.IsShowingReplay() && !g_64B30C)
        ProgressReplayHook(p);
    if (g_game.IsShowingReplay()) {
        if (g_64B30C)
            return;
        int v = RawField<int>(p, 0x98);
        int t0 = (int)RawField<float>(g_735524, 0x3A8);
        int t1 = (int)RawField<float>(g_735524, 0x3A4);
        int t2 = (int)RawField<float>(g_735524, 0x3A0);
        if (v >= t2)
            RawField<int>(p, 0x78) = 2;
        else if (v >= t1)
            RawField<int>(p, 0x78) = 1;
        else
            RawField<int>(p, 0x78) = v >= t0 ? 0 : 4;
    }
    if (!g_64B30C)
        memcpy(&RawField<char>(r, 0x16D0), p, 200);
}

// FUNCTION: 0x00024400 ?V67@C_vt_003A9B18@@UAEXXZ
// h18c 27 -> MATCH: the lap count is a per-racer array like the other three (`laps[i]`); a scalar local folds into the
// compare for both racers, the game loads racer 0's into ECX first (0x24421). Older notes (h12c: 27 holds, 8 forms incl. the racer pool through g_world; h10c: 27 after 39 forms of the two tests as inlines with locals or a 4-byte view; prologue, frame (0x18) and everything from the loop at 0x244a0 on follow the original, but the unrolled flag set-up allocates lim=ECX/temps=AL/anyAbsent=DL where the game has lim=EAX, the field in ECX, temps and anyAbsent in CL, and cmp [mem],reg for racer 1; tried: first draft (frame 0x14), locals initialised before the V67 call (frame now right), lim local with <= and >= forms, level local; sv18_10: no lim local, racer pointer local, walked pointer, bool temps, assignment-in-if, inline Reached helper (expr and if/return forms), statement/flag order swaps, anyAbsent declared after the call: all 27 or worse; suspect: pure allocation tie in the unrolled first iteration, probably a cross-module LTCG effect; best score 27; esc662: esc660's aggregate / memcpy copies of lap and/or the lap count (in the loop or hoisted; the racers sit at constant addresses after unrolling, so the copies are forwarded) and the count read first: 27, `laps <= lap` 32, hoisted byte aggregate 29 (11 forms). The game's two iterations differ: racer 0 loads lap into ECX and `cmp ecx,eax; setge cl`, racer 1 `cmp [lap],eax; setge al`: the setcc result takes the register of an operand that dies; f5c: 10 more forms, all 27: the lap count read before the loop, lap/laps at function scope in either order, no locals, an unsigned char laps local, lap read through racers[i], `!(lap < laps)`, `? true : false`; worse: a bool local stored into reached[i] 147, a do-while walking the pool 146. The game never uses EDX in the unrolled part yet takes ESI for the absent field: its EAX/ECX/EDX rotation saw one more temp than ours; f38r, 8 more forms: the lap count read first with r / lap in three orders, racers[i] set first and read back, no r local, the lap read inside the compare: 27; racers[i] stored after the flag 38, `missing` declared first 33; no look-alike)
// Slot 67: run the 0x3A99A8 slot 67 on this object, then finish the local racers of a split-screen
// race: when a local racer is out, the other one that has reached the finish count (or the last
// one standing) is finished too.
void C_vt_003A9B18::V67()
{
    bool anyReached = false;
    bool anyAbsent = false;
    int missing = 0;
    ((C_vt_003A99A8 *)this)->C_vt_003A99A8::V67();
    CRacer *racers[2];
    bool reached[2];
    bool absent[2];
    int laps[2];
    int i;
    for (i = 0; i < 2; i++) {
        CRacer *r = &g_raceState.racerPool[i];
        racers[i] = r;
        laps[i] = RawField<int>(r, 0x1138);
        reached[i] = laps[i] >= g_463C60;
        if (reached[i])
            anyReached = true;
        absent[i] = RawField<int>(r, 0x16C8) == 0;
        if (absent[i]) {
            anyAbsent = true;
            missing++;
        }
    }
    if (anyAbsent) {
        for (i = 0; i < 2; i++) {
            if (!absent[i] && RawField<int>(racers[i], 0x10D8) == 0 && missing == g_raceState.numLocal - 1)
                FinishLocalRacer(racers[i], 5);
        }
    } else if (anyReached) {
        for (i = 0; i < 2; i++) {
            if (RawField<int>(racers[i], 0x10D8) == 0) {
                if (reached[i])
                    FinishLocalRacer(racers[i], 5);
                else
                    FinishLocalRacer(racers[i], 4);
            }
        }
    }
}
