// EA online SDK: ProtoSSL, the SSL-like secure socket layer of the DirtySock family (ea7b).
// .text 0x222EB0-0x224CA0 (config/tu_split_eaonline.csv). Non-/GL C (tools/srcsets.py).
// Done: the random byte source, the hash wrappers, the socket object create / destroy / reset / accept.
// Not done: 0x223070 (record build), 0x223240 (record read), 0x223440 / 0x2233D0 (static helpers of 0x223500),
// 0x223500 (root certificate data + verification), 0x224240 / 0x2243E0 / 0x224400 (connect / listen), 0x224AC0 (send),
// 0x224B40 (receive), 0x224C50.
#ifndef EAONLINE_PROTOSSL_H
#define EAONLINE_PROTOSSL_H

#include "eaonline/cryptrsa.h"

#ifdef __cplusplus
extern "C" {
#endif

struct SslObjT;

typedef struct SslObjT
{
    void *pad[3];
    void (*pfnRelease)(struct SslObjT *pObj);   // +0x0C
} SslObjT;

typedef struct SslRecT
{
    int iSeqOut;                    // +0x0000
    int iEnd;                       // +0x0004
    unsigned char aOut[0x4000];     // +0x0008
    int iRecords;                   // +0x4008 (+0x4018: record header bytes follow at 0x4008..)
    int iRdPos;                     // +0x400C
    int iRdEnd;                     // +0x4010
    int iRdUsed;                    // +0x4014
    unsigned char aIn[0x4000];      // +0x4018
    int iSeqIn;                     // +0x8018
    int iRdBuf;                     // +0x801C
    unsigned char aPad1[4];         // +0x8020
    int iRdState;                   // +0x8024
    unsigned char aPad2[0x80];      // +0x8028
    int iMacLen;                    // +0x80A8
    unsigned char aMacSecret[0x80]; // +0x80AC
    int iCipherLen;                 // +0x812C
    unsigned char aCipherKey[0x80]; // +0x8130
    unsigned char aPad3[4];         // +0x81B0
    int iIdLen;                     // +0x81B4
    unsigned char aId[0x504];       // +0x81B8
    EaArc4T aStream;                // +0x86BC
    unsigned char aPad4[0x88C0 - 0x87BE];
} SslRecT;                          // 0x88C0 bytes

typedef struct SslT
{
    int iSock;                      // +0x000 socket handle (0x2209B0 closes it)
    SslObjT *pObj;                  // +0x004 helper object, released through +0x0C
    char aName[0x100];              // +0x008 host name
    unsigned char aAddr[0x10];      // +0x108 sockaddr_in: family, port, ip
    int iType;                      // +0x118 0x10 = ssl, 0x14 = plain
    int iFlag;                      // +0x11C
    SslRecT *pRec;                  // +0x120
} SslT;                             // 0x124 bytes

void EaRandomBytes(int iLen, EaArc4T *pState, unsigned char *pData);        // 0x222EB0
int  SslReset(SslT *pSsl, int iKeepRec);                                     // 0x222F40
void EaMd5Hash(const unsigned char *pData, int iLen, char *pOut);            // 0x223350
void EaSha1Hash(const unsigned char *pData, int iLen, unsigned char *pOut);  // 0x223390
SslT *SslNew(void);                                                          // 0x224160
void SslDestroy(SslT *pSsl);                                                 // 0x224190
SslT *SslAccept(SslT *pListen, int iFlags, const void *pAddr, int *pAddrLen); // 0x2241B0

#ifdef __cplusplus
}
#endif

#endif
