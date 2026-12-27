// EA online SDK: XlUser, the Xbox Live user list (0x210710-0x210DE0).
// The game declares these in include/cg1/netconn.h with an opaque XlUserRefT and
// `int` for the entry pointer.
#ifndef EAONLINE_XLUSERXBOX_H
#define EAONLINE_XLUSERXBOX_H

#ifdef __cplusplus
extern "C" {
#endif

#include "eaonline/onlinemessage.h"
typedef OnlineMessageT XlUserEntryT;    // the "users" given to XlUserCreate are the sign-in messages; XlUserEntryIndex = the number of one

typedef struct XlUserRefT       // 0x17C4 bytes, allocated by XlUserCreate
{
    char aUnk0000[0x1700];
    char aStatus[0x80];         // +0x1700 the status record XlUserStatus builds
    char aName[0x10];           // +0x1780 gamertag
    char aServer[0x10];         // +0x1790 service id
    XlUserEntryT *pUsers;       // +0x17A0 the message table
    int iPending;               // +0x17A4 the step XlUserUpdate runs next (1 start, 2 query, 3 connect)
    int iState;                 // +0x17A8 0..5 (XlUserGetState)
    int iError;                 // +0x17AC the result of the current state
    int iIndex;                 // +0x17B0 index of the selected user
    int iNetCfg;                // +0x17B4 the NetConnQuery result
    unsigned int uTag;          // +0x17B8 the last NetConnStatus tag ('+isp', '-svc', ...)
    unsigned int uTimeout;      // +0x17BC NetTick() deadline for the start step
    unsigned char bFlag;        // +0x17C0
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
void XlUserLaunch(XlUserRefT *pRef, const unsigned int *pArg);  // 0x210CC0 (XLaunchNewImage with a reason code; the game's SessionHelper_210CC0)
int  XlUserGetName(char *pOut, unsigned int uSize);             // 0x210D80

// the helper 0x210710 (config in EDI, ref in ESI) is `static` in src/eaonline/xluserxbox.cpp and must stay so:
// the compiler passes the parameters of a static function in registers

#ifdef __cplusplus
}
#endif

#endif
