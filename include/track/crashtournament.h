// CCrashTournamentTurn: the round and the turn of the crash tournament. It is a second view of the tournament task,
// CB3TurnBasedCrashChallenge (track/racetasks.h), in the same memory: CB3Game::crashTournament (g_game+0x2E0D0, 0x004D5270).
#ifndef TRACK_CRASHTOURNAMENT_H
#define TRACK_CRASHTOURNAMENT_H

// Where a tournament on one console stands: the players hand on the pad after each turn, and a round is over when all have had one.
struct CCrashTournamentTurn
{
    char          pad00[0xb0];
    unsigned char current[2];               // +0xB0 the round and the player whose turn it is (m_round, m_player)
    unsigned char count[2];           // +0xB2 how many there are of each (m_numRounds, m_numPlayers)

    bool IsLastTurn();                 // 0x0002DD30 (this=ECX) the last turn of the round
};

#endif
