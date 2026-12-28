// EA online SDK: LobbySession (0x21AE50-0x21B830): the steps of connecting to the lobby server and signing in.
// The state on top of a small stack is the step the session is in: 0 nothing, 1 connect, 2 sign in, 3 the terms of service
// have to be accepted, 4 the questions about mail and sharing answered, 5 the account is signed in elsewhere, 6 signed in.
// The caller does a step with LobbySessionSend.
#ifndef EAONLINE_LOBBYSESSION_H
#define EAONLINE_LOBBYSESSION_H

#ifdef __cplusplus
extern "C" {
#endif

struct LobbySessionT;
// called when a step has ended: (session, the step, 3 = done, the session is in another state now / 2 = failed, user)
typedef void (*LobbySessionCbT)(struct LobbySessionT *pSession, int iState, int iResult, void *pUser);

typedef struct LobbySessionT
{
    void *pApi;                 // +0x00 LobbyApi object (the EA lobby connection)
    int iUnk04;                 // +0x04
    int iUnk08;                 // +0x08 second argument of LobbySessionCreate: the message table (LobbySessionMessages 0x36F228); never read
    char aUnk0C[0x10];          // +0x0C
    int aState[16];             // +0x1C state stack; aState[iDepth] is the current state (index 0 = nothing)
    int iDepth;                 // +0x5C top of aState (0..15)
    int iStatus;                // +0x60 the current step: 0 = waits for LobbySessionSend, 1 = running, 2 = failed
    int iUnk64;                 // +0x64 why it failed: -1 = the server refused, 0 = disconnected
    int hReq68;                 // +0x68 no request: the id of the handler LobbySessionOnMsg
    int hReq6C;                 // +0x6C no request: the id of the handler LobbySessionPoll
    int hReq70;                 // +0x70 id of the last request ('auth' or 'pers')
    int iPending;               // +0x74 state whose end the callback is to hear of (-1 none)
    LobbySessionCbT pCallback;  // +0x78
    void *pUser;                // +0x7C
    char aUnk80[0x20C - 0x80];  // +0x80 the account's personas (LobbyPersonaListT)
    char aGtag[0x294 - 0x20C];  // +0x20C gamer tag sent as GTAG when cFlag8F5 is 1; nothing here sets it
    int iInfo294;               // +0x294 always 0
    int iInfo298;               // +0x298 the last message's 4cc error, 0 = none
    char aName[0x200];          // +0x29C no name: the last message's record
    char aUnk49C[0x6D4 - 0x49C]; // +0x49C the account's name
    char aRequest[0x200];       // +0x6D4 the 'auth' request; later steps add to it and send it again
    char aUnk8D4[0x8F5 - 0x8D4]; // +0x8D4 the text sent as CDEV: a hash that the server's CPAT asked for
    char cFlag8F5;              // +0x8F5 1 = sign in as soon as connected; nothing here sets it
    char aUnk8F6[0x8F8 - 0x8F6];
} LobbySessionT;

typedef struct LobbySessionMsgT  // LobbyApiEventT under another name
{
    char aUnk00[8];
    int iType;                  // +0x08 4cc ('conn', 'disc')
    int iCode;                  // +0x0C 0 or the 4cc of an error
    const char *pText;          // +0x10 the message's record, may be 0
} LobbySessionMsgT;

typedef struct LobbySessionInfoT
{
    int aUnk00[2];
    int iInfo294;               // +0x08
    int iInfo298;               // +0x0C the last error
    char *pName;                // +0x10 the last message's record (LobbySessionT::aName)
} LobbySessionInfoT;

void LobbySessionDestroy(LobbySessionT *pSession);                                  // 0x21B0A0
int  LobbySessionGetResult(LobbySessionT *pSession, int iState);                    // 0x21B0D0
int  LobbySessionGetState(LobbySessionT *pSession);                                 // 0x21B0F0
void LobbySessionGetInfo(LobbySessionT *pSession, LobbySessionInfoT *pInfo);        // 0x21B100
void LobbySessionPoll(int iA, int iB, LobbySessionT *pSession);                     // 0x21B140
void LobbySessionSetState(LobbySessionT *pSession, int iState, int iAdvance);       // 0x21B1A0
void LobbySessionOnMsg(void *pApi, LobbySessionMsgT *pMsg, LobbySessionT *pSession);  // 0x21B470 (handler 3)
LobbySessionT *LobbySessionCreate(void *pApi, int iArg);                            // 0x21B560
int  LobbySessionSend(LobbySessionT *pSession, int iState, const char *pParam, LobbySessionCbT pCallback, void *pUser);  // 0x21B5D0
void LobbySessionTransition(LobbySessionT *pSession, int iEvent);                   // 0x21B7D0

#ifdef __cplusplus
}
#endif

#endif
