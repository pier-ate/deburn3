// PC port partial override of src/eaonline/lobbyapi.cpp (the EA SDK's LobbyApi; pc-port.md "Port build": the
// src/ TU is included through PORT_ORIGINAL_TU unchanged).
//
// on1: the lobby protocol's version tag (docs/research/pc-port-online.md "Version tag"), so deburn3 never meets
// a lobby server or client of another port of this game (no cross-play with takedawn, user decision 2026-11-28):
// - LobbyApiCreate adds `DEBURN=<protocol>` to the title's VERS record (CLobbyClient::Func_1B9480 0x1B9480 builds
//   VERS SKU SLUS LANG FROM MID). The SDK sends that record as the '@dir' request to the redirector and as part of
//   every 'auth' / 'acct' / 'pass' request, so the server sees the tag in the client's first record.
// - The redirector's '@dir' reply must carry the same field: one without it is replaced, as LobbyApiUpdate reads it
//   (ProtoAriesPeek), by a reply without a server address and with a DOWN text, which the SDK reports as kind 3
//   'disc' 'down' (the game's "cannot connect" path).
#include <port/online.h>
#include <stdio.h>
#include <string.h>

#define LobbyApiCreate LobbyApiCreate_Xbox
#define ProtoAriesPeek PortLobbyAriesPeek
#include PORT_ORIGINAL_TU
#undef LobbyApiCreate
#undef ProtoAriesPeek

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
    return LobbyApiCreate_Xbox(aVers, iArg2, iArg3);
}

int PortLobbyAriesPeek(ProtoAriesT *pAries, unsigned int *pKind, unsigned int *pType, char **ppData)
{
    static char s_aRefused[] = "DOWN=\"not a deburn3 lobby server (no " PORT_LOBBY_TAG "=" PORT_LOBBY_PROTOCOL ")\"";
    int iLen = ProtoAriesPeek(pAries, pKind, pType, ppData);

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
