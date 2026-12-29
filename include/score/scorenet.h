// Score functions that tell the other players of an online race about a racer (score.cpp, 0x190270-0x190400). Each sets a
// flag bit in byte [+0x4D8D or +0x4D93 + slot] of every connected player's record.
// The bits: 1 a takedown, 2 a slam, 4 a shunt, 8 trading paint, 0x10 grinding. _A: the racer in `slot` has done it to the player
// of this console; _B: that player has done it to the racer in `slot`.
#ifndef SCORE_SCORENET_H
#define SCORE_SCORENET_H

#include "net/netsession_min.h"

void NetFlag10_A(CNetSession *session, int slot);   // 0x00190270 (+0x4D8D |= 0x10)
void NetFlag10_B(CNetSession *session, int slot);   // 0x001902A0 (+0x4D93 |= 0x10)
void NetFlag08_A(CNetSession *session, int slot);   // 0x001902D0 (+0x4D8D |= 0x08)
void NetFlag08_B(CNetSession *session, int slot);   // 0x00190300 (+0x4D93 |= 0x08)
void NetFlag01_A(CNetSession *session, int slot);   // 0x001903D0 (+0x4D8D |= 0x01)
void NetFlag01_B(CNetSession *session, int slot);   // 0x00190400 (+0x4D93 |= 0x01)
void __stdcall NetFlagSet_A(CNetSession *session, int slot, bool shunt);  // 0x00190330 (slot=ECX, shunt=BL, session on the stack, ret 4)
void __stdcall NetFlagSet_B(CNetSession *session, int slot, bool shunt);  // 0x00190380 (same, +0x4D93)

#endif
