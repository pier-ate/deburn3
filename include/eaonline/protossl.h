// EA online SDK: ProtoSSL, the SSL-like secure socket layer of the DirtySock family (ea7b).
// .text 0x222EB0-0x224CA0 (config/tu_split_eaonline.csv). Non-/GL C (tools/srcsets.py).
// All of it is written and matches in the harness: random byte source, hash wrappers, record build / read, the socket
// object, SslUpdate (ea19e), and the server certificate 0x2233D0 / 0x223440 / 0x223500 (l4t).
#ifndef EAONLINE_PROTOSSL_H
#define EAONLINE_PROTOSSL_H

#include "eaonline/cryptrsa.h"

#ifdef __cplusplus
extern "C" {
#endif

struct SslObjT;

typedef struct SslObjT
{
    void *pad0;
    unsigned int uAddr;                         // +0x04 resolved address (0 = lookup failed)
    int (*pfnDone)(struct SslObjT *pObj);       // +0x08 non-zero once the lookup has finished
    void (*pfnRelease)(struct SslObjT *pObj);   // +0x0C
} SslObjT;

// the names of a certificate's issuer / subject, one per OID id 1..6 (g_aSslOid 0x370B78)
typedef struct SslNameT
{
    char aCountry[0x20];            // +0x00 id 1, 2.5.4.6
    char aState[0x20];              // +0x20 id 2, 2.5.4.8
    char aCity[0x20];               // +0x40 id 3, 2.5.4.7
    char aOrg[0x20];                // +0x60 id 4, 2.5.4.10
    char aUnit[0x20];               // +0x80 id 5, 2.5.4.11
    char aCommon[0x20];             // +0xA0 id 6, 2.5.4.3
} SslNameT;                         // 0xC0 bytes

// server certificate, filled by 0x223500 from the SERVER-HELLO certificate (ea19e; l4t: the fields in front of the key)
typedef struct SslCertT
{
    int iPad0;                      // +0x000 not used by the written code
    SslNameT Issuer;                // +0x004
    SslNameT Subject;               // +0x0C4
    char aFrom[0x20];               // +0x184 valid from (UTCTime)
    char aTill[0x20];               // +0x1A4 valid till (UTCTime)
    int iSerialLen;                 // +0x1C4
    unsigned char aSerial[0x20];    // +0x1C8
    int iSigType;                   // +0x1E8 OID id of the signature: 8 = MD5 with RSA, 9 = SHA-1 with RSA
    int iSigLen;                    // +0x1EC
    unsigned char aSig[0x80];       // +0x1F0
    int iKeyType;                   // +0x270 OID id of the key: 7 = RSA
    unsigned char aPad274[0x40];    // +0x274 not used by the written code
    int iKeyLen;                    // +0x2B4
    unsigned char aKey[0x100];      // +0x2B8 the encoded key: SEQUENCE { modulus, exponent }
    int iModLen;                    // +0x3B8 RSA modulus length in bytes
    unsigned char aMod[0x81];       // +0x3BC (0x223500 bounds both by 0x81)
    int iExpLen;                    // +0x440 RSA exponent length in bytes
    unsigned char aExp[0x81];       // +0x444
} SslCertT;                         // 0x4C8 bytes

typedef struct SslRecT
{
    int iOutPos;                    // +0x0000 start of the built record in aOut (0x223070)
    int iOutEnd;                    // +0x0004 end of the built record in aOut (0 = nothing pending)
    unsigned char aOut[0x4000];     // +0x0008 record header, MAC (aOut+4), payload
    int iRecords;                   // +0x4008 outgoing record counter (MAC input, big endian)
    int iRdPos;                     // +0x400C
    int iRdEnd;                     // +0x4010 payload length of the parsed record
    int iRdUsed;                    // +0x4014 payload bytes already handed out
    unsigned char aIn[0x4000];      // +0x4018
    int iSeqIn;                     // +0x8018 incoming record counter
    unsigned char *pRdBuf;          // +0x801C payload of the parsed record (0x223240)
    unsigned char aCipher[4];       // +0x8020 cipher spec the server chose (3 bytes; [2] = key bits)
    int iKeyLen;                    // +0x8024 master key length in bytes (aCipher[2] >> 3)
    unsigned char aMaster[0x80];    // +0x8028 master key (random)
    int iMacLen;                    // +0x80A8
    unsigned char aMacSecret[0x80]; // +0x80AC
    int iCipherLen;                 // +0x812C
    unsigned char aCipherKey[0x80]; // +0x8130
    int iBlockLen;                  // +0x81B0 cipher block size (0 = stream)
    int iIdLen;                     // +0x81B4
    unsigned char aId[0x10];        // +0x81B8 challenge ("0123456789:;<=>?")
    unsigned char aPad3[8];         // +0x81C8
    int iConnIdLen;                 // +0x81D0 connection id from SERVER-HELLO
    unsigned char aConnId[0x20];    // +0x81D4
    SslCertT Cert;                  // +0x81F4
    EaArc4T aStream;                // +0x86BC incoming cipher state
    EaArc4T aStreamOut;             // +0x87BE outgoing cipher state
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

void EaRandomBytes(unsigned char *pData, int iLen, EaArc4T *pState);        // 0x222EB0
int  SslReset(SslT *pSsl, int iKeepRec);                                     // 0x222F40
void EaMd5Hash(const unsigned char *pData, int iLen, char *pOut);            // 0x223350
void EaSha1Hash(const unsigned char *pData, int iLen, unsigned char *pOut);  // 0x223390
SslT *SslNew(void);                                                          // 0x224160
void SslDestroy(SslT *pSsl);                                                 // 0x224190
SslT *SslAccept(SslT *pListen, int iFlags, const void *pAddr, int *pAddrLen); // 0x2241B0
int  SslOidFind(const unsigned char *pData, int iLen);                       // 0x2234B0 (ea14a: id of the OID table entry the data starts with)
int  SslConnect(SslT *pSsl, int iSecure, const char *pHost, unsigned int iAddr, int iPort);   // 0x224240 (ea14a)
int  SslDisconnect(SslT *pSsl);                                              // 0x2243E0 (ea14a)
void SslUpdate(SslT *pSsl);                                                  // 0x224400 (ea19e: connect / handshake / record pump)
int  SslCertVerify(SslT *pSsl, SslCertT *pCert, const unsigned char *pData, int iLen);  // 0x223500 (l4t; < 0 = rejected)
int  SslSend(SslT *pSsl, const char *pData, int iLen);                       // 0x224AC0 (ea14a)
int  SslRecv(SslT *pSsl, char *pBuf, int iLen);                              // 0x224B40 (ea14a)
int  SslControl(SslT *pSsl, int iSelect, void *pBuf, int iLen);              // 0x224C50 (ea14a; buffer before length: ea23e)

#ifdef __cplusplus
}
#endif

#endif
