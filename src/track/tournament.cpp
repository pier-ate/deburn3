// Crash Party (CB3TurnBasedCrashChallenge, vtable 0x003AA0F8): the players at one console hand on the pad and take turns on a list of
// crash events. A round is one event, which every player (in split screen, g_splitScreenStage, every pair) drives once; the totals of all
// rounds give the running order. SetupCrashParty (game/eventrecords.cpp) fills in the events, the rounds and the players.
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
#include "core/inobject.h"
#include <string.h>
#include "assets/idlist.h"
#include "frontend/menuflow.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "track/series.h"
#include "track/crashtournament.h"

#include "track/racetasks.h"            // CB3TurnBasedCrashChallenge

#define g_replayRunning IN_OBJECT(g_world, 0x144332, bool *)  // 0x00752D32
#define g_tourEvent IN_OBJECT(g_eventRequest, 0x140, CgsID *)  // 0x00463C30
#define g_tourTrack IN_OBJECT(g_eventRequest, 0xe8, CgsID *)  // 0x00463BD8
#define g_tourPairs IN_OBJECT(g_eventRequest, 0x174, bool *)  // 0x00463C64
#define g_onlineCarId IN_OBJECT(g_eventRequest, 0x80, int *)  // 0x00463B70
#define g_tourCarIds IN_OBJECT(g_onlineCarId, 0, CgsID (*)[])  // 0x00463B70
#define g_tourCarColours IN_OBJECT(g_eventRequest, 0xc0, int (*)[])  // 0x00463BB0

// ONLY-MATCHING: nothing reads this variable, but without it the code of 0xB4B10 and 0xF31E0 changes in the whole-program link.
__declspec(selectany) void *volatile g_linkEscapeTour[] = { &g_tourPairs };

// Slots 0 and 2 are both this and nothing else, so the linker keeps one body (the table has 0x2D7B0 twice).
__forceinline void CB3TurnBasedCrashChallenge::Clear()
{
    m_type = 2;                         // CHALLENGETYPE_CRASH_TOURNAMENT
    m_started = false;
    for (int r = 0; r < kTourRounds; r++) {
        m_events[r] = 0;
        m_tracks[r] = 0;
    }
    for (int i = 0; i < kTourPlayers; i++) {
        m_score[i] = 0;
        m_total[i] = 0;
        m_carsCrashed[i] = 0;
        m_order[i] = i;
        m_lastOrder[i] = i;
    }
    m_round = 0;
    m_player = 0;
    m_numRounds = 0;
    m_numPlayers = 0;
}

// Must stay in front of slot 0, so that the linker keeps that copy.
void CB3TurnBasedCrashChallenge::Release()
{
    Clear();
}

// FUNCTION: 0x0002d7b0
void CB3TurnBasedCrashChallenge::Construct()
{
    Clear();
}

// FUNCTION: 0x0002d880
// Called before each turn; only the first time it clears the scores.
bool CB3TurnBasedCrashChallenge::Prepare()
{
    if (m_started)
        return true;
    for (int i = 0; i < kTourPlayers; i++) {
        m_score[i] = 0;
        m_total[i] = 0;
        m_carsCrashed[i] = 0;
        m_order[i] = i;
        m_lastOrder[i] = i;
    }
    m_round = 0;
    m_player = 0;
    m_started = true;
    return true;
}

void CB3TurnBasedCrashChallenge::Destruct()
{
}

void CB3TurnBasedCrashChallenge::Update()
{
}

// FUNCTION: 0x0002d8f0
// Scores the turn (both players' results in split screen) and, after the last turn of a round, re-sorts the running order.
void CB3TurnBasedCrashChallenge::OnChallengeFinishDriving()
{
    bool split = g_game.current && g_game.current == &g_splitScreenStage;
    m_score[m_player] = g_raceState.racerPool[0].progress.finalScore.crashTotal;
    m_carsCrashed[m_player] += g_raceState.racerPool[0].progress.finalScore.carsCrashed;
    if (split) {
        m_score[m_player] += g_raceState.racerPool[1].progress.finalScore.crashTotal;
        m_carsCrashed[m_player] += g_raceState.racerPool[1].progress.finalScore.carsCrashed;
    }
    m_total[m_player] += m_score[m_player];
    unsigned char turns = m_numPlayers;
    if (split)
        turns >>= 1;
    if (m_player + 1 >= turns) {
        bool sorted;
        do {
            sorted = true;
            for (int i = 1; turns > i; i++) {
                long behind = m_order[i];
                char ahead = m_order[i - 1];
                if (m_total[ahead] < m_total[behind]) {
                    m_order[i] = ahead;
                    m_order[i - 1] = behind;
                    sorted = false;
                }
            }
        } while (!sorted);
    }
}

// FUNCTION: 0x0002d9f0
// What comes next: the next player's turn, or the first player's in the next round, or the front end.
void CB3TurnBasedCrashChallenge::OnEndOfChallenge()
{
    unsigned char turns;
    if (g_game.current && g_game.current == &g_splitScreenStage)
        turns = m_numPlayers >> 1;
    else
        turns = m_numPlayers;
    if (++m_player >= turns) {
        for (int i = 0; i < kTourPlayers; i++)
            m_lastOrder[i] = m_order[i];
        if (++m_round < m_numRounds) {
            m_player = 0;
        } else {
            SeriesFinish();
            return;
        }
    }
    LoadRace();
}

// FUNCTION: 0x0002dab0
// Starts the whole tournament again from the first event, with no scores.
void CB3TurnBasedCrashChallenge::OnChallengeRestart()
{
    m_round = 0;
    m_player = 0;
    for (int i = 0; i < kTourPlayers; i++) {
        m_score[i] = 0;
        m_total[i] = 0;
        m_carsCrashed[i] = 0;
        m_order[i] = i;
        m_lastOrder[i] = i;
    }
    g_tourEvent = m_events[m_round];
    g_tourTrack = m_tracks[m_round];
    LoadRace();
}

// Starts loading the next turn: the round's event and track, with the car and colour the player (or the pair) has chosen.
// FUNCTION: 0x0002db60
void CB3TurnBasedCrashChallenge::LoadRace()
{
    SRaceSetupData *setup = &g_game.current->setup;
    setup->event = m_events[m_round];
    setup->track = m_tracks[m_round];
    g_tourEvent = setup->event;
    g_tourTrack = setup->track;
    g_game.trackList.GetTrackPath(setup->trackPath, g_game.trackList.ids[g_game.trackList.Find(m_tracks[m_round])]);
    strcat(setup->trackPath, g_gameDataFile);
    if (g_tourPairs) {
        unsigned char player = m_player * 2;
        setup->CarId(0) = g_tourCarIds[player];
        setup->colours[0] = g_tourCarColours[player];
        player++;
        setup->CarId(1) = g_tourCarIds[player];
        setup->colours[1] = g_tourCarColours[player];
    } else {
        setup->CarId(0) = g_tourCarIds[m_player];
        setup->colours[0] = g_tourCarColours[m_player];
    }
    ChangeState(&g_menuFlow, kStateLoading, 0);
    g_game.state = GAMESTATE_NEXT_TRACK;
    g_replayRunning = false;
}
