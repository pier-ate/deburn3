// EA online SDK: ProtoAries, the message transport of the lobby and buddy clients (.text 0x221320-0x221E80,
// config/tu_split_eaonline.csv ea15). Wire format: include/eaonline/protoaries.h.
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py). 0x221630 (ProtoAriesUpdate, 1292 bytes) is not done.
#include <stdlib.h>
#include <string.h>
#include "eaonline/protoaries.h"

extern "C" {

int EaFn1D2238(void);                                       // 0x1D2238 (one-time init, result kept at 0x41CFF4)
int EaSecretGet(void *pCert, void *pKey, void *pTicket);     // 0x2262F0 (certificate -> 0x20-byte key + 0x34-byte ticket)
void EaSecInit(void *pCrypt, void *pKey);                  // 0x226330 (set the cipher key, 0 = clear)
int EaSecPacketLen(void *pCrypt, int iSize);                    // 0x226460 (packet size as sent)
void EaSecSign(void *pCrypt, unsigned char *pPacket, int iSize); // 0x226480
void EaSecDecrypt(void *pCrypt, unsigned char *pPacket, int iSize); // 0x2264E0
unsigned short __stdcall XdkNtohs(unsigned short uPort);    // XDK 0x33A271
unsigned int __stdcall XdkNtohl(unsigned int uAddr);        // XDK 0x33A280

int g_iAriesInit; // 0x41CFF4

#define ARIES_GET32(p) ((((((unsigned int)(p)[0] << 8) | (p)[1]) << 8 | (p)[2]) << 8) | (p)[3])

// FUNCTION: 0x00221320 _ProtoAriesBufReserve (static, ref in EBX; drops the sent packets from the send buffer, grows it)
static int ProtoAriesBufReserve(ProtoAriesT *pAries, int iNeed, int iExtra)
{
    unsigned char *pBuf;
    unsigned char *pNew;
    int iOff;
    int iLen;

    pBuf = pAries->pBuf;
    if (pBuf == 0)
    {
        pAries->iBufLen = 0;
        pAries->iBufPos = 0;
        pAries->iBufCap = iNeed;
        pAries->pBuf = (unsigned char *)malloc(iNeed);
        return pAries->iBufCap - pAries->iBufLen;
    }
    iOff = 0;
    iLen = 0;
    while (iOff < pAries->iBufPos)
    {
        iLen = (int)ARIES_GET32(pBuf + iOff + 8);
        iOff += iLen;
    }
    if (iOff > pAries->iBufPos)
    {
        iOff -= iLen;
    }
    if (iOff > 0)
    {
        memcpy(pAries->pBuf, pAries->pBuf + iOff, pAries->iBufLen - iOff); // the member re-read, not pBuf: `lea esi,[edi+eax]` (ea10e)
        pAries->iBufLen -= iOff;
        pAries->iBufPos -= iOff;
    }
    if (iNeed > pAries->iBufCap - pAries->iBufLen)
    {
        pNew = (unsigned char *)malloc(pAries->iBufLen + iNeed + iExtra);
        if (pNew == 0)
        {
            return 0;
        }
        memcpy(pNew, pAries->pBuf, pAries->iBufLen);
        free(pAries->pBuf);
        pAries->pBuf = pNew;
        pAries->iBufCap = pAries->iBufLen + iNeed + iExtra;
    }
    return pAries->iBufCap - pAries->iBufLen;
}

// FUNCTION: 0x00221420 _ProtoAriesCreate
ProtoAriesT *ProtoAriesCreate(int iBufSize)
{
    ProtoAriesT *pAries;

    if (g_iAriesInit == 0)
    {
        g_iAriesInit = EaFn1D2238();
    }
    pAries = (ProtoAriesT *)malloc(sizeof(ProtoAriesT));
    if (pAries != 0)
    {
        memset(pAries, 0, sizeof(ProtoAriesT));
        pAries->pSsl = 0;
        pAries->iState = 0;
        pAries->sCertSet = 0;
    }
    return pAries;
}

void ProtoSslDestroy(void *pSsl);                           // 0x224190

// FUNCTION: 0x00221470 _ProtoAriesDestroy
void ProtoAriesDestroy(ProtoAriesT *pAries)
{
    if (pAries->pSsl != 0)
    {
        ProtoSslDestroy(pAries->pSsl);
    }
    if (pAries->pRecv != 0)
    {
        free(pAries->pRecv);
    }
    if (pAries->pBuf != 0)
    {
        free(pAries->pBuf);
    }
    free(pAries);
}

// FUNCTION: 0x002214B0 _ProtoAriesStatus
int ProtoAriesStatus(ProtoAriesT *pAries, int iSelect)
{
    if (iSelect == 'port')
    {
        return XdkNtohs(pAries->uPort);
    }
    if (iSelect == 'addr')
    {
        return XdkNtohl(pAries->uAddr);
    }
    if (iSelect == 'ladr')
    {
        return pAries->iLocalAddr;
    }
    if (iSelect == 'lprt')
    {
        return pAries->iLocalPort;
    }
    if (iSelect == 'obuf')
    {
        return pAries->iBufLen - pAries->iBufPos;
    }
    if (iSelect == 'ibuf')
    {
        if (pAries->pRecv != 0)
        {
            return pAries->iRecvTotal - pAries->iRecvGot;
        }
    }
    else if (iSelect == 'stat')
    {
        return pAries->iState;
    }
    else if (iSelect == 'secu')
    {
        return pAries->sSecure;
    }
    else if (iSelect == 'cryp')
    {
        return *(int *)&pAries->aCrypt[0];
    }
    return 0;
}

// FUNCTION: 0x00221570 _ProtoAriesDisconnect
int ProtoAriesDisconnect(ProtoAriesT *pAries)
{
    if (pAries->pSsl != 0)
    {
        ProtoSslDestroy(pAries->pSsl);
        pAries->pSsl = 0;
    }
    if (pAries->pBuf != 0)
    {
        free(pAries->pBuf);
        pAries->pBuf = 0;
    }
    pAries->iState = 4;
    return 0;
}

// FUNCTION: 0x002215B0 _ProtoAriesControl
void ProtoAriesControl(ProtoAriesT *pAries, int iSelect)
{
    pAries->sSecure = (iSelect == 1);
}

// FUNCTION: 0x002215D0 _ProtoAriesSetCert
void ProtoAriesSetCert(ProtoAriesT *pAries, const void *pCert, int iSize)
{
    if (pCert != 0)
    {
        if (iSize != 0)
        {
            if (iSize == 0x54)
            {
                pAries->sCertSet = 1;
                memcpy(pAries->aCert, pCert, 0x54);
                return;
            }
        }
    }
    pAries->sCertSet = 0;
    EaSecInit(pAries->aCrypt, 0);
}

void *ProtoSslCreate(void);                                          // 0x224160
void *SslAccept(void *pListen, int iFlags, void *pAddr, int *pAddrLen);   // 0x2241B0
int  SslConnect(void *pSsl, int iSecure, const char *pHost, unsigned int uAddr, int iPort);   // 0x224240
void SslUpdate(void *pSsl);                                          // 0x224400
int  SslControl(void *pSsl, int iSelect, int iValue, void *pValue);  // 0x224C50
int  SslSend(void *pSsl, const char *pData, int iLen);               // 0x224AC0
int  SslRecv(void *pSsl, char *pBuf, int iLen);                      // 0x224B40
void EaSecEncrypt(void *pCrypt, unsigned char *pData, int iLen);     // 0x226380 (stream cipher over the data)
int  EaSecCheck(void *pCrypt, unsigned char *pData, int iLen);       // 0x2263B0 (checks the packet's trailing hash, < 0 = bad)
int  EaSecFn226430(void *pCrypt, int iSize);                         // 0x226430 (the next packet size state)

// the receive buffer of a fresh packet: a 12-byte header (0xFF.. kind, type, size = 12) in a 13-byte block
static __inline void ProtoAriesNewRecv(ProtoAriesT *pAries, unsigned char ucType)
{
    unsigned char *pHead;

    if (pAries->pRecv != 0)
    {
        free(pAries->pRecv);
    }
    pAries->iRecvTotal = 12;
    pAries->iRecvGot = 12;
    pHead = (unsigned char *)malloc(13);
    pAries->pRecv = pHead;
    pHead[3] = 0xFF;
    pHead[2] = 0xFF;
    pHead[1] = 0xFF;
    pHead[0] = 0xFF;
    pHead[7] = ucType;
    pHead[6] = ucType;
    pHead[5] = ucType;
    pHead[4] = ucType;
    pHead[10] = 0;
    pHead[9] = 0;
    pHead[8] = 0;
    pHead[11] = 12;
}

// FUNCTION: 0x00221630 _ProtoAriesUpdate (NONMATCHING first pass: connection state machine (1 accepting, 2 connecting, 3 listening/ready, 4 pending send), send buffer flush and the two-stage packet receive; the game keeps bl=0xFF / cl=0xFE / esi=4,0xC constants in registers across the three inline packet-reset blocks and ours does not (374 vs 441 insns); tried: static helper, static __inline helper (417); suspect: the reset block is written out by hand each time with shared locals; best score 417)
int ProtoAriesUpdate(ProtoAriesT *pAries)
{
    struct
    {
        unsigned short uFamily;
        unsigned short uPort;
        unsigned int uAddr;
        char aZero[8];
    } Sock;
    int iSockLen;
    void *pNew;
    int iResult;

    if (pAries->iState == 3 && pAries->pSsl == 0)
    {
        ProtoAriesNewRecv(pAries, 0xFE);
        pAries->iState = 4;
    }
    if (pAries->iState == 4 && pAries->pBuf != 0)
    {
        pAries->iState = 2;
        pAries->iUnk60 = 0;
    }
    if (pAries->iState == 1)
    {
        iSockLen = 0x10;
        pNew = SslAccept(pAries->pSsl, 0, &Sock, &iSockLen);
        if (pNew == 0)
        {
            return 0;
        }
        ProtoSslDestroy(pAries->pSsl);
        pAries->pSsl = pNew;
        pAries->iState = 3;
        pAries->iBufPos = 0;
        ProtoAriesNewRecv(pAries, 0xFF);
    }
    if (pAries->iState == 2)
    {
        if ((unsigned int)EaFn1D2238() > (unsigned int)pAries->iUnk60)
        {
            if (pAries->pSsl != 0)
            {
                ProtoSslDestroy(pAries->pSsl);
            }
            pAries->pSsl = ProtoSslCreate();
            if (pAries->pSsl == 0)
            {
                return 0;
            }
            iResult = SslConnect(pAries->pSsl, pAries->sSecure != 0, pAries->acName, XdkNtohl(pAries->uAddr),
                                 XdkNtohs(pAries->uPort));
            if (iResult < 0)
            {
                return 0;
            }
            pAries->iUnk60 = EaFn1D2238() + 30000;
            EaSecInit(pAries->aCrypt, 0);
        }
        if (pAries->pSsl == 0)
        {
            return 0;
        }
        SslUpdate(pAries->pSsl);
        if (SslControl(pAries->pSsl, 'stat', 0, 0) <= 0)
        {
            return 0;
        }
        if (pAries->uAddr == 0)
        {
            SslControl(pAries->pSsl, 'peer', 0x10, &pAries->uFamily);
        }
        if (SslControl(pAries->pSsl, 'bind', 0x10, &Sock) == 0)
        {
            pAries->iLocalAddr = XdkNtohl(Sock.uAddr);
            pAries->iLocalPort = XdkNtohs(Sock.uPort);
        }
        pAries->iState = 3;
        pAries->iBufPos = 0;
        ProtoAriesNewRecv(pAries, 0xFF);
    }
    if (pAries->pSsl == 0)
    {
        return 0;
    }
    SslUpdate(pAries->pSsl);
    if (pAries->pBuf != 0 && pAries->iBufPos != pAries->iBufLen)
    {
        iResult = SslSend(pAries->pSsl, (const char *)pAries->pBuf + pAries->iBufPos, pAries->iBufLen - pAries->iBufPos);
        if (iResult < 0)
        {
            ProtoSslDestroy(pAries->pSsl);
            pAries->pSsl = 0;
            return 0;
        }
        if (iResult > 0)
        {
            pAries->iBufPos += iResult;
        }
        if (pAries->iBufPos == pAries->iBufLen)
        {
            free(pAries->pBuf);
            pAries->pBuf = 0;
        }
    }
    if (pAries->pRecv == 0)
    {
        if (pAries->iRecvTotal == pAries->iRecvGot)
        {
            pAries->iRecvTotal = 12;
            pAries->iRecvGot = 0;
        }
        iResult = SslRecv(pAries->pSsl, (char *)pAries + 0x80 + pAries->iRecvGot, pAries->iRecvTotal - pAries->iRecvGot);
        if (iResult < 0)
        {
            ProtoSslDestroy(pAries->pSsl);
            pAries->pSsl = 0;
            return 0;
        }
        if (iResult > 0)
        {
            pAries->iRecvGot += iResult;
        }
        if (pAries->iRecvGot == pAries->iRecvTotal)
        {
            unsigned char *pHead = (unsigned char *)pAries + 0x80;

            EaSecEncrypt(pAries->aCrypt, pHead, 12);
            pAries->iRecvTotal = ARIES_GET32(pHead + 8);
            if (pAries->iRecvTotal < 12 || pAries->iRecvTotal > 0x8000)
            {
                ProtoSslDestroy(pAries->pSsl);
                pAries->pSsl = 0;
                return 0;
            }
            pAries->pRecv = (unsigned char *)malloc(pAries->iRecvTotal + 1);
            if (pAries->pRecv == 0)
            {
                ProtoSslDestroy(pAries->pSsl);
                pAries->pSsl = 0;
                return 0;
            }
            memcpy(pAries->pRecv, pHead, pAries->iRecvGot);
            if (pAries->iRecvGot == pAries->iRecvTotal && pAries->pBuf != 0 && pAries->iBufPos == pAries->iBufLen)
            {
                free(pAries->pBuf);
                pAries->pBuf = 0;
            }
        }
    }
    if (pAries->pRecv != 0 && pAries->iRecvGot < pAries->iRecvTotal)
    {
        iResult = SslRecv(pAries->pSsl, (char *)pAries->pRecv + pAries->iRecvGot, pAries->iRecvTotal - pAries->iRecvGot);
        if (iResult < 0)
        {
            ProtoSslDestroy(pAries->pSsl);
            pAries->pSsl = 0;
            return 0;
        }
        if (iResult > 0)
        {
            pAries->iRecvGot += iResult;
        }
        if (pAries->iRecvGot == pAries->iRecvTotal)
        {
            EaSecEncrypt(pAries->aCrypt, pAries->pRecv + 12, pAries->iRecvGot - 12);
            if (EaSecCheck(pAries->aCrypt, pAries->pRecv, pAries->iRecvTotal) < 0)
            {
                ProtoSslDestroy(pAries->pSsl);
                pAries->pSsl = 0;
                return 0;
            }
            pAries->iRecvTotal = EaSecFn226430(pAries->aCrypt, pAries->iRecvTotal);
            pAries->iRecvGot = pAries->iRecvTotal;
        }
        if (pAries->iRecvGot == pAries->iRecvTotal && pAries->pBuf != 0 && pAries->iBufPos == pAries->iBufLen)
        {
            free(pAries->pBuf);
            pAries->pBuf = 0;
        }
    }
    return 0;
}

// FUNCTION: 0x00221B40 _ProtoAriesSend
int ProtoAriesSend(ProtoAriesT *pAries, int iKind, int iType, const void *pData, int iSize)
{
    unsigned char *pPacket;
    int iTotal;

    ProtoAriesUpdate(pAries);
    if (iSize < 0)
    {
        iSize = (int)strlen((const char *)pData) + 1;
    }
    iTotal = EaSecPacketLen(pAries->aCrypt, iSize + 12);
    if (ProtoAriesBufReserve(pAries, iTotal, 0x8000) < iTotal)
    {
        return -1;
    }
    pPacket = pAries->pBuf + pAries->iBufLen;
    if (iSize > 0)
    {
        memcpy(pPacket + 12, pData, iSize);
    }
    pAries->iBufLen += iTotal;
    pPacket[8] = (unsigned char)(iTotal >> 24);
    pPacket[9] = (unsigned char)(iTotal >> 16);
    pPacket[10] = (unsigned char)(iTotal >> 8);
    pPacket[11] = (unsigned char)iTotal;
    pPacket[0] = (unsigned char)(iKind >> 24);
    pPacket[1] = (unsigned char)(iKind >> 16);
    pPacket[2] = (unsigned char)(iKind >> 8);
    pPacket[3] = (unsigned char)iKind;
    pPacket[4] = (unsigned char)(iType >> 24);
    pPacket[5] = (unsigned char)(iType >> 16);
    pPacket[6] = (unsigned char)(iType >> 8);
    pPacket[7] = (unsigned char)iType;
    EaSecSign(pAries->aCrypt, pPacket, iTotal);
    EaSecDecrypt(pAries->aCrypt, pPacket, iTotal);
    if (iKind == '@tic')
    {
        pAries->sCertSet = 0;
    }
    ProtoAriesUpdate(pAries);
    return 0;
}

// FUNCTION: 0x00221C60 _ProtoAriesPeek (payload size of the received packet, -1 = none; text payloads get their NUL)
int ProtoAriesPeek(ProtoAriesT *pAries, unsigned int *pKind, unsigned int *pType, char **ppData)
{
    unsigned char *pMsg;
    char *pText;
    int iLen;

    if (pAries->pRecv == 0 || pAries->iRecvGot != pAries->iRecvTotal)
    {
        if (pKind == 0 && pType == 0 && ppData == 0)
        {
            return -1;
        }
        ProtoAriesUpdate(pAries);
        if (pAries->pRecv == 0 || pAries->iRecvGot != pAries->iRecvTotal)
        {
            return -1;
        }
    }
    iLen = pAries->iRecvTotal - 12;
    pMsg = pAries->pRecv;
    pText = (char *)pAries->pRecv + 12;
    if (iLen < 1)
    {
        pText = "";
    }
    else
    {
        pText[iLen] = 0;
    }
    if (pKind != 0)
    {
        *pKind = ARIES_GET32(pMsg);
    }
    if (pType != 0)
    {
        *pType = ARIES_GET32(pMsg + 4);
    }
    if (ppData != 0)
    {
        *ppData = pText;
    }
    return iLen;
}

// FUNCTION: 0x00221D20 _ProtoAriesRecv (copies the payload out and drops the packet)
int ProtoAriesRecv(ProtoAriesT *pAries, unsigned int *pKind, unsigned int *pType, void *pBuf, int iBufSize)
{
    int iLen;

    iLen = ProtoAriesPeek(pAries, pKind, pType, 0);
    if (iLen >= 0)
    {
        if (iBufSize > iLen)
        {
            iBufSize = iLen;
        }
        if (pBuf != 0)
        {
            memcpy(pBuf, pAries->pRecv + 12, iBufSize);
        }
        free(pAries->pRecv);
        pAries->pRecv = 0;
    }
    return iLen;
}

// FUNCTION: 0x00221D90 _ProtoAriesConnect (starts the connection; with a certificate set it sends the '?tic' ticket first)
int ProtoAriesConnect(ProtoAriesT *pAries, const char *pName, int iAddr, int iPort)
{
    char acKey[0x20];
    char acTicket[0x34];

    if (pAries->pSsl != 0)
    {
        return -1;
    }
    if (pAries->pRecv != 0)
    {
        free(pAries->pRecv);
        pAries->pRecv = 0;
    }
    memset(&pAries->uFamily, 0, 16);
    pAries->uFamily = 2;
    pAries->uAddr = XdkNtohl(iAddr);
    pAries->uPort = XdkNtohs((unsigned short)iPort);
    if (pName != 0)
    {
        strncpy(pAries->acName, pName, 0x3F);
        pAries->acName[0x3F] = 0;
    }
    pAries->iState = 2;
    pAries->iUnk60 = 0;
    pAries->sSecure = 0;
    if (pAries->sCertSet != 0)
    {
        if (EaSecretGet(pAries->aCert, acKey, acTicket) > 0)
        {
            ProtoAriesSend(pAries, '?tic', 0, acTicket, 0x34);
            EaSecInit(pAries->aCrypt, acKey);
            return 0;
        }
        pAries->sCertSet = 0;
    }
    return 0;
}

}
