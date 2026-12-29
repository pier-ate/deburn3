# Matching notes: src/net/eventhandlers.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

net/eventhandlers: the game's source file of row 352 of config/xcu/header_profiles.csv. Part of snapshothandlers.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`#include "game/snapshotin.h"`
k2x: g_snapshotIn.data (0x004D5148), the incoming snapshot buffer

## 0x000FDB40 HandleHello

w56c: the two ints ApplyPendingProfile gets (a, b) are the session's own +8 / +0xC (the game reads
`[g_session + 8]`, not the mode object's: the draft read the mode's fields).

esc399: both values are read before the first AddScore (the game holds g_73B938 in EDI across the
virtual call): by-value parameters of an inline helper.

`const char *session = (const char *)g_session;`
i7s: the session in a local for the first call only (2 -> 0)

## 0x000FDBA0 HandleJoinInfo

FUNCTION: 0x000fdba0 HandleJoinInfo
i7s 37 -> MATCH: ONE ApplyPendingProfile call after an if / else that sets `delta` (VC copies the call into both
arms, with the pushes behind the value as in the game; two written calls had their pushes hoisted above the
branch), and ModeMoveScore reads g_session into a local for its first call. The "Left:" text below is history.
i3n (behaviour fix): UnpackPeer's arguments were crossed. 0xFDC5E passes the racer's record in EAX and the
slot's message in ECX, and 0x102C00 reads ECX and writes EAX: the join message goes INTO the racer's record.
w56c 97 -> 37 (behaviour fix included): the two ints ApplyPendingProfile gets are the SESSION's +8 / +0xC
(`mov esi,[eax+8]` with eax = g_session; the draft read the mode object's m_08/m_0c): SSessionView. The slot
count `n` is read just before `m_numSlots = n + 1` (not at entry: ESI = n, EDI = msg as the game, the 4-constant
lands in ESI), the end-block `this` is built in the call (`push 0; lea edi` order), and no `m` local in the
tail (Mode() re-read for the flag and the Kind==5 test: the game reloads g_session after the first call).
Left: the game holds b in EBX and pushes a/b inside each ApplyPendingProfile arm after computing the value
(ours EDI, pushes hoisted above the branch; arm polarity swapped 40, val local 37), and the first
ModeMoveScore g_session load is in ECX (ours EDX).
esc399 138 -> 97: stand-in conventions fixed (Func_198250 this=EDI from the real body's shape: `other` in
ESI across a second call; ApplyPendingProfile's real body with ProfileAdd ESI/EDI, ApplyProfile EAX,
RefreshMenuLists stack: req=EBX, delta=EDI), 131; the -f98/g_73B938 AddScore pair as an inline helper with
by-value params (the game reads g_73B938 into EDI before the first virtual call), and one `e` end-block
pointer for both f98 reads (the first folds to [racer+0x1768]), 97. Left: the slot count is held in ESI
by the game (EDI + an EDX copy for the first loop test here) and msg in EDI (ours ESI), so the 4-constant
lands in EDI (game ESI). Tried esc399: `i < n` loop bound (142: the game re-reads m_numSlots per iteration),
n read before id (neutral, kept). Earlier: for/do-while slot search with a found pointer, n+1 vs m_numSlots-1 slot index, PackPeer/
UnpackPeer/BreakerKind/BreakerScale stand-in shapes (now the real bodies). Fields by disassembly.

## 0x000FDE90 HandlePeerList

FUNCTION: 0x000fde90
esc307 MATCH: m_30DE4 read through MATCH_VOLATILE (a volatile load is never folded into comiss, so the game's
two loads + `comiss xmm1,xmm0` come back without the __m128 frame alignment). Earlier history: (entry compare loads m_30DE4 into XMM0 then m_30D98 into XMM1 (comiss xmm1,xmm0) where mine does comiss xmm0,[mem] (4 bytes short, shifts every jump); the player stores of ids[] are scheduled in a different order (orig: load/store pairs ascending); tried: SPeerList struct local, scalar locals, struct{id,time}+int ids[8], >=/<=/!< orientations, float local for m_30DE4 (scoped too), explicit 8 id stores (93, worse); unsigned short clock compare fixed cmp cx,0xffff and the -1 ECX hoist; suspect: m_30DE4 read through an inline helper/float value kept in XMM0 web; esc116: the ids copy through `int *d = dst->ids` keeps the game's ascending load/store pairs (39 -> 24); entry compare still folds: both-float locals with !(now < last) 41, a forceinline by-value helper 39, !(DE4 > D98) 41; esc224: the esc221 intrinsic `_mm_comige_ss(_mm_set_ss(D98), _mm_set_ss(DE4))` gives the game's two loads and `comiss xmm1,xmm0` but its __m128 temporaries make the frame 16-aligned (push ebp/and esp, 126; in a forceinline helper 144), so it is not the source here)
A peer list arrived (cdecl: msg, unused, session): remember it for every player that is not in
it, and if it is newer than the session's own clock drop back to the lobby menu.
