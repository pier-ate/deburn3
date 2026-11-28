// EA online SDK: ProtoHttp, a small HTTP client (.text 0x219020-0x219F10, config/tu_split_eaonline.csv ea6).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include <string.h>
#include "eaonline/protohttp.h"

extern "C" {

void *ProtoSslCreate(void);                     // 0x224160
void ProtoSslDestroy(void *pSsl);               // 0x224190
void *DirtyMemAlloc(int iSize);                 // 0x1B9070
void DirtyMemFree(void *pMem);                  // 0x1FEDC0

// FUNCTION: 0x00219020 _ProtoHttpCreate (NONMATCHING only EBX/EBP swapped between the ssl and buffer pointers; tried: declaration order x3, single `&&` condition vs nested ifs; suspect: use order of the two pointers; best score 9)
ProtoHttpT *ProtoHttpCreate(int iBufSize)
{
    ProtoHttpT *pHttp;
    char *pBuf;
    void *pSsl;

    if (iBufSize < 0x800)
    {
        iBufSize = 0x800;
    }
    pSsl = ProtoSslCreate();
    pBuf = (char *)DirtyMemAlloc(iBufSize);
    pHttp = (ProtoHttpT *)DirtyMemAlloc(sizeof(ProtoHttpT));
    if (pSsl != 0)
    {
        if (pBuf != 0 && pHttp != 0)
        {
            memset(pHttp, 0, sizeof(ProtoHttpT));
            pHttp->iState = 0;
            pHttp->pSsl = pSsl;
            pHttp->pBuf = pBuf;
            pHttp->iBufSize = iBufSize;
            return pHttp;
        }
        ProtoSslDestroy(pSsl);
    }
    if (pBuf != 0)
    {
        DirtyMemFree(pBuf);
    }
    return pHttp;
}

// FUNCTION: 0x002190B0 _ProtoHttpDestroy
void ProtoHttpDestroy(ProtoHttpT *pHttp)
{
    ProtoSslDestroy(pHttp->pSsl);
    DirtyMemFree(pHttp->pBuf);
    DirtyMemFree(pHttp);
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
