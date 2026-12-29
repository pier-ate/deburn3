// EA online SDK: LobbySession (0x21AE50-0x21B830): the steps of connecting to the lobby server and signing in.
// The state on top of a small stack is the step the session is in (LOBBYSESSION_..). The caller does a step with
// LobbySessionSend.
#ifndef EAONLINE_LOBBYSESSION_H
#define EAONLINE_LOBBYSESSION_H

#ifdef __cplusplus
extern "C" {
#endif

struct LobbySessionT;
struct LobbyApiEventT;      // lobbyapi.h

// the states of a session (LobbySessionT::aState)
enum
{
    LOBBYSESSION_NONE = 0,          // the bottom of the stack
    LOBBYSESSION_CONNECT = 1,       // to be connected
    LOBBYSESSION_SIGN_IN = 2,       // to be signed in
    LOBBYSESSION_TERMS = 3,         // the terms of service have to be accepted: the server refused with 'tosa'
    LOBBYSESSION_SHARE = 4,         // the questions about mail and sharing have to be answered: refused with 'shar'
    LOBBYSESSION_DUPLICATE = 5,     // the sign-in was refused with 'dupl' (elsewhere the server says so of a name that is taken)
    LOBBYSESSION_SIGNED_IN = 6,
    LOBBYSESSION_STATES = 7,
    LOBBYSESSION_BACK = 0x1000      // no state: goes back to the one below (LobbySessionSetState, LobbySessionTransition)
};

// how a step is going (LobbySessionT::iStatus, LobbySessionGetResult, the callback)
enum
{
    LOBBYSTEP_WAITS = 0,            // for LobbySessionSend
    LOBBYSTEP_RUNNING = 1,
    LOBBYSTEP_FAILED = 2,
    LOBBYSTEP_DONE = 3              // the session is in another state now; never in iStatus
};

// called when a step has ended: (session, the step, LOBBYSTEP_DONE or LOBBYSTEP_FAILED, user)
typedef void (*LobbySessionCbT)(struct LobbySessionT *pSession, int iState, int iResult, void *pUser);

typedef struct LobbySessionT
{
    void *pApi;                 // +0x00 LobbyApi object (the EA lobby connection)
    int iUnk04;                 // +0x04
    int iMessages;              // +0x08 second argument of LobbySessionCreate: the message table (LobbySessionMessages 0x36F228); never read
    char aUnk0C[0x10];          // +0x0C
    int aState[16];             // +0x1C state stack; aState[iDepth] is the current state (index 0 = nothing)
    int iDepth;                 // +0x5C top of aState (0..15)
    int iStatus;                // +0x60 how the current step is going, LOBBYSTEP_..
    int iError;                 // +0x64 why it failed: -1 = the server refused, 0 = disconnected
    int iMsgHandler;            // +0x68 the id of the handler LobbySessionOnMsg
    int iPollHandler;           // +0x6C the id of the handler LobbySessionPoll
    int iRequest;               // +0x70 id of the last request ('auth' or 'pers')
    int iPending;               // +0x74 state whose end the callback is to hear of (-1 none)
    LobbySessionCbT pCallback;  // +0x78
    void *pUser;                // +0x7C
    char aPersonas[0x20C - 0x80];  // +0x80 the account's personas (LobbyPersonaListT)
    char aGtag[0x294 - 0x20C];  // +0x20C gamer tag sent as GTAG when cAutoSignIn is 1; nothing here sets it
    int iInfo294;               // +0x294 always 0
    int iLastError;             // +0x298 the last message's 4cc error, 0 = none
    char aLastRecord[0x200];    // +0x29C the last message's record
    char aAccount[0x6D4 - 0x49C]; // +0x49C the account's name
    char aRequest[0x200];       // +0x6D4 the 'auth' request; later steps add to it and send it again
    char aCdev[0x8F5 - 0x8D4]; // +0x8D4 the text sent as CDEV: a hash that the server's CPAT asked for
    char cAutoSignIn;              // +0x8F5 1 = sign in as soon as connected; nothing here sets it
    char aUnk8F6[0x8F8 - 0x8F6];
} LobbySessionT;

typedef struct LobbySessionInfoT
{
    int aUnk00[2];
    int iInfo294;               // +0x08
    int iLastError;             // +0x0C the last error
    char *pLastRecord;          // +0x10 the last message's record (LobbySessionT::aLastRecord)
} LobbySessionInfoT;

void LobbySessionDestroy(LobbySessionT *pSession);                                  // 0x21B0A0
int  LobbySessionGetResult(LobbySessionT *pSession, int iState);                    // 0x21B0D0
int  LobbySessionGetState(LobbySessionT *pSession);                                 // 0x21B0F0
void LobbySessionGetInfo(LobbySessionT *pSession, LobbySessionInfoT *pInfo);        // 0x21B100
void LobbySessionPoll(int iA, int iB, LobbySessionT *pSession);                     // 0x21B140
void LobbySessionSetState(LobbySessionT *pSession, int iState, int iAdvance);       // 0x21B1A0
void LobbySessionOnMsg(void *pApi, struct LobbyApiEventT *pMsg, LobbySessionT *pSession);  // 0x21B470 (handler 3)
LobbySessionT *LobbySessionCreate(void *pApi, int iArg);                            // 0x21B560
int  LobbySessionSend(LobbySessionT *pSession, int iState, const char *pParam, LobbySessionCbT pCallback, void *pUser);  // 0x21B5D0
void LobbySessionTransition(LobbySessionT *pSession, int iEvent);                   // 0x21B7D0

#ifdef __cplusplus
}
#endif

#endif
