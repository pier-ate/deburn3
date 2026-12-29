# Matching notes: src/vehicle/vehiclemodel.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0018C470 CB3PlayerCar::Slot0

hud/playercars.h redefines CPlayerCar (clashes with vehicle/playercar.h): the CCarMgr view it declares,
same layout, with the out-of-line GetPlayerCar at 0x1A8F0 (this=ECX, player=EAX).
esc681 (behaviour fix): the two cars are 0x4AD0 apart (playercars.h's CPlayerCar). This TU sees
vehicle/playercar.h's shorter CPlayerCar, so `&cars[player]` had the wrong stride here, and the whole-program
link kept THIS copy of ?GetPlayerCar@CCarMgr@@ (one COMDAT per name): 0x1A8F0 differed by `imul eax,eax,0x1560`
for the game's 0x4AD0, and player 2's car would have been wrong. The stride is written out so both copies agree.

The model object as CModelBase::Slot1 0x18D790 sees it (vtable 0x3B11C8 family): the road-key tracking fields.
esc680: 0x18D790 IS the family base's own slot 1 (esc56's dead base-class virtual: its three callers are the slot-1 overrides 0x18C3B0 /
0x18C510 / 0x170820, which call it qualified). Virtual, it keeps thiscall (this=ECX) in the whole program and the 0x18C3B0 override is the
game's bare `jmp`; as a plain member the whole-program link gave it this=EDI. Always call it qualified.

esc598: the CVec4 zero store lives in a call-free forceinline helper. Written in Slot1's own body it makes Slot1 a
16-class caller of CB3AICar::Slot1 0x170820, and in the whole-program link that re-homes TargetSpeedA/B's EBX
`this` (0x172BC0/0x172D20, four levels down: Slot1 -> Update 0x171A10 -> CalculateDesiredSpeed/UpdateTargetSpeed)
on the stack (sublink ai/aiplanner + C_vt_003B1204 + vehiclemodel; the same rule as CopyDriverDir in ai/aiplanner, esc570).

## 0x0018C510 CB3PlayerCar::Slot1

FUNCTION: 0x0018c510 (MATCH l2w 15 -> 0: a ternary with equal arms at the 0x18C940 call. Before: esc288 behaviour fix: the byte is CRaceState +0x16 (0x73A19A, as Slot4 reads it), the
body read pointToPoint (+0x14) and the masked diff hid it; score unchanged at 15. The byte is pushed via xor ecx,ecx / mov cl, the game uses xor eax,eax / mov al (+1 byte); all else identical; tried: bool/int/!= 0/unsigned char argument, inline_depth(0) (breaks CVec4 inlining), noinline GetPlayerCar view, real-body / EAX-clobbering Func_10A960 stand-in (no change); suspect: the Func_18C940 stand-in or its declaration, since Slot4 0x18C820 shows the same xor/mov pattern at its call; best score 15; esc646: 65 from esc500 to esc645 (aligned frame through 0x18C940's direct call of the aligned 0x18E3E0; PlaceAtFreeNode wrapper there), 15 again)
f38h (15, 15 forms, docs/research/batches/f38h.md): a `bool side` local after Func_10A960, `(CB3PlayerCar *)s`,
car declared at the top, a CVehicle local, `int idx = m_27d0`, Func_11F890's result in a local, a `CCarMgr *mgr`
local: no change; the local before Func_10A960 74, `(int)byte != 0` 21, the m_27d4 store after GetPlayerCar 35.
Diagnostic: without the Func_10A960 call the byte load is scheduled above `mov edi,eax` and takes ECX because
EAX holds the car; with the call it stays ECX. The game's 0x10A960 keeps EAX and writes ECX, as the stand-in does.
f42a (15): the Func_10A960 stand-in as `extern inline __declspec(noinline)` (COMDAT = clobber-all, RULES f1d):
no change in any function of the TU, so the ECX pick is not the callee's clobber set.

esc288: +0x16 (0x73A19A) as in Slot4, not pointToPoint (+0x14). l2w: the ternary decides nothing (equal arms) and
leaves no instruction; it only turns the scratch registers one step (15 without it).

## 0x0018C6F0 CB3PlayerCar::Slot7

FUNCTION: 0x0018c6f0
esc204: it returns bool (the hoisted `mov al,1` is the `return true`), 0x18C3D0's loop form. esc244 (ddc): the
voice in a local, the id read through a CgsID cast, the slot inline in the Init call (Init's argument
registers then agree: slot=EDI, id=EAX/EDX).

esc204: 0x18C3D0's form (claim in the loop arm, unsigned index, set pointer, goto to the store).

## 0x0018C820 CB3PlayerCar::Slot4

`CLocalSlotView *MATCH_VOLATILE slot;`
MATCH_VOLATILE: only form found (plain loses MATCH 0x18C820)

esc199: the game reads the byte at 0x73A19A (CRaceState +0x16), not pointToPoint (+0x14); TODO(merge): name it in game/racers.h

The player's respawn placement (0x114D10 -> 0x119C00 -> 0x11FE90 -> racer slot 4 0x18C820 -> here -> 0x18E3E0); as
a trap the car stayed where it crashed, and a wreck off the road was respawned in the terrain and re-crashed by
0x11C24E at once (mvploop58). Compiled in harness builds since esc500: FindFreeRoadNode 0x18E2F0 is an `inline`
member (see there), which stops Slot4's aligned frame from re-homing IsRacerIdFree's EBX id. History below.
esc76: promotion tried and reverted (IsRacerIdFree 0x18E2A0 MATCH -> differs). With this body compiled,
FindFreeRoadNode 0x18E2F0 gets its second caller (as in the game) and its own (NONMATCHING) allocation
changes: it holds the track pointer in EBX in the loop (`mov ebx,[edx+8]`) and grows to sub esp,8 (game:
push ecx), so it can no longer pass IsRacerIdFree's id in EBX and LTCG moves that parameter to the stack
(`push ebp; push ecx; call`). The fix is FindFreeRoadNode's body (keep EBX free for the id: the game
keeps dir in EBP and the flag byte in BL), not this function. build/agent_esc76/showvm.txt.
esc471 bisect (drafts build, build/agent_esc471/vehicle_vehiclemodel_e*.txt): the flip of IsRacerIdFree's id from EBX
to the stack comes from 0x18C940's two FindFreeRoadNode calls (both replaced by byte reads: IsRacerIdFree MATCH,
FindFreeRoadNode back to 27). NOT the cause: the driver's direct IsRacerIdFree call, out pointers into self
(static locals instead: same), the driver's extra FindFreeCalls sites (3 -> 1: same), `int` vs `(unsigned short)`
node (same). With the calls FindFreeRoadNode spills `s` and keeps nextNode in BX (game: s in EBX, nextNode in a slot).
esc481 (drafts build: 0x18C940 107, FindFreeRoadNode 27 -> 93, IsRacerIdFree 28): also NOT the cause: `found` kept in
a stack byte as in the game (0x18C98A mov byte [esp+0x13],0; MATCH_VOLATILE diagnostic: 104, no flip change), and
dropping all three driver FindFreeRoadNode call sites (0x18C940's two remain): no change.
esc498 (3 s mini, build/agent_esc498/m0.cpp): any __m128 holder above the chain re-homes the id, even a deleted
`_mm_setzero_ps()` member store like Slot4's; FindFreeRoadNode body variants cannot win EBX back (ltcg-matching.md).
esc500: the aligned context does not travel through a call edge whose caller is an inline candidate. With
FindFreeRoadNode `inline` (still called out of line, as in the game) IsRacerIdFree MATCHes with this body compiled;
`inline` on this function instead does the same in the harness but leaves the 0x18C820 -> 0x1709F0 path open.
Where a racer stands on the road graph (0x18C940): its segment and node.

esc646: 0x18C940 calls the 16-aligned 0x18E3E0 through this wrapper. Called directly, 0x18E3E0 (an `and esp,-16`
function) makes 0x18C940 a NEED callee: the aligned Slot4 0x18C820 pads for it and then CB3PlayerCar::Slot1
0x18C510, its other caller, grows an `and esp,-16; sub esp,8` frame the game doesn't have (15 -> 65 since esc500
compiled this body). NEED is judged before inlining (esc97), so the wrapper hides the W callee: Slot1 15, this 107 -> 60.

## 0x0018C940 Func_18C940

FUNCTION: 0x0018c940
w20a: 60 -> MATCH by porting the whole source shape of the matched twin 0x1709F0 (CB3AICar::Func_1709F0, ai/b3aicar.cpp):
`side = pointToPoint != 0`, a `nodes` local, `pnode = &P->m_node` read once, the walk, then `pseg = &P->m_seg` taken AFTER
the walk, `done = Find(..) ? true : found` with `found` MATCH_VOLATILE (the game's zeroed byte [esp+0x13]), `start = node`
after the first call and the retry loop as `if (Find(..) || node == start) break`, final flags read through *pseg/*pnode.
(Before: score 107 / 60 with the PlaceAtFreeNode wrapper; ECX/EDX order, the start slot and `found` all came from this shape.)
Walks the racer's road position to the end of the chain of linked segments in the travel direction, then
searches (wrapping on a looped track) from there for the first free node and handles its node flags.

w20a: the shape of the matched twin 0x1709F0 (CB3AICar::Func_1709F0): `side`, a `nodes` local, the node
position read through a pointer to the driver's m_node, the seg pointer taken after the walk.

## 0x0018CB60 SetAIControlled

`unsigned p = (cur + align - 1) & ~(align - 1);`
the member, not `al` (h2c: 160 -> 35)

Alloc for byte arrays. Both arms of `align ? ..` are the same sum, so it decides nothing and leaves no instruction, but
it keeps the sum a value of its own, which gives the game's `lea r,[p + n]` in both requests (m4v: 2 -> 0). `n` is
widened after the align store: widened by the caller, its spill comes before that store.

## 0x0018CBC0 Func_18CBC0

FUNCTION: 0x0018cbc0
q1x: in the game `a` is a CFeStreamBuffer with its constructor and destructor (app/feloadtask.h): the first three failures are
`a.Release(); return true;` plus the destructor's own Release (two calls), later exits have it expanded. Written that way, with
Release an inline member, the compiler gives the game's mixture itself, except that it expands Release at the `counts` failure
too (156 rows); so the calls stay written out by hand here.
h2c levers: TryAcquire's result through one `held` local (self->base is then re-read after the join, 181 -> 160);
Alloc rounds with the member `align`, not its parameter (160 -> 35); size and Init before the index, count before
nbytes (35 -> 2). m4v: the byte requests' `lea [p + nbytes]` order from SStreamArena::AllocBytes (2 -> 0).
esc653: `and esp,-16` comes from the CVec4 row copies (CVec4::operator= temporaries); Alloc's early `result = 0;
return 0` gives jbe/xor where result stays live and sbb/not/and where it is dead; Release twice on the first three
failures, one inlined-Release guard per late exit (lists / lists[j][i] failures share the success tail); harness
escapes g_streamIndex/g_statusTable.mode (p289).

## 0x0018D020 ResetModelState

A key handle's table: handle+4 -> +8 -> 10-byte records whose first short 0x18D0E0 reads.

esc65: 0x18D0E0 below is aligned (and esp); called directly from it, FixupLoadedModel's callee
RelocateBlurFile 0x31010 lost its EBX parameter in the final link (esc57). A wrapper with no aligned object.
q17x: the helper takes the car and reads the buffer itself; with the buffer as its parameter the temporary flips a register
pair 100 rows later in 0x18D0E0 (esc681's rule).

esc575: 0x18D0E0 is aligned; called directly from it, Func_1318F0's callees ModelPartMatrix 0x128680 and
PartProbeExtents 0x131780 lost their EBX parameter in the whole-program link. Called through this forceinline
wrapper (esc500) they keep it. The body below is under inline_depth(0), where a forceinline helper is not
expanded (esc568: 0x18D0E0 lost its harness MATCH), so the one call statement is wrapped in inline_depth(1):
the pragma switches per statement inside a body (esc392), the helper expands, its own call stays out of line.

esc593: the realigned frame of 0x18D0E0 from a call-free forceinline helper, not a dead CVec4 in the body
(an __m128 holder above RenderWater 0x3D9E0 in the whole program, esc591's 0x828F0 rule).

esc681: the same for CIdList::GetVehiclePath 0x157210 (`ebxhunt hunt --ltcgfull 0x157210:eax` names this object
alone): called directly from the aligned 0x18D0E0 its `out` went to the stack in the whole program (game EAX).
The helper takes the id's address and does the IndexOf lookup itself: with the lookup left in the caller a
by-value CgsID parameter loads the low dword first (0x18D0E0 0 -> 78 in its harness), a `const CgsID &` leaves a
dead `lea` (55), and an `int index` parameter flips an unrelated `lea edi,[esi+eax]` tie 140 rows later (2).

## 0x0018D0E0 CModelBase::Slot0

FUNCTION: 0x0018d0e0
Under inline_depth(0): matrix rows copied inline as .v moves (CMatrix::operator= would be a call).
esc246: matched with ddc's case-23 body (was 248); g_raceState.f10 | f0c order fixes ddc's swapped DATA.
esc680: the family base's own slot 0 (vehicle/modelbase.h; esc56's dead base-class virtual: its callers are the
slot-0 overrides 0x18C2C0 (tail jmp) and 0x1706A0). Virtual, so thiscall as in the game.

`#pragma inline_depth(1)`
esc593: only this statement, so ModelAlign16 expands

`#pragma inline_depth(1)`
esc681: only this statement, so ModelVehiclePath expands (see above)

`#pragma inline_depth(1)`
q17x: so that the helper expands and is not emitted as a function (0x18D2B6 calls 0x310F0)

`FixupModelData(v);`
q4x: a direct call costs 0x18D0E0 and 0x1A4260 in the whole program (stack parameter)

esc246 (ddc): the placement through a `def` pointer, the matrix copies as inline row loops, and the
six-float blocks (+0xFF0, +0x18A4) zeroed by i<6 loops through float pointers.

`#pragma inline_depth(1)`
esc575: only this statement, so PartFxSetup expands (see above)

`if (g_raceState.f10 | g_raceState.f0c) {`
f10 first: f0c | f10 matched with DATA? WRONG (swapped)

## 0x0018D790 CModelBase::Slot1

FUNCTION: 0x0018d790 (m9v MATCH, see the last note; m5v 27, 17 forms: the members read into locals before the by-reference
copies in six orders 28-43, volatile reads and stores 27-28. h3c 27 unchanged, ~75 forms: every KeyAcquire parameter order (27 or 55), declaration orders, value / reference wrappers, a TrackKey member helper (29-44), a stored bool (72-75); left: game mode=EDI, idx=EAX, the key stored after the idx load. Earlier: layout and prologue now match (and esp,-16, this=EBX, ctx=ESI, early-out block last); the original spills the `m_19bd != 0` argument of Func_11F890 through a stack byte at [esp+0x1c] and reloads it as a dword (ours keeps it in EBX), keeps the flag byte at [esp+0x13] (ours 0x12) and loads m_18c4/m_1920 before m_18ca; tried: CONV_ALIGN_NEED vs a dead CVec4 local, operator= (calls out of line under inline_depth(0)), unsigned short vs unsigned idx, local declaration orders, flat vs nested early-out)
f10a 78 -> 62: the Func_11F890 flag as `bool b = true; if (!m_19bd) b = false;` (the game's two byte stores
around a jne; `!= 0` and `? true : false` give setne). f11a 62 -> 57: CVehicle::Func_11F890's first parameter is
a bool (vehiclesim.h; the game keeps it in its own dword slot 0x1C and pushes it with a dword load: the slot rows
are gone).
h1c 57 -> 27: idx a real `unsigned short` whose address is passed (`xor eax,eax; mov ax,[m]`, as KeyAcquire's own
copy) and declared last, with a `mode` local after key. Left: register picks before the KeyAcquire call only (game
mode=EDI, idx=EAX; ours mode=EAX, idx=EDX, key stored earlier). Tried: `!!mode`, `mode ? true : false`, `0 != mode`,
a ctx local (27), unsigned mode 29, idx first 35, no mode local 44-46, a bool local 72-75.
m9v 27 -> 10 -> MATCH: an equal-arm condition on the ctx argument, `idx && flag && key`, in that order: each variable in
it takes the first free scratch register, one after the other (idx EAX, flag ECX, key EDX), which leaves EDI to mode;
`key && idx` 15, `idx && key && flag` 14. Then the four stores behind the call as key, node, flag, out (10 -> 0).

m9v: both arms are the same address; the condition only sets the order in which idx, flag and key get registers

`bool b = true;`
f10a: the game's `mov byte [slot],1; jne; mov byte [slot],0`

## 0x0018DA00 Func_18DA00

racer=ESI. Replay model wobble: for a short window after the follow-time mark, tilts the replay placement about
the pivot and stores the sin/cos pair of the wobble angle (m_54/m_58 for kind 0, m_5c/m_60 for kind 1).
FUNCTION: 0x0018da00
f6a 19 -> MATCH: both window tests are the inlined mark test of CRaceProgress (TimeSinceMarkA's body with the
mark offset and margin as parameters), called on &racer->progress: the followed racer is then read through the
progress pointer at each use, which gives the game's scratch registers in the first block and the
`mov eax,edx` pointer copy in the second (m->m_1198 re-read by hand: 24; an f local or helpers taking f: 19).
History (esc667: still 19:the second block as nested ifs, one `||` return, one `&&`
(all 19, same code), `0.0f <= x` / `x >= 0.0f &&` forms (33), first test through m->m_1198 then the f local (19),
the first block's window test with an extra && (97); esc585: still 19; the scratch picks of the first block (m_50 load, the three
return-slot lea pushes) are all rotated by one register against the game (game ECX/EDX/EAX/ECX, ours
EAX/ECX/EDX/EAX) and the second block's `mov eax,edx` copy is missing; tried: m_1198 re-read at both tests or the
window test (24), a `g = m->m_1198` after the first test, `float lim` (19), one function-level f assigned in both
blocks with the second block's first test through m->m_1198 (19, the copy does not appear), permuter --gen mix
600 s (19); esc296: the game's second block tests f->m_158c through EDX and then a copy (`mov eax,edx`) for the window test, and the first block takes ECX for m_50 while f (EAX) is dead; one `f` shared by both blocks and a `g = f` copy before the window test are both unchanged (19); esc254 from ddc 117 -> 19 (rot declared at the top, t/w shared, nested ifs, the m_1930 copy row by row through a `place` pointer, `const CMatrix &r = rot * *place`, early returns in the second block; frame now 0xBC as the game's); left: register choices (ECX/EDX/EAX) for the lea pushes and the f pointer; earlier: body flow and constants match (fade before angle, per-branch sin*amp, rot*m, row3 -/+ pivot); esc31: the Rotation (0x11900) convention now matches (axis=EAX, pushed return slot) with the driver's game inliner thresholds (HARNESS-LINK /d2:"-inlT56 -inlfcsw20": Rotation then calls Normalise out of line); left: frame 0xAC vs 0xBC because the game copies `ang` into a fresh slot for each inlined Sin(ang) (x not coalesced with ang; one more float slot), and operator* results are read back from the caller's temp ([esp+0x80]) where ours uses [eax] (55 of 82 game operator* call sites read the temp); Sin(<expr>) per call gives the copy but a larger frame; also the game lea edi,[esi+0x1930] after the first row copy; tried: inline_depth(0) in src (inlines nothing else), real vec4.cpp as callee (harness/vehicle/vehiclemodel.vec4.cpp), ternary vs per-branch amplitude, ang-before-fade)

## 0x0018DD20 CModelBase::Slot2

FUNCTION: 0x0018dd20
The family base's own slot 2 (vehicle/modelbase.h, esc56): virtual, so thiscall (this=ECX) as in the game.

`if (g_raceState.f10 | g_raceState.f0c) {`
esc62: the game loads 0x73A190 first (the operands load in reverse)

esc568: DrawModel aligns (and esp); its direct call into the effects manager took EBX away from
FxSub187C70 0x187C70 below it in ltcgfull (esc57/esc65). A forceinline wrapper carries no aligned context.

## 0x0018DE00 DrawModel

FUNCTION: 0x0018de00
Draws the model at the level of detail its distance to the view allows (this=ESI).
Harness MATCH; in ltcgfull it matched with the pre-w32a draft of DrawModelAtLod 0x303D0 and lost it to the
w32a rewrite (lod in ECX, the 0x19ab/0x18fe byte loads in EAX: EAX/ECX swapped, 10 rows; 2026-11-21 test link
with only the old carmeshdraw.cpp: MATCH again). The callee's body decides the caller's EAX/ECX choice here.
g12: fixed in the callee (its LOD walk works the slot out again between the two loops, lod = EAX): MATCH in the
whole-program relink of build/ltcgfull_g10.

## 0x0018E050 CRacer::Retire

esc66: reason stays on the stack as in the game even when no aligned caller forces it (ScoreUpdate
0x1935F0 calls through a wrapper so this subtree keeps its register params).

## 0x0018E0E0 UpdateRacerGaps

FUNCTION: 0x0018e0e0
esc246: matched with ddc's body (own distance written out with a zero arm, others through RacerDistance,
gaps stored by index; was 64 with a gap pointer walk and two RacerDistance calls).
Rubber-band gap of a racer: the distance to every other racer is stored at +0x18A4[i]; the biggest 0.005-scaled
lead of an AI-controlled racer (or of a racer in last place) goes to +0x11E8, capped at 8.

esc246 (ddc): our own distance written out here (RacerDistance's body with a zero arm for no
splits), the other's through RacerDistance; the gap stored by index.

## 0x0018E2F0 CRoadSeg::FindFreeRoadNode

FUNCTION: 0x0018e2f0 ?FindFreeRoadNode@CRoadSeg@@QAE_NHPAUCRacer@@_NPAPAU1@PAG@Z
(h12v 18 -> MATCH: every node read in the loop goes through the segment's own accessor, s->Node(n)->field, with no local
for the node array. History: esc407: 146 -> 27, f9b 27 -> 18, notes below)
f9b: the segment index as ONE int local `k = next` used by both `&g_roadSegs[k]` and the flag read: VC then
keeps the zero-extended index and uses `[k*8 + ..]` twice as the game does instead of sharing `next*8`
(shl eax,3). Left (18): the game keeps k in EBX (s's register) across the m_nodes load, ours in EAX with the
`lea ebx` one row earlier, and n / n*10 still sit in EDI/ESI (game ESI/EDI). Tried f9b (85 variants, none
below 18): `unsigned k`, `g_roadSegs + next`, k for only one of the two uses (27), every order of the k / s /
n / f statements, a `nodes` / `nd` local for the flag read, the tail through `&nodes[n]` (132), nextNode read
before next (152), the tail through `g_roadSegs[k].m_track` (129), `int n` / `unsigned n` (66), nextNode in
place of n in the read, the call or the tail (same code).
f38h (18, 10 more forms, build/agent_f38h/s18e2f0_a.py): the node array of g_roadSegs[k] through the function's
`nodes` variable or a block local, placed before or after s and n; a `CRoadTrack *` local; IsRacerIdFree's
argument as `(int)&g_roadSegs[k]`: all 18 (f before s 19, no k 27). The game loads the node array BEFORE
`lea ebx,[ebx*8+g_roadSegs]`, which is what keeps k out of EAX; no statement order moves our lea below that load.
esc407: the game's convention (node=ECX, this=EDX, ret 0x10) now agrees: `int node` (callers pass their int node
without the (unsigned short) cast: 0x1709F0 stays MATCH), `dir` computed before the m_track load, ONE
`return found` that the success path reaches through `found = true; break;` + `if (found)` stores (the game
reads found back from flag's slot, esc405), and the flag read through `g_roadSegs[next].m_track` (index
form, so it is not CSE'd with the tail's `s->m_track` re-read). Left (27): the loop head shares `next*8`
(shl eax,3) where the game indexes [ebx*8+..] twice, and n/n*10 sit in EDI/ESI (game ESI/EDI); tried: s
assigned after f (29), `int n` (67).
Older notes (esc293: an unpinned CRoadSeg member (node=ECX, this=EDX in the game, set up ECX first
at all 3 calls, 0x1709F0 MATCH with it); `int node` scored 142 here but cost 0x1709F0 a `movzx ecx,si` (18)
while its calls kept the (unsigned short) cast. Our body still got
a different LTCG convention (this in EAX or on the stack, ret 0x14; the game: ECX/EDX, ret 0x10): the game's
body takes EAX first for `xor eax,eax; sete al` (dir), keeps flag in BL, dir in EBP and stores found (0) into
flag's slot, ours has 74 of its 85 instructions; HEAD's free __fastcall form was no better in a final link:
unpinned it is re-homed to seg=ECX, node on the stack, ret 0x14 (build/agent_esc293/ff.cpp). Earlier: register assignment: with the pinned fastcall the node/dir temporaries land in other registers (ours dir in ECX, node in EDX; the game keeps dir=EBP, flag read from its stack slot into BL, the next-node local stored as a dword at [esp+0xC] and the flag slot reused as the result byte); tried: written params vs locals, found local, CONV_STACK(flag), PIN_FUNC)
esc500: `inline` (probably a class-body definition in the original's road header; never expanded: 4 call sites in
2 functions): an inline candidate does not pass its callers' aligned context (Slot4 0x18C820) on to its callees,
so IsRacerIdFree keeps its EBX id under 0x18C940. Without it the id is re-homed on the stack (28) and this is 93.

## 0x0018E3E0 Func_18E3E0

FUNCTION: 0x0018e3e0
h2c 153 -> MATCH: no pointer locals for the pair table / point table (146 -> 107 -> 38: the m_seg->m_track reload
after the switch), `up` local to an inlined helper (its slot is the Lerp temporary's), the direction in row 2 of an
otherwise unused CMatrix (three dead 16-byte slots, 38 -> 26), the real LookBasis in the harness, the point names.
