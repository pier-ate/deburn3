// EA online SDK: ProtoAries, the message transport of the lobby and buddy clients (.text 0x221320-0x221E80,
// config/tu_split_eaonline.csv ea15). Non-/GL C (tools/srcsets.py).
//
// Wire format (ea5b, from the senders 0x221B40 / receiver 0x221C60; the connection is a ProtoSSL socket, the
// 0xE4-byte tail of the ref keeps the stream cipher state, see ProtoAriesSend):
//   +0x00  u32 BE  kind   4cc message id ('@tic', '?tic' ticket set-up, then the lobby / buddy commands)
//   +0x04  u32 BE  type   sub id / sequence
//   +0x08  u32 BE  size   whole packet length, header included (the sender rounds it through 0x226460)
//   +0x0C  payload (size - 12 bytes; text payloads are sent with their NUL: size -1 = strlen + 1)
// Send buffer = packets back to back (+0x70 data, +0x64 used, +0x68 flushed position, +0x6C capacity); the
// compactor 0x221320 walks the packet sizes to find the first unsent packet boundary.
// The receive side is one malloc'ed packet at +0x7C (+0x74 total size, +0x78 bytes received so far).
#ifndef EAONLINE_PROTOARIES_H
#define EAONLINE_PROTOARIES_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProtoAriesT
{
    struct SslT *pSsl;              // +0x00 ProtoSSL ref (SslNew 0x224160) of the live connection, 0 = none
    unsigned short uFamily;         // +0x04 sockaddr_in shaped remote address: 2 (AF_INET)
    unsigned short uPort;           // +0x06 port, network order
    unsigned int uAddr;             // +0x08 IPv4 address, network order
    char aSockZero[8];              // +0x0C
    int iLocalAddr;                 // +0x14 'ladr'
    int iLocalPort;                 // +0x18 'lprt'
    char acName[0x40];              // +0x1C host name (0x3F chars + NUL at +0x5B)
    int iState;                     // +0x5C 'stat': 0 new, 2 connecting, 4 disconnected
    int iUnk60;                     // +0x60 cleared by connect
    int iBufLen;                    // +0x64 bytes queued in the send buffer
    int iBufPos;                    // +0x68 bytes already handed to the socket
    int iBufCap;                    // +0x6C send buffer capacity
    unsigned char *pBuf;            // +0x70 send buffer (malloc)
    int iRecvTotal;                 // +0x74 size of the packet being received
    int iRecvGot;                   // +0x78 bytes of it received
    unsigned char *pRecv;           // +0x7C received packet (malloc)
    char aUnk80[0x0C];              // +0x80
    short sSecure;                  // +0x8C 'secu' (set by ProtoAriesControl(1))
    short sCertSet;                 // +0x8E 1 when a 0x54-byte certificate blob sits at +0x90
    char aCert[0x54];               // +0x90
    char aCrypt[0x2F0 - 0xE4];      // +0xE4 stream cipher / packet size state (0x226xxx helpers)
} ProtoAriesT;                      // 0x2F0 bytes

ProtoAriesT *ProtoAriesCreate(int iBufSize);                                                // 0x221420 (ea8e: LobbyApiCreate passes 0x8000; unused)
void ProtoAriesDestroy(ProtoAriesT *pAries);                                                // 0x221470
int  ProtoAriesStatus(ProtoAriesT *pAries, int iSelect);                                    // 0x2214B0
int  ProtoAriesDisconnect(ProtoAriesT *pAries);                                             // 0x221570
void ProtoAriesControl(ProtoAriesT *pAries, int iSelect);                                   // 0x2215B0
void ProtoAriesSetCert(ProtoAriesT *pAries, const void *pCert, int iSize);                  // 0x2215D0
void ProtoAriesUpdate(ProtoAriesT *pAries);                                                 // 0x221630 (returns nothing: ea23e)
int  ProtoAriesSend(ProtoAriesT *pAries, int iKind, int iType, const void *pData, int iSize); // 0x221B40
int  ProtoAriesPeek(ProtoAriesT *pAries, unsigned int *pKind, unsigned int *pType, char **ppData); // 0x221C60
int  ProtoAriesRecv(ProtoAriesT *pAries, unsigned int *pKind, unsigned int *pType, void *pBuf, int iBufSize); // 0x221D20
int  ProtoAriesConnect(ProtoAriesT *pAries, const char *pName, int iAddr, int iPort);       // 0x221D90

#ifdef __cplusplus
}
#endif

#endif
