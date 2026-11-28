// EA online SDK: ProtoHttp (.text 0x219020-0x219F10, config/tu_split_eaonline.csv ea6). Non-/GL C (tools/srcsets.py).
// A small HTTP client over ProtoSsl; the game's lobby client uses it for the web text pages.
#ifndef EAONLINE_PROTOHTTP_H
#define EAONLINE_PROTOHTTP_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProtoHttpT
{
    struct SslT *pSsl;          // +0x000 ProtoSsl connection (SslNew 0x224160 / SslDestroy 0x224190)
    char aHost[0x100];          // +0x004 host of the open connection (ProtoHttpRequest)
    int iSecure;                // +0x104 1 = https
    int iState;                 // +0x108 5 = receiving header/body, 6 = body complete, 7 = failed
    int iMode;                  // +0x10C request mode ('mode')
    int iCode;                  // +0x110 HTTP result code ('code')
    int iDate;                  // +0x114 'date'
    int iUnk118;                // +0x118
    int iHeadSize;              // +0x11C 'head'
    int iBodySize;              // +0x120 'body' (content length)
    char *pBuf;                 // +0x124 receive buffer
    int iBufSize;               // +0x128
    int iBufRead;               // +0x12C read offset in pBuf
    int iBufEnd;                // +0x130 end of the received data in pBuf
    int iBodyRecv;              // +0x134 body bytes received
    int iUnk138;                // +0x138
    int iReqCount;              // +0x13C requests sent on this object (keep-alive from the second)
} ProtoHttpT;

ProtoHttpT *ProtoHttpCreate(int iBufSize);                                  // 0x219020
void ProtoHttpDestroy(ProtoHttpT *pHttp);                                   // 0x2190B0
void ProtoHttpUpdate(ProtoHttpT *pHttp);                                    // 0x2190E0 (not done)
int  ProtoHttpRequest(ProtoHttpT *pHttp, const char *pUrl, int iMode);       // 0x219570 (ea16a: 0, -1 bad url, -2 buffer too small)
int  ProtoHttpStatus(ProtoHttpT *pHttp, int iSelect);                       // 0x219930 (4cc selector)
int  ProtoHttpRecv(ProtoHttpT *pHttp, char *pBuf, int iMin, int iMax);      // 0x219A00

#ifdef __cplusplus
}
#endif

#endif
