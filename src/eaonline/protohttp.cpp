// EA online SDK: ProtoHttp, a small HTTP client. C code, compiled without /GL (see tagfield.cpp).
#include <string.h>
#include "eaonline/protohttp.h"
#include "eaonline/protossl.h"

extern "C" {

void *DirtyMemAlloc(int iSize);                 // 0x1B9070
void OnlineFree(void *pMem);                  // 0x1FEDC0
int  sprintf(char *pBuf, const char *pFormat, ...);                  // 0x243215

// FUNCTION: 0x00219020 _ProtoHttpCreate
// a client with a buffer of iBufSize bytes (at least 2 KB) for the request and the answer; 0 without memory. When only the
// connection or the buffer is missing, it returns the client all the same, uncleared. It must have one return
ProtoHttpT *ProtoHttpCreate(int iBufSize)
{
    ProtoHttpT *pHttp;
    char *pBuf;
    SslT *pSsl;

    if (iBufSize < 0x800)
    {
        iBufSize = 0x800;
    }
    pSsl = SslNew();
    pBuf = (char *)DirtyMemAlloc(iBufSize);
    pHttp = (ProtoHttpT *)DirtyMemAlloc(sizeof(ProtoHttpT));
    if ((pSsl == 0) || (pBuf == 0) || (pHttp == 0))
    {
        if (pSsl != 0)
        {
            SslDestroy(pSsl);
        }
        if (pBuf != 0)
        {
            OnlineFree(pBuf);
        }
    }
    else
    {
        memset(pHttp, 0, sizeof(ProtoHttpT));
        pHttp->iState = HTTPSTATE_NONE;
        pHttp->pSsl = pSsl;
        pHttp->pBuf = pBuf;
        pHttp->iBufSize = iBufSize;
    }
    return pHttp;
}

// FUNCTION: 0x002190B0 _ProtoHttpDestroy
void ProtoHttpDestroy(ProtoHttpT *pHttp)
{
    SslDestroy(pHttp->pSsl);
    OnlineFree(pHttp->pBuf);
    OnlineFree(pHttp);
}

// FUNCTION: 0x002190E0 _ProtoHttpUpdate
// one step of the request (HTTPSTATE_..). The test for "done" behind the header must stay two arms that both store
// HTTPSTATE_DONE, not one `||`
void ProtoHttpUpdate(ProtoHttpT *pHttp)
{
    char aTemp[0x100];
    char *pHead;
    char *pEnd;
    const char *pText;
    char c;
    int iResult;

    SslUpdate(pHttp->pSsl);
    if (pHttp->iState == HTTPSTATE_CONNECTING)
    {
        iResult = SslControl(pHttp->pSsl, 'stat', 0, 0);
        if (iResult > 0)
        {
            pHttp->iState = HTTPSTATE_SEND;
        }
        if (iResult < 0)
        {
            pHttp->iState = HTTPSTATE_FAILED;
        }
    }
    if (pHttp->iState == HTTPSTATE_SEND)
    {
        SslSend(pHttp->pSsl, pHttp->pBuf, (int)strlen(pHttp->pBuf));
        pHttp->iState = HTTPSTATE_FIRST_BYTE;
    }
    if (pHttp->iState == HTTPSTATE_FIRST_BYTE)
    {
        iResult = SslRecv(pHttp->pSsl, aTemp, 1);
        if (iResult > 0)
        {
            pHttp->pBuf[0] = aTemp[0];
            pHttp->iBufEnd = 1;
            pHttp->iState = HTTPSTATE_HEADER;
        }
        if (iResult < 0)
        {
            pHttp->iState = HTTPSTATE_FAILED;
        }
    }
    if (pHttp->iState == HTTPSTATE_HEADER)
    {
        iResult = SslRecv(pHttp->pSsl, pHttp->pBuf + pHttp->iBufEnd, pHttp->iBufSize - pHttp->iBufEnd);
        if (iResult > 0)
        {
            pHttp->iBufEnd += iResult;
        }
        if (iResult < 0)
        {
            pHttp->iState = HTTPSTATE_FAILED;
        }
        if (pHttp->iState == HTTPSTATE_HEADER && pHttp->iBufEnd > 4)
        {
            pHead = pHttp->pBuf;
            pEnd = pHttp->pBuf + pHttp->iBufEnd - 3;
            for (; pHead != pEnd; pHead++)
            {
                if (pHead[0] == '\r' && pHead[1] == '\n' && pHead[2] == '\r' && pHead[3] == '\n')
                {
                    break;
                }
            }
            if (pHead == pEnd)
            {
                return;
            }
            // the header is complete: result code, length of the body, and whether the server closes the connection
            pHttp->iHeadSize = pHead - pHttp->pBuf + 4;
            pHead[3] = 0;
            pHead[2] = 0;
            if (pHttp->iMode != HTTPMODE_HEADER_AND_BODY)
            {
                pHttp->iBufRead = pHttp->iHeadSize;
                pHttp->iBodyRecv = pHttp->iBufEnd - pHttp->iHeadSize;
            }
            pText = pHttp->pBuf;
            if (pText[0] != 'H' || pText[1] != 'T' || pText[2] != 'T' || pText[3] != 'P')
            {
                pHttp->iState = HTTPSTATE_FAILED;
                return;
            }
            while (*pText != 0 && *pText > ' ')
            {
                pText++;
            }
            while (*pText != 0 && *pText <= ' ')
            {
                pText++;
            }
            pHttp->iCode = 0;
            while (*pText >= '0' && *pText <= '9')
            {
                pHttp->iCode = pHttp->iCode * 10 + (*pText++ & 0xF);
            }
            pHttp->iBodySize = -1;
            pText = strstr(pHttp->pBuf, "\nContent-Length:");
            if (pText != 0)
            {
                c = *++pText;
                while (c >= ' ')
                {
                    if (c >= '0' && c <= '9')
                    {
                        break;
                    }
                    c = *++pText;
                }
                pHttp->iBodySize = 0;
                while (*pText >= '0' && *pText <= '9')
                {
                    pHttp->iBodySize = pHttp->iBodySize * 10 + (*pText++ & 0xF);
                }
            }
            pHttp->iDate = 0;
            pHttp->iClose = strstr(pHttp->pBuf, "\nConnection: close") != 0;
            pHttp->pBuf[pHttp->iHeadSize - 2] = '\r';
            pHttp->pBuf[pHttp->iHeadSize - 1] = '\n';
            if (pHttp->iMode == HTTPMODE_HEADER)
            {
                pHttp->iState = HTTPSTATE_DONE;
            }
            else if (pHttp->iBodySize >= 0 && pHttp->iBodyRecv >= pHttp->iBodySize)
            {
                pHttp->iState = HTTPSTATE_DONE;
            }
            else
            {
                pHttp->iState = HTTPSTATE_BODY;
            }
        }
    }
    while (pHttp->iState == HTTPSTATE_BODY)
    {
        if (pHttp->iBufEnd > 0 && pHttp->iBufRead == pHttp->iBufEnd)
        {
            pHttp->iBufEnd = 0;
            pHttp->iBufRead = 0;
        }
        if (pHttp->iBufSize - pHttp->iBufEnd <= 0)
        {
            if (pHttp->iMode == HTTPMODE_BODY_CUT)
            {
                while (SslRecv(pHttp->pSsl, aTemp, sizeof(aTemp)) > 0)
                {
                }
            }
            break;
        }
        iResult = SslRecv(pHttp->pSsl, pHttp->pBuf + pHttp->iBufEnd, pHttp->iBufSize - pHttp->iBufEnd);
        if (iResult == 0)
        {
            break;
        }
        // closed by the server: the end of a body whose length wasn't told, else an error
        if (iResult == -1)
        {
            if (pHttp->iBodySize != -1 && pHttp->iBodySize != pHttp->iBodyRecv)
            {
                goto failed;
            }
            pHttp->iBodySize = pHttp->iBodyRecv;
            SslDisconnect(pHttp->pSsl);
            pHttp->iState = HTTPSTATE_DONE;
            break;
        }
        if (iResult < 0)
        {
        failed:
            pHttp->iState = HTTPSTATE_FAILED;
            break;
        }
        pHttp->iBufEnd += iResult;
        pHttp->iBodyRecv += iResult;
        if (pHttp->iBodySize >= 0 && pHttp->iBodyRecv >= pHttp->iBodySize)
        {
            pHttp->iState = HTTPSTATE_DONE;
            break;
        }
    }
    if (pHttp->iState == HTTPSTATE_FAILED)
    {
        if (SslControl(pHttp->pSsl, 'stat', 0, 0) >= 0)
        {
            SslDisconnect(pHttp->pSsl);
        }
    }
}

// case-insensitive compare (the game expands it inline: tolower by xor 0x20 on 'A'..'Z')
static __inline int ProtoHttpStrICmp(const char *pA, const char *pB)
{
    int iDiff;
    char a;
    char b;

    do
    {
        a = *pA++;
        if (a >= 'A' && a <= 'Z')
        {
            a ^= 0x20;
        }
        b = *pB++;
        if (b >= 'A' && b <= 'Z')
        {
            b ^= 0x20;
        }
        iDiff = a - b;
    } while (a != 0 && iDiff == 0);
    return iDiff;
}

// FUNCTION: 0x00219570 _ProtoHttpRequest
// parses [scheme:][//]host[:port]/path, reuses or reopens the connection and writes "GET|HEAD path HTTP/1.0" into the buffer,
// from where ProtoHttpUpdate sends it. 0, or -1 no host, -2 too long for the buffer. (HEAD or GET is chosen by the mode of
// the request before this one; the original does that)
int ProtoHttpRequest(ProtoHttpT *pHttp, const char *pUrl, int iMode)
{
    char aScheme[0x40] = "";
    char aHost[0x100];
    char aTail[0x100];
    const char *pText;
    const char *pScan;
    int iSecure;
    int i;

    pText = pUrl;
    while (*pText != 0 && *pText <= ' ')
    {
        pText++;
    }
    for (pScan = pText; *pScan >= 'a' && *pScan <= 'z'; pScan++)
    {
    }
    if (*pScan == ':' && pScan - pText < 0x40)
    {
        for (i = 0; pText[i] != ':'; i++)
        {
            aScheme[i] = pText[i];
        }
        aScheme[i] = 0;
        pText += i + 1;
    }
    while (*pText != 0 && *pText <= ' ')
    {
        pText++;
    }
    if (pText[0] == '/' && pText[1] == '/')
    {
        pText += 2;
    }
    for (i = 0; i < sizeof(aHost) - 1; i++)
    {
        if (*pText <= ' '|| *pText == '/' || *pText == '?')
        {
            break;
        }
        aHost[i] = *pText++;
    }
    aHost[i] = 0;
    while (*pText != 0 && *pText <= ' ')
    {
        pText++;
    }
    if (aHost[0] == 0)
    {
        pHttp->iState = HTTPSTATE_FAILED;
        return -1;
    }
    if (ProtoHttpStrICmp(aHost, pHttp->aHost) != 0)
    {
        SslDisconnect(pHttp->pSsl);
        pHttp->iState = HTTPSTATE_NONE;
    }
    if (pHttp->iState != HTTPSTATE_DONE || pHttp->iClose != 0 || pHttp->pSsl == 0)
    {
        SslDisconnect(pHttp->pSsl);
        pHttp->iState = HTTPSTATE_NONE;
    }
    sprintf(aTail, " HTTP/1.0\r\nAccept: */*\r\n%sContent-Length: 0\r\nUser-Agent: Custom/1.0\r\n\r\n",
            pHttp->iReqCount > 1 ? "Connection: Keep-Alive\r\n" : "");
    if (strlen(pText) + strlen(aTail) + 0x20 > (unsigned int)pHttp->iBufSize)
    {
        return -2;
    }
    // the game's bug: this tests the PREVIOUS request's mode (0x2197DD), the new one is stored below
    strcpy(pHttp->pBuf, pHttp->iMode == HTTPMODE_HEADER ? "HEAD " : "GET ");
    strcat(pHttp->pBuf, pText);
    strcat(pHttp->pBuf, aTail);
    pHttp->iReqCount++;
    pHttp->iMode = iMode;
    iSecure = strcmp(aScheme, "https") == 0;
    if (pHttp->iState == HTTPSTATE_DONE && ProtoHttpStrICmp(aHost, pHttp->aHost) == 0 && iSecure == pHttp->iSecure)
    {
        pHttp->iState = HTTPSTATE_SEND;
    }
    else
    {
        strcpy(pHttp->aHost, aHost);
        SslConnect(pHttp->pSsl, iSecure, aHost, 0, 0);
        pHttp->iState = HTTPSTATE_CONNECTING;
    }
    ProtoHttpUpdate(pHttp);
    return 0;
}

// FUNCTION: 0x00219930 _ProtoHttpStatus
// the value that iSelect names: 'done' and 'data' (the header is here) are 0 or 1, 'mode', 'head', 'body', 'date' and 'code'
// are fields of ProtoHttpT. -1 = the request has failed, -2 = no header yet
int ProtoHttpStatus(ProtoHttpT *pHttp, int iSelect)
{
    if (iSelect == 'done')
    {
        if (pHttp->iState == HTTPSTATE_FAILED)
        {
            return -1;
        }
        return pHttp->iState == HTTPSTATE_DONE;
    }
    if (iSelect == 'data')
    {
        if (pHttp->iState == HTTPSTATE_FAILED)
        {
            return -1;
        }
        if (pHttp->iState == HTTPSTATE_BODY || pHttp->iState == HTTPSTATE_DONE)
        {
            return 1;
        }
        return 0;
    }
    if (iSelect == 'mode')
    {
        return pHttp->iMode;
    }
    if (pHttp->iState == HTTPSTATE_FAILED)
    {
        return -1;
    }
    if (pHttp->iState != HTTPSTATE_BODY && pHttp->iState != HTTPSTATE_DONE)
    {
        return -2;
    }
    if (iSelect == 'head')
    {
        return pHttp->iHeadSize;
    }
    if (iSelect == 'body')
    {
        return pHttp->iBodySize;
    }
    if (iSelect == 'date')
    {
        return pHttp->iDate;
    }
    if (iSelect == 'code')
    {
        return pHttp->iCode;
    }
    return 0;
}

// FUNCTION: 0x00219A00 _ProtoHttpRecv
// takes between iMin and iMax bytes of the body to pBuf (0 = skip them) and returns how many, fewer than iMin only for the last
// ones; 0 = fewer than iMin are here yet, -1 at the end, -2 failed, -3 no body yet, -4 only the header was asked for
int ProtoHttpRecv(ProtoHttpT *pHttp, char *pBuf, int iMin, int iMax)
{
    int iAvail;

    if (pHttp->iState == HTTPSTATE_FAILED)
    {
        return -2;
    }
    if (pHttp->iState != HTTPSTATE_BODY && pHttp->iState != HTTPSTATE_DONE)
    {
        return -3;
    }
    if (pHttp->iMode == HTTPMODE_HEADER)
    {
        return -4;
    }
    if (iMax < 1)
    {
        return 0;
    }
    if (iMin < 1)
    {
        iMin = 1;
    }
    if (iMax < iMin)
    {
        iMax = iMin;
    }
    if (iMin > pHttp->iBufSize)
    {
        iMin = pHttp->iBufSize;
    }
    if (iMax > pHttp->iBufSize)
    {
        iMax = pHttp->iBufSize;
    }
    // no room for iMin bytes behind the read position: move the rest to the front
    if (iMin > pHttp->iBufSize - pHttp->iBufRead)
    {
        memcpy(pHttp->pBuf, pHttp->pBuf + pHttp->iBufRead, pHttp->iBufEnd - pHttp->iBufRead);
        pHttp->iBufEnd -= pHttp->iBufRead;
        pHttp->iBufRead = 0;
        ProtoHttpUpdate(pHttp);
    }
    iAvail = pHttp->iBufEnd - pHttp->iBufRead;
    if (iAvail > iMax)
    {
        iAvail = iMax;
    }
    if (iAvail == 0 && pHttp->iState == HTTPSTATE_DONE)
    {
        return -1;
    }
    if (iAvail < iMin && pHttp->iBodyRecv != pHttp->iBodySize)
    {
        return 0;
    }
    if (pBuf != 0)
    {
        memcpy(pBuf, pHttp->pBuf + pHttp->iBufRead, iAvail);
    }
    pHttp->iBufRead += iAvail;
    return iAvail;
}

}
