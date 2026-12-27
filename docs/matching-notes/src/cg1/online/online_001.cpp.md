# Matching notes: src/cg1/online/online_001.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`const float krTimeRange = 4294967300.0f;`
2^32 (q18x: in front of the maths constants, as in rows 541-545)

## 0x001B6840 __declspec

FUNCTION: 0x001b6840 ?Reset@SPeerSlot@@QAEXH@Z
An out-of-line inline (COMDAT): the body leaves EAX untouched, yet every caller (0x1B6900,
0x1B6A90, 0x1B6BC0, 0xFDB05) reloads EAX after the call, because callers assume a COMDAT callee
clobbers all scratch registers (esc327; R6b). A plain definition lets them keep the slot
pointer in EAX. Defined here, not in netpeers.h, so the copy lands in this module.

## 0x001B6DB0 CNetPlayer::Reset

i3n: the game reads the flags byte twice (`mov dl,[ecx]; mov bl,[ecx]`): the first read goes through the
header's first word, so VC does not share it with the second.

## 0x001B6E10 CNetPlayer::Func_1B6E10

FUNCTION: 0x001b6e10 (MATCH m9h 12 -> 0, 40 forms: the message pointer read through volatile behind the `hello` byte, the id a
plain argument again. History: k4s 22 -> 12: the id for Func_1B80C0 read first (volatile; a plain local 22). Left: `hello` loaded into CL before the ack store in the game, behind it (DL) in ours; volatile stores / slot reads there 12, a volatile `hello` 102. i3n 181 -> 22: two separate reads of the flags byte in SealMsg, SIpOctets, one loop counter for both loops; ~200 forms of those statements all give 22)
Transmit pass of one player: sends every in-slot message that is waiting, then every out-queue entry
whose peer stamp is stale, through the player's transport.

matching (m9h): the byte is read before the message pointer

## 0x001B7240 NetPlayerRemoveSlot

FUNCTION: 0x001b7240 ?NetPlayerRemoveSlot@@YAXPAUCNetPlayer@@H@Z (matches with the ddc src/drivers (esc239); earlier notes: logic and block order match; register allocation differs: game keeps id=EDI, null=ESI, i=ECX, n loaded into EDX first, ours id=ESI, null=EDI; tried: rotated do-while, hoisted zero local (ptr/int), pointer walk, loop-with-break)
Removes the message slot with the given id: resets its out message, moves the last slot into the hole.

## 0x001B7A40 CNetSession::Func_1B7A40

FUNCTION: 0x001b7a40 ?Func_1B7A40@CNetSession@@QAE_NPAVCXNetLink@@HHM@Z
(f38y: parameters in the order the game's one call site loads them, right to left: time and b pushed, then
a in ECX, then link in EDI (0x9668F..0x966A2); this in EAX.)

## 0x001B7EB0 CNetSession::Func_1B7EB0

`void (*g_netTypeHook)(int) = 0;`
0x004A1EC0 (q35x: in front of the counters, as in the game)

## 0x001B7EF0 CNetSession::Func_1B7EF0

FUNCTION: 0x001b7ef0
Drains the transport's receive queue and routes each datagram: acknowledgements, messages
addressed to another slot (relayed), messages from known players (echoed, filtered, stored)
and messages from unknown senders.
esc171: the pump is a done-flag loop; esc185: DispatchMsgSlot is declared (player, msg), so the call sets msg
(EBX) first, right to left, as the game does (R9; the registers stay msg=EBX, player=ESI).

A done-flag loop: c2 merges its two `size <= 0` tests and leaves the pump top-tested (esc171).

## 0x001B81B0 CNetSession::Func_1B81B0

FUNCTION: 0x001b81b0 (matches with the ddc src/drivers (esc239); earlier notes: the original strength-reduces to a base at +0xA8 = m_08 and ours at +0xA4 = m_04, so every store displacement is off by 4; tried: msg computed into a local before the stores (54 -> 25, the original computes msg before the first store), pointer walk (173), hand-unrolled x4 do/for (25), int-index stores (25), int* m_08 store (30), entry declared outside the loop (25); suspect: the strength-reduction base choice (which entry field the induction pointer names); best score 25)

## 0x001B8390 CNetSession::Func_1B8390

FUNCTION: 0x001b8390
i1n: the per-entry test is an inline that sets the caller's slot through a reference (55 -> 6), and the entry
pointer starts after the counter (6 -> 0).
