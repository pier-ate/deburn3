# Matching notes: src/vehicle/networkcarsetup.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0018C2C0 C_vt_003B11C8::Slot0

FUNCTION: 0x0018c2c0
(esc244: matches with ddc's body, the chained `m_1a94 = m_1a23 = false` and the +0x1A22 byte masked through a
byte pointer. Earlier history, when it differed: the game stores the masked +0x1A22 byte right after +0x1A21 (before +0x1A24..0x1A28), ours after +0x1A28; tried: |= mask in place, local keep byte; esc85: five 1-bit bitfields cleared (same code), the clear before the +0x1A20/21 stores, the three stores in a forceinline helper (no change); sv47_10: char bitfields for +0x1A20/+0x1A22 in either order, the &= after +0x1A28 (all score 10), one unsigned-int bitfield word for +0x1A20..23 (15, dword and/or); sv82_10: the +0x1A20..22 group before the vector stores (47: the whole RMW moves up with it); suspect: scheduler priority from something outside this body, e.g. the original reset was an inline CPlayerInput helper; best score 10)

esc244 (ddc): the +0x1A22 byte read before the +0x1A20/21 stores and written back masked after them
(gear/f8/f10 cleared, top kept) puts its store right after +0x1A21's, as the game.

## 0x0018C3D0 C_vt_003B11C8::Slot7

esc204: the claim is the loop's own arm (the game places it after the return and jumps back to the
store); `unsigned i` gives the `cmp offset,0x708; jb` exit; the set pointer gives the found arm's
set+i*0x168 base (flag +0x615, voice +0x550).
