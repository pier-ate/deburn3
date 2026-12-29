// EA online SDK: ProtoHttp (0x219020-0x219F10).
// A small HTTP client over ProtoSsl; the game loads the news and the terms of use with it, always in mode 3
// (HTTPMODE_BODY).
#ifndef EAONLINE_PROTOHTTP_H
#define EAONLINE_PROTOHTTP_H

#ifdef __cplusplus
extern "C" {
#endif

// ProtoHttpT::iState, the steps of a request (ProtoHttpUpdate)
enum
{
    HTTPSTATE_NONE = 0,             // no request
    HTTPSTATE_CONNECTING = 1,
    HTTPSTATE_SEND = 2,             // the request is to be sent
    HTTPSTATE_FIRST_BYTE = 3,       // waits for the first byte of the answer
    HTTPSTATE_HEADER = 4,           // reads its header
    HTTPSTATE_BODY = 5,             // reads its body
    HTTPSTATE_DONE = 6,
    HTTPSTATE_FAILED = 7
};

// what a request wants (ProtoHttpT::iMode)
enum
{
    HTTPMODE_HEADER = 1,            // only the header
    HTTPMODE_HEADER_AND_BODY = 2,
    HTTPMODE_BODY = 3,              // any other value does the same
    HTTPMODE_BODY_CUT = 4           // the body; what the buffer has no room for is thrown away
};

typedef struct ProtoHttpT
{
    struct SslT *pSsl;          // +0x000 ProtoSsl connection (SslNew 0x224160 / SslDestroy 0x224190)
    char aHost[0x100];          // +0x004 host of the open connection (ProtoHttpRequest)
    int iSecure;                // +0x104 meant for 1 = https, but nothing sets it: always 0, so ProtoHttpRequest never uses an
                                //        open https connection again
    int iState;                 // +0x108 HTTPSTATE_..
    int iMode;                  // +0x10C what is wanted ('mode'), HTTPMODE_..
    int iCode;                  // +0x110 HTTP result code ('code')
    int iDate;                  // +0x114 'date', always 0
    int iClose;                // +0x118 1 = the server closes the connection after this answer
    int iHeadSize;              // +0x11C 'head'
    int iBodySize;              // +0x120 'body' (Content-Length, -1 = not told)
    char *pBuf;                 // +0x124 receive buffer
    int iBufSize;               // +0x128
    int iBufRead;               // +0x12C read offset in pBuf
    int iBufEnd;                // +0x130 end of the received data in pBuf
    int iBodyRecv;              // +0x134 body bytes received
    int iUnk138;                // +0x138 not used
    int iReqCount;              // +0x13C requests made with this object (keep-alive is asked for from the third on)
} ProtoHttpT;

ProtoHttpT *ProtoHttpCreate(int iBufSize);                                  // 0x219020
void ProtoHttpDestroy(ProtoHttpT *pHttp);                                   // 0x2190B0
void ProtoHttpUpdate(ProtoHttpT *pHttp);                                    // 0x2190E0
int  ProtoHttpRequest(ProtoHttpT *pHttp, const char *pUrl, int iMode);       // 0x219570 (0, -1 bad url, -2 buffer too small)
int  ProtoHttpStatus(ProtoHttpT *pHttp, int iSelect);                       // 0x219930 (4cc selector)
int  ProtoHttpRecv(ProtoHttpT *pHttp, char *pBuf, int iMin, int iMax);      // 0x219A00

#ifdef __cplusplus
}
#endif

#endif
