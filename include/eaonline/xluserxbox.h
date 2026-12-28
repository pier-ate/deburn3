// EA online SDK: XlUser, the Xbox Live accounts on this console and signing in with one of them (0x210710-0x210DE0).
// The game declares these in include/cg1/netconn.h with an opaque XlUserRefT and
// `int` for the entry pointer.
#ifndef EAONLINE_XLUSERXBOX_H
#define EAONLINE_XLUSERXBOX_H

#ifdef __cplusplus
extern "C" {
#endif

#include "eaonline/onlinemessage.h"
// the "users" given to XlUserCreate are the sign-in messages; XlUserEntryIndex = the number of one
typedef OnlineMessageT XlUserEntryT;

typedef struct XlUserRefT       // 0x17C4 bytes, allocated by XlUserCreate
{
    char aUnk0000[0x1700];      // +0x0000 the accounts found, 0x100 bytes each, at most 16 (NetConnQuery)
    char aStatus[0x80];         // +0x1700 the status record XlUserStatus builds
    char aName[0x10];           // +0x1780 gamertag
    char aServer[0x10];         // +0x1790 service id
    XlUserEntryT *pUsers;       // +0x17A0 the message table
    int iPending;               // +0x17A4 what XlUserUpdate waits for: 1 the network, 2 the accounts, 3 the sign-in, 0 nothing
    int iState;                 // +0x17A8 1 starting, 2 reading the accounts, 3 an account must be chosen, 4 its pass code is
                                //         wanted, 5 signed in
    int iError;                 // +0x17AC how the state is going: 0 well, 1 = the memory units are being looked at, 2 = signing
                                //         in, 3 = failed (XlUserGetMessage says why)
    int iIndex;                 // +0x17B0 number of the message for a failure in states 1 and 2
    int iNetCfg;                // +0x17B4 number of accounts
    unsigned int uTag;          // +0x17B8 the last NetConnStatus tag ('+isp', '-svc', ...)
    unsigned int uTimeout;      // +0x17BC NetTick() deadline for the network
    unsigned char bFlag;        // +0x17C0 1 = sign in with the first account unasked; nothing sets it
    unsigned char bVoice;       // +0x17C1 the voice ban bit of the xuid
    char aUnk17C2[2];
} XlUserRefT;

XlUserRefT *XlUserCreate(XlUserEntryT *pUsers);                   // 0x210940
void XlUserDestroy(XlUserRefT *pRef);                             // 0x2109B0
char *XlUserStatus(XlUserRefT *pRef, int iState);                 // 0x2109F0 (status record text)
void XlUserUpdate(XlUserRefT *pRef);                              // 0x2107B0 (NetConn idle callback)
int  XlUserAnswer(XlUserRefT *pRef, int iState, const char *pRecord);   // 0x210A80
XlUserEntryT *XlUserGetMessage(XlUserRefT *pRef, int iState);      // 0x210BB0
int  XlUserEntryIndex(XlUserRefT *pRef, XlUserEntryT *pEntry);   // 0x210C40 (index of pEntry in the table)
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
