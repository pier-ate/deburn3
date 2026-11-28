// EA online SDK: small helpers at 0x21C3E0-0x21C5C0 (config/tu_split_eaonline.csv ea12). Non-/GL C (tools/srcsets.py).
// 0x21C3E0/0x21C3F0 belong to LobbyList (list +0x34, LobbyListT::pUser; callers in lobbyapi 0x216394/0x2163D5):
// declared in eaonline/lobbylist.h (ea6c).
#ifndef EAONLINE_21C3E0_H
#define EAONLINE_21C3E0_H

#include "eaonline/lobbylist.h"

#ifdef __cplusplus
extern "C" {
#endif

long NetTimeGetSeconds(void);                                      // 0x21C540 (CRT time(0))
unsigned int NetTime(void);                                        // 0x21C550 (ea12b: local time zone offset, cached)
// 0x21C440 (ea12b): MD5 of pText, of the memory ranges "start:end," it names, and of pText again
void NetMd5Digest(const char *pText, int iLen, char *pOut, int iOutLen);

#ifdef __cplusplus
}
#endif

#endif
