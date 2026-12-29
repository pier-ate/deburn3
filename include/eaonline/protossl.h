// EA online SDK: ProtoSSL, the secure sockets (SSL 2) of the DirtySock family (0x222EB0-0x224CA0): random byte source,
// hash wrappers, record build / read, the socket object, SslUpdate, and the server certificate 0x2233D0 / 0x223440 /
// 0x223500.
#ifndef EAONLINE_PROTOSSL_H
#define EAONLINE_PROTOSSL_H

#include "eaonline/cryptrsa.h"

#ifdef __cplusplus
extern "C" {
#endif

struct SslObjT;

// the lookup of a host name
typedef struct SslObjT
{
    void *pad0;
    unsigned int uAddr;                         // +0x04 resolved address (0 = lookup failed)
    int (*pfnDone)(struct SslObjT *pObj);       // +0x08 non-zero once the lookup has finished
    void (*pfnRelease)(struct SslObjT *pObj);   // +0x0C
} SslObjT;

// SslT::iState, the steps of a connection (SslUpdate). Those from CLIENT_HELLO to SERVER_FINISHED are SSL 2's handshake, each
// named after the message that it sends or waits for
enum
{
    SSLSTATE_CLOSED = 0,
    SSLSTATE_LOOKUP = 1,                    // waits for the address of the host's name
    SSLSTATE_CONNECT = 2,                   // the socket is to be connected
    SSLSTATE_CONNECTING = 3,                // waits for the socket
    SSLSTATE_CLIENT_HELLO = 10,
    SSLSTATE_SERVER_HELLO = 11,
    SSLSTATE_CLIENT_MASTER_KEY = 12,
    SSLSTATE_SERVER_VERIFY = 13,
    SSLSTATE_CLIENT_FINISHED = 14,
    SSLSTATE_SERVER_FINISHED = 15,
    SSLSTATE_SECURE = 0x10,                 // open, with SSL
    SSLSTATE_PLAIN = 0x14,                  // open, without it
    SSLSTATE_FAILED_LOOKUP = 0x1001,        // no such name
    SSLSTATE_FAILED_CONNECT = 0x1002,       // the socket is closed
    SSLSTATE_FAILED_CERTIFICATE = 0x1003    // the server's certificate was refused
};

// the ids of the object identifiers that a certificate can hold (SslOidFind; the table g_aSslOid 0x370B78). Not found = 0
enum
{
    SSLOID_COUNTRY = 1,
    SSLOID_STATE = 2,
    SSLOID_CITY = 3,
    SSLOID_ORGANISATION = 4,
    SSLOID_UNIT = 5,
    SSLOID_COMMON_NAME = 6,
    SSLOID_RSA = 7,                         // of a key: PKCS #1 rsaEncryption
    SSLOID_MD5_WITH_RSA = 8,                // of a signature
    SSLOID_SHA1_WITH_RSA = 9
};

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

// server certificate, filled by 0x223500 from the SERVER-HELLO certificate
typedef struct SslCertT
{
    int iPad0;                      // +0x000 not used
    SslNameT Issuer;                // +0x004
    SslNameT Subject;               // +0x0C4
    char aFrom[0x20];               // +0x184 valid from (UTCTime)
    char aTill[0x20];               // +0x1A4 valid till (UTCTime)
    int iSerialLen;                 // +0x1C4
    unsigned char aSerial[0x20];    // +0x1C8
    int iSigType;                   // +0x1E8 how it is signed: SSLOID_MD5_WITH_RSA or SSLOID_SHA1_WITH_RSA
    int iSigLen;                    // +0x1EC
    unsigned char aSig[0x80];       // +0x1F0
    int iKeyType;                   // +0x270 the kind of key: SSLOID_RSA
    unsigned char aPad274[0x40];    // +0x274 not used
    int iKeyLen;                    // +0x2B4
    unsigned char aKey[0x100];      // +0x2B8 the encoded key: SEQUENCE { modulus, exponent }
    int iModLen;                    // +0x3B8 RSA modulus length in bytes
    unsigned char aMod[0x81];       // +0x3BC (0x223500 bounds both by 0x81)
    int iExpLen;                    // +0x440 RSA exponent length in bytes
    unsigned char aExp[0x81];       // +0x444
} SslCertT;                         // 0x4C8 bytes

// the state of a secure connection: the records on their way out and in, the keys and the server's certificate
typedef struct SslRecT
{
    int iOutPos;                    // +0x0000 what is still to be sent of the built record begins here in aOut (0x223070)
    int iOutEnd;                    // +0x0004 end of the built record in aOut (0 = nothing pending)
    unsigned char aOut[0x4000];     // +0x0008 record header, MAC (aOut+4), payload
    int iRecords;                   // +0x4008 outgoing record counter (MAC input, big endian)
    int iRdPos;                     // +0x400C bytes received of the record
    int iRdEnd;                     // +0x4010 below 4: the bytes received so far; then the length of the record with its header;
                                    //         once deciphered, of the payload
    int iRdUsed;                    // +0x4014 payload bytes already handed out
    unsigned char aIn[0x4000];      // +0x4018 the record as received (longer ones are possible and not caught)
    int iSeqIn;                     // +0x8018 incoming record counter
    unsigned char *pRdBuf;          // +0x801C payload of the parsed record (0x223240)
    unsigned char aCipher[4];       // +0x8020 cipher spec the server chose (3 bytes; [2] = key bits)
    int iKeyLen;                    // +0x8024 master key length in bytes (aCipher[2] >> 3)
    unsigned char aMaster[0x80];    // +0x8028 master key (random)
    int iReadKeyLen;                    // +0x80A8 length of the read key, 0 = not agreed yet, records come in clear
    unsigned char aReadKey[0x80]; // +0x80AC read key: deciphers and checks what comes in
    int iWriteKeyLen;                 // +0x812C length of the write key, 0 = records go out in clear
    unsigned char aWriteKey[0x80]; // +0x8130 write key: enciphers and signs what goes out
    int iBlockLen;                  // +0x81B0 cipher block size (0 = stream)
    int iIdLen;                     // +0x81B4
    unsigned char aId[0x10];        // +0x81B8 challenge ("0123456789:;<=>?")
    unsigned char aPad3[8];         // +0x81C8
    int iConnIdLen;                 // +0x81D0 connection id from SERVER-HELLO
    unsigned char aConnId[0x20];    // +0x81D4
    SslCertT Cert;                  // +0x81F4
    EaArc4T aStreamIn;                // +0x86BC incoming cipher state
    EaArc4T aStreamOut;             // +0x87BE outgoing cipher state
} SslRecT;                          // 0x88C0 bytes

// a socket, plain or secure
typedef struct SslT
{
    int iSock;                      // +0x000 socket handle (0x2209B0 closes it)
    SslObjT *pObj;                  // +0x004 the running lookup of the host name
    char aName[0x100];              // +0x008 host name
    unsigned char aAddr[0x10];      // +0x108 sockaddr_in: family, port, ip
    int iState;                      // +0x118 SSLSTATE_..
    int bClosed;                      // +0x11C 1 = not connected, or closed by the other side
    SslRecT *pRec;                  // +0x120 0 = a plain connection
} SslT;                             // 0x124 bytes

void EaRandomBytes(unsigned char *pData, int iLen, EaArc4T *pState);        // 0x222EB0
int  SslReset(SslT *pSsl, int iKeepRec);                                     // 0x222F40
void EaMd5Hash(const unsigned char *pData, int iLen, char *pOut);            // 0x223350
void EaSha1Hash(const unsigned char *pData, int iLen, unsigned char *pOut);  // 0x223390
SslT *SslNew(void);                                                          // 0x224160
void SslDestroy(SslT *pSsl);                                                 // 0x224190
SslT *SslAccept(SslT *pListen, int iFlags, const void *pAddr, int *pAddrLen); // 0x2241B0
int  SslOidFind(const unsigned char *pData, int iLen);                       // 0x2234B0 (id of the OID table entry the data starts with)
int  SslConnect(SslT *pSsl, int iSecure, const char *pHost, unsigned int iAddr, int iPort);   // 0x224240
int  SslDisconnect(SslT *pSsl);                                              // 0x2243E0
void SslUpdate(SslT *pSsl);                                                  // 0x224400 (connect / handshake / record pump)
int  SslCertVerify(SslT *pSsl, SslCertT *pCert, const unsigned char *pData, int iLen);  // 0x223500 (< 0 = rejected)
int  SslSend(SslT *pSsl, const char *pData, int iLen);                       // 0x224AC0
int  SslRecv(SslT *pSsl, char *pBuf, int iLen);                              // 0x224B40
int  SslControl(SslT *pSsl, int iSelect, void *pBuf, int iLen);              // 0x224C50

#ifdef __cplusplus
}
#endif

#endif
