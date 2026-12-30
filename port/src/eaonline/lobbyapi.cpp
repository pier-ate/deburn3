// PC port partial override of src/eaonline/lobbyapi.cpp (the EA SDK's LobbyApi; pc-port.md "Port build": the
// src/ TU is included through PORT_ORIGINAL_TU unchanged).
//
// on1: the lobby protocol's version tag (docs/research/pc-port-online.md "Version tag"), so deburn3 never meets
// a lobby server or client of another port of this game (no cross-play with takedawn, user decision 2026-11-28):
// - LobbyApiCreate adds `DEBURN=<protocol>` to the title's VERS record (CLobbyClient::Prepare 0x1B9480 builds
//   VERS SKU SLUS LANG FROM MID). The SDK sends that record as the '@dir' request to the redirector and as part of
//   every 'auth' / 'acct' / 'pass' request, so the server sees the tag in the client's first record.
// - The redirector's '@dir' reply must carry the same field: one without it is replaced, as LobbyApiUpdate reads it
//   (ProtoAriesPeek), by a reply without a server address and with a DOWN text, which the SDK reports as kind 3
//   'disc' 'down' (the game's "cannot connect" path).
// on3: peer UDP ports (pc-port-online.md "Two instances on one PC (on3)"): the VERS record also carries `DBUDP=<our
// race socket's wire port>`, and every game record read through ProtoAriesPeek registers the other players'
// (ADDRn, DBUDPn) with the race socket's port map (port/online/xonline.cpp PortNetSetPeer).
//
// A bug of the original: LobbyApiGameDecode 0x216810 reads as many players (COUNT) and parts (NUMPART) of a game as the
// server says into arrays of 8 and 2. PortLobbyFind / PortLobbyNumber, which this file's reads go through, limit both
// numbers, so the loops and everything that reads the record later stay inside. A room's COUNT (the 'move' and 'room'
// replies) may be higher and stays: only a game's follows SYSFLAGS. Test: tools/test_lobbylimits.py.
#include <port/online.h>
#include <stdio.h>
#include <string.h>
#include "eaonline/lobbygame.h"
#include "eaonline/tagfield.h"

static const char *PortLobbyFind(const char *pRecord, const char *pName);
static int PortLobbyNumber(const char *pData, int iDefval);

#define LobbyApiCreate LobbyApiCreate_Xbox
#define ProtoAriesPeek PortLobbyAriesPeek
#define TagFieldFind PortLobbyFind
#define TagFieldGetNumber PortLobbyNumber
#include PORT_ORIGINAL_TU
#undef LobbyApiCreate
#undef ProtoAriesPeek
#undef TagFieldFind
#undef TagFieldGetNumber

static const char *s_pLobbyField = "";          // the field looked up last, and the one before it
static const char *s_pLobbyFieldBefore = "";

static const char *PortLobbyFind(const char *pRecord, const char *pName)
{
    s_pLobbyFieldBefore = s_pLobbyField;
    s_pLobbyField = pName;
    return TagFieldFind(pRecord, pName);
}

// called with what PortLobbyFind just returned
static int PortLobbyNumber(const char *pData, int iDefval)
{
    const LobbyApiGameT *pGame = 0;             // for the sizes only
    int iValue = TagFieldGetNumber(pData, iDefval);
    int iMost;

    if (strcmp(s_pLobbyField, "COUNT") == 0 && strcmp(s_pLobbyFieldBefore, "SYSFLAGS") == 0)
        iMost = sizeof(pGame->aOpp) / sizeof(pGame->aOpp[0]);
    else if (strcmp(s_pLobbyField, "NUMPART") == 0)
        iMost = sizeof(pGame->aPart) / sizeof(pGame->aPart[0]);
    else
        return iValue;
    if (iValue >= 0 && iValue <= iMost)
        return iValue;
    fprintf(stderr, "deburn3: online: the server sent a game with %s=%d, limited to 0..%d\n", s_pLobbyField, iValue, iMost);
    return iValue < 0 ? 0 : iMost;
}

extern "C" {

int ProtoAriesPeek(ProtoAriesT *pAries, unsigned int *pKind, unsigned int *pType, char **ppData);   // 0x221C60
LobbyApiT *LobbyApiCreate(const char *pVers, int iArg2, int iArg3);                                 // 0x216E10

LobbyApiT *LobbyApiCreate(const char *pVers, int iArg2, int iArg3)
{
    char aVers[0x200];

    aVers[0] = 0;
    if (pVers != 0)
    {
        if (strchr(pVers, '=') != 0)
            TagFieldCopyStr(aVers, sizeof(aVers), pVers);
        else
            TagFieldSetString(aVers, sizeof(aVers), "VERS", pVers);
    }
    TagFieldSetString(aVers, sizeof(aVers), PORT_LOBBY_TAG, PORT_LOBBY_PROTOCOL);
    // on3: our race socket's wire port, which the server hands to the other players as DBUDPn
    TagFieldSetNumber(aVers, sizeof(aVers), PORT_LOBBY_UDPFIELD, PortNetLocalPort());
    return LobbyApiCreate_Xbox(aVers, iArg2, iArg3);
}

// on3: the players of a game record ('+agm', '+gam', '+ses', the 'gget' reply: OPPOn / ADDRn / DBUDPn) other than
// ourselves, registered with the race socket's port map (port/online/xonline.cpp PortNetSetPeer)
// on5: with the server's virtual addresses, ADDRn is the player's virtual address and DBADDRn its real one
// (PORT_LOBBY_ADDRFIELD); the room's user rows ('+usr': N, A, DBADDR, DBUDP) are registered too, as the peer
// lookups read the room's user list (CLobbyClient::GetMachineAddress 0x1BD970)
static void PortLobbyPeers(const char *pRecord)
{
    const char *pSelf = PortOnlineLobbyName()[0] ? PortOnlineLobbyName() : PortOnlineName();
    if (TagFieldFind(pRecord, "ADDR0") == 0)
    {
        char aName[16];
        if (TagFieldFind(pRecord, PORT_LOBBY_UDPFIELD) == 0 || TagFieldFind(pRecord, "A") == 0)
            return;
        TagFieldGetString(TagFieldFind(pRecord, "N"), aName, sizeof(aName), "");
        unsigned int uAddr = TagFieldGetAddress(TagFieldFind(pRecord, "A"), 0);
        unsigned int uReal = TagFieldGetAddress(TagFieldFind(pRecord, PORT_LOBBY_ADDRFIELD), 0);
        int iPort = TagFieldGetNumber(TagFieldFind(pRecord, PORT_LOBBY_UDPFIELD), 0);
        if (aName[0] != 0 && uAddr != 0 && iPort != 0 && _stricmp(aName, pSelf) != 0)
            PortNetSetPeer(uAddr, uReal, iPort, aName);
        return;
    }
    int iCount = TagFieldGetNumber(TagFieldFind(pRecord, "COUNT"), 0);
    for (int i = 0; i < iCount && i < 8; i++)
    {
        char aName[32], aField[16], aOppo[16];
        snprintf(aField, sizeof(aField), "OPPO%d", i);
        TagFieldGetString(TagFieldFind(pRecord, aField), aOppo, sizeof(aOppo), "");
        snprintf(aField, sizeof(aField), "ADDR%d", i);
        unsigned int uAddr = TagFieldGetAddress(TagFieldFind(pRecord, aField), 0);
        snprintf(aField, sizeof(aField), PORT_LOBBY_ADDRFIELD "%d", i);
        unsigned int uReal = TagFieldGetAddress(TagFieldFind(pRecord, aField), 0);
        snprintf(aField, sizeof(aField), PORT_LOBBY_UDPFIELD "%d", i);
        int iPort = TagFieldGetNumber(TagFieldFind(pRecord, aField), 0);
        snprintf(aName, sizeof(aName), "%s", aOppo);
        if (uAddr == 0 || iPort == 0 || _stricmp(aName, pSelf) == 0)
            continue;
        PortNetSetPeer(uAddr, uReal, iPort, aName);
    }
}

// on5: the name the server signed us in as (pc-port-online.md "The online name (on5)"). deburn3-lobby appends a
// number to a name already signed in ("BURNOUT" -> "BURNOUT2") and returns it as the 'auth' reply's NAME. The SDK
// takes it for the 'pers' request (LobbySessionOnReply 0x21B2A0 keeps NAME as the GTAG it sends), but the game's
// CLobbyClient keeps the name it asked for: Login 0x1BA7E0 copies it to m_userName (+0x3A8) and m_gameName + 0x40,
// and IsGameOwner / the player lists compare game records against m_userName. So both copies take the server's
// name here, before any game record arrives (g_netSession.m_lobby = CLobbyClient at 0x57BCFC: g_lobbyAddrText
// 0x57C0F8 is its +0x3FC).
static void PortLobbySignedIn(const char *pRecord)
{
    char aName[16];
    // on6: the token of our NAT signalling connection (port/online/nat.cpp)
    char aToken[64];
    TagFieldGetString(TagFieldFind(pRecord, PORT_LOBBY_NATFIELD), aToken, sizeof(aToken), "");
    if (aToken[0] != 0)
        PortNatSignedIn(aToken);
    TagFieldGetString(TagFieldFind(pRecord, "NAME"), aName, sizeof(aName), "");
    if (aName[0] == 0 || strcmp(aName, PortOnlineLobbyName()) == 0)
        return;
    PortOnlineSetLobbyName(aName);
    char *pClient = (char *)(uintptr_t)0x57BCFC;
    char *pUserName = pClient + 0x3A8;
    if (strcmp(pUserName, aName) != 0)
    {
        fprintf(stderr, "deburn3: online: the server signed us in as '%s' (asked for '%s')\n", aName, pUserName);
        snprintf(pUserName, 0x20, "%s", aName);
        strncpy(pClient + 0x348 + 0x40, aName, 0x20);
    }
    else
    {
        fprintf(stderr, "deburn3: online: the server signed us in as '%s'\n", aName);
    }
}

int PortLobbyAriesPeek(ProtoAriesT *pAries, unsigned int *pKind, unsigned int *pType, char **ppData)
{
    static char s_aRefused[] = "DOWN=\"not a deburn3 lobby server (no " PORT_LOBBY_TAG "=" PORT_LOBBY_PROTOCOL ")\"";
    int iLen = ProtoAriesPeek(pAries, pKind, pType, ppData);

    if (iLen > 0 && ppData != 0 && *ppData != 0 && pType != 0 && *pType == 0 && pKind != 0 && *pKind == 'auth')
        PortLobbySignedIn(*ppData);
    if (iLen > 0 && ppData != 0 && *ppData != 0 && pType != 0 && *pType == 0 && pKind != 0 && *pKind != '@dir')
        PortLobbyPeers(*ppData);
    if (iLen >= 0 && pKind != 0 && *pKind == '@dir' && ppData != 0)
    {
        char aTag[16];

        TagFieldGetString(TagFieldFind(*ppData, PORT_LOBBY_TAG), aTag, sizeof(aTag), "");
        if (strcmp(aTag, PORT_LOBBY_PROTOCOL) != 0)
        {
            fprintf(stderr, "deburn3: online: the lobby server's '@dir' has no %s=%s: refused\n", PORT_LOBBY_TAG,
                    PORT_LOBBY_PROTOCOL);
            *ppData = s_aRefused;
            return (int)strlen(s_aRefused);
        }
    }
    return iLen;
}

}
