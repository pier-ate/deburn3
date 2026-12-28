# Matching notes: src/score/score.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const char kScoreCfg[64] = "../Export/ValueDB/Score.cfg";`
0x003A4990 (p5x: a constant array in the game, 64 bytes)

Link-only escape (p572, esc229 linkctx.py kind 2): score's, gamemodes/crashmode's, crashprops' and vehicleaudio's
harnesses escape g_slotCars. /OPT:REF drops the array.

## 0x00197680 RegisterNetworkSlam

FUNCTION: 0x00197680 RegisterNetworkSlam
The first stack argument is the other racer's CRaceProgress ([esp+4], read at +0xC8), the second a value passed
through to SlamImpl, as the net callers at 0x102A86.. push them (esc223). esc226: MATCH once SlamImpl is declared
(other, mine, arg, flag) with its register param `mine` second (all 12 orders of this declaration kept 18 with
the old SlamImpl order; (other, arg, flag, mine) 18, (mine, ...) 29, (other, arg, mine, flag) 22) and `value`
pinned to the stack like TradingPaint's `arg` (without it LTCG passes it in ECX: ret 4, 5).

## 0x00198F90 TruncateTimeToHundredths

`float rest = t - (float)(int)(t / 60.0f) * 60.0f;`
a literal: the first function compiled that reads 60 gives it its one address (q24x)

## 0x001942F0 CRaceProgress::RacerAhead

FUNCTION: 0x001942f0
esc562: 4 -> MATCH as a member function with this = x (CRaceProgress::RacerAhead, game/racers.h since esc564; esc562
used a TU-local view; the driver calls a->RacerAhead(b)): both racer pointers load before the slot byte, dl = x, as in the game. Free-function forms tried in
esc562, all 4-5 or worse: `y < x`, `<=`/`>=` with swapped returns, parentheses, int casts, bool local, `!= 0`,
`&x &&`, a forceinline (b, a) helper, (y, x) parameter copies, racer locals at the top, an inline (y, x) body.
History (esc317 class: load order + regalloc in the slot compare (skip); esc317 tried: forceinline SlotAhead(a, b) helper in the if (4) / returned directly (27), typed CRacer::progress.slot (4), (int) difference > 0 (21), racer pointer array (73); esc268:declared (y, x) (x second) this body gives the game's slot block exactly (both racer pointers first, dl = x, setg) but x/y homes swap to ESI/EDI (8 regalloc only); `y < x` with (x, y) loads both first but keeps dl = y/setl (5); use-count tweaks did not move the homes; esc252 29 -> 4 (ddc's form): `if (y > x) return false; else if (slot compare) return true; else return false;`, `if (d >= half) return false; return true;` and `if (!(d < 0 && d >= -half)) return true; else return false;` give the game's block layout; left: the game loads both racer pointers before the slot byte (racer locals, y first, change nothing; a direct bool return 27); before esc252: block layout: orig puts the shared `xor al,al; ret` right after the 2nd frac compare and the slot compare after it, ours moves the false-return to the end; tried: early returns, if(c)return true forms, !(y>x) nesting; m35: `if (y>x) return false; return slot compare`, return d<half / d<-half forms: 27-35 diff lines, worse; esc150: racer pointer locals (29), slot compare swapped y<x (30), signed char pointer locals (29), `if (y>x) return false` + if-return slot (29), one result variable (51), goto to a shared false label (50); the slot loads' order (game loads both racers before the byte) also stays; best score 29)
True if the racer x is ahead of racer y (this=none: x=EDI, y=ESI). Splits are compared with
wrap-around over half the split count on a circuit.

## 0x00197A20 ScoreTakedownEvent

FUNCTION: 0x00197a20
A takedown-style event for the racer: bumps the counters, adds boost and (when the mode scores)
points. progress=EDI. esc246 (ddc body): the time copied as an int, the streak computed into a local
before the stores, and the work inside `if (state != 3)` (the int *c forms all stayed at score 6).

## 0x00197920 Func_197920

FUNCTION: 0x00197920 ?Func_197920@@YIXPAUCRaceProgress@@H@Z
esc82: the window test is `!(time > field + g)` with the field read twice (no local): a `mark` local
gives `g + mark` into a new XMM register; `t <= lim` gives comiss lim,[time] / jb.
Remembers `arg`'s attacker id in the per-racer slot table (8 entries at +0x3E8, time at +0x3F0).

## 0x00194200 CRaceProgress::IsAheadOf

FUNCTION: 0x00194200 ?IsAheadOf@CRaceProgress@@QBE_NPBU1@@Z
Whether this (`a`, EDX) is ahead of `b` (ECX). The game calls it as a member (ECX set before EDX at
every site: esc293); it was the free __fastcall RaceProgressAhead(b, a) here, which left the member
undefined in the MVP link (the IsAheadOf trap).

## 0x00197EA0 Func_197EA0

`if (RawAt<float>(g_slotCars[RawAt<signed char>(a, 0x19BC)].car, 0xBC) * g_k38994C < 40.0f)`
mph; a literal, as 60 above (q24x)

## 0x001991F0 ScoreComboReset

FUNCTION: 0x001991f0
Clears the combo state: history table back to -1 and every timer disarmed. this=EAX, returned.
esc246 (ddc body): counted for loops for the history (an inner j<6 loop of -1.0f) and the six timers at
+0xF8; the do/while with unrolled stores strength-reduced two pointers.

## 0x00198E60 Func_198E60

FUNCTION: 0x00198e60 (m8r 9 -> MATCH, about 100 forms: the plain order (+0x500 store before the levels load) with the hit count
read through volatile, then an equal-arm use of `i` for the registers. History: 9; m4b unchanged, 12 forms with the increment in a local and volatile accesses: 31-78;m1b unchanged, ~95 forms: equal-arm ternaries on the loads turn the registers step by step, down to 7 with a volatile store of +0x500 (not kept: the +0x68 load still comes before that store); k1a unchanged, 24 forms with the counter at +0x68 as an object with an inlined Add: 56-89; i3a unchanged, 405 generated forms; h15a 14 -> 9: the hit counter and the +0x500 store last (148 of 325 orders of the five statements built; AssignRef 13 at best); h11a no change, 19 forms of the hit counter as an inlined struct method 56-93; esc583 22 -> 14: Credit 0x1994D0 pinned to its declared thiscall in score.drv.cpp (the game's push-victim arg set-up); left: the game stores +0x500 before the +0x68 increment's store and loads +0x80 between them; 17 statement orders: those with the 0x500 store first re-allocate the whole function (51-84), the rest 14-17; permuter 600 s no gain. Older: register roles in the level loop (orig i=EAX lp=EBP tmp=EDX, ours lp=ECX i=EDX tmp=EBP) and the load/store schedule: the game loads [p+0x80] after the [p+0x500] store, ours hoists it above; same shape otherwise; tried: index loop, ++ forms, levels local before/after the 0x500 store, hits0 loaded first, i/lp declaration order, do-while vs while, pointer-end loop, hits through a pointer; suspect: a load/store scheduling difference from the caller context or a struct-typed p; best score 67; esc264: ddc's loop/statement order 67 -> 54, Credit's two flags typed unsigned char (the game's xor ecx,ecx; mov cl,[..] arg loads) 37, byVictim pointer (add eax,esi) 27; left: the 0x500/0x68 store order (game loads +0xC and +0x68, stores +0x500, loads +0x80, inc, stores +0x68; separate hits/increment forms 43-62) and the session/+0xC8 load order after Credit)
f7a: 11 more forms of the five statements, none better: +0x500 store first with levels before/after the increment
(61 / 51: the head is then the game's except the +0x68/+0x80 load order, but the Credit argument set-up turns into
movzx + another push order), post-increment and re-read (61, 68), `hits = old + 1` stored after the levels load
(78, levels in EBP), AssignRef on the +0x500 or +0x68 store (17, 78, 61), hits through an int pointer (61), levels
before the +0x4D4 store (14, identical).
Registers the hit of `p`'s racer on `victim`: marks the contact, advances the level and credits the award.
victim=EDI, p=ESI. Returns false if the victim was already hit.

matching (m8r): the time through a reference and the hit count through a volatile read keep the game's order of
these loads and stores; the equal arms on `i` below emit nothing but count as one more use of it, which
gives i / hits / levels / lp the game's EAX / ECX / EDX / EBP.

## 0x001991B0 ScoreComboExpire

The world's racer slots seen as a member whose inner offset (+0x4D8) equals the takedown times' offset in
CRaceProgress. VC reduces the slot address onto the times pointer only when the two constants agree (h16a).

## 0x00197040 CalculateScoreForTakedowns

FUNCTION: 0x00197040 ?CalculateScoreForTakedowns@@YGXPAUCRaceProgress@@@Z
matching (h16a, 7 -> 0): a plain for loop with a pointer to the current time, and the victim read through
CWorldRaceView4D8 (h3e's rule from 0x194A80). Either change alone stays at 7 or worse.
Older notes (formerly not matching: esc658: the game's `mov ecx,(racers-0x4D8); lea eax,[ebp+0x4D8]; sub ecx,ebp` means its strength reduction saw the walker's start as the TREE p+0x4D8 (so the constant folds into the racers address), ours sees the `times` register; but with no `times` variable (a `#define times ((float *)((char *)p + 0x4D8))`, 74; an in-loop `float *fp = &..[i]` in the do / a for loop, 67; unguarded do 96) VC still walks the times and reads the victim as `[ebx*4+racers]`, with or without a `CRacer **racers` local in the guard / at the top / const / raw (67, in the loop 74), and the window add / 0x18FA test change shape; a `float (&times)[6]` reference or `float *const times` 7; the victim through `&times[i] - times` 83 (as bytes 7; with the macro 33 / 74, through an fp copy 24). esc566: still 7 with times
from a 0x4D8 overlay member array, `(unsigned)p + 0x4D8`, a `CRacer **racers` local; an explicit int racer offset
against times (10) or `(racers - 0x4D8) - p` (36); permuter 600 s mix + 480 s own: 7; esc323: still 7 with `(float *)p + 0x4D8/4`, a hoisted `CRacer **racers` local; a 0x4D8 overlay struct 67, *times walker 73; the game's racer offset is (racers - 0x4D8) - p, ours racers - (p + 0x4D8): IV factoring tie; esc252 27 -> 7 (ddc's form): guarded do-while (`if (i < n) { times = ..; do .. while (++i < n); }`, times declared inside the guard: outside it 27) and the chained `a = b = false` flag clear; left: `sub ecx,ebp` (racers - 0x4D8 - p) where ours subtracts the times walker; esc114: 37 -> 31 with `times[i]` / `racers[i]` indexed off a loop-invariant `times` (the game then derives the racer address from the time walker, `racers - 0x4D8 - p`); left: the game forms that difference against p (`sub ecx,ebp`) after the jle and loads numRacers into EAX before the pushes, ours against times (`sub ecx,eax`) before the jle; victim kind lands in ECX not EAX; tried: >= 0 form, char/bool/RacerNoAwards forms, stamp as local, pointer-walk fp/rp (37), lim local, !(lim>time); esc114: raw `p + 0x4D8 + i*4` / float-index / cast forms (70-77, everything indexed off EBX), an `n` local (78); esc223: 31 -> 27: the game re-tests the victim's kind after the first arm's `me` test fails (`jne` to `cmp ecx,2`), so the net-flag block is `if (victim kind 0 && me kind 2) A; else if (victim kind 2 && me kind 0) B;` (kind now in ECX like the game) with no `stamp` local (`*fp + window`; with the local the add operands flip); left: the entry (numRacers into EAX before the pushes, racer offset formed against p); a member-array overlay / raw index of the times is 67; hk6_02: outer `if (numRacers > 0)` guard 84, victim fetched before the timer test 62, `int n` bound local 83; esc278 (on the score-7 form): times as `(float *)p + 0x136` (7), times declared inside the do (93), a `CRacer **racers` local before/after times (7), victim through an explicit `&times[i] - p - 0x4D8` byte offset (83); best score 7)
f3a (13 forms, none kept): the loop in a __forceinline helper taking `times` as a parameter 27, `times` from an
inline getter 7 (per use 74), a per-entry helper taking `float *` / `float &` 67; a source walker `float *t`
stepped with i (do / for / while, 8 forms) 67-88: the victim is then read as [ebx*4 + racers], so the game's
walker is VC's own strength reduction of times[i], not a source pointer.
Pays out the takedowns whose window has closed (or that were confirmed) against every racer.

## 0x00197D20 Func_197D20

Func_197F90's third argument: the body never reads it, yet both game callers push it (push / add esp,4).
LTCG drops an unread scalar parameter but keeps an unread aggregate passed by value, so it is a one-int POD
struct (no constructor: a converting constructor builds it in the argument slot instead of a push). esc384.
SMeetArg is declared in score/scoreprogress.h (esc688: TradingPaintImpl takes it and SMeetFlag by value too).

## 0x00197F90 Func_197F90

`static float s_parallelAngle = 25.0f;`
0x0041A798 (q33x: it lies among the function statics)

`MATCH_VOLATILE union { float f;`
MATCH_VOLATILE: the sign-bit round trip through memory; plain loses MATCH 0x197F90

## 0x00198390 ProgressReplayHook

FUNCTION: 0x00198390 ?ProgressReplayHook@@YAXPAUCRaceProgress@@@Z
esc102: matched once BreakerKind was declared (state, a, b) and BreakerScale (b, a, mode) (register
arguments are set up in reverse declaration order; sv59_03 found the sites) and the linked arm's
g_fe_5A3759 test jumps to the shared tail (`if (g_fe) goto done; goto swap;`: game jne done / jmp swap).
Fills the Crash Breaker part of the end-of-race block (shares, award total, flags, scale) of this
progress object and, in a linked session, of the other racer's, then swaps via Func_198250.
progress=EAX (EDI inside).

## 0x001987A0 TradingPaintImpl

FUNCTION: 0x001987a0 (m1b MATCH, 26 -> 0: kind stored and points read back through volatile, instead of CONV_EXPOSE(points);
g_tradePoints and rb read first. History: k1a unchanged, 28 forms of an inlined award step without the exposed points (parameter
orders, kind chosen inside / outside, points by reference): 44-84; i3a unchanged, 182 generated forms; h9a: no one-step edit helps; h6a 31 -> 26: rb and combo before points, the bonus as a ternary assignment (~120 forms;
rb exposed 67, kind exposed 33-38, the ternary as the argument 36). h3e no change at 31, 10 forms: a separate `total` local 55 (kind exposed 54), ternary
total 41, step helper variants 48-92, const-ref parameters 59-61; h1e 37 -> 31: the closing flash tests are `A && B .. else if (C && D)`, not
nested ifs (the game's failed inner test falls into the second pair, 0x19894C). h1e, no better: kind picked by
a ternary 49, a value local for the bonus 41-55, a (combo, head, rb, points) helper with one of them exposed
58-81; a volatile read keeps rb's load early but VC then spills rb, not points (59-89). f43j 55 -> 37: CONV_EXPOSE(points) (local-exposure sweep): the game keeps
points at [esp+0x10] (stored at 0x1987F9, reloaded at 0x198811) and kind at [esp+0x14]; with points in memory
the frame is the game's `sub esp,8` and kind gets its `mov [slot],4 / 3` stores by itself. Left: the game
loads points (EDX) and rb (ECX) right after Func_197F90, before head is formed, and never stores points back
after the bonus add (a spill, not a memory variable): ours loads rb at its push and re-stores points. kind
exposed alone 38, both 42, + combo 50, + boost 53, rb exposed 66-70; declaration / statement orders of
points / rb / combo / kind no change; a forceinline (combo, kind, rb, points) helper with the bonus test inside
(arguments right to left = the game's load order) 74-78, with kind / points exposed in it 61-70.
esc688 62 -> 55 and the game's convention in the whole-program link (a, b, arg,
flag all pushed): arg and the never-read flag are one-member PODs passed by value (SMeetArg / SMeetFlag,
score/scoreprogress.h); with `int arg, bool flag` LTCG took arg in EAX and dropped flag, which cost
RegisterNetworkTradingPaint 0x1976D0 and Func_197D20 0x197D20 their call set-up there. Tried: points/kind as one
local struct (60: VC splits it). esc594 68 -> 62: CBoostBar::Add's tail through a `CBoostBar *bar = &pa->boostBar`
pointer (both adds now load the field and add v's register, the whole boost block agrees); left: the game loads rb
right after Func_197F90 and spills points/kind (sub esp,8), ours keeps points in ECX and puts kind in the arg slot;
esc592 81 -> 68: the boost fields loaded into a local before `+= v` (the game loads
the field and adds v's register); the 0x108 add still copies v (tried `v + field`, `t = v; t += field`, `+=`: all keep
it); esc384 105 -> 81: the 3rd argument push comes back with Func_197F90's param as
the POD SMeetArg (103), then the combo pointer local (the 0x26C test read as combo+0x148, as the game) and an rb local
(81). Left: the game spills points and kind (sub esp,8), ours keeps points in ECX and loads rb at its use; tried:
rb/combo/kind/points declaration orders (81/92/115). Older note: orig pushes the 3rd arg to Func_197F90 (push eax / add esp,4; callee never reads it, ours LTCG-drops it) and keeps kind/points/boost in two stack slots (sub esp,8) with ecx=a, eax=arg; ours has a different register/spill layout throughout; same operations and order; tried: (b,a)->(a,b) call order, kind/points locals, 3rd unused param on Func_197F90)
Pays out a paint trade between the cars a and b (placeholder names; the progress objects are
those of the racers each car belongs to): combo award for `a`'s racer, scaled boost and score
on the first racer, a flash when a human trades with an AI.

The game spills kind and points around the test. The volatile store of kind and the volatile read of points are the
only forms found that keep both in memory (m1b: without the first 77, without the second 42).

CBoostBar::Add's tail (0x17A530) through a bar pointer, as the game inlined it (esc594): with raw
RawAt<float>(pa, 0x108) offsets VC copied v and added the field from memory (`movaps xmm1,xmm0;
addss xmm1,[edi+0x108]`); the member form gives the game's `movss xmm1,[edi+0x108]; addss xmm1,xmm0`

## 0x001959A0 DetectAndScoreTailgating

FUNCTION: 0x001959a0 ?DetectAndScoreTailgating@@ (i7a MATCH, 25 -> 0: a dead test on the old target's pointer, the frame time read first; h12a unchanged, 16 forms; h9a: every one-step edit, 24 with `p + 0x598` in a local, not
kept; h6a unchanged: ~100 climbed forms of the kind switch and the tracker
close helper. esc622 53 -> 47: the flash time +0x1BC0 stored before
the pattern +0x1BC4 (as SlamImpl 0x1989A0 writes them); a slot on +0x1BC4 no effect. History: the game stores a dead `mov dword [esp+0x1c],0` (the dist spill slot) at the head of the target-switch branch, which shifts every later jump; the close sequences then differ only in register names; everything else identical; tried: a `prev` racer local set to 0, award argument order (fixed: ScoreTailgateAward is (combo, tracker)), dist declared in the loop (no change), `dist = 0.0f` re-set inside the switch branch (LTCG deletes it as dead, no change); suspect: the game's dist slot escapes or is read later, which LTCG keeps; best score 53)
f42c 47 -> 25: that dead store is an INT zero (`mov dword`, not `xorps; movss`) = an address-exposed int local
of the switch block (`int unusedZero = 0; CONV_EXPOSE(unusedZero);`, it shares the dist spill slot); the same
local at function scope 40, `dist = 0.0f` in the branch with dist exposed 50, a `const float &` zero argument of
a forceinline close helper 47 (deleted). Left: EAX/ECX/EDX names in the two inlined ScoreTrackerClose copies
(game first copy value=EAX flag=CL clock=EDX, second ECX/DL/EAX; ours ECX/DL/EAX and EDX/AL/ECX) and the
m_5B4 index in EDX before the racer load; permuter 300 s: 23.
(comparisons written `!(limit >= x)` for the game's `movss xmm1,[limit]; comiss xmm1,x; jb`)
The nearest other racer ahead (1.5..15 m, faster than 60 mph, within 15 deg of its heading). Staying behind
the same one for 0.5 s pays boost dt*15 a frame (CBoostBar::Add); an AI tailgater flashes its lights (the
inlined CAIBehaviour::StartFlash), a player marks the car ahead (+0x1688). Switching targets (0.3 s after the
last switch) pays the tailgate award (0x199460) and restarts the tracker +0x598.

f42c (47 -> 25): the game stores an int 0 into the dist spill slot here and never reads it
(`mov dword [esp+0x1c],0` between `cmp cur,-1` and its je): an address-exposed int local of
this block (a block-scoped exposed local shares a spill slot; at function scope 40, as a
float `dist = 0` with dist exposed 50: `xorps; movss`).

i7a: the dead test (same value, no instruction left) lets the pointer take EAX; the scratch registers
of the whole function follow it (25 -> 0).

MATCH_VOLATILE: the game loads the frame time first; VC orders the two globals itself in every plain form
(ten forms, i7a), as in 0x197260.

`*(float *)(me + 0x1BC0) = 0.05f;`
esc622: the game's order (53 -> 47)

The category minima of the score-event slots (b7x: floats, not vtables: src/core/gamedata.cpp).

The split a road node belongs to and the distance of a split along the course, read through typed records (i7a: with
a `splits` pointer local VC loads it before the node index).

## 0x00192EA0 CB3Score::Prepare

FUNCTION: 0x00192EA0 ?Prepare@CB3Score@@ (MATCH, m4b 7 -> 0: `found` read through a volatile lvalue at its last use. Older: 7; m1b unchanged, 31 forms: 7-20; i7a 42 -> 7: a dead test on the racer pointer, typed records for the split distances, the real ai/aiplanner bodies in the harness (KeyLookup never reads its ECX argument: a pinned stand-in shifts the stack slots). Left: the scratch register of the last split read, ~40 forms; h18a: KeyFind's stand-in without its idx pin, 43 -> 42; h9a unchanged: 18 forms; the real ai/aiplanner callees linked in front of the
harness give 42, KeyFind's stand-in without its four CONV_STACK pins 42 too: the link's 30 is not one callee; h3e no change, 17 forms: the key lookup as an inline helper (segment and index
through out pointers 50, returned 104, a {segment, index} struct 80, &idx as the output 54), the racer through `slot`, a
slots pointer or a g_world view 43. Left: racer in ESI first, `node` in found's slot, one register rotation; h1e 97 -> 43: InitScoreEvt's
+0x13 byte after the vtable store (every record agrees now, no flag needed: 81), the six met-flags at +0x5B9 as a
byte loop (VC's own `xor edx,edx` dword + word), no `grid` local (the racer's grid slot read twice), and a `node`
copy of idx for KeyLookup as in KeyAcquire 0x174960 (h / idx slots as in the game). Left: `node` shares found's
slot, the game's shares idx's (`mov [esp+18],ecx` onto itself); the racer in EAX at the start (game ESI), and the
EAX/ECX/EDX rotation behind both. h1e tried: the whole KeyAcquire body inlined (stores of *flag appear, 69-76),
CONV_EXPOSE(found) (node gets a third slot, 49), found through a pointer / reference, node at function scope,
splits read twice (47), racer / bar locals, racers through g_racerSlots73A1A8. w18d 334 -> 97 (81 with a `tagFirst` flag that stored the +0x13 byte before or after the vtable store per record, dropped as a scheduling-only form; 0 MATCH lost): (1) the XMM0/XMM1 swap came from the start-key copy: the game copies the 16-byte vector with movaps (`CVec4 pos(((const CVec4 *)**(char ***)(this+0x294))->v)`), our scalar copy kept 0.0f live in XMM0; with the vector copy the zero lives longest and takes XMM1; (2) InitScoreEvt reads the time base inside the record (was an argument evaluated first); the +0x13 byte is stored first when its value already sits in AL (records 0x374/0x390/0x564/0x598/0x5C4), after the vtable store when it is a byte immediate (0x3AC, 0x418); (3) +0x528[i] is a float 0.0f store (movss xmm1) not an int zero; (4) the game has no `if (seg)` around the last-split store (null seg read, see comment); (5) split cursors stored through an `int *sp` (the racer pointer is re-read after the +0x34C store). Left: grid in EAX/ESI at the +0x34C store (game reloads +0x34C into ESI instead of keeping grid), the h/idx stack slots swapped (game h 0x14, idx 0x18, found 0x1C; ours idx 0x14, h 0x18; declaration order does not move them), the start (game loads the racer into ESI, stores, then lea esi,[edi+0xCC]; ours lea first), g_game read via EAX vs ECX, +0x5B9 dword + +0x5BD word zero stores use a second zero (xor edx,edx) in the game (memset(.,0,7) 3 more; ebx/bx in ours), loop-head padding. Tried before w18d: record store order, tb re-read per record, CVec4 zero stores, neg/sbb for !CanRestart, split zero runs, racer re-read)

i7a: the dead test (same value, no instruction left) makes the pointer more than a block-local temporary: it takes
slot's ESI as in the game, and the scratch registers behind it follow (42 -> 24).

The game has no `if (seg)` here: with no start key found it reads through the null segment (low memory,
harmless on the Xbox). Kept as the game's code; a port must guard it (seg == 0 skips the store).
MATCH_VOLATILE (m4b, the only matching form found, 7 -> 0): `found` is in memory here either way; read through
a volatile lvalue, its index product stays in the register it was loaded into (EAX) and the node array takes EDX.

---- 0x1935F0 CB3Score::Update (progress=EAX) --------------------------------------------------------------
mvploop20: MVP draft from the disassembly (0x1935F0-0x1941B5), replacing round 19's stand-in in
playercarphysics.cpp. Left out: the takedown and crash-escape detectors 0x194A80 / 0x195490 (both add boost
inline). The near-miss, tailgating and air detectors 0x194EE0 / 0x1959A0 / 0x196940 were drafted in
mvploop53 (without them the player earned no boost in normal driving). Everything else is in, including the start countdown: state +0x27C 0 (grid) / 1 (rolling start) /
2 (racing), start time +0x280 against the world clock, race time +0xC, racer state +0x179C 0 -> 1.

The pending best-award message (+0x254 id, +0x258 points, +0x25C stamp) for a finished streak; the level
(+0x429) is re-read at the end (the game's movsx after the calls). The game calls Max (0x11510) out of line
here (esc444), so the helper itself sits under inline_depth(0) and calls Max directly, with the session's
mode read by a macro (an inline accessor would become a call): f16a, a __forceinline wrapper around Max
(MvpMaxOutOfLine) cost one argument temp and moved every EAX/ECX/EDX choice after it (0x194EE0 33 -> MATCH).

`ProgressPointsA((CRaceProgress *)p) += n;`
esc543: the reference accessor (0x194EE0's `add [esi+0xb8],eax`)

f41a: the near-miss test's 2D vector, WITHOUT core/vec2.h's 8-byte alignment. With the aligned class the
whole-program link made 0x195DD0 a NEED callee and its caller DetectAndScoreNearMiss 0x194EE0 padded its frame by
4 (`sub esp,0x10`; the game `sub esp,0xc`: link score 17 -> 0, relink f41a_x1). 0x195DD0's own code is the same
with either type (707 in the link both ways; its `and esp,-16` comes from the CVec4 difference).
n9x: the PS2 map lists CGtV2d's operator-, operator*, operator+, operator*=, GetLength, DotProduct and GetSquaredLength for this function. X() / Y()
are not in the map; they come from matching the code. Their NUMBER matters: VC orders the terms of a sum by symbol numbers, and every inlined call adds
to them (ltcg-matching.md "n9x").

n9x: read-only views of the racer's car (progress+0xC8) and the traffic car, with the accessors above in mind.

## 0x00195DD0 DetectNormalNearMiss

FUNCTION: 0x00195dd0 DetectNormalNearMiss (n9x 147 -> MATCH, plain C++: one `centre` for both cars, the four edge tests written alike (the
compiler joins the last two), one `w` for them, components through X() / Y(), `hi` before `lo` for the racer; the inlined accessors
shift the symbol numbers that order the sums' terms, direct members give another order). progress=EAX, traffic driver=ECX, returns al. Before: 1165 -> 707 (esc467) -> 147 (h11a .. m15r).
2D (x/z) test of the racer's model box against the traffic car's: within +-4 m of height, and the closest
corner/edge distance under g_nearTrafficMargin.

ThresholdUpdate 0x192D20's body, expanded inline by the near-miss scorer (esc594).

## 0x00194EE0 DetectAndScoreNearMiss

FUNCTION: 0x00194ee0 DetectAndScoreNearMiss (f16a 33 -> MATCH: MvpScoreStreakMessage is defined under
inline_depth(0) and calls Max directly, as the matched twin 0x196BE0 does, instead of through the __forceinline
wrapper MvpMaxOutOfLine: the wrapper's argument temp was the "one step off" below and the EBP-for-EBX home of
0x74. History: f5b 39 -> 33: MvpScoreStreakMessage stores +0x134
through a named `bool *posted` as the matched twin 0x196BE0 does (the +0x429 load now follows it as in the game).
Left: 0x74 hoisted into EBP (game EBX; VC hoists it for a literal too) and the else arm's temps one step off (game
racer ECX / flag AL / session EDX / mode ECX / vtable EAX, the twin's pattern; ours EAX / CL / ECX / ECX / EDX);
f5b no change: bool / CRacer* typed reads, the session expression written out, the helper expanded by hand with a
literal id. esc594 94 -> 39: the boost tail through a CBoostBar pointer
(94 -> 54; raw-offset `t = field; t += add` forms reached 76), the +0x418 tracker update as ThresholdUpdate
0x192D20's body inlined (ThresholdUpdateInl through a CThresholdTracker pointer, v converted once first: 54 -> 47)
with the +0x428 flag stored through `p` (a char store through the other pointer keeps the tracker loads below it,
the game's order; `tr->f10 = 1` let them rise: 47 -> 39). Left: the streak message block loads +0x429 before the
+0x258/+0x134 stores (game after) and the EAX/ECX/EDX rotation that follows; tried esc594: level through the tracker
pointer / an inline accessor, *(bool *) for +0x134 (all 39), f10 store before v (51), MvpInlineBoost in the bar form
(costs 0x194A80 152 -> 187, 0x195490 39 -> 48; kept raw); esc543 129 -> 94: the +0x4C add through the inline reference
accessor ProgressPointsA (as the takedown scorer does) keeps the +0xB8 load below that store, so the game's
`add [esi+0xb8],eax`; tried esc543: the level / +0x134 flag through inline reference accessors (94, no change; the
game still loads +0x429 after the +0x134 store, ours right after the Max call). 172, esc444 from 502: MvpScorePoints/MvpScoreStreakMessage/
ScoreTrackerClose were out of line in ours, inlined in the game (__forceinline; that alone fixed conv DIFF
EAX -> the game's ESI), Max out of line through MvpMaxOutOfLine (inline_depth(0)), the streak message's level
re-read at the end, `P_(0x254) > msg` arm first, the boost in MvpInlineBoost's form, the slot search with the
game's goto exits, `signed char lvl`, `!(mph >= K)`. Left: tc stays in ECX across the DetectNormalNearMiss call
in ours (our 0x195DD0, score 1165 and not CVec4-shaped yet, leaves ECX alone; the game's clobbers it, so tc
is in EDI, slot in EBP and k in a stack slot); the 0x4C/0xB8 point adds (`add [esi+0xb8],eax` in the game;
pointer locals and per-statement casts gave the same). progress=ESI)
Up to 8 traffic cars seen near (+0x3E8 ids, +0x3F0 last-near times, +0x410 armed flags). A car that was near
and has been left behind counts one near miss: boost g_score3F73CC (the inlined CBoostBar::Add, no replay
test), points count*20, the streak tracker +0x418 steps up its level. The streak ends 5 s after the last one
or below 30 mph and pays g_score3F74E4[level] (message 0x74).

`CBoostBar *bar = (CBoostBar *)(p + 0xCC);`
CBoostBar::Add's tail (esc594)

h11a: __forceinline: the game has no copy of it, and the whole-program link called it out of line (0x194A80).

`P_(float, 0x108) += add;`
(esc594: the CBoostBar-pointer form of 0x194EE0 costs here: 0x194A80 152 -> 187,

`P_(float, 0x104) += add;`
 0x195490 39 -> 48)

## 0x00194A80 DetectNonSlamTakedowns

FUNCTION: 0x00194a80 DetectNonSlamTakedowns (MATCHING m15r, 8 -> 0, 58 forms: the grade sum's frame time and the +0x57C pointer read through
volatile, the old value through a reference, a block copy of `p` for the grade block (that alone turns `[edi+ecx]` in the loop). History: m8r unchanged, ~58 forms: BLOCK_BORDER after the +0x56C copy 5 (the 0x57C load / store order wrong instead), volatile g_frameTime 11, `racers[p ? i : i]` 47; the [edi+ecx] order never turned; m4b unchanged, 50 forms: `if (numRacers > 0)` in front of the loop 65-69, volatile g_frameTime 11, ternaries on the index 47-216, a second pointer to p 8;m2b unchanged, 12 forms; m1b unchanged, 48 forms, a volatile g_frameTime 11; k1a unchanged, 11 forms of the grade sum: 8-55; i3a unchanged, 168 generated forms; h4e no change, ~180 forms: the grade block as an inline of
ThresholdUpdate 0x192D20 and the tail as an inline reset 8-44, volatile g_frameTime 11 (fixes the sum, moves the EDX
load), a second name for `p` fixes `[edi+ecx]` but flips the timer sum (7, not applied); h3e 152 -> 8: (1) the racer slots read as a nested member of
g_world whose innermost offset equals the timers' (+0x528): the game's preheader and `[edi + ecx]` read (194 alone);
(2) the four rammed tests as CarHitWithin (88), which takes the progress object and re-reads its car pointer
(racer + 0x10D0 is racer i's own progress object): the game's second [racer+0x1198] load, and the register homes once
no `own` local is left (23, 8 with the plain sum). Left: `[edi+ecx]` base / index order, and the grade sum loads
g_frameTime first in the game (`movss xmm0,[g_frameTime]; mov ecx,[esi+0x564]; addss xmm0,[esi+0x564]`). About 50 forms
of that sum: 8, or 11-50 (operand order, redundant parentheses alone and in pairs over the function's sums, `g = dt;
g += ..`, references, inline helpers, a nested timer struct, the clock as a member of g_world).
Superseded notes:
esc456 369 -> 152: if/else arms instead of `continue`, the partner window = MaxF(1.0f, 1.0f) (the game's maxss of two
1.0 slots), `p = 0` / `else if` / `else p = ..` partner chains, the grade search as a walking pointer (`t--`). Left:
the game strength-reduces the racer read onto the timer pointer (edi = timer, racer = [edi + (slots - 0x528 - p)]),
ours indexes slots[i] and keeps the timer pointer in memory; regalloc follows. Tried: HitWithinSecond helper for the
rammed tests (231: CSEs the game's second [racer+0x1198] load), timer as a macro (no local; 152, same), racer/timer
declaration order, operand order of `g` and the timer add (no change)
f12b: the game's preheader is `mov ecx,0x739C80 / sub ecx,esi / lea edi,[esi+0x528]` after the loop guard
(0x739C80 = racers - 0x528), with i in memory, racer in EDX and partnerA in EBP. Tried: g_raceState.racers[i] /
numRacers instead of the raw externs (kept, same code); a walking `CRacer **slot` (195); a walking `timer++` (232);
both walking (229; with timer[6] / timer[-6] 222: this gives the delta form `mov eax,racers / sub eax,ebp`, but the
timer is set up before the guard, takes EBP and pushes partnerA into memory). The game's form is compiler-made
strength reduction of slots[i] onto the timer family; what makes VC reduce a global array index is not found.
f42g (diffiv MISSING lead `0x739C80 - esi`, f42d's nested-member rule; 152 holds): the racer read as a member
at +0x528 of a struct view placed at `(char *)&g_raceState - 0x504` (plain, through a pointer local, nested
0x20 + 0x508): 152, the same code (the constant offset folds into g_raceState + 0x24). The same view as its
own extern object (an undefined `g_raceOuter739C80`, racers at +0x528, with or without numRacers through
it): 194, different code, not checked row by row. A stand-alone `extern char *g_racers73A1A8[8]`: 152.
Not tried: a harness-defined object at 0x739C80 holding g_raceState at +0x504 for the whole TU.
h1e: slots[i] written at every use (223, with the timer the same way 218), re-read after partnerA 188, read inside
the flag arm 153, through a reference 152: none makes VC reduce the global index.
Per racer i: while i's takedown flag (+0x55E[i]) is up and neither car was rammed in the last second, the timer
+0x528[i] (start +0x540[i]) runs; past 0.3 s it is our takedown of i (+0x580 = i): the grade time +0x564 grows,
the grade +0x575 steps up the table at +0x570, boost 15/s goes into the bar. The first frame without one pays
the grade's points (ScoreComboStep 0x19A050) and resets the tracker.

`char *p = self;`
matching (m15r): a copy for this block, it turns the loop's `[edi+ecx]` above

## 0x001965F0 DetectCrashNearMiss

FUNCTION: 0x001965f0 DetectCrashNearMiss
Is the wreck (matrix wreckMat, model box wreckBox) near us and not behind: flat centre distance under 8 + 20 m,
60 degrees either side of our heading; then within 8 m centre to centre or bumper to bumper (front/back
points of both boxes along the headings). Keeps the nearest distance in +0x4A0[idx].
progress=ESI, idx=EDI, ret 8: __stdcall (the callee pops the two stack args). esc246 (ddc body): the flat
vectors written out (y = 0 after each subtraction, one reused `delta`/`offset`), the slot object read
from g_racerSlotObjs64B38C.

The game calls CVec4::Length (0x13C10) out of line in the racer loop only (this=EAX = the Vec4Sub temp,
call at 0x19560E); the traffic loop inlines it. `inline` makes the wrapper a COMDAT (esc327/esc174).

## 0x00195490 DetectAndScoreCrashEscape

FUNCTION: 0x00195490 DetectAndScoreCrashEscape (h1e 22 -> MATCH: the delay tunable read as
MATCH_VOLATILE in `K + left`, the documented exception; a volatile read of `left` in the compare also matches, in
the sum it scores 6; plain forms tried by h1e: `due = K; due += left` 42, `C - left > K` 28, a reference to K 22.
History, f5b 39 -> 22: the traffic car's matrix pointer is a local named BEFORE the DetectCrashNearMiss call and read again after it (the argument temps then take the game's
ECX box / EAX m). Left: only `K + left` (game `movss xmm0,[K]; addss xmm0,[ebx]`, ours reuses the compare's xmm0);
f5b tried: the second read as P_(0x440 + i*4) (59), a by-value CrashTimeSet(left) helper or `float t = left` for
the compare (42 each: still shared, and the boost tail changes). f16a: `left + K` no change; the second read as
`P_(float, 0x440 + i * 4)` 42 with the load STILL shared, so it is not the spelling of the access: something
in the game's source stops VC reusing the compared value (no instruction sits between the two reads).
esc444 from 434: CrashLengthOf out-of-line wrapper,
MvpInlineBoost __forceinline with its own `add` local (boost keeps its slot), MvpModePaysBoost as nested ifs, one
`int i` for loops 1 and 3 (the game's slot), the near-list count re-read each pass, the matrix re-read after the
call. Left: `K + left` re-loads K and adds [ebx] in the game (ours reuses left in xmm0; `!(left < 0)`, direct
P_ access, a box local all worse), traffic call loads box into ECX/m into EAX in the game (swapped in ours).
progress=EAX)
f18a (22, nothing moved; 30 forms): the load is unshared only when one of the two reads goes through an explicit
walking pointer (`float *left = &P_(0x440); .. left++`) and the other through the index: the game's
`movss xmm0,[K]; addss xmm0,[reg]` appears, but the walker stays a second induction register (EDI) beside EBX (57;
every access through the walker 127). Every other spelling of either read ((unsigned)i, (&P_(0x458))[i - 6], an
int-cast address, `i << 2`, pointer / reference / member / (p, i) helpers, a ternary) still shares the load and
scores 42, because ANY change of this condition also flips MvpInlineBoost's tail to load-then-add (the 22 form's
tail agreement is fragile; bar-pointer tail 31, `add + field` sums 22-27, none stable under the other change).
f38z (22, nothing moved): `left >= 0.0` (double literal) compiles to x87 `fld [ebx]; fcompi` and also flips the
boost tail (55); the game's tail is `movaps xmm1,xmm0; addss xmm0,[+0x104]; comiss; addss xmm1,[+0x108]`.
Above 70 mph: crashed rivals (not ours) and crashed traffic near our slot are tested with DetectCrashNearMiss;
one we were near and have left for 1 s is a crash escape: count +0x434, boost 120 (inlined Add), the award
(ScoreCrashEscapeAward 0x199AB0). +0x438[i] near last frame, +0x440[i] left time, +0x458[i] last escape,
+0x470[i] kind (0xC rival, else the flow car's +0x2420), +0x488[i] height above us.

`const CMatrix *m = *(const CMatrix **)(tc + 0x204);`
named before the call: box in ECX, m in EAX (f5b)

esc66 (esc44 wrappers): called straight from ScoreUpdate's aligned body, these subtrees lost their register
params in the final link: CrashBreakersLeft 0x17E030 (ESI) -> BreakerPlayedCount 0x17DEB0 (EBX), and through
Retire 0x18E050 / ScoreGateCheckA 0x194550 BreakerScale 0x17DCA0 (EDX) (tools/ebxhunt.py).

esc683: CVehicle::Func_119C90 through an inline candidate. ScoreUpdate has a realigned frame; its direct call
(Func_119C90 reaches CSfxPlayer) took FindSound 0x1C9E50's id out of EBX for the whole program (hubscan
depth 3). esc568's rule.

`if (RawAt<CB3GameMode *>(g_session, 0x1B8)->ScoreFlags() & 1)`
m17s: g_game.current's dword, under ScoreUpdate's name

## 0x001935F0 ScoreUpdate

FUNCTION: 0x001935f0 ?ScoreUpdate@@ (MATCH since m17s, 3 -> 0: the clear loop walked by hand with the walker renamed at the bottom test, one name
for g_game.current / g_session in PostAir; history: m15r unchanged, 40 forms: 0x194A80's block copies of `p` in nine places, alone and in pairs, turn
the sums at +0x3F8 and +0x73E (9, 24) but never the lea; m8r unchanged, ~30 forms: dead vector and loop forms 3, equal arms 7-306; m4b unchanged, 19 forms: 3-78;m2b unchanged, 10 forms (3-9); i8a 41 -> 3, ~900 forms: a dead conditional keeps the test in EBX (so -1 is
not hoisted there), the ids are cleared as eight 0xFF bytes, i7a's dead test is gone. Left: `lea esi,[eax+edx]` in the
reset loop, ours [edx+eax] (~500 loop forms). i7a 92 -> 41: a dead test on the tailgated racer's pointer lets the reset block be plain stores; left: our -1 lives in EBX across the function, the game's in EAX for two stores; i3a 96 -> 92, ~480 climbed forms of the reset block: the three clears through a
stepped pointer, +0x5B4 read once; 90 with a volatile read of g_frameTime, not used. h15a 96 unchanged, ~70 forms of the reset block (the only part left): an 8-step byte loop
of 0xFF over +0x3E8 gives the game's `or eax,-1` and two dword stores, but the int zero is then hoisted into EBX (190); memset 108,
__int64 124. h11a 101 -> 96: the air-time tracker through ThresholdUpdateInl; 80 forms of
the reset block (ids as int / __int64 / char loop, clears as loop / bytes, statement order) no lower; h9a: 81 with a `char **` to racer + 0x2440 used for the mode test only, not
kept: the test itself gets worse and the two extra bytes only realign the jump targets; both uses through it 101, a named car
117, +0x3C8..+0x3CA as three stores 130; h6a 226 -> 101: g_worldTime and g_scoreRacerCount73A188 escaped in the
driver (the game reloads them after pointer stores; g_worldTime alone 210 = the whole-program score), the split cursors
through an int pointer (165 without), the flow index re-read from progress+0xC8 (237 with the `racer` local), +0xC cleared
before +0x44 (134 the other way round), +0x3C8..+0x3CA cleared in a loop (129 as three stores: every EAX/ECX/EDX choice after
it rotates). Left: -1 is kept in EBX from +0x3B5 (game: `or eax,-1` at the two stores, immediates for +0x5B4); as an 8-byte
0xFF loop or memset the stores agree but the zero then moves to EBX (109-131); the three byte clears (ours a word and a
byte); the load order of g_frameTime and +0x3AC (both source orders the same).
Earlier: h4e 341 -> 226: the countdown test as one `(..) || (..)` with the
not-started arm as its else (282), the gate test as `2DC >= 2E0`, the quarter count computed at both uses (239), the
air award through PostAir and +0x2D6 stored from the tested byte (226). Left: -1 lives in EBX (game: `or eax,-1`
after the takedown call and immediates for +0x5B4; an __int64 -1 or memset of +0x3E8 does not help), `old` and the
racer count are not kept in EBX / ECX, two g_worldTime loads are scheduled above the +0x179C store, and the loads of
g_frameTime and +0x3AC are swapped (both source orders 226). Earlier: 341 (w7c, was 391; w6d 721): w7c: the harness stand-in Func_1204C0 (score.fold.cpp) now has the game's convention (this=EAX, aligned frame: the old `this + (int)(t*t)` form homed it in ECX, conv verdict "differs"), the air points through MvpScorePoints (`add [edi+0xb8],eax` as in the game), `P_(0x3AC) + g_frameTime` operand order, the countdown's `kind && A0` arms swapped and `!(x >= 0.0f)` for the NaN-taking `jb` (game `comiss x,[0]; jb`), case 2's gate test as `2E0 >= 2DC + 1` (permuter; flips the jl/jge polarity: 356 -> 341, equivalent for ints). Not reproduced: the game's three separate StartLap calls (cross-jump merges ours; the game's esi copy is hoisted above case 2's test) and ns laid out after GO (ours: ns first; the permuter reached 296 only with a semantic change, [179c]=1 moved into the Reset block and `now` not re-read: rejected); `or ebx,-1` hoisted for the 3E8/3EC/5B4 stores (game: `or eax,-1` after the CalcTakedowns call, cmp/store 5B4 with immediates: unsigned compare / chain assign / local `none`: no change); `mov [2d6],al` vs imm (p[0x2D6] = p[0x11E] folds to imm). w6d: MVP draft from the disassembly, harness-visible (p566); progress=EAX. w6d: the racer's 0x19D0 zero is one CVec4 store (movaps), `d.Length()` and `CVec4::Dot` for the distance and the facing test (the game uses the inline SSE forms), the air tracking is `if (!p[0x11E]) {p[0x2D6] = 0;} else {..}` (the air block sits behind the else arm), `bool kind = ReplayType() == 2` (sete/test). Left: the game hoists `mov esi,edi` (progress for the three StartLap/GateCheck calls) above the case-2 branch and keeps two separate StartLap calls, ours cross-jumps them into one at the end (every later jump target is 0x15 bytes off); frame 0x14 vs 0x24 (ours keeps `d` 16 bytes higher); ebx holds -1 here for the 0x3E8/0x3EC/0x5B4 stores, the game uses eax and an immediate; the near-miss/crash-escape hunks in the else branch are untouched)

i8a: canRetire decides nothing here (both arms are the same value, no instruction is left), but it keeps the flag's EBX
busy up to this test, so neither the reset block's 0 nor its -1 is hoisted into EBX (190 -> 3).

matching (m17s): the clear loop walked by hand, the counter formed from the walker under a second name (equal arms) at the
bottom test: `lea esi,[eax+edx]` as in the game. Same as the loop below.

esc630: the tunable "Prop Hit Chain time" (addss [0x3F741C] at 0x193A5B), was the literal 2.0f

h11a: the air-time tracker through ThresholdUpdate's inline copy (101 -> 95)
MATCH_VOLATILE: the game loads the frame time first, as in 0x1959A0; every plain form loads +0x3AC first

One lap award: a boost, points when the mode scores, and the best-award message id kept at +0x254..+0x25C.
esc246 (ddc): the message goes through the combo's Post (inlined), message ids 0x77/0x78 (game: mov edi,0x77 at
0x19472C, mov edi,0x78 at 0x194845).

## 0x00194600 ScoreLapEvent

FUNCTION: 0x00194600 ?ScoreLapEvent@@
esc246 (ddc body): lap read in each arm, the medal loop as a do/while down a threshold pointer, the racer
pointer taken inside the finish test; LapAward posts through the combo (ids 0x77/0x78).
Called by ScoreGateCheckA when the racer crosses the lap gate: records the lap time and the best lap, the
lap's medal (thresholds at +0x7C), the two lap awards, advances the lap; at the last lap retires the racer
(finish), otherwise a leader on a multi-racer race gets message 0x76. Clears the split counters.

esc479: SlamImpl is built everywhere now (was `B3_MVP || B3_FINAL_DRAFTS`: p555/esc58/esc64/esc471 found it cost
Func_197BE0 0x197BE0 and RegisterNetworkSlam 0x197680 because `other`, not `mine`, took its EAX param).

The HUD message and sound cue of one human player's racer (w50d: the game copies the racer pointer for the
+0x1920 / +0x27D0 reads of the attacker's block, as an inlined helper's parameter does).

## 0x001989A0 SlamImpl

FUNCTION: 0x001989a0 SlamImpl (f42j 8 -> MATCH: the victim's race time (pM + 0xC) is a float local read through the tally pointer ahead of the tally stores; through pM it is not forwarded past the struct-pointer stores and travels in XMM (56), as an int local 46. History, f42g 39 -> 8: (1) the victim's tally (+0x4C0 count, total, time, flag) written through one `SSlamTally *` (39 -> 30: the count store stays ahead of the time store and the +0x11C test); (2) the rO group as locals read before the first store (`given`, `total = +0x1588 + pts`, `when = +0x10DC`, then the four stores: 30 -> 8; the game loads all three, then stores). Left: one moved row, the game loads pM+0xC before the `addss +0x4C4`, ours right before its store. Tried for that: a float local for the time before or after a total local 56 (the time then goes through XMM and the later +0xC read for +0x5F0 changes), an int-bits local 46 (CSE'd with the later read), the time store before the total store 18, RawAt with locals 17, a total local or a `const float *` to +0xC 8 (same code); for (2): the tally-struct pointer on rO's +0x1588 group 38, an int pointer for +0x1174 30. Before, w50d 39 (was 186 after w49aj's real sfx bodies in the harness, 198 before; conv lines all SAME now): left = the rO group's stores sunk by the game (1174 / 1588 stores after the 10dc and flag loads, 11cc loaded before the 1588 store) and the pM group's order (game: load 4c0, 0xc; store 4c0; flag; stores 4c4 4c8 4cc; THEN the 0x11C test; ours hoists 4c8 and the test above the 4c0 store); tried there: `slams`/`segments` locals (no change / 106), 1588 before 1174 (52), swapped 4c8/4cc (47), 4c4/4c8 swapped (50), `+=` form for 4c4 (57), `boostLocked` bool (no change). Levers that landed: (1) the game's rO web is in EDI and pM in ESI because the game copies rO to EAX for the first announce block (`mov eax,edi`, 1 use instead of 3): the pos load goes through a RE-READ `SlotRacer(other)` and rO is declared AFTER it (esc672's pair of re-reads with the named local second): 186 -> 98, regs fixed; the two announce blocks are one __forceinline SlamAnnounce(who, kindFlag, kindSide, ..); (2) pM's count as `int slammed = ..4C0; ..4C0 = slammed + 1` (load/inc/store, no `inc [mem]`) with `4C4 = pts + 4C4` (pts in XMM0 as the game) 98 -> 78; (3) the cap as `float stored = 11D4 + fill; 11D4 = stored; if (stored > 11D0)` (the game compares before the second store, no movaps copy) 78 -> 43; (4) 16BC stored before 16C0 (the game loads mine's racer before the 16C0 store) 43 -> 39. Older history (w49af 198): the harness stand-ins Func_140480/140610 (score.drv.cpp) took car=EAX pos=EDX whatever the use order, 7 stand-in bodies tried; w49aj links the real C_vt_003AD188 bodies (harness/score/score.sfx.cpp). w25a 274 -> 196: the flow object formed per arm (FlowOf, `&g_playerFlows[i]` after the flag test: the game's imul + folded `[ecx+0x4CFB20]` vtable load; a shared `flow` local computed the address before the test) 274 -> 207; Func_197F90 args (other, mine) = game's EAX=mine ECX=other (206); `rMine` local for the victim's racer (the game spills it to [esp+0x18] after the call) 198; left: the harness stand-ins Func_140480/140610 take pos=EDX car=EAX where the game's are pos=EAX car=EDX (no statement order, read count, read after the call changed it; a deref of car makes it ECX or the stack), rO/pM in ESI/EDI swapped vs the game (game: pM ESI, rO EDI, mine EBX; pM defined first did not change it); esc479 398 -> 274: conv SAME with the right param in EAX, Func_140480/140610 stand-ins SAME; left: rO/pM in ESI/EDI swapped vs the game)
History (the cost below is fixed by the esc479 rewrite):
p574 (lab build/agent_p574/s, stand-in removed): visible, only Func_197BE0 is lost (48/73 vs 49; ScoreMarkMet stays MATCH).
Cause: ours takes `other` (first declared) in EAX and `mine` on the stack ([ebp+0x10]); the game has mine=EAX copied
to EBX, other/arg/flag on the stack. CONV_STACK(other/arg/flag) goes all-stack (4 args, caller pushes mine too).
Also the callees are re-homed by the aligned body (R11): Func_140480/140610 pos=ECX car=EAX (game pos=EAX car=EDX),
Func_197F90 likewise; static __forceinline wrappers (esc44) for the three calls did not restore them. The header
declaration was (other, arg, flag, mine) then; esc226 made it (other, mine, arg, flag) (RegisterNetworkSlam MATCH).
A slam by `other` (the attacker, slot 25 kinds 5/6 via Func_197BE0) on `mine` (the victim): each human player
gets the HUD message and the sound cue (0x140480 when flag, else 0x140610 with the hit side). The attacker's
combo gets kind 5 with points by how the cars met (more if the victim was weak: just hit, slow or flagged),
its slam counters and boost (the bar's unit over its segment count, scaled by +0x11E4/+0x11E8 and the mode,
capped at +0x11D0) grow; the victim's boost shrinks by the same unit. Each records the other and the time
(+0x16BC/+0x16C0, read by the takedown detectors). An AI victim of a human gets angrier (+0x23E0) and may
start a headlight flash (+0x1BBC..+0x1BC8, the pattern from g_flashPatterns).
esc479: the game reads mine->racer (+0x13F4) afresh at each use (6 loads off EBX: 0x198A42, 0x198ABF, 0x198B28,
0x198C93, 0x198D61) and keeps only the attacker's racer and the victim's progress in locals; with a cached rM
`other` was the hotter param and took EAX (the esc471 wrong-param-in-EAX finding).

w25a behaviour fix: the game passes EAX=mine, ECX=other (0x198B1E..0x198B23), and Func_197F90 takes its
first declared parameter in ECX (b) and the second in EAX (a): so the call is (other, mine). esc479's
(mine, other) put the registers the wrong way round (the callee then measures the cars the other way).

f42g: the three values are read before the first store (30 -> 8: the game loads +0x1174, +0x1588 and
+0x10DC, then stores; `+= 1; += pts; = when` kept each load next to its store).

f42g: the victim's "slammed" tally written through one pointer (39 -> 30: the count store stays ahead of
the +0x4C8 store and the +0x11C test, as the game; with RawAt on pM c2 hoisted both above it).

f42j: the victim's race time (pM + 0xC) as a local read through the TALLY pointer, before the stores
(8 -> MATCH: the game loads it right after the count). Read through pM the local is a different alias
class from the tally stores, is not forwarded past them and travels in XMM (56).

Credit a crash of the racer owning `progress` to every rival that had it in contact (the contact timer
+0x528[i] over 0.5 s, or the takedown flag +0x5B8 and the rival targeting it), within 160 units (25600 = 160^2):
the rival's "took down slot s" time +0x15A8[s] and flags +0x15C0/+0x15C6. The racer that last slammed it (+0x5EC
within a second of +0x5F0) gets the same, and the crash record's other racer (+0xC) when it is a local human.
The game reads player-car+0x4AC5 even when the slot is out of range (null + 0x4AC5).
esc678: vec4.h's LengthSq as a TU-local __forceinline copy: the game expands both uses below; with the header
`inline` the whole-program link called the out-of-line copy 0x38BC0 for one (the harness expanded both).

## 0x00197430 UpdateTakeDownStats

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`float g_boundsStartMin[3] = { 10000.0f, 10000.0f, 10000.0f };`
0x003F7388 (q27x: nothing reads the two)

`int g_positionPoints[5] = { 500, 400, 300, 200, 100 };`
0x003F74F4 (b6x: entry 0 is position 1)

`int g_takedownChainPoints[10] = { 300, 500, 750, 1000, 300, 500, 750, 1000, 300, 500 };`
0x003F7508 (q31x: with the next seven, from core/gamedata.cpp)

`float g_score3F75D4 = 7.0f;`
0x003F75D4 (q27x: nothing reads it, nor the next)

`int g_comboRepeatPoints[10] = { 0, 0, 0, 0, 20, 30, 20, 30, 20, 50 };`
0x003F75DC (q27x: two per kind, kinds 0 and 1 are empty, as g_comboRepeatMsg)
