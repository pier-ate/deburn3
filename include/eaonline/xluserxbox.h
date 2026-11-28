// EA online SDK: XlUser, the Xbox Live user list (.text 0x210710-0x210DE0, config/tu_split_eaonline.csv ea0).
// Non-/GL C (tools/srcsets.py). The game declares these in include/cg1/netconn.h with an opaque XlUserRefT and
// `int` for the entry pointer (C linkage; merge item ea1-1).
#ifndef EAONLINE_XLUSERXBOX_H
#define EAONLINE_XLUSERXBOX_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct XlUserEntryT     // 16 bytes (XlUserFn_210C40 divides by it)
{
    int aData[4];
} XlUserEntryT;

typedef struct XlUserRefT
{
    char aUnk0000[0x17A0];
    XlUserEntryT *pUsers;       // +0x17A0 the user table
    int iPending;               // +0x17A4 set to 2 when the state becomes 2
    int iState;                 // +0x17A8 0..5 (XlUserGetState)
    int iError;                 // +0x17AC the result of the current state
} XlUserRefT;

int  XlUserFn_210C40(XlUserRefT *pRef, XlUserEntryT *pEntry);   // 0x210C40 (index of pEntry in the table)
int  XlUserGetError(XlUserRefT *pRef, int iState);              // 0x210C60 (4 unless iState is the current one)
void XlUserSetState(XlUserRefT *pRef, int iState);              // 0x210C80
int  XlUserGetState(XlUserRefT *pRef);                          // 0x210CB0

#ifdef __cplusplus
}
#endif

#endif
