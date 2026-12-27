# Matching notes: src/vehicle/vehicle_013.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0018FFB0 CCarControls::Receive

h5v (64 holds, 18 forms): the tail laid out with goto or a switch, the Write pointer forms: 64 or worse; the left byte
count as a local 142, the copy in an inline helper 127.
FUNCTION: 0x0018ffb0 ?Receive@CCarControls@@QAE_NPAUCSnapshotBuffer@@_N@Z
(h12v 64 -> MATCH: two returns at the end, `if (extra) return false; return true;`, not a stored bool (55 -> 0), and
the stream calls take pkt.Data(), an inline that returns `this` (64 -> 55: VC does not merge it with the &pkt PackFull
gets, so the full arm takes the address again). History: esc518 200 -> 64: StreamSeek
through (CMemStream *)&snap->f60 with StreamTell through s (two access paths: cl does not fold base - base, the game's
rewind), `bool ok = extra == 0` before f7c++ (the game's load/inc/store), basic[4] (the game's dword load of the
3-byte packet); left: the shared `return false` block sits after the full check in the game (ours after the basic
one) and the full arm's Write(&pkt) re-leas &pkt (ours mov eax,esi); tried for the block: basic arm first (69),
else-arm reads (130/147), split checks/reads (74), ?: and || conditions (145/74), buf/n locals (123), goto (64).
f11c (all 64, same code): Write(&pkt) through a helper taking the packet by reference, PackFull's argument through
a by-reference address helper, a `full8` pointer local for the Write, the full check as `!(left >= 8)` and as
`if (left >= 8) Read; else return false;`.
f42j: a bool-returning check + Read helper (`if (!TryRead(s, &pkt, 8)) return false;`, either body order, or
through a `got` flag) 127; a bool CanRead(s, n) helper 64 (same code); the basic arm as `if (>= 3) Read; else
return false;` 147; one `fail:` label in the full arm with a goto from the basic arm 64 (same code).
Older note: frame/branch shape match; stream remaining-bytes check hoists m_cur (esi) in the original vs m_base here, and the original rewinds as m_cur = (m_base - m_base) + m_cur - N; tried: size-cur+base, size+(base-cur), cur local, split full/basic paths; esc421: Tell/Seek inline helpers (kept as the readable form, same 200), unsigned Tell/Seek (200), a StreamLeft helper (200), ReadN/Back helpers (229), explicit `(int)base - (int)base + (int)cur - n` int arithmetic (200: cl folds base - base in every form, so the game's unfolded `mov ecx,edx; sub ecx,edx` is not source arithmetic; suspect two separately loaded m_base reads merged after reassociation))

esc518: Seek through the snapshot member and Tell through s: two access paths keep
the game's unfolded (base - base) + cur - 8
