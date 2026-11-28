// EA online SDK: LobbySession (.text 0x21AFE0-0x21B830, config/tu_split_eaonline.csv ea9). Non-/GL C (tools/srcsets.py).
// A session is the lobby client's state machine record: a small state stack plus the pending request.
#ifndef EAONLINE_LOBBYSESSION_H
#define EAONLINE_LOBBYSESSION_H

#ifdef __cplusplus
extern "C" {
#endif

struct LobbySessionT;
// completion callback of a pending request: (session, request state, result 2 = ok / 3 = failed, user)
typedef void (*LobbySessionCbT)(struct LobbySessionT *pSession, int iState, int iResult, void *pUser);

typedef struct LobbySessionT
{
    void *pApi;                 // +0x00 LobbyApi object (the EA lobby connection)
    char aUnk04[0x18];          // +0x04
    int aState[16];             // +0x1C state stack; aState[iDepth] is the current state (index 0 = idle)
    int iDepth;                 // +0x5C top of aState (0..15)
    int iStatus;                // +0x60 1 = running, 2 = ok, 3 = failed
    int iUnk64;                 // +0x64 -1 = request finished
    int hReq68;                 // +0x68 LobbyApi request handle
    int hReq6C;                 // +0x6C LobbyApi request handle
    int hReq70;                 // +0x70 LobbyApi request handle (0x21B2A0's send)
    int iPending;               // +0x74 state the callback waits for (-1 none)
    LobbySessionCbT pCallback;  // +0x78
    void *pUser;                // +0x7C
    char aUnk80[0x294 - 0x80];  // +0x80
    int iInfo294;               // +0x294
    int iInfo298;               // +0x298
    char aName[0x200];          // +0x29C
    char aUnk49C[0x8F6 - 0x49C];
} LobbySessionT;

typedef struct LobbySessionInfoT
{
    int aUnk00[2];
    int iInfo294;               // +0x08
    int iInfo298;               // +0x0C
    char *pName;                // +0x10 -> LobbySessionT::aName
} LobbySessionInfoT;

void LobbySessionDestroy(LobbySessionT *pSession);                                  // 0x21B0A0
int  LobbySessionGetResult(LobbySessionT *pSession, int iState);                    // 0x21B0D0
int  LobbySessionGetState(LobbySessionT *pSession);                                 // 0x21B0F0
void LobbySessionGetInfo(LobbySessionT *pSession, LobbySessionInfoT *pInfo);        // 0x21B100
void LobbySessionPoll(int iA, int iB, LobbySessionT *pSession);                     // 0x21B140
void LobbySessionSetState(LobbySessionT *pSession, int iState, int iAdvance);       // 0x21B1A0

#ifdef __cplusplus
}
#endif

#endif
