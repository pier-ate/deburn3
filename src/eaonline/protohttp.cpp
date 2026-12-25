// EA online SDK: ProtoHttp, a small HTTP client (.text 0x219020-0x219F10, config/tu_split_eaonline.csv ea6).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include <string.h>
#include "eaonline/protohttp.h"
#include "eaonline/protossl.h"

extern "C" {

void *DirtyMemAlloc(int iSize);                 // 0x1B9070
void OnlineFree(void *pMem);                  // 0x1FEDC0
int  sprintf(char *pBuf, const char *pFormat, ...);                  // 0x243215

// FUNCTION: 0x00219020 _ProtoHttpCreate (k1s 9 -> MATCH: one `if (failed) { clean up } else { fill in }` with a single return.
// Earlier notes: only EBX/EBP swapped between the ssl and buffer pointers; tried: declaration order x3, single `&&` condition vs nested ifs, `if (pBuf) { if (pHttp) .. }`, the failure branch first (ea21e, all 9); the permuter's MATCH needs a duplicated `pBuf != 0` test and `if (pBuf) return pHttp; else return pHttp;` (dead code, not applied): the game gives pBuf more weight than ours; ea23e: goto fail / nossl, an else arm, one
// `pSsl && pBuf && pHttp` test with separate cleanup ifs (VC threads it to the same code), ternary clamp, nulling
// the freed locals, reordered stores and declarations: all 9; best score 9)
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
        pHttp->iState = 0;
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

// FUNCTION: 0x002190E0 _ProtoHttpUpdate (k1s 266 -> MATCH: the head scan's cursor set before its end, the blank scan testing for the
// NUL too, the body loop a while with the full-buffer case first and one shared failure block, and the done test after the
// header as two arms that both store 6 (one `||` moves that block behind the body loop). Earlier: first pass: states 1-4 agree in structure, the header parse and body loop differ in register homes / order (44 moved, 42 operand, 23 regalloc, 10 missing); tried: one form; suspect: the inlined number / strstr loops, ebx=2 / ebp=3 constants kept in registers; best score 266; the state machine: 1 connecting, 2 send the request, 3 first byte, 4 header, 5 body, 6 done, 7 failed)
void ProtoHttpUpdate(ProtoHttpT *pHttp)
{
    char aTemp[0x100];
    char *pHead;
    char *pEnd;
    const char *pText;
    char c;
    int iResult;

    SslUpdate(pHttp->pSsl);
    if (pHttp->iState == 1)
    {
        iResult = SslControl(pHttp->pSsl, 'stat', 0, 0);
        if (iResult > 0)
        {
            pHttp->iState = 2;
        }
        if (iResult < 0)
        {
            pHttp->iState = 7;
        }
    }
    if (pHttp->iState == 2)
    {
        SslSend(pHttp->pSsl, pHttp->pBuf, (int)strlen(pHttp->pBuf));
        pHttp->iState = 3;
    }
    if (pHttp->iState == 3)
    {
        iResult = SslRecv(pHttp->pSsl, aTemp, 1);
        if (iResult > 0)
        {
            pHttp->pBuf[0] = aTemp[0];
            pHttp->iBufEnd = 1;
            pHttp->iState = 4;
        }
        if (iResult < 0)
        {
            pHttp->iState = 7;
        }
    }
    if (pHttp->iState == 4)
    {
        iResult = SslRecv(pHttp->pSsl, pHttp->pBuf + pHttp->iBufEnd, pHttp->iBufSize - pHttp->iBufEnd);
        if (iResult > 0)
        {
            pHttp->iBufEnd += iResult;
        }
        if (iResult < 0)
        {
            pHttp->iState = 7;
        }
        if (pHttp->iState == 4 && pHttp->iBufEnd > 4)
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
            pHttp->iHeadSize = pHead - pHttp->pBuf + 4;
            pHead[3] = 0;
            pHead[2] = 0;
            if (pHttp->iMode != 2)
            {
                pHttp->iBufRead = pHttp->iHeadSize;
                pHttp->iBodyRecv = pHttp->iBufEnd - pHttp->iHeadSize;
            }
            pText = pHttp->pBuf;
            if (pText[0] != 'H' || pText[1] != 'T' || pText[2] != 'T' || pText[3] != 'P')
            {
                pHttp->iState = 7;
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
            pHttp->iUnk118 = strstr(pHttp->pBuf, "\nConnection: close") != 0;
            pHttp->pBuf[pHttp->iHeadSize - 2] = '\r';
            pHttp->pBuf[pHttp->iHeadSize - 1] = '\n';
            if (pHttp->iMode == 1)
            {
                pHttp->iState = 6;
            }
            else if (pHttp->iBodySize >= 0 && pHttp->iBodyRecv >= pHttp->iBodySize)
            {
                pHttp->iState = 6;
            }
            else
            {
                pHttp->iState = 5;
            }
        }
    }
    while (pHttp->iState == 5)
    {
        if (pHttp->iBufEnd > 0 && pHttp->iBufRead == pHttp->iBufEnd)
        {
            pHttp->iBufEnd = 0;
            pHttp->iBufRead = 0;
        }
        if (pHttp->iBufSize - pHttp->iBufEnd <= 0)
        {
            if (pHttp->iMode == 4)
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
        if (iResult == -1)
        {
            if (pHttp->iBodySize != -1 && pHttp->iBodySize != pHttp->iBodyRecv)
            {
                goto failed;
            }
            pHttp->iBodySize = pHttp->iBodyRecv;
            SslDisconnect(pHttp->pSsl);
            pHttp->iState = 6;
            break;
        }
        if (iResult < 0)
        {
        failed:
            pHttp->iState = 7;
            break;
        }
        pHttp->iBufEnd += iResult;
        pHttp->iBodyRecv += iResult;
        if (pHttp->iBodySize >= 0 && pHttp->iBodyRecv >= pHttp->iBodySize)
        {
            pHttp->iState = 6;
            break;
        }
    }
    if (pHttp->iState == 7)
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

// FUNCTION: 0x00219570 _ProtoHttpRequest (k1s 404 -> MATCH: the scheme copied by index, the host bound unsigned (sizeof), the compare an
// __inline, HEAD / GET from the old mode. Earlier notes: first pass, parses [scheme://]host[:..]/path, reuses or reopens the connection and queues "GET|HEAD url HTTP/1.0"; tried: `char aScheme[0x40] = ""` (memset form 464 -> 404); suspect: the game inlines strlen/strcpy/strcat as loops and rep movs, unrolls the host copy 4x, stricmp as a local static; best score 404)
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
        pHttp->iState = 7;
        return -1;
    }
    if (ProtoHttpStrICmp(aHost, pHttp->aHost) != 0)
    {
        SslDisconnect(pHttp->pSsl);
        pHttp->iState = 0;
    }
    if (pHttp->iState != 6 || pHttp->iUnk118 != 0 || pHttp->pSsl == 0)
    {
        SslDisconnect(pHttp->pSsl);
        pHttp->iState = 0;
    }
    sprintf(aTail, " HTTP/1.0\r\nAccept: */*\r\n%sContent-Length: 0\r\nUser-Agent: Custom/1.0\r\n\r\n",
            pHttp->iReqCount > 1 ? "Connection: Keep-Alive\r\n" : "");
    if (strlen(pText) + strlen(aTail) + 0x20 > (unsigned int)pHttp->iBufSize)
    {
        return -2;
    }
    // the game's bug: this tests the PREVIOUS request's mode (0x2197DD), the new one is stored below
    strcpy(pHttp->pBuf, pHttp->iMode == 1 ? "HEAD " : "GET ");
    strcat(pHttp->pBuf, pText);
    strcat(pHttp->pBuf, aTail);
    pHttp->iReqCount++;
    pHttp->iMode = iMode;
    iSecure = strcmp(aScheme, "https") == 0;
    if (pHttp->iState == 6 && ProtoHttpStrICmp(aHost, pHttp->aHost) == 0 && iSecure == pHttp->iSecure)
    {
        pHttp->iState = 2;
    }
    else
    {
        strcpy(pHttp->aHost, aHost);
        SslConnect(pHttp->pSsl, iSecure, aHost, 0, 0);
        pHttp->iState = 1;
    }
    ProtoHttpUpdate(pHttp);
    return 0;
}

// FUNCTION: 0x00219930 _ProtoHttpStatus
int ProtoHttpStatus(ProtoHttpT *pHttp, int iSelect)
{
    if (iSelect == 'done')
    {
        if (pHttp->iState == 7)
        {
            return -1;
        }
        return pHttp->iState == 6;
    }
    if (iSelect == 'data')
    {
        if (pHttp->iState == 7)
        {
            return -1;
        }
        if (pHttp->iState == 5 || pHttp->iState == 6)
        {
            return 1;
        }
        return 0;
    }
    if (iSelect == 'mode')
    {
        return pHttp->iMode;
    }
    if (pHttp->iState == 7)
    {
        return -1;
    }
    if (pHttp->iState != 5 && pHttp->iState != 6)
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
int ProtoHttpRecv(ProtoHttpT *pHttp, char *pBuf, int iMin, int iMax)
{
    int iAvail;

    if (pHttp->iState == 7)
    {
        return -2;
    }
    if (pHttp->iState != 5 && pHttp->iState != 6)
    {
        return -3;
    }
    if (pHttp->iMode == 1)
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
    if (iAvail == 0 && pHttp->iState == 6)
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
