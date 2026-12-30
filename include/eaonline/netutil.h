// EA online SDK: small helpers at 0x21C3E0-0x21C5C0.
// 0x21C3E0/0x21C3F0 belong to LobbyList (list +0x34, LobbyListT::pUser; callers in lobbyapi 0x216394/0x2163D5):
// declared in eaonline/lobbylist.h.
#ifndef EAONLINE_NETUTIL_H
#define EAONLINE_NETUTIL_H

#include "eaonline/lobbylist.h"

#ifdef __cplusplus
extern "C" {
#endif

long NetTimeGetSeconds(void);                                      // 0x21C540 (CRT time(0))
unsigned int NetTimeZoneOffset(void);                                        // 0x21C550 (local time zone offset, cached)
// 0x21C440: MD5 of pText, of the ranges of the game's memory "start:end," it names, and of pText again. The lobby server names them
// at the sign-in (CPAT) and gets the digest back (CDEV), probably to find cheat devices
void NetMd5Digest(const char *pText, int iLen, char *pOut, int iOutLen);

#ifdef __cplusplus
}
#endif

#endif
