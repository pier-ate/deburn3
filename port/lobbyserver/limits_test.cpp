// Test of the game client's reader for game records (LobbyApiGameDecode 0x216810) with counts that a lying server could send.
// Built and run by tools/test_lobbylimits.py with the PC version's lobbyapi.cpp and tagfield.cpp; neither the server nor the
// game contains this file. Exit code: the number of cases that failed.
#include <stdio.h>
#include <string.h>
#include <string>
#include "eaonline/lobbyroom.h"

extern "C" void LobbyApiGameDecode(LobbyApiGameT *pRoom, const char *pRecord);
extern "C" unsigned int NetTimeGetSeconds(void) { return 1; }       // for a record without WHEN

static const unsigned char kGuard = 0xA5;
static struct { LobbyApiGameT game; unsigned char behind[0x20000]; } s_block;

static std::string Record(const char *pCount, const char *pParts, int iPlayers, int iParts)
{
    std::string r = std::string("IDENT=7\nNAME=Game\nSYSFLAGS=0\n") + pCount + "MINSIZE=2\nMAXSIZE=8\n" + pParts + "SEED=5\nSESS=s\n";
    for (int i = 0; i < iPlayers; i++) {
        std::string n = std::to_string(i);
        r += "OPID" + n + "=" + std::to_string(100 + i) + "\nOPPO" + n + "=P" + n + "\nADDR" + n + "=10.0.0.1\nOPPARAM" + n + "=x\n";
    }
    for (int i = 0; i < iParts; i++)
        r += "PARTSIZE" + std::to_string(i) + "=" + std::to_string(50 + i) + "\nPARTPARAMS" + std::to_string(i) + "=y\n";
    return r;
}

static int Case(const char *pTitle, const std::string &r, int iCount, int iParts)
{
    memset(&s_block, kGuard, sizeof(s_block));
    LobbyApiGameDecode(&s_block.game, r.c_str());

    int iTouched = 0;
    for (unsigned char b : s_block.behind)
        iTouched += b != kGuard;
    const LobbyApiGameT &g = s_block.game;
    bool ok = iTouched == 0 && g.iCount == iCount && g.iNumPart == iParts && g.iIdent == 7 && g.iSeed == 5 && g.iMaxSize == 8;
    for (int i = 0; ok && i < iCount; i++)
        ok = g.aOpp[i].iId == 100 + i && strcmp(g.aOpp[i].aName, ("P" + std::to_string(i)).c_str()) == 0;
    for (int i = 0; ok && i < iParts; i++)
        ok = g.aPart[i].iSize == 50 + i;
    printf("%s %s: %d players, %d parts, %d bytes written behind the record\n", ok ? "ok  " : "FAIL", pTitle, g.iCount, g.iNumPart, iTouched);
    return !ok;
}

int main()
{
    int iFailed = 0;
    iFailed += Case("2 players", Record("COUNT=2\n", "NUMPART=0\n", 2, 0), 2, 0);
    iFailed += Case("full game", Record("COUNT=8\n", "NUMPART=2\n", 8, 2), 8, 2);
    iFailed += Case("no counts", Record("", "", 0, 0), 0, 0);
    iFailed += Case("9 players", Record("COUNT=9\n", "NUMPART=0\n", 9, 0), 8, 0);
    iFailed += Case("200 players", Record("COUNT=200\n", "NUMPART=0\n", 200, 0), 8, 0);
    iFailed += Case("3 parts", Record("COUNT=8\n", "NUMPART=3\n", 8, 3), 8, 2);
    iFailed += Case("negative counts", Record("COUNT=-5\n", "NUMPART=-1\n", 0, 0), 0, 0);
    iFailed += Case("the count sent twice", Record("COUNT=2\nCOUNT=200\n", "NUMPART=0\n", 200, 0), 2, 0);
    return iFailed;
}
