// The lobby library's record of a game (not of a chat room), on its own so that the game's lobby client (cg1/lobbyclient.h) can hold one
// without the library's other declarations.
#ifndef EAONLINE_LOBBYGAME_H
#define EAONLINE_LOBBYGAME_H

// LobbyApiGameDecode 0x216810 output (0x4E0 bytes): the record of a game that the server sends, with its players (aOpp)
typedef struct LobbyApiOppT
{
    int iId;                    // +0x00 OPIDn
    char aName[0x10];           // +0x04 OPPOn
    unsigned int uAddr;         // +0x14 ADDRn
    unsigned int uLAddr;        // +0x18 LADDRn
    char aMAddr[0x1C];          // +0x1C MADDRn
    int iPart;                  // +0x38 OPPARTn
    int iFlag;                  // +0x3C OPFLAGn
    char aParam[0x24];          // +0x40 OPPARAMn
} LobbyApiOppT;

typedef struct LobbyApiPartT
{
    int iSize;                  // +0x00 PARTSIZEn
    char aParams[0x24];         // +0x04 PARTPARAMSn
} LobbyApiPartT;

typedef struct LobbyApiGameT
{
    int iIdent;                 // +0x000 IDENT
    char aName[0x24];           // +0x004 NAME
    char aSelf[0x10];           // +0x028 SELF
    char aHost[0x10];           // +0x038 HOST
    int iRoom;                  // +0x048 ROOM
    char aSess[0x40];           // +0x04C SESS (or "<opp0>-<opp1>-<when>")
    char aParams[0x84];         // +0x08C PARAMS
    int iCustFlags;             // +0x110 CUSTFLAGS
    int iSysFlags;              // +0x114 SYSFLAGS
    int iMinSize;               // +0x118 MINSIZE
    int iMaxSize;               // +0x11C MAXSIZE
    int iSeed;                  // +0x120 SEED
    unsigned int uWhen;         // +0x124 WHEN
    char aAuth[0x40];           // +0x128 AUTH
    int iNumPart;               // +0x168 NUMPART
    LobbyApiPartT aPart[2];     // +0x16C
    int iCount;                 // +0x1BC COUNT
    LobbyApiOppT aOpp[8];       // +0x1C0 COUNT entries (nothing tests that the server's COUNT is at most 8)
} LobbyApiGameT;

#endif
