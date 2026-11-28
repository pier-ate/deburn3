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

// FUNCTION: 0x00221320 _ProtoAriesBufReserve (NONMATCHING one lea operand order: game `lea esi,[edi+eax]`, ours `[eax+edi]`; tried: pBuf + iOff, iOff + pBuf, &pBuf[iOff], length in a local; suspect: operand canonicalisation by register; best score 1) (static, ref in EBX; drops the sent packets from the send buffer, grows it)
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
        memcpy(pBuf, pBuf + iOff, pAries->iBufLen - iOff);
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
