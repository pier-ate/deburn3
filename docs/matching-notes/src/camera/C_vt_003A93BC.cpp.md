# Matching notes: src/camera/C_vt_003A93BC.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00159750 C_vt_003A93BC::V02

FUNCTION: 0x00159750
h5a MATCH, 36 -> 0: the key loop as a guarded do-while over a float pointer at the first key's y (36 -> 8), and the
scan start stored through the member instead of the `lo` pointer (8 -> 0: m_path loads before the store).
History (before the match): f42k 55 -> 36: the replay-key loop indexed over a `keys` pointer (f42b's
rule; it was a `k++` walk): the loop pointer is set up behind the guard, copy registers and store order agree.
Left: the game biases it to &keys[i].y (`lea edi,[eax+0x998]`, guard through the base), ours adds 0x994 before
the guard. Same code (36): an explicit guard + do-while, a while form, a key reference, an unsigned index;
worse: the array as a member of a view struct over the base (45), other t component orders (38-59), `p`
assigned or by fields (85 / 118), `!= 0` (73), stmtsweep's 31 moves (37+). f10b 73 -> 55: the position is row 3 of the matrix `q` that GetQuat reads
(the game's pos slot [esp+0x70] is row 3 of the matrix at [esp+0x40]; frame 0xF4 now), and the scan start is
a `start` local stored to *lo and divided (the game does not reload *lo after the m_speed store). Left: the
replay-key loop pointer bias (+4), m_scan loaded into EAX with m_path before the pushes (named scan / flow
locals before the call: no change), EAX/ECX/EDX rotation after it. esc518 181 -> 73: real FlowProjectCars/AddPoint bodies in the harness
(C_vt_003A93BC.flow.cpp / .addpoint.cpp), pos.v = PosAt(..).v, a `len` local, the row-by-row CMatrix copy q
that the game's GetQuat reads (movaps copy after the rep movsd one), outQuat / outQuat[1], a `path` local for
the zero stores; left: frame 0xC4 vs the game's 0xF4 (the second PosAt slot and pos sit 0x40 apart in the
game), the replay-key loop pointer is biased +4 in the game (lea edi,[eax+0x998]), the g_camScanSpeedMid
load is scheduled before the *lo store; tried: q/basis in their own scopes (81/110), q declared first (73),
Target via a temp or .v (81/73), key loop by index (114), speed read into a local first (no change).
Older: esc232: LookBasisCall (slot in EBX) 229 -> 215)
Differs: this lands in EDI (game ESI) and the zero in ESI (game EDI), frame 0xB4 vs the game's 0xF4,
the game's AddPoint arg in EDX (stand-in gives ECX). Tried: hoisted vs per-arm g_replayCameraBase
load, CVec4 temp + copy for the key point (matches the game's x/y/z stack shuffle), pointer walk vs
index, `int i = 0` shared with m_964, AddPoint stand-in shapes. Logic follows the disassembly.

## 0x00159A80 C_vt_003A93BC::Update

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`const char *g_challengeDataPaths[5] = { "/ProgData", "/Champ", "/Series", "/Chall", "/Stage" };`
0x003F70F0 (q27x: nothing reads them)
