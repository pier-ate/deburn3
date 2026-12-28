// Stand-ins for src/frontend/online/accountdetails.cpp's StartEaTosDownload (p123_fe): same as the 0xA5800 case.
#include "frontend/online/createaccount.h"
#include "net/netsession_min.h"
#include "common/conv.h"
#include "common/pin.h"

extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")

static void (*volatile g_tcLib)(int);
static void *volatile g_tcEsc[8];
static volatile int g_tcSink[16];

extern "C" {
ProtoHttpRefT *ProtoHttpCreate(int size) { g_tcLib(size); return (ProtoHttpRefT *)g_tcEsc[0]; }
int ProtoHttpRequest(ProtoHttpRefT *h, const char *url, int mode) { g_tcEsc[1] = (void *)url; g_tcEsc[2] = h; g_tcLib(mode); return 0; }
}
PIN_FUNC(ProtoHttpCreate);
PIN_FUNC(ProtoHttpRequest);

// 0x1BA6A0 CLobbyClient::GetTosUrl: this=ESI (kept), buf and size on the stack, ret 8; calls out.
void CLobbyClient::GetTosUrl(char *buf, int size)
{
    CONV_STACK(buf);
    CONV_STACK(size);
    char *p = (char *)this;
    g_tcLib(1);
    g_tcSink[0] = p[8];
    g_tcSink[1] = p[9];
    g_tcEsc[3] = buf;
    g_tcSink[2] = size;
}
