# Matching notes: src/gamemodes/gamemodes_013.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#define OWN_g_snapshot`
(b6x) config/inobject_keep.txt

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

`#include "game/snapshotin.h"`
k2x: g_snapshotIn (0x004D5144, was two globals)

CBoostBar::Add (0x17A530) as the game expands it in ResetForRace 0x29140: the same steps with the scaled
amount in a local of its own (the game's frame has a slot for the argument and one for the scaled amount).
f38a: the two sums as `bar.m_earned += scaled; bar.m_fill += scaled` (Add's own lines) or as
`fill = scaled + bar.m_fill` cost 0x29140 10 / 6 and flip the m_minFill mulss operands of BOTH V20 functions
below (this body is expanded there and removed late); keep the copies.
i4v: BarCopy reads a value the way a by-value getter does (a copy of the scaled amount for each sum, the bar size read
before the compare); with plain reads ResetForRace scores 18.

Sets the bar's "keep full" flag; a bar that is now kept full is topped up by its whole size. The test reads
the stored flag back (ResetForRace: DL stored, copied to AL, tested). With a constant false the branch is
dead, but VC removes it late: the bar pointer keeps a second use until then, which is why the game's
0x29D30 has `add eax,0x119c; mov byte [eax+0x50],0` instead of a folded `[eax+0x11ec]` (f38a).

## 0x00029B40 CModeCOnline::V00

FUNCTION: 0x00029b40
ResetState: CModeCOnline's own slot 0 (esc56: base vtable dead; every concrete mode's V00 and V51 call it
qualified, so it keeps thiscall).

## 0x00029D30 CModeCOnline::V20

FUNCTION: 0x00029d30 ?V20@CModeCOnline@@UAEXPAUCCarEntity@@@Z
(f38a) The unfolded `add eax,0x119c; mov byte [eax+0x50],0` is BarSetFull(bar, false): the dead read-back of the flag is the bar pointer's second use.

## 0x00029DF0 CModeCOnline::V23

FUNCTION: 0x00029df0 ?V23@CModeCOnline@@UAEXPAUCRacer@@0@Z
h10c 2 -> 0: the m_minFill product reads g_minBoostTime as CBoostBar::Reset does. Older history (h5h 21 -> 2: the
m_minFill product loads m_rate first (the game g_minBoostTime); ~80 forms of that line (either base, both orders,
a local, a helper, before m_multiplier) give 2, 9 or more. Older, w21a: twin 0x273F0's StepBoostLevel is our shape already (the game has ONE m_30 < 3 test, the twin two); per-table value accessors `static __forceinline float BoostSizeAt(int level)` x3 = 27, the game's edx/ecx level copies do not appear; body and frame identical except register choice: orig copies the level through edx/ecx for the rate/multiplier indices and loads the Add argument via eax (ours: eax index, ecx); tried: bar reference vs direct, local size float, bar pointer, set-level helper with level param x2, m_30 re-read as each index; suspect: each table read through its own inline accessor taking the level (the copies are inline-param copies), ours also stores m_30 after the size load; esc125: nested/sequential inline setters taking the level (23-49), `sizes[++m_30]`, an `int lvl` for all three or for the first only (all 21), a rate local (27); f38r (27 forms, 21): the scratch registers rotate, so the game's first arm has two more index temps than ours, each a copy of the one before (that is also why its other arm's Add argument is EAX, ours ECX); no copy survives in: m_30 re-read at each use (++ / + 1 / post-inc 21, through a CBoostBar & 43), level declared outside the if (21), table pointer locals (27), float value locals (27), member-address locals (23), const int & accessors (27), BarSetLevel(bar, m_30 + 1) (27), three per-table setters (27), minFill from the table (26); a chained plain copy (int / long / unsigned) is folded but reschedules the m_rate reload (49); best score 21)
Slot 23 of the group C modes: the race-event bookkeeping, then the boost bar steps up a level
(at the top level it is filled and an award is posted instead) and earns boost for the event.
CBoostBar::Add (0x17A530) is inlined for the 720-unit earning, so it is written out.

h5h: written through `bar`, the level read back through the racer: each re-read is then a copy of the
register (`mov edx,eax`, `mov ecx,edx`) as in the game instead of one shared index.

## 0x0002A180 Func_2A180

h17c 4 -> MATCH: the driver's PIN_FUNC(Func_2A180) dropped (it exchanged EBX / EBP). The notes below are history.
h16c 17 -> 4 (0 in the whole-program link h16cL2: the EBX / EBP exchange is the harness's): the start time read into a local before the leader is stored (0x2A418 .. 0x2A426, -6), and the ids copied
in two groups of four (-7; splits 1+7 .. 3+5 9-10, 5+3 .. 7+1 11). Left: EBX / EBP of the ids[2] / ids[3] copies exchanged;
about 100 forms of the fill, the copy and the header stores.
h15c 116 -> 17: the empty list is filled once in front of the loop (pointer walk), g_5A3768 read into a local before
the m_58 store, the message stamp / type stored before the pending flag. Left: EBX / EBP of the ids[2] / ids[3] copies
exchanged, the in-loop -1 copy two stores early, and the order of the last two global stores. About 650 climbed forms.
FUNCTION: 0x0002a180 ?Func_2A180@@YG_NPAVCModeCOnline@@@Z (MATCH h17c, see above; h15c 17; h13c 129 -> 116: the payload is
CNetPlayer::m_peers, sent from a local SPeerList whose ids are filled by one loop and copied by another; everything up to
the send loop is equal now. Left: the game makes the four -1 copies (ECX, EDI, EBX, EBP) once in front of the loop and
keeps self / clock / index in scratch registers. About 1,000 climbed forms. h5h: 129 holds; g_netClock escaped in the driver 163+ and three
MATCHes of this file lost; the payload in two loops 150, as a struct copy 167. Older: f43k 157 -> 129: CONV_EXPOSE(numPlayers), the game's [esp+0x10] (stored 0x2A235, reloaded 0x2A32E); logic and convention (stack arg) match; the game keeps 3 locals in a 0xC frame, loads the clock with movzx before the Reply push (ours drops it), lays Reply before the host test with Update after it, and unrolls the ten payload stores through four -1 registers (ebx/edi/ebp/ecx); ours: 8-byte frame, Update block at the end, -1 via edx; tried: reply bool + if/else, goto-shared Reply/Update blocks, volatile mode param, int clock with ushort cast, unrolled payload stores; esc407: plain (non-volatile) mode param 166 (mode in ESI as in the game, but the frame drops to 8 and the four -1 registers vanish), `for (k = 2; k < 10; k++) payload[k] = -1` 197 (fully unrolled through one register). The game's -1 in ECX copied to EDI/EBX/EBP and EDX (stores 2..9) looks like copies of one variable, not a constant: esc543 tried `int none = -1, n3 = none, n4 = none, n5 = none;` before the loop for stores 2..9 (155, same: propagated as constants))
Per-frame lobby step of an online group C mode: the host answers the clients' clock requests and a
client syncs to the host, the player list is checked, and once everyone said hello (or the wait
timed out) every player gets a start message with the common timeout. Returns whether to go on.
f12b (155 -> 157, `volatile` parameter removed): the parameter is plain and the driver pins the function
(PIN_FUNC, RULES f8), which gives the game's late `mov reg,[esp+..]` of mode after Func_FCE80 (ours EBX, game ESI).
Left: the frame (game 0xC: numPlayers, self and the send loop's index in memory), the else arm's `-1.0f` store
re-reads mode from the stack in the game, and the send loop: the game reloads g_netClock (ESI) every iteration
(ours hoists it: its address does not escape in the harness), copies the time through XMM0 and stores -1 from
ECX (+0x08, +0x24), EDI (+0x0C), EBX (+0x10), EBP (+0x14) and an in-loop copy EDX (+0x18..+0x20).
Tried for the payload: a struct with int / unsigned / long / unsigned long fields and a 3-entry loop for
+0x18 (178: one -1 register, the loop gives the game's in-loop copy); an inline Set(who, when, a, b, c, d) with
by-value parameters (172: gives the game's movss copy of the time, still one -1 register).

`CONV_EXPOSE(numPlayers);`
f43k: numPlayers lives in [esp+0x10] (stored 0x2A235, reloaded 0x2A32E; the note above)

## 0x0002A440 Func_2A440

FUNCTION: 0x0002a440 ?Func_2A440@@YG_NPAVCModeCOnline@@@Z (NONMATCHING only the movzx ecx,ax widening before the Reply push; tried: int clock + cast at the call (no change); proven: MATCH with CNetMsgPairTable::Reply's stamp declared int - merge item for netclock.h + C_vt_003AC6F8.cpp + the 013 driver copy; best score 16)
Per-frame online upkeep of a group C mode. Until the mode has flagged itself (m_51) the host side
answers the clients' clock requests and a client syncs its clock to the host; then, when the clock
is stable and nothing has been heard for a second, the host is pinged once. Returns whether
the front end's flag is up and keeps m_58 in step with it.

## 0x0002A720 Func_2A720

m8s (65 forms, 21 holds; 19 found, not used): `int count = g_netSession.m_numSlots; char *ref = (char *)g_localPeerRef;` in front of `prog` and the
search inlined over (*(int *)(ref + 8), count) gives every register of 0x2A817-0x2A855 (count EDX, ref ECX, index EAX); `int back =
prog->f98; AddScore(-(back ? back : back))` then keeps the code behind the first AddScore. Left: the id load sinks into the loop's guard, and
f98 is in EAX for EDX. Each way to hold the id load up (volatile, a border, equal arms) puts the count in ECX.
FUNCTION: 0x0002a720 ?Func_2A720@@YA_NXZ (MATCH, m37x 21 -> 0: scratch register rotation, see the comment in the score block; older notes superseded)
m13s 21 unchanged, scratch 19 (47 builds): equal arms on the slot index with a volatile id 29; the id load stays late or the registers turn (68-90).
h19c 40 -> 21 (about 480 forms of the score block): the two racers' scores in an array, the session read before the
slot store, the other racer's block found before the slot search. Left: the slot count / peer reference load order and
the racer index in ECX for EAX (0x2A817-0x2A83A). With FindSlotAmong(ref->id, numSlots) after `prog` those rows agree but for
the late id load, and EAX / EDX swap at the first AddScore instead (26).
h12c (40 holds): g_73B938 through the end block or the racer pool 40; the id read before the slot count 53, prog early 78.
h5h (40 holds, ~270 forms): FindSlotAmong's argument order, a flag local, prog before the search, score-move helpers.
h2k 85 -> 40: the slot search is an inlined helper that receives the peer id and the slot count (FindSlotAmong), both
read before the racer pointer. Left: count/ref registers (game count EDX, ref ECX), `add edi,0x16d0` ahead of the slot
loop in the game, old/f98 in EAX/ECX (game ECX/EAX), `mov ebp,ecx` two rows late; permuter 600 s: 40.
f10c 91 -> 85: `slot->m_44 += prog->f98 - g_73B938; int old = g_73B938;` (two reads; VC keeps the first in a
scratch register and copies it to EBP for the second AddScore, the game's `mov ebp,ecx`; a named `old` first
went straight to EBP). Left: old/f98 in EAX/ECX where the game has ECX/EAX, the copy two rows late, and the
first slot search loads numSlots before the peer ref (the other two sites load the id first and match).
esc538 98 -> 91: BEHAVIOUR FIX: the Send result and Key() go into the peer message (msg.d[11]/d[12],
game [esp+0x40]/[esp+0x44] inside the 0x38-byte msg at [esp+0x14]) before it is copied to every player;
the slot search compares `id == slot.id` (game `cmp esi,[ecx]`). Left: the game loads old (g_73B938) into
ECX before f98 and copies it to EBP after the m_44 store, and loads the peer ref before numSlots; tried esc538:
slot search before `other` (126), a named delta (91).
Differs: the prologue to the player stamp loop and the Func_198250 call match; the slot searches and the kind
switch match in shape but the join layout and registers differ in the scaling tail (v/a/b homes EDI/EBP/EBX vs
ours; the early `return true` exits are laid out differently), the ProfileAdd stand-in's registers are a guess.
Tried: old = g_73B938 first, per-arm slot->m_34 stores. Draft from the disassembly; always returns true.
Stamps every player's peer message and ping clock, folds the local racer's Crash Breaker result into the lobby
slot (kind -> scale -> score deltas sent through the link), then applies the pending profile. Always returns true.

m37x: computed with tools/scratchorder.py. The peer id is read before the racer index; the index is a value of its own
(EAX), and the session is read in place, a scratch temporary (EDX) and not a named local.

`g_73B938 = GmBreakerScale(POOL0(int, 0x1754), m, POOL0(int, 0x1760));`
b4x: the order the game loads them (masked in the harness)

CNetSession::FindSlot (0x0FE590) as the game inlines it into 0x2AB80, 0x2AC30 and 0x2B4C0 (p587: the
link resolves the member to the game's out-of-line copy, so the harness-visible inline body is
repeated here; esc679: the whole-program link called the member from 0x2AB80 / 0x2AC30).

## 0x0002AD10 Func_2AD10

FUNCTION: 0x0002ad10 ?Func_2AD10@@YA_NPAVC_vt_003A98A0@@@Z
esc549: 210 -> MATCH. Both served-slot scans walk a pointer copied from `served` with the counter set
first (`k = 0; s = served;`), the free slot is stored through `(m + 0x24)[k]` (another access path),
id is read before served is formed, `done = true` before FillHeader, the receive arm last
(`if (!flag) {..} ReceiveSnapshot(); return true;`) and the flag written once from a bool local;
the driver's CNetPlayer::SendSnapshotStep is the real body (it was a stand-in with this on the stack).
Online host/client snapshot hand-off (mode in EBX). A client waits for the host's snapshot and
receives it; the host offers its snapshot to every player that has not got it yet. Returns
true when the snapshot was received (client) or every live player has been served (host).
The mode's +0x20 is the host's player id, +0x24 the eight ids already served, +0x48 a flag.

## 0x0002AEA0 ReceiveSnapshot

FUNCTION: 0x0002aea0 ?ReceiveSnapshot@@YAXXZ
(f38a MATCH, layout-sensitive: with the nested BarTopUp / BarSetFull inlines defined earlier in this TU the two loads come out in the reverse of the declaration order while the lea stays [first-loaded + second-loaded], so `size` declared before `base` gives the game's rows; without the nested helper the same source scores 1-5. Re-score this function after any change to the helpers above. History, all before f38a: only the lea's operand order: game lea [ecx+edx] (base+size), ours lea [edx+ecx]; esc187: the header through a reference `h` (h.size in both the memcpy and the sum) fixes the load order (base first) 5 -> 1, the lea order is then source-invariant: size+base, end += forms, end via member/reference, char* and int casts, a SnapSetEnd helper all 1; the real Prepare body in the driver (score.cpp 0x190220) costs 2 (memcpy src/dst homes); earlier: memcpy src/dst order fixed by escaping g_snapshotInHeader/Data in the driver; tried: size+base swap, end via member, s local, memmove; best score 1; esc271: score 5 -> 1 in the 2026-11-01 scorer: base and size as locals (base first) loads size first like the game's lea semantics (base+size) but the two loads then trade registers; ours always emits lea [second-loaded + first-loaded], the game [first + second]: hw cached first, (int)/char* casts, base-(0-size), &((char*)base)[size], forceinline SnapEnd(b,s), chained end store, highWater < end all keep that shape; esc560: still 1 after ~50 more forms + a 900 s permuter run (495 variants):
our lea's LEFT operand is always the second-loaded value (base/size load order flipped by access path: score 5,
lea flips with it), the game's is the first; *(char **) pointer views of base/end, forceinline SnapReceive(ref|ptr)
helpers, base/size/hdr references, raw-offset reads, condition shapes (bool/`!= 0`/always-true `&local` guards:
the esc560 lever of 0x115FC0/0x1298B0), Prepare's result used, a Prepare stand-in that also writes hdr.size: all 1 or 5;
esc660, 19 more: base and/or size copied as 4-byte aggregates or by memcpy into locals (the 0x18510 lever) give
`mov; mov; add eax,ecx` (7-9: the 3-register lea needs both values forwarded), the sum written twice or three
times (9), member-only forms, an aggregate end, a char* base indexed by size, highWater in a local: all 1)
w49f: `g_snapshot.base + h.size` straight into `end` (no base/size locals, h.size in the sum): still 1. The loads
are base then size in both; the game's lea is [base+size], ours [size+base] whatever the source order; fullscore
says the whole-program link scores 6 (worse), so no harness repair to chase.
k1: the load pair of the memcpy is a symbol-pad tie (tools/padscan.py: 0 at 2 of 3 pads); 12 forms leave the same pads.
A snapshot arrives: copy the header and the payload into the buffer and prepare it.

`h = *g_snapshotIn.header;`
k2x: g_game members (see game/snapshotin.h): 2 -> 0 in the whole-program link

`int        f08, f0c;`
+0x08 the snapshot's f18/f1c

The 8-byte ids of the snapshot header and the session mirror (f18/f1c, f08/f0c, a racer's a/b pair) are
compared and copied as 64-bit integers (esc662): `mov r1,[a.lo]; mov r2,[b.lo]; cmp r1,r2; jne;
mov r1,[a.hi]; cmp r1,..` is VC's `__int64 !=`, not two int compares joined with ||.

## 0x0002AF10 SyncSnapshotToSession

FUNCTION: 0x0002af10 SyncSnapshotToSession
h8p 90 -> 0: `changed` is a plain bool (the CONV_EXPOSE was wrong), set first in every arm; numLocal read before numRemote;
if / else for the state. Notes from before the match: `changed` as char / through a pointer / a helper 90; loop bound `s->numLocal` 89, and 90 even without the CONV_EXPOSE. Older: f43k 107 -> 90: CONV_EXPOSE(changed), the game's byte slot [esp+0xb] (stores 0x2AF36 / 0x2AF4F / 0x2AF8A; CONV_EXPOSE_BYTE did not help); esc662 108 -> 107, and the volatile flag is gone: the ids as __int64 (SNAPID) give the game's compare/copy shapes in both places (the header id: lo of both sides loaded, hi against memory, lo store reusing the register, hi reloaded; the loop: snapshot id indexed [eax*8+abs] into two registers, session side walked, stores lo, hi, flag) and the plain bool still lives in the stack byte. ALL that is left is one web: ours makes an EBX zero register (xor ebx,ebx; push ebx; mov [..],bl; cmp [..],ebx) and keeps numLocal in EBP, the game has no zero register (push 0 / immediate stores, `mov esi,[s+0xb0]; test esi,esi`, `mov al,[752D31]; test al,al`) and numLocal in EDX with the temps in ESI/EAX. Diagnostic builds: the zero register goes away when either `s->fB0 = 0` or `g_752D30 = false` stores a non-zero (score 96 / 83), not with push 1, i from 1 or `1 != s->fB0`. Same 107: `const int n` copy of the bound, `numLocal > i`, decl order swaps, long counts, changed declared first, `|| s->fB0`, continue form, `? :` state with the plain bool 110. Worse: an `__int64 id` local in the loop (146-155), walkers for the session side (137), guarded do-while (116), header id through a local (140), unsigned i (112). Lower score but wrong loop shape (kept out): only the header id as __int64 with the old two-int loop 93; loop bound re-read from s->numLocal / the snapshot 91 / 96. Before esc662: orig keeps numLocal=EDX/numRemote=EAX, indexes the snapshot arrays by EAX*8 and walks only the session pointers, and builds state as sete/lea; tried: plain bool, volatile bool, cached numLocal/numRemote/f18, !changed ?: / 10+2*!changed / if-else state, reversed compares.
esc385: BEHAVIOUR FIX f18 is a full int (the game compares and stores the dword at 0x64B2A0; the old
`unsigned short` local truncated it): 106 -> 108. Session walked by pointer locals `r`/`fl` with the
snapshot indexed by i (a/b in int locals, stores a, b, changed, flag) gives the game's [eax*8+abs]
snapshot indexing and lea esi/add ecx walkers, but adds an EBX zero register over the whole function
(push 0, changed=false, fB0, the guard, g_752D30...): 150, 142 with the walkers in the for-init. Kept the
indexed form.)
Mirrors the buffered snapshot's header into the session; whatever changed decides the race state
(10 = changed, 12 = unchanged). The race clock is restarted on the way out.

## 0x0002B4C0 Func_2B4C0

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
