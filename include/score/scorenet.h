// Score-side net session helpers (score.cpp, 0x190270-0x190400; n2_score). Each is called with
// ESI = &g_netSession and EDI = the racer's slot (signed byte): sets a flag bit in byte
// [+0x4D8D or +0x4D93 + slot] of every connected player record. Placeholder names.
#ifndef SCORE_SCORENET_H
#define SCORE_SCORENET_H

#include "net/netsession_min.h"

void NetFlag10_A(CNetSession *session, int slot);   // 0x00190270 (+0x4D8D |= 0x10)
void NetFlag10_B(CNetSession *session, int slot);   // 0x001902A0 (+0x4D93 |= 0x10)
void NetFlag08_A(CNetSession *session, int slot);   // 0x001902D0 (+0x4D8D |= 0x08)
void NetFlag08_B(CNetSession *session, int slot);   // 0x00190300 (+0x4D93 |= 0x08)
void NetFlag01_A(CNetSession *session, int slot);   // 0x001903D0 (+0x4D8D |= 0x01)
void NetFlag01_B(CNetSession *session, int slot);   // 0x00190400 (+0x4D93 |= 0x01)
void __stdcall NetFlagSet_A(CNetSession *session, int slot, bool flag);   // 0x00190330 (slot=ECX, flag=BL, session on the stack, ret 4)
void __stdcall NetFlagSet_B(CNetSession *session, int slot, bool flag);   // 0x00190380 (same, +0x4D93)

#endif
