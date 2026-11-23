// PC-port shim: XNet types and functions the game uses (Xbox layouts; online is stubbed by port/platform).
#pragma once

#include <winsock2.h>

typedef struct {
    IN_ADDR ina;
    IN_ADDR inaOnline;
    WORD wPortOnline;
    BYTE abEnet[6];
    BYTE abOnline[20];
} XNADDR;

typedef struct { BYTE ab[8]; } XNKID;
typedef struct { BYTE ab[16]; } XNKEY;

extern "C" {
INT WSAAPI XNetRegisterKey(const XNKID *pxnkid, const XNKEY *pxnkey);
INT WSAAPI XNetUnregisterKey(const XNKID *pxnkid);
INT WSAAPI XNetCreateKey(XNKID *pxnkid, XNKEY *pxnkey);
DWORD WSAAPI XNetGetTitleXnAddr(XNADDR *pxna);
INT WSAAPI XNetXnAddrToInAddr(const XNADDR *pxna, const XNKID *pxnkid, IN_ADDR *pina);
INT WSAAPI XNetInAddrToXnAddr(const IN_ADDR ina, XNADDR *pxna, XNKID *pxnkid);
}
