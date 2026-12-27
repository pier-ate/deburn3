# Matching notes: src/net/C_vt_003AC6E8.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#define OWN_g_localSlotA`
(b6x) config/inobject_keep.txt

`const float krNetSteps = 255.0f / (2.0f * krPi);`
(q18x: krTwoPi is not in this file's run) 0x005A3900 40.5845 angle to the byte of a packed pose

`#include "game/snapshotin.h"`
k2x: g_snapshotIn.header (0x004D5144)

## 0x000FF090 AbsVec

FUNCTION: 0x000ff090
Componentwise absolute value (result slot in EAX, the vector pushed).
HAND-ASM: 0xFF09A stores the mask to [esp+0xC] and reloads the pointer `mov esi,[ebp+8]` for
`andps xmm0,[esi]`; VC 7.1 _mm_and_ps loads both operands into registers (esc18 t1.cpp f_absv).

## 0x000FF0E0 __declspec

FUNCTION: 0x000ff0e0
Dot product of two unit vectors, clamped to [-1, 1] (a = EAX, b = ECX, result in XMM0).
match_m36: declared (b, a) so the EAX operand is set up first at the call sites (ClampedDotR in trackaudio.h).
g16: `extern inline` (COMDAT, esc514): SignedAngleAbout 0x10C3B0 spills its two normalised vectors to the stack
across this call and reloads them (0x10C42F / 0x10C489), where a plain function let the whole-program link keep
them in XMM3 / XMM4 (47 -> MATCH there; AngleBetween 0xFF160 and the other three callers unchanged).

## 0x000FF160 HEADER_INLINE

FUNCTION: 0x000ff160 AngleBetween
Angle in degrees between two vectors (a = EAX, b = ECX, result in XMM0). A header inline
(include/core/anglebetween.h), out of line in every caller: a COMDAT, so the callers assume it clobbers
every XMM register (esc227: 0x17AEC0, 0x125D70; moved into the header by esc229).

## 0x000FF270 CMatrix::Orthonormalise

FUNCTION: 0x000ff270
Whole function under inline_depth(0) with spelled-out cross products in the degenerate cases.
Orthonormalises the rotation rows of the matrix in ESI. The rows are normalised first; a row of
zero length is rebuilt as a cross product of the other two; otherwise the two rows least
aligned (smallest |dot|) with the third are rebuilt from the cross products.
esc564: a CMatrix member (core/matrix.h), as esc562 found from its caller 0x160080.

esc246 (ddc): the two lengths live in d.x/d.y (the game's [esp+0x10]/[esp+0x14] slots, reused for the
dots), the row pointers taken after each previous NormaliseLength, `0.0f < l` compares, and the
3-way pick as plain nested if/else (no early returns or goto).

## 0x000FF650 MatrixAxisAngle

i1n: the parameter order (m, axis, angle, pos) is read from MatrixSlerp's argument set-up.
FUNCTION: 0x000ff650 ?MatrixAxisAngle@@YAXPAUCMatrix@@PAUCVec4@@PAM1@Z
Axis, angle (degrees) and translation of a matrix (axis = EAX, angle on the stack, pos = EDI,
m = ESI): the axis is the antisymmetric part of the rotation, the angle atan2(|axis|, trace-1);
a near-zero angle with a negative trace falls back to MatrixToQuatAxis. The translation is
re-expressed in the basis (I - m) with its origin row, normalised like NormaliseLook.

`*angle = ATan2(len, trace) * 57.2957764f;`
esc62: the game's 0x42652EE0 (0x3B1C28); RAD_TO_DEG is ...EE1

## 0x000FF830 MatrixSlerp

FUNCTION: 0x000ff830 MatrixSlerp
i1n (119 -> 0): the slots come from one matrix built up in r on both paths, a separate `step` matrix, `rel` as a
reference to the product temporary, and one `aPos` declared outside the branches and used by both.
Blends matrix a towards b by t in [0, 1]: t <= 0 gives a, t >= 1 gives b; otherwise the relative
rotation (normalised a * b, as axis and angle in degrees) is scaled by t and applied to a, with
the translation interpolated linearly (a nearly-equal pair is interpolated row-wise and
renormalised instead). *angleOut receives the remaining angle in degrees.

The game copies the Rotation result into rot through the returned pointer (EAX):
CMatrix::operator= inlined. Under this inline_depth(0) the assignment would be a call, so
the rows are copied by hand through the temporary's address (a `const CMatrix &` copy
reads the slot off ESP instead; a __forceinline helper drops the copy) (esc119).

## 0x000FFDD0 Func_FFDD0

FUNCTION: 0x000ffdd0 Func_FFDD0
esc246: MATCH with the row-by-row copy of the slerp result into dst (ddc). sv46_09 had tried that copy
alone at score 9; it matched here together with this TU's other ddc bodies (0xFF270, 0x100F00).
Builds the per-step transform towards matrix `a`: dst = normalised(src) * a, out = (a.pos -
src.pos) / n, then dst = slerp(identity, dst, 1 / n). src = EDI, dst = ESI, rest on the stack.

`dst->row[0] = m.row[0];`
esc246 (ddc): row by row, not *dst = m

The trailing header and counter of the snapshot state (+0x1740 / +0x1750 of the player): cleared together
by one inline member (f38u: that makes them ONE statement in front of the ResetBoundsAndMsg call, so the
call's EAX argument `lea` is set up above all eight stores, as in the game).

## 0x000FFF00 CNetPlayer::Func_FFF00

FUNCTION: 0x000fff00 ?Func_FFF00@CNetPlayer@@QAEXHH@Z
f38u 8 -> MATCH: the header at +0x1740 and the dword at +0x1750 are one sub-object cleared by an inline
member (SNetSnapTail::Clear). VC sets up a register argument one STATEMENT above the call: with the
header Reset() and the `m_1750 = 0` store as two statements the `lea eax,[esi+0x6f8]` sat between them
(score 8 in every earlier form: arg locals, typed views, swapped stores); as one inlined statement the
lea goes above all eight stores. History: esc368's Init() member on the +0x6F8 object put the lea first
too, but based the stores on EAX (16).
Constructs a player record in place (called for the eight records at session+0x9A60): clears the
record (owner forwarded to Reset), stores `value` at +0x1654 and puts every message header slot
into the "none" state.

## 0x001002F0 CNetPlayer::Func_1002F0

==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
address order; .bss in predicted name-hash order (docs/research/bss-order.md).

`CVec4F g_netWorldMargin(50.0f, 50.0f, 50.0f, 0.0f);`
0x0040A200 (b4x)

The same reset in another store order: the block at +0x6F8 in 0x100440 (its a/c take AL from the
preceding memset's zero EAX). esc207: the Reset order there scores 13, this one 6.

## 0x00100440 CNetPlayer::Func_100440

FUNCTION: 0x00100440 ?Func_100440@CNetPlayer@@ (MATCH: the 0x5E8 zero block as an explicit int loop of 0x40 stores, not memset; the memset form scheduled `mov ecx,0x40` early (score 6). Earlier levers: short -1 at +0x6EA, SMatPair::Init inline vs call, head store order)
Clears the player record to its idle state (called for each lobby slot and from Vfn00).

## 0x00100B00 SSampleRing::Add

Wrapped 16-bit stamp order: s is newer than o (s just past the wrap while o is near the top counts as newer).
esc207: the branchy form with ushort params is what 0x100BB0 inlines (its param copy is the `mov cx,ax`).

Link-only escape (p572, esc229 linkctx.py kind 2): six harnesses escape g_audioTime. /OPT:REF drops the array.

## 0x00100BB0 CNetPlayer::Func_100BB0

FUNCTION: 0x00100bb0 ?Func_100BB0@CNetPlayer@@
(esc207: SSampleRing::Add's 2nd param is unsigned short (`mov dx,[+0x95e]`), and both stamp checks are one
inline StampNewer(unsigned short, unsigned short) whose ushort param copy gives the game's `mov cx,ax`.)
Handles a pending received message (header at +0x938) for the stamp `id`: records the arrival
time in the sample ring, queues it in the entry ring when newer than the last one (and the
race allows it), otherwise passes it on to 0x1012B0, then clears the pending bit.

## 0x00100F00 SEntryRing::FindAndPrune

FUNCTION: 0x00100f00
esc246: matched once the final lookup is written out as its own loop (ddc) instead of a second FindStamp
call (was 71; esc10/esc207 history: ring in EBX, StampNewer helper, `p = &m_e[j]` in the arm).
Finds the entry with the given stamp, drops every entry older than it (RemoveEntry inlined),
then looks the stamp up again (ring EBX, stamp EDX, result EAX).

`SRingEntry *result = 0;`
esc246 (ddc): the second search written out, not FindStamp again

## 0x00101080 RemoveEntry

FUNCTION: 0x00101080
Removes an entry by moving the last one into its place. (r, e): the caller sets e=EAX before r=EBX (esc144).

## 0x001010F0 NetClockSinceBase

`int                  m_24[3];`
never set or read; matching (i5s): the record is 0x30 bytes. A frame

## 0x001012B0 CNetPlayer::Func_1012B0

esc44 wrapper (from ddc): ApplyCarPose holds the aligned SMatPair, so a direct call from its body limits
Unpack to two register params (R11: out1 re-homed on the stack); through this it keeps out1 in EBX.

## 0x001014F0 ApplyCarPose

FUNCTION: 0x001014f0 ?ApplyCarPose@@YGXHPAUCNetPlayer@@PAUSRingEntry@@@Z
esc377 (96 -> 39): the ring slot is written by index and the ring pointer re-derived from the reloaded count,
g_trafficDrivers[id] indexed at each use. i1n (39 -> 0): Unpack's parameter order (msg, tag, out1, out2), which
also fixes the later scratch registers (39 -> 8), and the snap byte stored through a named reference, which puts
its store before the `add esp` (8 -> 0).
Applies pose n of a received snapshot entry (poses are 0x16 bytes each from +0x30): unpacks it
into a scratch matrix pair, finds the traffic car it names (assigning it to this player's racer
slot when it is not a trailer), checks the car belongs to this player and stores the pair in the
player's pose ring (+0x3B70, index +0x4D70) with the step transform towards it.

## 0x00101790 CNetPlayer::Func_101790

FUNCTION: 0x00101790 ?Func_101790@CNetPlayer@@ (l4c 7 -> MATCH: the peer pointer read in two equal arms. Older, all 7: f38u: both guard bytes through one `const char *` local, one `char` local, both, a FlagSet(const char &) inline, a FlagAt(const char *, int) inline; only scratch registers differ:original loads this+0x6f4 into EAX and the byte into CL (mine ECX/AL), so the stamp goes through ECX not EDX and the pose count through EDX not EAX; everything else, incl. the EBX save and the 0x10EC10 call, agrees; tried: ready/active byte locals, peer pointer local, stamp local, towed==car operand order, unsigned char id, one || guard instead of three early returns = same 7, do-while pose loop = 16; suspect: scratch tie-break from the NONMATCHING callees Func_101120/ApplyCarPose; esc324 (all 7): the guard as a forceinline bool helper (43), both guard bytes through one `NetByteAt(base, ptrOff, off)` inline, a stamp local + shared loop counter, the driver's direct call removed (game has 1 call site, ours 2); class: regalloc tie (instructions identical); esc576: the peer byte through a typed struct pointer, NET_FIELD(char *, 0x6f4)[0x210], the m_race byte raw, separate/nested guards, a bool `ok` value (esc560), `&& this` / `|| !this` (esc562), permuter 500 s mix: all 7; w54c (all 7): the byte as a `bool` member of a typed peer struct, the same behind a nested struct member (like guard 1's m_1a20.m_24), the peer pointer as a member of a CNetPlayer view struct, `((char *)((void **)&m_race)[1])[0x210]`; the guard-3 pair (ecx/al vs the game's eax/cl) is the allocator's free order after guard 1 (ours frees ptr then byte, so the next ptr takes ECX; the game's next ptr takes EAX again), not a source typing; best score 7)
Applies a decoded car-pose ring entry (e=EAX, this=ECX): runs the car update, queues the pose
records, then un-validates the poses of any two cars that tow each other and nudges the
scripted car (id at +0x4D9D).

## 0x001019B0 Func_1019B0

FUNCTION: 0x001019b0
i1n (98 -> 0): every ring access is indexed (`m_ring[i]`, no entry pointer local), which gives the loop pointer
the game's +0x20 bias, and the rows go through a reference to the master matrix (its pointer read once).
Applies the stored pose-ring entries of a player (player on the stack, ret 4): when the flag at
+0x4D78 is set, hands each entry's velocity to its car and, unless the entry carries the "snap"
byte, makes its matrix the car's master and current matrix; then while the catch-up count at
+0x4D74 is positive, blends every flagged entry's step transform into its car's master matrix
(orthonormalised, translation moved by the entry's step) and drops the count by one.

## 0x00101C90 CNetPlayer::Func_101C90

FUNCTION: 0x00101c90 ?Func_101C90@CNetPlayer@@
Matching notes: RemoveEntry is declared (ring, e) (the game sets e=EAX before ring=EBX), the old stamp is
read twice from the field (`*(int *)` for the -1 test, `*(unsigned short *)` for IsStampNewer) and 0x4D8C is
cleared before the m_179c restore (esc144). esc303: the stamp stays 16-bit all the way down: `now` is an
unsigned short passed raw to Func_100BB0(unsigned short), which hands it to SSampleRing::Add(unsigned short,
..) and Func_1012B0(m, unsigned short); with all three ushort (and the driver's extra direct 100BB0 call gone:
the game's only caller is here) the `movzx` goes and the 100BB0 entry keeps id=EAX, this=ECX.
Per-tick receive step (this=EAX): stamps the player, then (when the lobby clock runs and the
player is a live remote) feeds the entry ring, applies the oldest due entry, and watches the
age of the last arrival: more than 180 ticks quiet switches the race record to state 2.

## 0x00101FA0 CNetPlayer::Func_101FA0

0x103F50: this=ESI, d=EDX, c=ECX, a/b on the stack (ret 8). esc102: a member with d declared before c
(game call sites set up ECX, then EDX, then `this`: reverse declaration order).

## 0x001020A0 CNetPlayer::Func_1020A0

FUNCTION: 0x001020A0 ?Func_1020A0@CNetPlayer@@
matching (i5s, 309 -> MATCH): `gate` is one `&&`; GetRec's results are used in place (no named SRec16); the message
address is formed at each use and named only after PackFull, in both arms; the gated arm comes first; `count` is
zeroed before PackFull; Push takes the tag as unsigned char; SPoseTailPack is 0x30 bytes.
Builds and queues the local car's pose message (this on the stack, ret 4): when the lobby clock
runs, the player is a live local and the send stamp is due, packs the slot car's state into the
0x30-byte message at +0x6F8 (PackFull) and, while the send-rate gate allows, appends one 0x16-byte
record per flow car that belongs to the free session slot (and per car it tows); then posts the
message with the record count folded into its length and resets the input tables.

## 0x00102610 SendPlayerList

FUNCTION: 0x00102610 ?SendPlayerList@@YIXHPAUCNetPlayer@@@Z (MATCH m9h 6 -> 0, 38 forms: the message copy with a
byte counter, its source through a `states` local. History: m8h 6 unchanged, 14 forms: source and target pointers from the counter 177-210, others 6-89. m3c 6 unchanged, 12 forms (equal arms and volatile accesses in the copy 6). i4s 99 -> 6 (about 2,000 climbed): the table and
the message as members of one view of the player, a count local, the message copy with a walked source and an indexed
destination. Left: `mov eax,ebp` stands before `lea ecx,[edx+0xcb0]` in ours, after it in the game; ~60 forms of that copy
(helpers, pointer / reference locals, AssignRef, index types) are all 6, two walked pointers 52. Older: body shape and p in EDX agree (fastcall dummy first param); original keeps the states pointer live in EBP across the function and makes separate src/dst pointer bumps in the message copy, mine merges them (ecx+eax addressing) and drops EBP; tried: indexed loops, struct overlay, pointer loops, fastcall dummy, dst/src declaration order; esc379 (best stays 99): the game loads m_numPlayers once (`mov edi,[count]` before the loop), but a hoisted `count` local scores 105 (sp still in EAX, not EBP), plus dst from msg+0x30 139, an indexed SPlayerListMsg copy 192)
Rebuilds the player's table of (id, state) pairs from the session (unused slots are -1 / 5)
and, when it differs from the last sent copy and no message is pending, queues a type 9
message carrying the table (header at +0xC80).

matching: the copy counts in bytes (m9h); an int index stays in the addresses or merges the two sides, a walked
source is set up before the target. ids stand 32 bytes in front of states in both tables.

## 0x00102730 AllPeersReady

FUNCTION: 0x00102730
i1n: the check clears one flag of the caller through a reference (the flag then keeps its stack slot).
True when the local player and every other connected player are acknowledged (state 3) in
this player's table of (id, state) pairs.

`CONV_STACK(p);`
i4s / i2o: the whole-program link puts p in EBX, the game pushes it (0xA062F)

## 0x001027C0 CNetPlayer::Func_1027C0

esc687 (esc568 wrapper, one level below the realigning holder Func_101120 as esc683 did for the sound): called
straight from DealWithShuntsAndSlams, RegisterNetworkSlam 0x197680 handed the aligned context on to SlamImpl
0x1989A0, which lost `mine` = EAX in the whole-program link (hubscan: this object, depth 2). The trading-paint
calls stay direct: the game's TradingPaintImpl 0x1987A0 takes everything on the stack.

## 0x00102810 DealWithShuntsAndSlams

FUNCTION: 0x00102810
esc246 (ddc): the race byte's double test comes from the accessors taking p's race pointer twice,
`NetRaceFlag(race)` then `NetRaceSetFlag(race, false)`; a session local in the first S16 branch gives its
EAX load (was 26).
Applies the shunt/slam tail of a received car message: cools down a pending contact, restarts the
local slot's contact timer and the effects, then registers the event the tail names (0..4)
against the racer it names.

esc683: through the inline helper: this function runs under Func_101120's realigned frame, and the
direct call took FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2).

## 0x00102B80 PackPeer

FUNCTION: 0x00102b80
Packs a peer record into its message form (record ECX, message EAX).
h15c: the message pointer in a local: stores through the parameter itself tell LTCG that the callee only fills *m, and
it then removes the caller's own message (0x6A130 175 -> 8). The code of this function does not change.

## 0x00102CA0 ExtractRotationBytes

FUNCTION: 0x00102CA0
i1n: the clamp works in place and returns its argument's reference; one named reference per ATan2 pair and
ATan2 through a by-reference wrapper decide which values reach the asm in registers (74 -> 0).
The three angle bytes of the matrix in EAX (inverse of BuildRotationBytes): a = roll-like
atan2(row0.y, row0.x), b = atan2(row1.z, row2.z), c = asin-like pitch from row0.z.

`if (Abs(pitch) != 1.57079637f) {`
game 0x39A25C = 0x3FC90FDB (esc308; was 1.5708f)

## 0x00103150 CPoseMatrix::Pack

Position as a fraction of the padded world bounds, the two velocity vectors clamped to the
+-127 bounds, then everything quantised. Shared by both packers up to the message offsets.
FUNCTION: 0x00103150 ?Pack@CPoseMatrix@@ (MATCH m9h 2 -> 0, 64 forms: the sign tested again behind the packed word, one tag store per
arm. History: 2, m6c 10 forms with the last component packed per arm 12-28; m3c 12 forms of the tag's read and store 2-75; k4s 28 -> 2 with the two volatile reads at the end; left: the second exit reads the tag into CL in the game, AL in ours; the tag stored in each arm 6-28. i1n 169 -> 28: the clamps write one local twice (`out = MaxOf(v, lo); out = MinOf(out, hi)`), the bounds are by-value VecOf temporaries, the sign flag is set first in AbsFrac, and the fraction packer keeps `whole << 16` (dead in the word, but it orders `neg` before `subss`). Tried (28): the last value named, through a pointer, a three-component helper, the tag in a helper, w as int / unsigned short; worse: tag stored first 63, c2 packed before c1 64, `*out++` 117)

`CONV_STACK_ASM(msg);`
t4: not CONV_STACK (g17 rule 1: &msg aliases the escaped locals); whole-program 191 -> 169

Matching (m9h): PackFixed88 written out, and its sign tested a second time, so that each exit reads the tag into a
register of its own (AL / CL). The volatile stores keep the first exit's two stores in order.

A position packed as 16-bit fractions of the world bounds (padded by the margin).
i1n: the fractions as one by-value vector assigned to a declared local, then the product named, then the sum
(0x103660 13 -> 0; the same helper serves UnpackFull).

## 0x00103660 CPoseMatrix::Unpack

FUNCTION: 0x00103660 ?Unpack@CPoseMatrix@@
esc253 (ddc's forms): UnpackPose wrapper in ApplyCarPose keeps out1 in EBX (R11), hi-first UnpackFixed88.
i1n (13 -> 0): UnpackPosition's fractions are a by-value MakePoint assigned to a declared local.
Unpacks a car pose message: rotation (angle bytes) and position into this matrix, two vectors
into out1 / out2 and the tag byte into *tag.

`extern int g_idBlock[31];`
0x00420BE0 (b6x)

## 0x00103950 CPoseMatrixFull::PackFull

FUNCTION: 0x00103950 ?PackFull@CPoseMatrixFull@@ (k4s 11 -> MATCH: the volatile read of the last component; i1n 152 -> 11 with Pack 0x103150's forms)

`CONV_STACK_ASM(msg);`
t4: as Pack 0x103150; whole-program 174 -> 152

## 0x00103FB0 CPoseMatrixFull::UnpackFull

`else if (msg->f2c & 2)`
i3n: `movzx edx,al; shr edx,1; and edx,1` (written as a shift: `shr eax`)

## 0x001043B0 CNetMsgBlob::Post

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`int g_3EBDBC = -1;`
0x003EBDBC (q27x: nothing reads it)
