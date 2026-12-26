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

const float krFirstStartTimer = 30.0f;
const float krStartCountdown  = 3.0f;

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

// The file's own constants, in the game's order (row 42 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krShowDelay     = 0.35f;
const float krNextStepDelay = 0.05f;
const float krResultTime    = 3.0f;

// Link-only escape (p572): see gamemodes_013.cpp. The game reloads/orders its stores around g_60EA24.
__declspec(selectany) void *volatile g_linkEscapeModes007[] = { &g_60EA24, &g_raceOver, &g_752D81 };

// FUNCTION: 0x00025fc0 ?V00@C_vt_003A9170@@UAEXXZ
void C_vt_003A9170::V00() { m_51 = false; m_40 = 0; }

// Raw field access for CRacer / CPlayerCar offsets that have no name yet.
template <class T>
static inline T &RawField(void *base, int off)
{
    return *(T *)((char *)base + off);
}

static const unsigned __int64 kStateRacePause = 0x94413EA3518C496Cui64;   // app/C_vt_003A939C.cpp's name

// FUNCTION: 0x00025fd0 ?V01@C_vt_003A9170@@UAE_NXZ
bool C_vt_003A9170::V01()
{
    if (!static_cast<CModeSlots *>(static_cast<CB3GameMode *>(this))->ResetSlotsAndFlag())
        return false;
    m_51 = false;
    if (!g_raceOver) {
        g_752D80 = true;
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0xF, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0xF, 0);
        m_40 = 1;
        m_50 = false;
    }
    g_752D81 = false;
    RawField<short>(this, 0x4C) = 0;
    RawField<short>(this, 0x4E) = 0;
    m_52 = false;
    m_44 = -1.0f;
    RawField<float>(this, 0x48) = -1.0f;
    RawField<char>(&g_graphicsManager, 0x63) = 0;
    RawField<bool>(this, 0x53) = false;
    return true;
}

// SetMode(6) with the scaled fade (the music player's inline SetMode; the old modes all take StopTrack).
static __forceinline void SetMusicMode6()
{
    g_musicPlayer.SetModeForwarded(6);
}

struct CB3EffectsManager;
extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00 (its head is a timer: value, limit, state)
struct SModeTimer { float value; float limit; int state; };
#define g_55A120 IN_OBJECT(g_screenMgr, 0xd90, char (*)[])  // 0x0055A120 (placeholder; passed to 0x72A30)
int  NoFlowActive();                    // 0x00167DF0
void FeExitScreen();                    // 0x00073C60
void NotifyLeader();                    // 0x00167EC0
void ReturnToFrontEnd();                // 0x00023BD0
bool __stdcall Func_72A30(void *screen);    // 0x00072A30 (one stack argument, ret 4; realigns the stack)

// FUNCTION: 0x00026050 ?V02@C_vt_003A9170@@UAEXXZ
// w49h 399 -> MATCH: (1) the harness stand-ins of CB3HUDManager::Setup (this=EBX, the esc77 loop recipe) and
// BreakerRefresh (real body over a BreakerId stand-in) now have the game's conventions: `this` stays in EBP;
// (2) the racer-timer loop is `i = 0; if (i < numRacers) do {} while (++i < numRacers)` (the for form unrolls x4);
// (3) the music mode 6 is the forwarded SetMode (the game skips the m_mode == 4 test on the default path);
// (4) `hidden` is declared before the m_52 block (the zero register is shared), m_40 = 4 before Func_72A30.
// The game tests AL after NoFlowActive, hence the (char) cast: its body sets all of EAX (`mov eax,1`), and
// race_003.cpp's definition loses its MATCH as `bool` (0 -> 6, checked 2026-11-22), so it stays int.
// Slot 2 of the single-race modes. State 1: with the intro flag (m_50) the music switches to mode 6
// and, once the front end has released the flows, the race starts (state 2); without it the front
// end screen is left when the music state is 13. State 2: music mode 6, then the view flag.
// State 3: arms the racers' timers (3 s) and ends the race once every local racer has finished
// (hud hidden; laps; or the delay), going to state 4 or 5. State 5: back to the front end.
// Every state ends with the per-racer score update.
void C_vt_003A9170::V02()
{
    CONV_ALIGN_NEED();
    static_cast<CModeSlots *>(static_cast<CB3GameMode *>(this))->Func_27700();
    int numRacers = g_raceState.numRacers;
    int i;
    switch (m_40) {
    case 1:
        if (m_50) {
            SetMusicMode6();
            if (g_4D538C) {
                CStateMachine *flow0 = &g_playerFlows[0];
                flow0->Notify(0xf, 0);
                CStateMachine *flow1 = &g_playerFlows[1];
                flow1->Notify(0xf, 0);
                g_menuFlow.SetState(0x94413E497BA7576Bui64, 0);
                m_40 = 2;
                m_50 = false;
                g_40FC80 = true;
                if (g_game.Is390())
                    g_graphicsManager.SetSplitViews();
                g_752D30 = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
            }
        } else {
            g_musicPlayer.SetModeOol(4);
            if (!m_53) {
                g_menuFlow.SetState(0x94413E532FEFE99Eui64, 0);
                m_53 = true;
                m_54 = false;
            }
            if ((char)NoFlowActive()) {
                if (g_musicPlayer.m_state == 13) {
                    if (!m_54) {
                        FeExitScreen();
                        m_54 = true;
                    }
                }
            }
        }
        break;
    case 2:
        SetMusicMode6();
        if (!RawField<bool>(&g_graphicsManager, 0x63))
            RawField<bool>(&g_graphicsManager, 0x63) = true;
        break;
    case 3:
        SetMusicMode6();
        i = 0;
        if (i < numRacers) {
            do {
                CRacer *r = g_raceState.racers[i];
                if (RawField<float>(r, 0x1350) < 0.0f)
                    RawField<float>(r, 0x1350) = krStartCountdown;
            } while (++i < numRacers);
        }
        if (m_52) {
            float t = g_worldTime - m_44;
            if (t > krShowDelay) {
                g_60EA24 = 1;
                g_audio3EBFD0 = 1.0f;
                m_44 = -1.0f;
                m_52 = false;
            } else if (t > 0.0f) {
                g_60EA24 = 6;
                g_audio3EBFD0 = 0.75f;
            }
        }
        {
            bool allDone = true;
            for (int i = 0; i < g_raceState.numLocal; i++) {
                CRacer *r = &g_raceState.racerPool[i];
                CStateMachine *flow = &g_playerFlows[i];
                if (!RawField<bool>(r, 0x18FA) && RawField<int>(r, 0x134C) == 3) {
                    flow->Notify(0x12, 0);
                    RawField<char>(r, 0x27D9) = 1;
                }
                if (RawField<int>(r, 0x134C) != 3)
                    allDone = false;
            }
            bool finish = allDone;
            if (allDone && !g_noFrontEndReturn) {
                SModeTimer *t = reinterpret_cast<SModeTimer *>(&g_effectsManager);
                if (t->state == 0) {
                    t->value = 0.0f;
                    t->state = 1;
                    t->limit = 0.5f;
                    finish = false;
                } else if (t->state == 1 && !(t->value > t->limit * 0.5f)) {
                    finish = false;
                }
            }
            if (finish) {
                bool hidden = false;
                if (m_52) {
                    g_60EA24 = 1;
                    g_audio3EBFD0 = 1.0f;
                    m_44 = -1.0f;
                    m_52 = false;
                }
                if (!g_noFrontEndReturn && g_raceState.numLocal > 0) {
                    for (int i = 0; i < g_raceState.numLocal; i++) {
                        if ((&g_hudHidden)[i * 0x27E0])
                            hidden = true;
                    }
                }
                if (hidden) {
                    if (RawField<int>(&g_raceState.racerPool[0], 0x1758) < RawField<int>(g_735524, 0x3AC) - 2) {
                        m_51 = true;
                        if (!g_noFrontEndReturn) {
                            g_game.current->owner->Slot7();
                            Func_61FC0(g_463C78);
                            g_menuFlow.SetState(0x94413EA3518C496Cui64, 0);
                        }
                    } else {
                        g_hudManager.m_174 = 0;
                        g_hudManager.Setup();
                        m_40 = 4;
                        Func_72A30(g_55A120);
                        NotifyLeader();
                        BreakerRefresh(&g_breakerState);
                        g_60EA24 = 1;
                        g_audio3EBFD0 = 1.0f;
                        m_44 = -1.0f;
                        m_52 = false;
                        RawField<bool>(&g_game, 0x2E21D) = true;
                        if (!g_noFrontEndReturn) {
                            g_752D80 = true;
                            g_752D81 = true;
                        }
                    }
                } else {
                    m_48 = g_worldTime;
                    m_40 = 5;
                }
            } else if (g_game.feLocalPlayer == -1 && !g_noFrontEndReturn) {
                for (char p = 0; p < 2; p++) {
                    if ((&g_raceViewReset)[p * 0x24]) {
                        if (g_game.input.ButtonAPressed(true, p))
                            RawField<int>(&g_game, 0x2E1E0) = p;
                    }
                }
            }
        }
        break;
    case 5:
        if (g_worldTime - m_48 > krResultTime) {
            m_51 = true;
            if (!g_noFrontEndReturn)
                ReturnToFrontEnd();
            m_40 = 6;
        }
        break;
    }
    for (int i = 0; i < numRacers; i++)
        ScoreUpdate(&g_raceState.racers[i]->progress);
}

// FUNCTION: 0x00026890 ?V04@C_vt_003A9170@@UAEXXZ
void C_vt_003A9170::V04() { m_51 = false; m_40 = 0; m_05 = false; }

// FUNCTION: 0x000268a0
int C_vt_003A9170::Slot13()
{
    CTaskView *owner = (CTaskView *)g_game.current->owner;
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return 10;
        case 1:
            return 6;
        case 2:
            return 15;
        }
    }
    return 10;
}

// FUNCTION: 0x000268d0 ?OnQuit@C_vt_003A9170@@UAEXXZ
// Slot 7 (shared by 0x3A93E8, 0x3A9650, 0x3A9C40).
void C_vt_003A9170::OnQuit()
{
    ChangeState(&g_menuFlow, kState_030, 0);
    m_40 = 3;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0x11, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0x11, 0);
    g_752D30 = false;
    if (!g_752D31 && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    g_40FC80 = false;
}

// FUNCTION: 0x000269a0
void C_vt_003A9170::V06()
{
    g_game.state = 4;
    g_4D538C = false;
    g_752D80 = false;
    m_50 = true;
}

// FUNCTION: 0x000269c0 ?V10@C_vt_003A9170@@UAEHXZ
int C_vt_003A9170::V10() { return 10; }

// FUNCTION: 0x000269d0
bool C_vt_003A9170::V33(int id)
{
    CRacer *racer = g_raceState.racers[id];
    int state = *(int *)((char *)racer + 0x16D8);
    if (state != 1 && state != 2)
        racer->Retire(6);
    g_60EA24 = 1;
    g_audio3EBFD0 = 1.0f;
    m_44 = -1.0f;
    m_52 = false;
    return false;
}

// FUNCTION: 0x00026a30
bool C_vt_003A9170::V09()
{
    m_51 = false;
    m_40 = 3;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0x14, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0x14, 0);
    return true;
}

// The kick of OnV21: its CVec4 sits in an inlined helper, so OnV21's own body holds no aligned object
// (esc44) and Func_111750 keeps racer=EBX (without it: 27).
static __forceinline void KickSlotCar(CSlotCar *car)
{
    CVec4 dir;
    dir = kPartAxisY;
    car->Func_125100(0x10, 0.5f, &dir);
    car->Func_125100(0x80, 1.6f, RawField<char *>(car, 0x204) + 0x20);
}

// FUNCTION: 0x00026a70 ?V21@C_vt_003A9170@@UAEXPAUCRacer@@H@Z
// esc144: MATCH once the 0x111750 stand-in has the game's registers (racer=EBX, mgr=ESI, two own values in EDI/EBP).
// Slot 21 (ret 8): the other car's flags say it was hit hard; flag the racer and kick the slot car.
void C_vt_003A9170::V21(CRacer *racer, int arg)
{
    CRacer *other = (CRacer *)arg;          // q31x: slot 21 hands a racer over as an int
    Func_197920(&racer->progress.opponent->progress, arg);
    unsigned char flags = RawField<unsigned char>(other, 0x174);
    if ((flags & 8) && !(flags & 2)) {
        unsigned char state = RawField<unsigned char>(racer, 0x1353) | 2;
        RawField<bool>(racer, 0x153F) = true;
        RawField<unsigned char>(racer, 0x1353) = state;
        RawField<float>(racer, 0x1538) = g_worldTime;
        CSlotCar *car = Func_111750(&g_carMgr, other, racer, 0);
        KickSlotCar(car);
        m_44 = g_worldTime + krNextStepDelay;
        m_52 = true;
    }
}

// FUNCTION: 0x00026b40 ?V08@C_vt_003A9170@@UAE_NXZ
bool C_vt_003A9170::V08() { return m_51; }

// FUNCTION: 0x00026b50
void C_vt_003A9170::V20(CCarEntity *car)
{
    CRacer *other = car->m_racer;
    if (other->progress.kind == 0) {
        int player = other->progress.playerIndex;
        m_timerB[player] = 4.0f;
        m_timerC[player] = 4.0f;
    }
}

// FUNCTION: 0x00026b90 ?V23@C_vt_003A9048@@UAEXPAUCRacer@@0@Z
void C_vt_003A9048::V23(CRacer *a, CRacer *b) { CModeSlotsBase::V23(a, b); }
// q31x: slot 23 of the 0x3A9170 family, the same body once more; the linker folds the two.
void C_vt_003A9170::V23(CRacer *a, CRacer *b) { CModeSlotsBase::V23(a, b); }

// q31x: slot 18 of 0x3A9170 and 0x3A9650, the body of CModeCRacing's 0x2BFE0 once more; the linker folds the two.
void C_vt_003A9170::OnRacerResult(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
    m_4c[racer->progress.opponent->progress.slot] = RacerPoints(racer->progress.opponent);
}

// FUNCTION: 0x00026ba0 ?V25@C_vt_003A9170@@UAE_NHPAUCCarEntity@@0H@Z
bool C_vt_003A9170::V25(int, CCarEntity *, CCarEntity *, int) { return true; }

// FUNCTION: 0x00026bb0 ?GetQueryValue@C_vt_003A9170@@UAEXHPBUCModeQuery@@PAH@Z
void C_vt_003A9170::GetQueryValue(int, const CModeQuery *query, int *out)
{
    *out = *(const int *)((const char *)query + 0x84);
}

// FUNCTION: 0x00026bd0
void C_vt_003A9170::ResetForRace()
{
    CB3GameMode::ResetForRace();
    for (int i = 0; i < g_raceState.numLocal; i++)
        g_raceState.racerPool[i].progress.startTimer = krFirstStartTimer;
}

// FUNCTION: 0x00026c10 ?Slot63@C_vt_003A9170@@UAE_NXZ
bool C_vt_003A9170::Slot63() { if (m_40 == 4) return true; return false; }

// FUNCTION: 0x00026c20 ?Func_26C20@C_vt_003A9170@@QAEXXZ (m48x 7 -> MATCH, 12 builds: only the session's register was left,
// EDX in the game, EAX in ours; see the call of OnQuit. The inlined copies at 0x25271 / 0x26F51 have it in EAX, the vtable in EDX.)
void C_vt_003A9170::Func_26C20()
{
    m_51 = true;
    g_game.b2E21E = true;
    bool paused = g_noFrontEndReturn;
    if (!paused) {
        void *session = (void *)g_session;
        CB3GameMode *mode = *(CB3GameMode **)((char *)session + 0x1BC);
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
        // m48x, only for the match: mode->OnQuit() (slot 7) through the vtable, with the session as an EDX argument that the callee
        // does not read. It costs no instruction and makes the session want EDX, as in the game; the plain call gives it EAX.
        typedef void (__fastcall *QuitFn)(CB3GameMode *mode, void *unused);
        (*(QuitFn **)mode)[7](mode, session);
#else
        mode->OnQuit();
#endif
        Func_61FC0(&g_463C78);
        g_menuFlow.SetState(kStateRacePause, 0);
    }
    if (g_session && (void *)g_session == (void *)&g_game.crashSetup2P)
        g_graphicsManager.SetSplitViews();
    g_752D80 = false;
    g_752D81 = false;
}
// ==== end of data ====
