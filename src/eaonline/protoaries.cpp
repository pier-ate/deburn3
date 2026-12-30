// EA online SDK: ProtoAries, the message transport of the lobby and buddy clients. What stands on the wire:
// include/eaonline/protoaries.h. C code, compiled without /GL (see tagfield.cpp).
#include <stdlib.h>
#include <string.h>
#include "eaonline/protoaries.h"
#include "eaonline/protossl.h"

extern "C" {

int CrtGetTickCount(void);                                       // 0x1D2238 (the millisecond tick, as NetTick)
int EaSecretGet(void *pCert, void *pKey, void *pTicket);     // 0x2262F0 (what '@tic' sent -> 0x20-byte key + 0x34-byte ticket)
void EaSecInit(void *pCrypt, void *pKey);                  // 0x226330 (set the cipher key, 0 = off)
int EaSecPacketLen(void *pCrypt, int iSize);                    // 0x226460 (packet size as sent)
void EaSecSign(void *pCrypt, unsigned char *pPacket, int iSize); // 0x226480
void EaSecEncrypt(void *pCrypt, unsigned char *pPacket, int iSize); // 0x2264E0 (enciphers the packet)
unsigned short __stdcall XdkNtohs(unsigned short uPort);    // XDK 0x33A271
unsigned int __stdcall XdkNtohl(unsigned int uAddr);        // XDK 0x33A280

int g_iAriesInit; // 0x41CFF4 the tick at the first ProtoAriesCreate; nothing else reads it

#define ARIES_GET32(p) ((((((unsigned int)(p)[0] << 8) | (p)[1]) << 8 | (p)[2]) << 8) | (p)[3])

// makes room for iNeed bytes (iExtra more when it has to grow); returns the room there is. A mistake of the original: the packet
// sizes it steps by are read from the buffer, where ProtoAriesSend has already enciphered them if the connection has a key
// FUNCTION: 0x00221320 _ProtoAriesBufReserve (drops the sent packets from the send buffer, grows it)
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
        memcpy(pAries->pBuf, pAries->pBuf + iOff, pAries->iBufLen - iOff); // must read the member, not pBuf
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
        g_iAriesInit = CrtGetTickCount();
    }
    pAries = (ProtoAriesT *)malloc(sizeof(ProtoAriesT));
    if (pAries != 0)
    {
        memset(pAries, 0, sizeof(ProtoAriesT));
        pAries->pSsl = 0;
        pAries->iState = ARIESSTATE_NEW;
        pAries->sKeySet = 0;
    }
    return pAries;
}

// FUNCTION: 0x00221470 _ProtoAriesDestroy
void ProtoAriesDestroy(ProtoAriesT *pAries)
{
    if (pAries->pSsl != 0)
    {
        SslDestroy(pAries->pSsl);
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

// a value by name: 'port' / 'addr' of the server, 'lprt' / 'ladr' our own, 'obuf' / 'ibuf' bytes still to send / receive,
// 'stat' the state, 'secu' SSL asked for, 'cryp' the packets are enciphered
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
        SslDestroy(pAries->pSsl);
        pAries->pSsl = 0;
    }
    if (pAries->pBuf != 0)
    {
        free(pAries->pBuf);
        pAries->pBuf = 0;
    }
    pAries->iState = ARIESSTATE_DISCONNECTED;
    return 0;
}

// 1 = connect with SSL. To be called after ProtoAriesConnect, which clears it
// FUNCTION: 0x002215B0 _ProtoAriesSecure
void ProtoAriesSecure(ProtoAriesT *pAries, int iSelect)
{
    pAries->sSecure = (iSelect == 1);
}

// keeps the key and the ticket (0x54 bytes) that the server sent for '@tic' for the next ProtoAriesConnect,
// or drops them and turns the cipher off
// FUNCTION: 0x002215D0 _ProtoAriesSetKey
void ProtoAriesSetKey(ProtoAriesT *pAries, const void *pKey, int iSize)
{
    if (pKey != 0)
    {
        if (iSize != 0)
        {
            if (iSize == 0x54)
            {
                pAries->sKeySet = 1;
                memcpy(pAries->aKey, pKey, 0x54);
                return;
            }
        }
    }
    pAries->sKeySet = 0;
    EaSecInit(pAries->aCrypt, 0);
}

void EaSecDecrypt(void *pCrypt, unsigned char *pData, int iLen);     // 0x226380 (deciphers received data)
int  EaSecCheck(void *pCrypt, unsigned char *pData, int iLen);       // 0x2263B0 (checks the packet's trailing hash, < 0 = bad)
int  EaSecPayloadLen(void *pCrypt, int iSize);                         // 0x226430 (packet size without the hash)

// makes a packet without data as if it had been received, to tell the owner about the connection: kind 0xFFFFFFFF and
// type 0xFFFFFFFF = connected, type 0xFEFEFEFE = the connection is lost
static __forceinline void ProtoAriesNewRecv(ProtoAriesT *pAries, unsigned char ucType)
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

// FUNCTION: 0x00221630 _ProtoAriesUpdate
// The state of the connection (connecting is tried again every 30 seconds; a lost connection is made again when there is
// something to send), then the send buffer is sent and one packet received in two steps, header and body. An error closes the
// connection. The one iResult for the address length and for the results of sending and receiving must stay
void ProtoAriesUpdate(ProtoAriesT *pAries)
{
    struct
    {
        unsigned short uFamily;
        unsigned short uPort;
        unsigned int uAddr;
        char aZero[8];
    } Sock;
    SslT *pNew;
    int iResult;

    if (pAries->iState == ARIESSTATE_CONNECTED && pAries->pSsl == 0)
    {
        ProtoAriesNewRecv(pAries, 0xFE);
        pAries->iState = ARIESSTATE_DISCONNECTED;
    }
    if (pAries->iState == ARIESSTATE_DISCONNECTED && pAries->pBuf != 0)
    {
        pAries->iState = ARIESSTATE_CONNECTING;
        pAries->iRetryTick = 0;
    }
    if (pAries->iState == ARIESSTATE_LISTENING)
    {
        iResult = 0x10;
        pNew = SslAccept(pAries->pSsl, 0, &Sock, &iResult);
        if (pNew == 0)
        {
            return;
        }
        SslDestroy(pAries->pSsl);
        pAries->pSsl = pNew;
        pAries->iState = ARIESSTATE_CONNECTED;
        pAries->iBufPos = 0;
        ProtoAriesNewRecv(pAries, 0xFF);
    }
    if (pAries->iState == ARIESSTATE_CONNECTING)
    {
        if ((unsigned int)CrtGetTickCount() > (unsigned int)pAries->iRetryTick)
        {
            if (pAries->pSsl != 0)
            {
                SslDestroy(pAries->pSsl);
            }
            pAries->pSsl = SslNew();
            if (pAries->pSsl == 0)
            {
                return;
            }
            if (SslConnect(pAries->pSsl, pAries->sSecure != 0, pAries->acName, XdkNtohl(pAries->uAddr),
                           XdkNtohs(pAries->uPort)) < 0)
            {
                return;
            }
            pAries->iRetryTick = CrtGetTickCount() + 30000;
            EaSecInit(pAries->aCrypt, 0);
        }
        if (pAries->pSsl == 0)
        {
            return;
        }
        SslUpdate(pAries->pSsl);
        if (SslControl(pAries->pSsl, 'stat', 0, 0) <= 0)
        {
            return;
        }
        if (pAries->uAddr == 0)
        {
            SslControl(pAries->pSsl, 'peer', &pAries->uFamily, 0x10);
        }
        if (SslControl(pAries->pSsl, 'bind', &Sock, 0x10) == 0)
        {
            pAries->iLocalAddr = XdkNtohl(Sock.uAddr);
            pAries->iLocalPort = XdkNtohs(Sock.uPort);
        }
        pAries->iState = ARIESSTATE_CONNECTED;
        pAries->iBufPos = 0;
        ProtoAriesNewRecv(pAries, 0xFF);
    }
    if (pAries->pSsl == 0)
    {
        return;
    }
    SslUpdate(pAries->pSsl);
    if (pAries->pBuf != 0 && pAries->iBufPos != pAries->iBufLen)
    {
        iResult = SslSend(pAries->pSsl, (const char *)pAries->pBuf + pAries->iBufPos, pAries->iBufLen - pAries->iBufPos);
        if (iResult < 0)
        {
            SslDestroy(pAries->pSsl);
            pAries->pSsl = 0;
            return;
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
        iResult = SslRecv(pAries->pSsl, (char *)&pAries->aHead[pAries->iRecvGot], pAries->iRecvTotal - pAries->iRecvGot);
        if (iResult < 0)
        {
            SslDestroy(pAries->pSsl);
            pAries->pSsl = 0;
            return;
        }
        if (iResult > 0)
        {
            pAries->iRecvGot += iResult;
        }
        if (pAries->iRecvGot == pAries->iRecvTotal)
        {
            unsigned char *pHead = pAries->aHead;

            EaSecDecrypt(pAries->aCrypt, pHead, 12);
            pAries->iRecvTotal = ARIES_GET32(pHead + 8);
            if (pAries->iRecvTotal < 12 || pAries->iRecvTotal > 0x8000)
            {
                SslDestroy(pAries->pSsl);
                pAries->pSsl = 0;
                return;
            }
            pAries->pRecv = (unsigned char *)malloc(pAries->iRecvTotal + 1);
            if (pAries->pRecv == 0)
            {
                SslDestroy(pAries->pSsl);
                pAries->pSsl = 0;
                return;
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
            SslDestroy(pAries->pSsl);
            pAries->pSsl = 0;
            return;
        }
        if (iResult > 0)
        {
            pAries->iRecvGot += iResult;
        }
        if (pAries->iRecvGot == pAries->iRecvTotal)
        {
            EaSecDecrypt(pAries->aCrypt, pAries->pRecv + 12, pAries->iRecvGot - 12);
            if (EaSecCheck(pAries->aCrypt, pAries->pRecv, pAries->iRecvTotal) < 0)
            {
                SslDestroy(pAries->pSsl);
                pAries->pSsl = 0;
                return;
            }
            pAries->iRecvTotal = pAries->iRecvGot = EaSecPayloadLen(pAries->aCrypt, pAries->iRecvTotal);
        }
        if (pAries->iRecvGot == pAries->iRecvTotal && pAries->pBuf != 0 && pAries->iBufPos == pAries->iBufLen)
        {
            free(pAries->pBuf);
            pAries->pBuf = 0;
        }
    }
}

// FUNCTION: 0x00221B40 _ProtoAriesSend
// puts a packet (12 bytes of header: kind, type, size; then pData) into the send buffer, signed and ciphered when the
// connection has a key. iSize < 0: pData is a text. -1 = no memory to make the buffer larger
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
    EaSecEncrypt(pAries->aCrypt, pPacket, iTotal);
    if (iKind == '@tic')
    {
        pAries->sKeySet = 0;
    }
    ProtoAriesUpdate(pAries);
    return 0;
}

// with no packet there yet it calls ProtoAriesUpdate first, unless all three outputs are 0
// FUNCTION: 0x00221C60 _ProtoAriesPeek (payload size of the received packet, -1 = none; text payloads get their NUL)
int ProtoAriesPeek(ProtoAriesT *pAries, unsigned int *pKind, unsigned int *pType, char **ppData)
{
    unsigned char *pMsg;
    char *pText;
    int iLen;

    if (pAries->pRecv == 0 || pAries->iRecvGot != pAries->iRecvTotal)
    {
        if (pKind == NULL && pType == NULL && ppData == NULL)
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
    pText = (char *)&pAries->pRecv[12];
    if (iLen < 1)
    {
        pText = "";
    }
    else
    {
        pText[iLen] = 0;
    }
    if (pKind != NULL)
    {
        *pKind = ARIES_GET32(pMsg);
    }
    if (pType != NULL)
    {
        *pType = ARIES_GET32(pMsg + 4);
    }
    if (ppData != NULL)
    {
        *ppData = pText;
    }
    return iLen;
}

// returns the payload's whole size, also when pBuf is too small for it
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

// FUNCTION: 0x00221D90 _ProtoAriesConnect (starts the connection; with a ticket kept it sends that first, '?tic', and enciphers all that follows)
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
    pAries->iState = ARIESSTATE_CONNECTING;
    pAries->iRetryTick = 0;
    pAries->sSecure = 0;
    if (pAries->sKeySet != 0)
    {
        if (EaSecretGet(pAries->aKey, acKey, acTicket) > 0)
        {
            ProtoAriesSend(pAries, '?tic', 0, acTicket, 0x34);
            EaSecInit(pAries->aCrypt, acKey);
            return 0;
        }
        pAries->sKeySet = 0;
    }
    return 0;
}

}
