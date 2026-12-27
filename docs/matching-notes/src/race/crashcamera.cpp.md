# Matching notes: src/race/crashcamera.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

`float g_3F727C[5] = { 3.5f, 20.0f, -0.1f, 0.8f, 135.0f };`
0x003F727C (q27x: nothing reads them)

esc593: the game's 16-aligned frames of 0x164200 and 0x166DA0 from a call-free forceinline helper, not a dead
CVec4 in the body (an __m128 holder in the whole program, esc591's 0x828F0 rule).

esc66 (esc44 wrapper): called straight from the aligned bodies of 0x164C80 and 0x166DA0,
CSphereQueryTree::Query 0x1BF640 lost its ctx=EDX in the final link (tools/ebxhunt.py).

## 0x001654F0 FlowStartShot

FUNCTION: 0x001654f0
Frames the entry's car for the flow camera: selects the shot, normalises its look matrix and
hands both to the shot setup (entry=EDI, part and out on the stack, ret 8).
h3g: a free __stdcall function whose LAST parameter is the entry: 0x1659A0 computes the entry address first
(before the push of out), i.e. as the rightmost argument; as a member the pushes came in another order there.
The control block goes through a pointer local: the game passes it as `mov eax,esi` (Select's ESI
reused); `&ctl` in the argument list re-leas it (esc128).

ClampF writing its result straight into the caller's variable (esc353: the game's maxss/minss result
lands in fov's own slot, not in an asm temporary copied afterwards).

Call-free forwarder with no aligned object (esc354, R11/esc44): called directly from Func_1655A0's own
body (which writes the CVec4 pos), CCamRig::Start would be limited to two register params (13); through
this wrapper it keeps the game's three (mode=EAX, owner=ECX, pos=EDX).

## 0x001655A0 CFlowPartState::Func_1655A0

FUNCTION: 0x001655a0
(history: was NONMATCHING; esc353 78 -> 23 with ClampInto (the clamp asm writes fov itself; lo temp before x);
esc354 -> MATCH: (1) the harness Start stand-in dereferenced owner before reading pos, which took EDX as a
scratch and pushed pos (fixed in the stand-in: 23 -> 10); (2) the key pointer through a CFlowKeyLive local
as in 0x165750 (-> 6); (3) CCamRig::Start declared (mode, owner, pos, ...): the game sets ECX=owner after
EAX=mode, i.e. mode is the first parameter (R9) (-> MATCH); (4) the RigStart wrapper is needed too (R11:
a direct call scores 13))
Restarts the camera rig in the next of the four shot modes (this=EDI; rig and owner on the stack, ret 8): the
owner's speed-scaled range (clamped to 8..30) shapes the offset z of modes 0 and 2/3, and the mode advances.

`ClampInto(fov, *(float *)(ownerCtx + 0xBC) * *(float *)((char *)owner + 0x54) * 1.5f, krShotSmallestFov, hi);`
ClampF(..) here: 0 -> 55 (w61c)

## 0x00165750 CFlowSnapshot::Build

FUNCTION: 0x00165750
(history: was NONMATCHING: esc203 tried: idx read before the Func_166C90 call (29), a named CVec4 pos before x74 (8), the call result through a bool local then ok (14), the +0x40 ctx as a char* local (8); esc128: the key ctx fixed (12 -> 8) by reading m_live into its own local and passing &live->m_ctx in the call (game mov eax,[eax+0x204]; lea esi,[eax+0x30]); idx first / idx or both in the arg list: 8; left: game loads m_28 before push 0, ours after the m_context load; tried: ok as out-flag local, separate ok2 (worse), pos as named local vs call-site temp CVec4(m_pos.v) (same), x74/idx locals (x74 then idx = best; idx only = 36), typed key view; suspect: m_28 load scheduling / ctx pointer formed in an inline helper; best score 12)
Frames the entry's car for the replay camera (this=EDI the snapshot, part and entry on the stack, ret 8).

## 0x00165840 CFlowSnapshot::Build2

FUNCTION: 0x00165840
(history: was NONMATCHING: esc128: key ctx fixed as in 0x165750 (m_live local, &live->m_ctx in the call: 12 -> 8); left: game loads m_28 before push 0, ours after (idx forms all 8); earlier, key ctx formed as mov esi,..+add esi,0x30 vs the game's mov eax,..+lea esi,[eax+0x30]; tried: pos as named CVec4 local (33) vs call-site temp (same), Func_166C90 inline in the args (48), x74 then idx locals (12, kept); suspect: ctx pointer formed in an inline helper; best score 12)
Like Build, but starts the camera (mode 0, flag clear) and marks the snapshot as state 2.

## 0x001659A0 CFlowPartState::Func_1659A0

FUNCTION: 0x001659a0 ?Func_1659A0@CFlowPartState@@QAEXM@Z
h3g MATCH (18 -> 0): 0x1654F0 takes the entry as its last parameter (18 -> 8); the m_2C == 3 and == 2 blocks written
out twice plus m_1C read into a local (8 -> 0; either half alone 8, also with a shared inline helper).
h1k 157 -> 18: the pose copy is FlowSnapCopy(dst, src) (149); two of the early exits repeat `m_18 = dt + m_18; return;`
instead of `goto done` (118: with only two uses of dt it stays a memory operand, with more it lives in XMM5 as in the
game; exits 1+2, 2+3 or 3+4 score alike, one alone 149-181, all 489); the world block is CWorldStream::ReadyB on
g_worldStreams[stream] with a named index (98); the first timer start stores the sub-state through the flow and
reads it back through the timer (24); `built` is set before f (18). Left: EAX/ECX at the StartShot call (+0x108; 9
forms of the entry expression all 18) and the tail `addss xmm5,[esi+0x18]` (ours loads m_18 first; 12 forms of the
sum: += / dt += / inline helper / step local / exposed dt all 18). The notes below are older.
Replay-free live flow, camera cut logic (this=ESI, dt on the stack, ret 4): notes in g_game which flow
states the player saw, then (first frame) starts the entry's shot, or (the shot's clock ran out, a fast
car) re-aims at it, or (a car close to the camera) builds a quick cut; the new shot is checked against
the world with a segment cast (the check flags the object kinds that block it) and installed with a
timer blend.
esc471: built everywhere. It used to cost Update 0x165940 its match (this arrived in EBX, game ESI): the cause
was the harness CShotTree::Cast stand-in taking its `this` in ESI (game EDI), so s->m_tree claimed ESI; with
the stand-in fixed (crashcamera.timer.cpp) this is in ESI, Update stays MATCH, 234 -> 163. Frame (and esp,-16; sub esp,0x118), prologue, the g_game notes, the three
shot arms and the section lookup follow the disassembly; the rest of the diff is the EBX/ESI swap
cascading (the game keeps `best` in EBX). Tried: if/goto form of the session test, `0.0f >= m_1C`
compare form, `best` declared at the top (no change to the register homes).
w23a 163 -> 157: the section test is `(*slot)->m_kind == 2 && *slot` (the game keeps the null test AFTER the
dereference: `cmp [ecx],2 / jne / test ecx,ecx / je`; a local `s` makes the compiler drop it, re-reading the
slot keeps it). Left (all tried or read from the diff): the game holds dt in XMM5 from entry (loaded before the
m_18 test, reloaded after Build2 and at the tail: `movss xmm5,[ebp+8] ... addss xmm5,[esi+0x18]`), ours folds
[ebp+8] into subss/addss (a `float step = dt` local changes nothing); the m_20 == 0 arm in the game is NOT
tail-merged with the other arm (its own `mov eax,[c20]; mov ecx,[c24]; or eax,0x400` tail, i170 re-read from
[edi+0xa90] for the shift count; reading it through `o->m_timer.i170` un-merges the arms but costs 41);
the stream pointer is `lea edi,[eax+0x7397c8]` (eax = index * 0x1CC) in the game, ours imul/add in EDI.

The two sub-states repeat the same block (h3g: written once with ||, the tail's addss loads m_18 first).

## 0x00165F30 CFlowPartState::UpdateReplay

`CFlowSnapshot *shot = &snap;`
the game reuses Build's EDI (esc128)

## 0x00165FA0 CFlowPartState::Func_165FA0

FUNCTION: 0x00165fa0
h1k 30 -> MATCH: the pose copy is FlowSnapCopy(dst, src), source last (30 -> 16), and 0x162440's slot argument goes
through an `int slot` local (16 -> 0; a driver or car local 3, a signed char local 16).
History (f38z (30 holds): in both off blocks the game loads a pointer and its field into ONE register (`mov eax,[edi+0xc]; mov eax,[eax+0xc20]`; `mov eax,[edx+eax+0x320]`), ours puts the pointer in a second one, which shifts every later EAX/ECX/EDX pick; same code from a `CPlayerFlow *flow` local, a 64-bit flags local, a `cam` local, nested ifs, `== 0`, a state local; worse: the key context named before the if 46, `&pos` reused for it 70, an unsigned cast of the flags 57. Older: convention, frame and calls agree; esc148 165 -> 63: the route helper's counter is `unsigned short` (a `short` counter gives `dec edx`, the game's ClearAhead copy `add edx,0xffff`), which also fixed the ESI-held 6; esc345 63 -> 32: FlowTimerStart stores in the game's order (i180, i170, i174, mode), the route and car-slot expressions written inline in the calls (right-to-left argument evaluation reads idx / the slot first) and the key position as a `const CVec4 &pos` local; left: EAX/ECX/EDX choice in the m_2C != 5 block (+0xDC..+0x127) and the m_flow+0x740 load hoisted above the float at +0x1C5; tried: idx read into a local before the route (no change), a cur snapshot pointer local (no change); the route helper must be __forceinline (a plain inline stays out of line and costs Update 0x165940 its match); not yet tried: m_2C stores through a local state, reordering the 6 branches; f5b (30, no change): a `char *cam = m_540` local for the +0xB4 read and the +0x10 Apply (the game holds m_540 in EAX and makes `this` with `lea ecx,[eax+0x10]`, ours loads it into ECX and adds). The m_2C != 5 block is one step off in the EAX/ECX/EDX order from its first load (game eax,eax / ecx,al / edx / eax,ecx; ours edx,eax / eax,cl / ecx / edx,eax): a value named before its use shifts that order (0x195490, f5b), not found here)
Live (non-replay) flow (this=EDI, dt on the stack, ret 4). On the first frame it frames the record's
current entry (sub-state 6); later, once the clock has run out, a check of the camera may switch to 6
again. When the followed car is off the camera's key track (or the camera says so) it switches to the
hold state 5 for 1.5 s; in state 5, when the car's route reaches a type-5 node, it starts the flow's
timer blend (mode 1, 1 s) from the current pose into a pose 5 units wider and enters sub-state 10.

Func_166DA0's sphere-tree path (b false) as the game inlines it into 0x1664E0 (a true) and 0x1662A0
(a false); the out-of-line 0x166DA0 is only called from 0x166790.
h1k: the owner is read again into a local after the branch (the game's `mov eax,ecx` copy of the shot pointer in
0x1664E0; reading the shot itself into a local 17, no local 21), and the key's horizontal tangent is copied as a
struct (integer copy, and the shot is read twice, in 0x1662A0; a float copy goes through XMM0: 35-72).

## 0x001662A0 CFlowPartState::Func_1662A0

MVP-only (match cost, not a runtime reason): harness-visible, this body costs Update 0x165940 its match.
With it, 0x165FA0 takes `this` in EAX and copies it to EDI instead of arriving in EDI directly (Update's
`mov edi,esi` goes). Bisected in mvploop79 (build/agent_mvploop79/h3-h13): a stub of 0x1662A0 that calls
both 0x166C30 and 0x166D60 is enough to flip it, one of them alone is not; real 0x1664E0 and the int
return of 0x1666A0 don't matter; tried: no driver calls of 0x166C30/0x166D60, no `cur` local, the timer
start as an inline helper. The harness keeps the stand-in in harness/race/crashcamera.standins.cpp.
esc60: the cause is this body's own entry. The game keeps p (EBX) and cur = p+0x10 (EDI) apart and reuses
ESI for the flow owner in the inlined FlowTimerStart, so `this` arrives in EAX and is copied to ESI. Ours
folds p into cur (`add ebx,0x10`), so EDI stays free and `this` arrives directly in EDI. 0x165FA0 then
forwards its `this` to an EDI parameter and copies it (R3f). A struct view of p (snapshot members at
+0x10/+0xF0) did not stop the folding. build/agent_esc60/r1.
p574: also tried reading p+0x94 (the entry) into a local first thing, as the game loads p (`mov ebx,[ebp+8]`)
first: same fold (`add ebx,0x10`), 18/41. build/agent_p574/r1.
FUNCTION: 0x001662a0 ?Func_1662A0@CFlowPartState@@QAE_NPAX@Z
h1k 91 -> MATCH: the owner local in FlowSnapWeight (91 -> 52), the tangent as a struct copy (-> 29), the weight in its
own local with the +0x1E0 byte read before it is stored to `score` (-> 21), FlowSnapCopy(dst, src) (-> 9),
PickOtherShot reading the entry itself (-> 0).
History (esc471 built everywhere, 91, Update 0x165940 stays MATCH (with 0x1659A0's Cast stand-in fixed); conv SAME (this=EAX); older note: this=EDI direct (game EAX copied to ESI), p in ESI/cur in EBX (game EBX/EDI))
Re-frame test once the part's clock has run out (this=EAX, p = the part's camera block on the stack,
ret 4): scores the current shot, builds the best other candidate and switches to it when it scores
more than 1.25x better or the current one is no longer usable (the camera asks for it, or in sub-state
6 the car left its key track). A first-choice candidate with no blend pending is taken outright;
otherwise the flow blends to it over 0.75 s (timer mode 1, sub-state 10).

## 0x001664E0 CFlowSnapshot::Func_1664E0

FUNCTION: 0x001664e0
h1k 42 -> MATCH: FlowOffTrack's int slot (42 -> 17), then FlowSnapWeight's owner local (17 -> 0).
History (convention (this=EAX copied to EDI, part=EBX), the 1.5/4.5 branch and the calls match; the frame is 0x10 larger (pos and the frustum window don't share a slot), the key ctx (fixed in esc128 with the m_live local as in 0x165750: 87 -> 84) and the pos copy/ok pushes are scheduled earlier; tried: Func_166DA0 call (not inlined: the game inlines it), CVec4 pos init vs .v copy; esc345 70 -> 42: FlowSnapWeight builds the frustum offset as a CVec2 temporary in the BuildFrustumPlanes call (y = x / ctx74 * 0.75 computed after the 0x88/0x84 pushes, and the frame/slot offsets now agree) with ctx read once into a local; left: an EAX/ECX/EDX rotation in the FlowShotSetup argument pushes (the game reads part->m_28 before m_context, ours after) and the game's `mov eax,ecx` copy of ctx; tried: idx/x74 locals in either order, idx local only, (int)ok, a `const CVec4 &` key-position local (all no change), 0x74 via the macro and the rest via ctx (59); the same CVec2-temporary form in the out-of-line Func_166DA0 costs it 31 -> 54, so that copy stays as it is; esc671 (42 holds; 3 min per build): in FlowSnapWeight the game reads +0x88/+0x84 through the `mov eax,ecx` copy and +0x74 through ECX: +0x84/+0x88 via the FLOWPART_CTX macro and +0x74 via the ctx local 62, a second `char *view = ctx` local for +0x84/+0x88 42 (identical code), a local for part->m_context with the +0x40 load written at each use 53; esc672 (42 holds): esc672's pair rule (two adjacent re-reads become a register copy of the local, 0x19A3E0) does not produce this copy. Here the game loads +0x88 and +0x84 through the copy BEFORE the CVec2 temporary is built (`mov eax,ecx; mov edx,[eax+0x88]; mov eax,[eax+0x84]`, the second load in place), ours loads +0x84 after the divide, in place in the ctx register. Tried in FlowSnapWeight: a `view` local from a second FLOWPART_CTX read before or after ctx 42, two `const float &` to the macro's +0x84/+0x88 in either order 42, float locals c88/c84 from the macro or from ctx in either order 42 (all the same code), c88 float local + view 42, two view locals 42, +0x74 through a `const float *` from the macro 42, an int local for +0x88 passed as `*(float *)&n88` + view 45 (both loads early but in ECX/EDX, no copy; 0x1662A0 91 -> 81), both as int locals 66, __assume on the view 50, +0x74 through the macro 59, the macro for both arguments 62 (the temporary is then built before the arguments and +0x40 is re-read))
Final setup of the chosen shot (this=EAX the snapshot, part on the stack, ret 4): re-runs the shot setup
in mode 3 from the snapshot's own pose and distances (the near distance widens from 1.5 to 4.5 once the
part has seen the car leave its key track) and returns the flow weight inside the resulting frustum.
f9a (42 holds, no build spent): read the diff against the esc345/esc671/esc672 notes; nothing new. The first
row is also a name rotation: the game converts m_19BC in the register that held the driver pointer
(`movsx eax,[eax+0x19BC]`), ours takes a fresh one, and the FlowShotSetup pushes inherit the shift.
f42g (42 holds, no build spent): the ptrcopy MISSING row at +0x157 is the esc671 / esc672 copy. +0x88 / +0x84
are BuildFrustumPlanes' two by-value floats pushed through GPRs (far first), both loaded through the copy
before the CVec2 window temporary, +0x74 through the original register after it; no form beyond the notes.

## 0x001666A0 CFlowPartState::Func_1666A0

FUNCTION: 0x001666a0
esc134: the callers reach it through PickShot (a __forceinline wrapper with no aligned object: esc44/esc105),
which gives Func_166790 e=EAX as in the game; the A-after-chain layout is a `wide` flag set false by the test.
Picks the distance triple for the part's state (close-ups while the flow is in an early state or
the replay is showing, wide otherwise) and forwards to Func_166790 (this=EAX, five stack args).

## 0x00166790 CFlowPartState::Func_166790

FUNCTION: 0x00166790 (f35a 10 -> MATCH: ONE function-scope `int i` counts both loops. The game's scalar slots pair the first
loop's dead locals with the second loop's: step 0x1c / Abs()'s temporary, idx 0x20 / bestIdx, i 0x24 / the visit counter; with a
second `int n` VC handed the freed slots out as bestIdx 0x1c, n 0x20, temporary 0x24. The same variable keeps its slot, and the
other two then fall into the game's places. Not levers (all 10): a named local for the Abs argument (new, `step` or `angle`
reused), declaration order of best/second/bestIdx/j/sawBad (17 / 22: only the init stores move), n declared outside the for.
f34a 106 -> 10 (n = today's i): the j step is `if (n >= 8) j--; else j++;` (the game's `jl` goes to the
j++ block, j-- is the fall-through; `if (n < 8) j++; else j--;` moved the sawBad = true and j++ blocks behind the first return:
106 -> 39) and the random pick is the generator's three statements (`a = (a << 16) + (a >> 16); a += b; b += a;`, the game's
`mov [edi],eax; add eax,ecx; mov ecx,[edi]` re-read of a; the one-expression `int r` form: 39 -> 10). Left: three scalar slots, the
game has Abs()'s temporary at 0x1c below bestIdx 0x20 and n 0x24 (ours bestIdx 0x1c, n 0x20, the temporary 0x24), and with it the
reload order `mov ebx,[bestIdx]; mov eax,[n]` at the join. Tried (all 10): the Abs result in a named local inside a nested if,
`int n` declared before best.
w48e 193 -> 106: `Abs(180.0f - angle)` for the spin test, the game's x87 fld/fabs/fstp through [esp+0x1c], not
fabsf; earlier: 299 diff lines; body, calls and frame size agree, esc134: e=EAX now (callers through PickShot), 412 -> 375, the rest is body allocation; earlier: ours took e on the stack (ret 0x20 shape, this=EDI) where the game has e in EAX, which shifts every frame offset; not yet tried: CONV shaping of e, a 1666A0 driver call site with e in a register, R11 vector objects in the callers; esc437 327 -> 195: `pos.v = e->node.m_sphere.v` (one movaps, 269), `CFlowSnapshot *cs = &cand[i]` for both uses and ok[] declared before cand (the game's IV is &cand[i], ours walked +0x70: 195); tried esc437: CFlowShotCtl padded to 0x50 (228), set-up locals closed in a { } block (211); left: stack slots only: our scalar area is 0x10 bigger and ok[] sits at 0x80 before look where the game has it at 0xc0 after look)
Builds 16 candidate shots of the entry's car, 22.5 degrees apart from 0 (or, with `keep`, 360/17
degrees apart starting one step past the current shot's angle +0xB0), marks the ones whose key point is
not a type-5 key, scores those (Func_166DA0; doubled near 180 degrees while the record's +0x1048 is
set) visiting them 0..8 then 15 down, and applies one to `snap`: the best; with `keep` the best of
those before the first unusable one if that scores at least as well; when every candidate is usable
(and the mode is not a 6/3/4/5 one and +0x1048 is clear) a random one. *out = the score;
returns 0 (none usable), 1 or 2.

`int i;`
one counter for both loops (f35a: the game's slot 0x24 holds both)

`pos.v = e->node.m_sphere.v;`
esc437: one movaps copy, as the game

## 0x00166C30 CFlowPartState::Func_166C30

True while the car is not more than 3 units above key `idx` (BlendKeys 0x163440 written out for the row's second
point, t = 0).
esc688: `static __forceinline`. As a plain `static inline` the whole-program link kept the blend out of line, which
moved Func_166C90's ctx from ESI to EDI and cost its callers 0x1655A0 / 0x165750 / 0x165840 / 0x165F30 their
full-link match.
h3g: the two points go through a CVec4 v[2], as in the matched BlendKeys (28 -> 18).
i4v: the point table is read again for each point, the first point is stored through a reference.

## 0x00166C90 CFlowPartState::Func_166C90

FUNCTION: 0x00166c90
Matches since m8s: the id passed plainly (without the FlowCopy helper) and the key index read back once, volatile, after
KeyLookup. The notes below are from before. (i4v 18 -> 10: the blended point is bound to a const reference, the point table read per point and v[0] stored through a reference: everything after the KeyLookup call agrees. Left: the driver's +0x18C4 is loaded into EAX and copied to EDX (game: into EDX), about 560 climbed forms of the call and the locals. Before: h18c: info / table / index in array elements, 9 forms, 18;h5a unchanged: KeyLookup without its unused first parameter, idx / table read again (24 forms, 18 or worse); h3g 28 -> 18: FlowBlendKeys' v[2] array puts the two points in the game's XMM
registers. Left: only the EAX/ECX/EDX step after KeyLookup (game table EDX, idx ECX, row EAX; ours ECX, EAX, EDX).
About 80 forms of it all 18: info / table / row / rows locals or none, idx copied first or last, the unused test as an
inline helper, the driver chain written twice, the KeyLookup call in a helper; an int copy of idx 43.
h1k 63 -> 28: the layout (`mov al,1; jbe; xor al,al` with both early exits on the
xor) is a bool result inside an inline helper after an early `return false`, and the point table is read before the
index pair. Left: EAX/ECX/EDX one step off from KeyLookup's result on, and the two points in each other's XMM
register; about 65 forms of the lerp, the index type, the locals and the compare.
Older notes: the inlined BlendKeys keeps a in XMM1 and b-a in XMM0 where the game has them swapped, keeps a's address live (extra add), regs after KeyLookup differ, and the false block sits after ret instead of before the join; index pair base now = game ([p+2]/[p+6]); tried: pointer-indexed copy, return !(..), nested if, SPair index (kept), __m128 value copies of a/b-a (worse 69); suspect: Vec4Add/Vec4Sub shape vs the game's operator form, plus the -3 compare written as a bool result; esc343: raw _mm intrinsics with a as an __m128 value (inline or in the helper) put a in XMM0 and drop the extra add but t takes XMM1 / b XMM2 (69); CVec4 value copies + -=/*=/+= (151, integer copies); a `bool ok` result variable with one nested block costs 4 race/crashcamera MATCHes (EBX/ESI pushed); best score 63; tried esc530 (36 differing lines base): the lerp written out in the body (36), `dv = b - a; dv *= t` (39), `(b - a) * t` local (36), Vec4Add operands swapped (38), index/point-base locals (35), `dv += a` (38); the compare as `<` (36), `return !(..)` (40), `>=` (39), a local for the constant (36); goto fail / nested blocks to share the false block (36 each: the false block stays after ret))
f42j (not landed, small): the game loads BOTH key indices before the first point (`movzx ecx,[edx+2]; movzx
edx,[edx+6]; shl; movaps; shl; movaps`), ours index / point / index / point with a dead `add eax,edx`. A copy of
the inline with the indices as locals first (`unsigned ia = idx[0].k[base], ib = idx[1].k[base]; pts[ia] ..`)
scores 59 (SPair form), 63 with unsigned short locals or references to the points, 64 with cameratuning.cpp's
`k = base + i * 2` body or a named `d` product. The shared-epilogue / false-block layout was not retried.
True while the current car is not more than 3 units above the key point it is on (this=EAX,
ctx=ESI; false for keys that are unused).

m8s: read once and volatile: then ctx keeps ESI and the rows EDI. About 90 plain forms leave them exchanged (ctx in EDI
also costs the callers their match) or copy the driver's +0x18C4 through EAX (10).

## 0x00166DA0 CFlowPartState::Func_166DA0

FUNCTION: 0x00166da0 (esc677 MATCH 31 -> 0: harness with the REAL BuildFrustumPlanes (crashcamera.geometry.cpp) 31 -> 2 = the ltcgfull score, then the two CVec2 arguments in geometry.cpp's corrected roles (window = the tan vector on the stack, offset = the zero vector in EDX; same values in the same registers, the two slots swap) 2 -> 0. History: esc314 37 -> 31: the BuildFrustumPlanes stand-in homes cam=ECX/window=EDX with a pinned __fastcall sink (esc293), so the call set-up now agrees; left: the Tan input/output temps sit 4 lower than the game's (game: tan out = offset.x slot) and y*0.75 is scheduled before the near/far loads (game after); no help from g_k3A55F8 (36), the y store inside the argument list via a forceinline helper (31), near/far locals (36); esc203 110 -> 37: BuildFrustumPlanes stand-in out on the stack (45) and offset.x stored in each arm (37); left: the stand-in still takes window=EAX/cam=ECX (game cam=ECX/window=EDX) so the call set-up differs, the Tan temp/offset.x slots; y * g_k3A55F8 (the game's object) costs 5 in the harness (opaque load not folded into mulss); earlier: frame/branch shape matches but part arrives in EDX (copied to EDI) and the planes address is kept in ESI, the original has part=ESI direct and re-lea of the planes address at each use; 0.5/0.0174533 products also stay separate there; tried: CFlowSnapshot member vs CFlowPartState member, aligned wrapper vs dead CVec4, separate fov multiplies, CVec2 pointer read)
Builds the view frustum for a snapshot (field of view from +0xB8, or the key's own window when `a`
is false) and returns the flow weight of the entries inside it: through the step callback when
`b`, else through the sphere-tree query (this=ECX the snapshot, part=ESI, a=AL, b on the stack, ret 4).

`window.y = y * krFlowWindowShare;`
the game reads g_k3A55F8; the opaque harness object costs 5 (esc203)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
