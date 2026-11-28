// EA online SDK: secure-transport helpers at 0x2262E0-0x226500 (config/tu_split_eaonline.csv ea21). Non-/GL C.
#ifndef EAONLINE_2262E0_H
#define EAONLINE_2262E0_H

#include "eaonline/cryptrsa.h"   // EaArc4T (0x102 bytes), EaArc4Init 0x226970 / EaArc4Apply 0x226AD0 (ea8e: were EaCipher*)

#ifdef __cplusplus
extern "C" {
#endif

// per-connection packet security: flag +0, "keys exchanged" +4, two cipher states
typedef struct EaSecT
{
    int bSecure;            // +0x00 a key was given
    int bReady;             // +0x04 set once a packet went through EaSecEncrypt
    EaArc4T cipherIn;     // +0x08 (offset +8: key bytes 16..31)
    EaArc4T cipherOut;    // +0x10A (key bytes 0..15)
} EaSecT;

typedef struct EaSecretHalfAT { unsigned int aWord[8]; } EaSecretHalfAT;     // 0x20 bytes
typedef struct EaSecretHalfBT { unsigned int aWord[13]; } EaSecretHalfBT;    // 0x34 bytes
typedef struct EaSecretT
{
    EaSecretHalfAT halfA;   // +0x00
    EaSecretHalfBT halfB;   // +0x20
} EaSecretT;

struct BuddyLookupT;   // include/eaonline/buddyclient.h
// host name or dotted quad, timeout in ms -> the lookup object (0 on failure)
struct BuddyLookupT *EaLookupCreate(const char *pName, int iTimeoutMs);                    // 0x2262E0 (tail jump to BuddyLookupCreate 0x221050)
int   EaSecretGet(const EaSecretT *pSecret, EaSecretHalfAT *pHalfA, EaSecretHalfBT *pHalfB); // 0x2262F0
int   EaSecInit(EaSecT *pSec, const unsigned char *pKey);                                   // 0x226330
void  EaSecEncrypt(EaSecT *pSec, unsigned char *pData, int iLen);                           // 0x226380
int   EaSecCheck(EaSecT *pSec, const unsigned char *pData, int iLen);                       // 0x2263B0
int   EaSecPayloadLen(const EaSecT *pSec, int iLen);                                        // 0x226430
int   EaSecPacketLen(const EaSecT *pSec, int iLen);                                         // 0x226460
int   EaSecSign(EaSecT *pSec, unsigned char *pData, int iLen);                              // 0x226480
void  EaSecDecrypt(EaSecT *pSec, unsigned char *pData, int iLen);                           // 0x2264E0

#ifdef __cplusplus
}
#endif

#endif
