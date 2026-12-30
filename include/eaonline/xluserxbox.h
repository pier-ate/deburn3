// EA online SDK: XlUser, the Xbox Live accounts on this console and signing in with one of them (0x210710-0x210DE0).
// The game declares these in include/cg1/netconn.h with an opaque XlUserRefT and
// `int` for the entry pointer.
#ifndef EAONLINE_XLUSERXBOX_H
#define EAONLINE_XLUSERXBOX_H

#ifdef __cplusplus
extern "C" {
#endif

#include "eaonline/onlinemessage.h"

// XlUserRefT::iState. The game's names for the same values are XLUSER_.. (EXlUserState, include/cg1/xnetlink.h)
enum
{
    XLUSERSTATE_STARTING = 1,       // waits for the network
    XLUSERSTATE_READING = 2,        // reads the accounts
    XLUSERSTATE_CHOOSE = 3,         // an account must be chosen
    XLUSERSTATE_PASS_CODE = 4,      // its pass code is wanted
    XLUSERSTATE_SIGNED_IN = 5,
    XLUSERSTATE_END = 6             // the first number that is no state
};

// how the state is going (XlUserRefT::iError, XlUserGetError)
enum
{
    XLUSERSTATUS_OK = 0,
    XLUSERSTATUS_MEMORY_UNITS = 1,  // the memory units are being looked at
    XLUSERSTATUS_SIGNING_IN = 2,
    XLUSERSTATUS_FAILED = 3,        // XlUserGetMessage says why
    XLUSERSTATUS_OTHER_STATE = 4    // only from XlUserGetError: the state asked for isn't the current one
};

// what XlUserUpdate waits for (XlUserRefT::iPending)
enum
{
    XLUSERWAIT_NOTHING = 0,
    XLUSERWAIT_NETWORK = 1,
    XLUSERWAIT_ACCOUNTS = 2,
    XLUSERWAIT_SIGN_IN = 3
};

typedef struct XlUserRefT       // 0x17C4 bytes, allocated by XlUserCreate
{
    char aAccounts[0x1700];      // +0x0000 the accounts found, 0x100 bytes each, at most 16 (NetConnQuery)
    char aStatus[0x80];         // +0x1700 the status record XlUserStatus builds
    char aName[0x10];           // +0x1780 gamertag
    char aServer[0x10];         // +0x1790 service id
    OnlineMessageT *pMessages;       // +0x17A0 the message table
    int iPending;               // +0x17A4 what XlUserUpdate waits for, XLUSERWAIT_..
    int iState;                 // +0x17A8 XLUSERSTATE_..
    int iError;                 // +0x17AC how the state is going, XLUSERSTATUS_..
    int iMessage;                 // +0x17B0 number of the message for a failure in states 1 and 2
    int iAccounts;                // +0x17B4 number of accounts
    unsigned int uTag;          // +0x17B8 the last NetConnStatus tag ('+isp', '-svc', ...)
    unsigned int uTimeout;      // +0x17BC NetTick() deadline for the network
    unsigned char bAutoSignIn;        // +0x17C0 1 = sign in with the first account unasked; nothing sets it
    unsigned char bVoice;       // +0x17C1 the voice ban bit of the xuid
    char aUnk17C2[2];
} XlUserRefT;

XlUserRefT *XlUserCreate(OnlineMessageT *pMessages);                //0x210940
void XlUserDestroy(XlUserRefT *pRef);                             // 0x2109B0
char *XlUserStatus(XlUserRefT *pRef, int iState);                 // 0x2109F0 (status record text)
void XlUserUpdate(XlUserRefT *pRef);                              // 0x2107B0 (NetConn idle callback)
int  XlUserAnswer(XlUserRefT *pRef, int iState, const char *pRecord);   // 0x210A80
OnlineMessageT *XlUserGetMessage(XlUserRefT *pRef, int iState);      // 0x210BB0
int  XlUserMessageIndex(XlUserRefT *pRef, OnlineMessageT *pEntry);   // 0x210C40 (index of pEntry in the table)
int  XlUserGetError(XlUserRefT *pRef, int iState);              // 0x210C60 (4 unless iState is the current one)
void XlUserSetState(XlUserRefT *pRef, int iState);              // 0x210C80
int  XlUserGetState(XlUserRefT *pRef);                          // 0x210CB0
void XlUserLaunch(XlUserRefT *pRef, const unsigned int *pArg);  // 0x210CC0 (leaves the game for the dashboard)
int  XlUserGetAcceptedInvite(char *pOut, unsigned int uSize);   // 0x210D80

// the helper 0x210710 (config in EDI, ref in ESI) is `static` in src/eaonline/xluserxbox.cpp and must stay so:
// the compiler passes the parameters of a static function in registers

#ifdef __cplusplus
}
#endif

#endif
