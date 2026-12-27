# Matching notes: src/cg1/online/C_vt_003AC7CC.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "eaonline/onlinemessage.h"`
XlUserDefaultConfig 0x36EEE8, the library's sign-in messages (q27x)

## 0x001B5D90 CheckPacketParity

FUNCTION: 0x001b5d90 ?CheckPacketParity@@YA_NPAEH@Z
(f38w: 13 -> MATCH without the volatile view. The final test reads the byte back, `pkt[0] == saved`, instead of
`sum == saved`, and the flag merge is four compound assignments; the game's three separate header loads are then
the compiler's own, each folded into its use.)
The first byte of a packet holds an XOR of the whole packet in its upper six bits; bits 0 and 1
are flags. Recomputes it in place and restores the byte when it doesn't match.

## 0x001B5E70 CXNetLink::Reset

f38w (6, unchanged): the eight stores after m_14 as one inline (LinkClearState(this)), all nine as one inline,
the strncpy in an inline too, a dst local in front: all 6; the inline of eight in front of `m_14 = 0` 8, behind
the strncpy 30. The f38u one-statement rule does not move a pushed argument here either.
FUNCTION: 0x001b5e70 (k4s: matches with the two first stores volatile, see below; earlier: m_14 store scheduled after the strncpy dst push in the game, before it here; tried: non-LTCG strncpy stand-in, dst local, literal local, int sizes, state-first, chained zero, zero local, loop/explicit m_2c, caller byte store, &m_addrText[0], this cast, this-copy local, inline CopyAddr helper, m_14 later/twice, hook/recv store swaps, socket first; suspect: scheduler tie, not source; esc271: strncpy first (49), second (30), after memset (46), a char* dst local with 16 (6); /G7 and /G5 do not move it either; no look-alike; esc318: char *dst local named after the other stores with m_14 last before the call (8), m_state = m_14 chain, src literal local, size_t count local (all 6); class: scheduler tie (one store vs the last push); esc576: permuter 500 s mix (6); best score 6)

k4s: both stores volatile keep this order in front of the strncpy's pushes (either one alone: 6).

## 0x001B62A0 CXNetLink::SendTo

Reads the link's waiting datagram into its receive buffer; returns its size, 0 on a socket error.
(No game copy: expanded in RecvFrom. f39e: a file-level helper only because the member declared for this in
include/cg1/xnetlink.h, ReadDatagram(void **, DWORD *, DWORD *), has the old, too large shape.)

## 0x001B6310 CXNetLink::RecvFrom

FUNCTION: 0x001b6310 ?RecvFrom@CXNetLink@@UAEHPAPAXPAK1@Z
(f38w: 6 -> MATCH. The receive half is an inline whose result is assigned to `result`: the inline's return value
is a phi the compiler keeps apart from `result`, so the n >= 0 paths return it from EDI with their own epilogue,
the n < 0 path returns the constant, and the select-fail path returns the zero register EBX. Written out in one
body, every form either merged the exits (6, 26) or lost the EBX zero register (83).
f39e: f38w's inline also held the three output stores and cost more than the game's inliner threshold: expanded
only under the harness's small-program bonus (tsweep: 0 at the driver's default and T64, 147 = a call at T56 /
T60 and in the whole-program link). With the inline cut down to recvfrom + the error check and the stores here it
expands at T56 too. Its arguments must be the link itself: passing m_socket / m_recvBuf / m_recvSize as values
loads all three before the two `lea`s (23).)
Polls the socket; returns the datagram's size (0 when nothing arrived or on error).
