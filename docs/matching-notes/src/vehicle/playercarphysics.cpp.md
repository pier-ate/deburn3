# Matching notes: src/vehicle/playercarphysics.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Player car simulation, small members (provisional; config/tu_split.csv tu 379, 0x117240-0x120800).
(q37x) All code reads this file's copy of the header's 0.35 (0x0039B2B0): its name for the other files.

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

---- playercarrumble_109EA0.cpp before the merge (tools/filemerge.py) ----

p8x: that byte is g_app.debug.b12 (ResetDebugDisplay 0x116080 sets it at boot); as a global of its own it stayed 0 in our link.
(q28x) The two limits 0x109EA0 reads are collidingbody.cpp's constants (start-up functions 0x2B92A0, 0x2B9280), not copies of this file's own.

`float g_rumbleAnchorPad = 0.5f;`
0x003EBF5C (q31x: from core/gamedata.cpp)

## 0x00109EA0 CVehicleBaseView::Func_109EA0

FUNCTION: 0x00109ea0 ?Func_109EA0@CVehicleBaseView@@
h2c 139 -> MATCH: `driven` is one bool expression tested after it (139 -> 86; an if/else that sets it keeps the
driven arm in line), `v` is reused for gravity, friction impulse and scaled velocities, the first spin damping goes
through the object and not through `w` (86 -> 59), so does the speed +0xBC (59 -> 16), push + pair buffer are one
record accessed directly (16 -> 8; through a reference 46), and +0x170 is a struct assignment (8 -> 0).
esc466: real SetupPairFromBody 0x10AAD0 linked (harness playercarphysics.setuppair.cpp; hit flag in AL), 0x4A52B2 a
plain global, `n.Dot(row)` out of line with the matrix re-read per row, maths.h Abs. esc626: +0x212/+0x214/+0x190
are written through char/short slots, else they sink below the CVec4 copies.
Body contact of a car against its gathered triangle list (+0x200): SetupPairFromBody + BuildContactManifold
(0x10AAD0; its AL result is the hit flag +0x212) fill the contact point +0x160, normal +0x170, surface +0x190,
+0x140/+0x1A0/+0x1B0/+0x214 and the push-out. A hit applies the restitution impulse of 0x106720 (e = +0x1F8) at
the point, then friction: the tangential velocity (plus gravity for a car not driven, +0x215 not 1..3) times
mass * -0.6 as an impulse when large enough, else a plain velocity damping (0.95, or 0.7/0.6/0.9/0.875 by state);
spin damping, the at-rest test (+0x20E) when slow and resting flat on a face, and the push-out added to +0x130.
esc681: the function is the rigid-body base's own virtual slot 4 (vehiclesim.h CVehicleBaseView); the body is a
forceinline member of the struct that has the fields.

`__declspec(align(16)) char pair[0x140];`
esc466: the game's frame (0x174) holds only 0x140 bytes here

esc466: vector code as the game's (addps gravity, operator*(float) splats, LengthSq 0x38BC0 per arm,
xyz-only stores of a scaled velocity, operator*= on the spin).
h2c: `v` is the one work vector (friction impulse, then each scaled velocity); the speed +0xBC and the first
spin damping go through the object, not through vel / w.

m43y (b6x's rule): members of the game's big objects. As a global of its own g_fe_5A3759 is a register candidate of 0x11D460 in the
whole-program link and turns the two loads at 0x11DBB4 round.

## 0x0011A7B0 CListCursor::Next

FUNCTION: 0x0011a7b0
w49e: `extern inline` (esc514's COMDAT form): Func_11ECF0 re-creates its zero XMM after the call (`xorps xmm4,xmm4`).

## 0x0011F890 CVehicle::Func_11F890

h1c 89 -> 28: no matrix pointer locals after the section query (c->m_matrix re-read per use), the ride position as
one intrinsic expression over `h`. Left: `mov ecx,eax` (the second copy of m_1390) and the second xorps before the
0x1440 store, and hit.normal's load above the matrix copy's first store. Tried on those: sub-object Reset(gear)
helpers 35, a second local 28, a reference setter 35, direct member stores 38, `*p40 = *p30` worse, the normal in a
__m128 or CVec4 local 28, Vec4Add over a temporary 53, row-by-row matrix copy 78.
h5v 28 -> 20: the harness links the real QueryB 0x19D360 (playercarphysics.worldstream.cpp), the whole-program score. Left:
the second copy of m_1390 in ECX and the xorps before the 0x1440 store: AssignRef on either store 20, m_1440 read
back from m_1430 or m_1390 (also through an untyped access) 23-30.
h12v 20 -> MATCH: the first six vector zeros are plain `.v =` stores (12), and +0x1390 / +0x1430 / +0x1440 are floats,
each copied straight from +0x1390 (a float copied from memory to memory goes through an integer register; the second
read of the same field becomes `mov ecx,eax`). A float local, or +0x1440 read from +0x1430: 24. The notes above and
below are from before the match.
FUNCTION: 0x0011f890 ?Func_11F890@CVehicle@@QAE_N_NH@Z (history: esc622 133 -> 123: m_1430/m_1440 through
`int *` slots; left: the game copies t to ECX for m_1440 and loads m_matrix into EDX (ours m into ECX), the second
xorps before m_1440; no effect: a float* over m_141C..m_142C, `*p40 = *p30` (127), `= c->m_1430` (134), a t2
copy (123). History: esc445 417 -> 133: the QueryB failure path is the fall-through with its own `return false` (`if (!QueryB) {..; return false;} else {..}`: 197); CONV_EXPOSE(zero) keeps the zero local's store after m_120 (190); the vector stores are `_mm_store_ps` (an intrinsic store is a scheduling barrier for VC7.1: the game loads m_217/m_matrix and g_frameTime only after them, and `m_c0` reads the first m_matrix load: 145 -> 133 with the m_f0..m_130 and seg stores); `int t = m_1390` read first; left: the 0x1430/0x1440 int stores still go before the float zeros (with `_mm_store_ss` for the nine float zeros they keep the game's order: 130, not kept: one xorps short and the m_1440 copy comes from EAX where the game copies it to ECX), g_frameTime still loads before the m_f0.. stores; earlier tries: chained vs separate stores, CVec4 operator= vs .v, early m local, one view struct for m_216/m_217, `m_1440 = m_1430` (145), seg via operator= (137))

## 0x0011BC60 CVehicle::Func_11BC60

FUNCTION: 0x0011bc60 ?Func_11BC60@CVehicle@@ (h8v 17 -> MATCH: the id byte through CSurfaceId::SetType in each arm (3), then the stream
taken once for the section query and again into `ws` after it. Older notes, NONMATCHING then: esc678 26 -> 17 with the real WalkMesh in the harness (playercarphysics.math001.cpp; = the whole-program score): `add eax,0x30` now sits before the q.z load as in the game; left: `lea edi,[edi+g_worldStreams]` vs our `add`, and the id address computed once before the branch; tried esc678 against the real callee: `char *id` local in three spellings (35 each), ws through an int local / byte arithmetic / `ws += stream` (17 each). esc540 46 -> 26:|vel| read into a local BEFORE the count store (the game loads [esi+0x1d0] above `mov [contacts],0`; a load cannot move above a store through another pointer); left: `add eax,0x30` before q.z (pos materialised between q.y and q.z), `lea edi,[edi+streams]` vs our `add`, and the id address computed once; tried esc540: `char *id` local (44), ternary (112), q.x/q.y off m_matrix (33), ws after q.w (26). esc398 134 -> 46: the id byte is an if/else with the store in each arm (the ternary became setge/dec/and/add and its extra register forced the EBX zero hoist and the 0x28 frame), q copied through a `CVec4 *pos = &row[3]` local; left: the game computes the id address once before the branch (`lea eax,[eax+edx*2]`; a short*/char* pointer local was worse, 64-74), materialises pos (`add eax,0x30`) for q.z only, and stores count = 0 after the vel square; tried esc398: for loop (387). Earlier: unrolled for, do-while loop)
Collects the contact triangles around the player car: queries the world mesh of the streamed
block under it (radius = speed this frame plus `a` frames' worth), then adds the six hull poses.

`float speed = v->m_vel.Length();`
esc540: read before the count store, as in the game (46 -> 26)

## 0x0011A810 AcquireTuning

FUNCTION: 0x0011a810
m12v (18 -> 0; m11v had the first two steps). The two reads through volatile give the game's own load of car on each path. The two
ifs / ternaries with equal arms only add uses: `owner` one behind CopyTuning (callee-saved register), `t` one in front of the racer's load (EAX).
Older attempts, all before that: f7b: 18, no change:car as a one-pointer struct by value (RULES esc688; VC
scalarises it, same code), do/while, a racer local (18), `break` with the new-slot arm after the loop (66), the
id compared as two halves (86); the game's car is two separate loads (EDI in the compare block, which dominates
the found arm, EBX in the new-slot arm): loads CSE'd along dominator paths, not one enregistered parameter, the
same thing as 0x242E0's late racer load. esc582: 18; car copies in the loop / in the new-slot arm, CONV_STACK_ASM(car),
CONV_EXPOSE(car) (36) and permuter 600 s (15 only with a copy left uninitialised on the loop path: invalid) did not
make car a per-block memory load; esc292: all 18, no change: id compare through an inline helper taking car by value or by `CVehicle *const &`, a `const CgsID &id` local in the loop, slots re-read with no t local, CONV_STACK(car) (optimised away in src); the game's car looks like a non-candidate param (loaded per block, CSE'd in-block) where ours is enregistered at entry; esc262: 20 -> 18 with CopyTuning declared (record, car) (R9: the game sets EAX=car before ECX=record); left: car loaded once into EBX at entry (game: re-read from its slot per path, EDI in the loop, EBX in the new-slot arm; id low word in EBX), tried copy local in the loop 18, slot pointer local 32; esc259: 33 -> 20 with ddc's body (i declared before the loop, &bank[i] repeated at each use, the id compare through a cast instead of an id local); left: car still loaded once at entry into EBX (the game reloads it from the stack per path, EDI in the loop, EBX in the new-slot arm) and CopyTuning's EAX/ECX setup order in the first arm; earlier: regalloc: game i=ESI, car reloaded into EDI/EBX per path, bank=EBP; RegisterTuning 0x132D10 stand-in takes car in EBX but re-homed from the stack; tried: volatile car (55), plain car + recipe-5 EBX stand-in (42), call from an unaligned driver entry HarnessEntryAcq (R11, 33); suspect: remaining regalloc of i/bank/car homes, check RegisterTuning --dump for direct EBX; best score 33)
f8b lab (build/agent_f8b/toy/acq.cpp, acq2.cpp: the function alone, 18 like the TU; 45 builds): car stays one EBX
web loaded at entry for every parameter TYPE (non-POD handle class, one-member union / array / bit-field struct,
bank+car as one 8- or 12-byte struct by value, a union with __int64, a struct with a copy constructor, read
through `&a`), every helper form (__forceinline / inline new-slot arm, found arm, id test; a __forceinline member
of the bank, with car by value or by reference), dllexport / noinline instead of the pin, and with car's uses
removed down to the id test + RegisterTuning. Only volatile gives memory loads (one per use, not the game's).
The game's 0x11A810 is called once, its address is taken nowhere in the image, and it still has both parameters
on the stack (ret 8); the game gives EBX to the id's low word in the loop and loads car twice.

`CONV_STACK_ASM(car);`
i8t: the driver's pin only holds in the harness; in the link car came in EAX (0x11A8F0: 18 -> 0)

esc246 (ddc): time stored before the amount, the fade global read in the helper (the game loads the time
before the amount store and the fade after it).

## 0x0011FC60 CVehicle::Func_11FC60

FUNCTION: 0x0011fc60 ?Func_11FC60@CVehicle@@
The jolt reads the rumble tuning globals 0x3C8460/64/68 (sv52). esc246: matched with ddc's JoltLargeInline
(fade read inside the helper, time stored before the amount; was 14).

## 0x0011FE90 CVehicle::Func_11FE90

FUNCTION: 0x0011fe90
esc657: MATCH with the racer pointer as a local used twice in the state-2 test (`rc = m_racer, rc->m_2440 &&
rc->m_2440[0x1550]`): a two-use pointer local does not advance the EAX/ECX/EDX rotation (esc642 rule 2a), so
the replay block's m_racer takes EAX. The same test with m_racer read twice, or an `other` local, scored 10.
History (only the replay block's scratch registers: the game loads m_racer into EAX (hi/lo id in ECX/EDX) and m_tuning into ECX, ours rotates them (ECX, EDX/EAX; EDX), as before esc49; the `mov cl,1; jne; xor cl,cl` flag now matches (esc49_setcc: the flag's if tests its own load of the state, so it is not jump-threaded); sv50: dropping the top `racer` copy local is score-neutral (10), so it is gone; suspect: allocation order set by the rest of the body, the score-10 block is pure EAX/ECX/EDX rotation; best score 10; earlier tries: if(state==3) flag=false forms (fold into je), ternary, ||-form with hoisted load, nested/duplicated call, go-flag; esc574: the same replay block in Func_11FC60 0x11FC60 (MATCH) takes ECX/EDX/EAX like ours, so the rotation is set by the rest of this body; a CgsID local, name[] declared outside the if, a tuning local (all 10), a `RacerIsHevy` inline helper (237: not expanded); esc642: a /GL probe of this body (build/agent_esc642/p7.py) reproduces ours and the game's replay registers: under VC7.1's scratch rotation (ltcg-matching.md "esc642") the game's mid `m_racer` reload (+0x63, feeding m_2440) behaves as a non-advancing value; dropping the whole mid gives the game's registers, and so does a `racer` local read before the 0x215 tests (but it hoists the load: 15); 30 instruction-identical mid/head forms (helpers, goto, ok-flag, reused variable, ternary, char/int flag, else-arm null) all 10; best score 10)

The game expands Abs and CVec4::Length here but calls Normalise (0x11640) and Dot (0x13C60) out of line:
inline_depth(1) expands the direct header inlines, and the two calls made from these inline wrappers sit at
depth 2, so they stay out of line (the vehicle_surfaces SlotNormalise trick; esc265, from ddc: replaces the
earlier inline_depth(0) + hand-expanded Length/__asm fabs form).

q4x: not static. The linker folds the emitted body with CVec4::Dot (0x13C60) and keeps this one; a static function has no
name /ORDER can give a place, so 0x13C60 stood behind everything else.

## 0x0011FFA0 inline_depth

FUNCTION: 0x0011ffa0 ?Func_11FFA0@CVehicle@@ (NONMATCHING block layout, branch conditions, Length/Abs sequences, Normalise/Dot out-of-line calls and VelocityAt result read through EAX all match; differs: the saved speed lives in xmm3 here (xmm0 in the game, reloaded from [esp+0x1c] at the 29.0 test, no reload at the loop bottom) so the slow test/constants shift registers, and the drag type argument is movzx here vs the game xor ecx/mov cl/and ecx,0xff; tried: speed local vs m_speed in the slow test (and no speed local at all: 65), reversed slow compare (54), slow as if/else with zero store (61), lim local (54), & 0xFF / unsigned char type, branch order, goto-shared A block, reading mode afresh, a VelocityAt stand-in with the real cross-product XMM0-4 clobbers (speed moved to xmm5 and this to EDX: 55, reverted); suspect: speed's XMM home is set by the callees' exact XMM clobbers (real VelocityAt clobbers xmm0-4, stand-in only xmm0-1) and the game spills it; esc265 (ddc's body): inline_depth(1) with Abs/Length as header inlines and Normalise/Dot behind inline wrappers (depth 2 stays out of line), `int slow = <cond>`, the drag type read as `*(unsigned short *)&m_60 & 0xFF` (the game's xor/mov cl/and): 54 -> 27; left: speed in xmm5 vs the game's xmm0 (register shift through the slow test); best score 27)
Classifies each wheel's surface state from its slip (|wheel speed ratio| against the ground speed), the player's
gear/handbrake state and the speed, then adds the drag of the surface type.

## 0x001202A0 CVehicle::Func_1202A0

FUNCTION: 0x001202a0
esc59: `imp += c0 * f` (CVec4::operator+=, which returns a CVec4 by value) only matched while the harness
module was small; with any ~20 more statements anywhere in the module (the 0x123000 draft, or an unrelated
probe function in another harness file) LTCG kept one of the four += out of line (type moved to EDX, `lea
ecx,[eax+0xF0]` for the thiscall), which is also what the final link built. Vec4Add inlines at every size.

## 0x001203A0 CVehicle::Func_1203A0

True when a and b have the same sign: each is turned into +-1 (the sign bit kept, the magnitude
bits of 1.0f forced) through one union that stays in memory, as the game does (esc180).

(b4x) The spin (rad/s) above which a push adds no more turn, .data of the game (0x120645 / 0x12077D read them from there).

## 0x001205E0 CCarEntity::ApplyImpulseCapped

FUNCTION: 0x001205e0 (w61c: Abs / SameSign are the header / file inlines; TorqueAt and ApplyImpulse go through depth-0 wrappers, still 0)
esc180: the add-then-call layout needs the bool flag, the one-slot sign round trip the in-memory union.
esc519: `extern inline` (esc514/esc516): 0x1121F0 spills XMM values across both its calls (a COMDAT).
s3x: no CONV_STACK_ASM(point): the game's callers put point on the stack by themselves (two callers in the driver), and the pin let the
callers' vectors escape (0x112E70's slots).

## 0x001206D0 ApplyForceCapped

FUNCTION: 0x001206d0
esc180: `bool plain = ...; if (plain)` gives the game's add-then-call layout (an if on the || chain always
put the call first); SameSign's in-memory union gives the one shared slot and the reg-reg ucomiss.
h18v: declared (car, point, force): 0x11AEF0 sets up the force (ECX) before the point (ESI).

## 0x0011A8F0 CCarSlot9Base::Func_11A8F0

FUNCTION: 0x0011a8f0 ?Func_11A8F0@CCarSlot9Base@@
(h12v 6 -> MATCH: +0x1430 and +0x1440 are two float copies, both read from +0x1390, and the +0x13FC byte is cleared in
front of the first one (after it, the second read is a reload: 44). VC moves a float from memory to memory through an
integer register, and the second read of the same field becomes the `mov ecx,eax` copy. History: only the [+0x1440] store differs: the game stores it after the 0x152B byte store via a mov ecx,eax copy, ours next to [+0x1430]; the car-id chain matched once written as one unsigned __int64 compare (two 32-bit words were jump-threaded), and moving the 0x1F4 store after 0x1540 fixed its placement; tried for 0x1440: = 0x1390 re-read, = 0x1430, before/after memset; esc135: writing +0x1440 through a pointer taken after the +0x1430 store puts the store after the 0x152B bytes as in the game (13 -> 6; the same store through the late `basis` pointer, 11); left: the game's `mov ecx,eax` copy before it (a local v, a re-read of 0x1390, a forceinline store helper: all 6); esc323: the 0x40 clear as a byte loop (esc318 lea-first rule; 6), an int loop (153), a 4-byte struct copy for +0x1440 (6), a float copy (38); class: register-copy tie (a pointless `mov ecx,eax`), skip; best score 6; esc566: no-op casts on the value
(void *, (__int64), float pun, char *), a local + unsigned copy, an inline ResetBasisRows(basis, v) store+memset
helper (11), a read through state - 0xB0 (39): all >= 6; the ui64 suffixes dropped so the permuter parses
the body (same code), permuter 600 s mix: 6; esc657 (6 unless noted; the value is a float, so is +0x1390, but
float-typed copies give movss: 19-45): an inline getter, the store inside any memset argument (comma), a
1-iteration loop (39), memcpy 4, a 4-byte struct for both copies (direct 13, through state 6, temp, by-value
getter, by-value setter 13, copy-ctor temp), the store after the memset or after the identity rows (45), through
memset's result (62), through `basis` before the memset (11); f2c (the three fields are floats, see 0x11B5C0's
uses): the store in its natural place after +0x143C is hoisted next to +0x1430 (19: VC groups the stores of
one value); both copies float-typed = one movss value with two stores (24, also with the store inside the
memset argument); float copy then an int re-read of +0x1430 = a real reload `mov eax,[esi+0x1430]`, hoisted
(45); the four +0x1528 bytes as a loop (int index, unsigned char index, counted pointer) become one dword
store and a real barrier: the store stays late but reloads +0x1430 (44). So the game's value is forwarded
(no reload) yet is a second int-class temporary defined late: no source form found)
Attaches the car to its input record: matrices, tuning record, gearbox, per-car steering limits, and
clears every per-run state field.

`bool CCarSlot9Base::Func_11A8F0(CPlayerInput *in)`
esc681: the car base's own slot 6 (virtual: thiscall without a pin)

m43x: AddContactTriangle stands here, in the game's address order (it was above 0x11BBE0). The compiler works through one call depth from the
end of the file to its start, and a function's first register round still uses the register set of the function before it: with this one (EBX is
its frame register) compiled right before UpdatePlayerControls 0x118410, that function lost EBX (238 instead of 114, in the link too).
A contact triangle: three corners and its plane (the normal's y is at +0x34).

## 0x0011AC30 AddContactTriangle

FUNCTION: 0x0011ac30
esc256 (6 -> MATCH): ClipTriangleAabb 0x1B0C00 is declared (out, tri, box): the call sets up tri (EAX) before
out (EDI), i.e. right to left in declaration order (R9). esc252 (ddc's form, 116 -> 6): clipped[15] (the
game's frame), `long flat`, the sum as a CVec4 copy of clipped[0], CVec4 += for the sums, `acc > surface` and
PointsClose(near, far) with PointsClose's parameters swapped (b, a: d = *b - *a). esc120: the EBP frame and
the transform block are the inlined asm TransformPointsInline (core/matrix.h).
Adds one world-mesh triangle to the car's contact sums: skipped in the replay when the surface or any wheel is
surface 0x26, when its corners are all close together, or when the clip against the box leaves less than a triangle.

## 0x0011C490 CPlayerCar::Func_11C490

FUNCTION: 0x0011c490 ?Func_11C490@CPlayerCar@@
esc244 ported ddc's loop (score 1: `this` for the 0x11AEF0 call in EAX, game ECX); esc246: MATCH once the
callee 0x11AEF0 has ddc's body too (its convention follows its body: this=ECX).
Advances the car by `steps` physics steps of dt (the first argument is a float passed as raw bits: the
caller, networkcarphysics.cpp, declares it int). Steps run two at a time while more than one remains.

`int i = steps;`
esc244 (ddc): the counter copied first, the step test on `steps`

esc685 (esc568 wrappers): the crash-start calls of this TU sit in aligned (CVec4-holding) bodies; made from
those bodies they re-homed the EBX `this` of CSlotCar::Func_10DD20 0x10DD20 (and Func_10DCA0's ESI) on the
stack in the whole-program link.

`#define g_envSlotValue IN_OBJECT(g_world, 0x1269e8, int (*)[])`
0x007353E8 (world/eventdata.h) per racer slot: the finish kind (2, 3: crash finishes; dword: w22c)

Engine/gearbox step of the block at car+0x1448 (0x00121560, MVP draft below: ESI = block, EDI = boost flag,
three stack dwords, ret 0xC, result in ST0). Called by the crash step here and by Func_11ECF0 (drive force).
Not decompiled (trap; reached only while the car is crashed, +0x210).
0x123000 is CVehicle::CrashStep (vehiclesim.h; h1c).
esc661/esc663/esc665: Func_11BE50 and traffic/trafficwreck's PoolCarUpdate have aligned frames and call 0x123000 directly, as
the game does. That context has to reach DetachPart 0x125A50 (its `car` stays on the stack) but must stop before
CarMgrFind 0x111340 -> BindMgrObj 0x1069C0 (game: part=EAX, car=ECX). So the cut is at the two CarMgrFind calls
below 0x123000 (CrashFindWheel here, DetachFindPart in carbody.cpp), not at 0x123000's callers: esc661's
CrashPartsCall wrapper around this call is gone (with both callers wrapped DetachPart took car in EBX).

## 0x00123790 CVehicle::CastWheelRay

FUNCTION: 0x00123790 ?CastWheelRay@CVehicle@@
h1c 92 -> MATCH: the three triangle corners are written as car->list->tris[i].row[k] in the call's arguments. A named
`tri` pointer let c2 share the loop's +0x200 load and the i * 0x40 offset across the Dot (EAX / EDX stayed live, `ok`
spilled, this / id in the wrong registers); with the argument form it reloads the list, keeps the offset in memory
and every home follows (this ESI, id EDI, ok CL). 0x1239C0 171 -> 148 with the `this` home.
Earlier notes (superseded): (regalloc: frame, ret 0x10, block layout, the Dot/Length
sequences and the call match; the game homes this/id/i in ESI/EDI/EBX (ours EBX/ESI/EDI), keeps the 0x40 tri offset
in memory only (ours caches it in EDX, so `ok` spills), and loads the id as xor edx,edx/mov dl/and edx,0xff (ours
movzx; same unsolved idiom as 0x11FFA0); tried: __stdcall free function (same body), skip flag, locals at the top,
count re-read in the loop test, tri pointer/CMatrix local, short/ushort/uchar id forms; esc409: score 164 and `this` now arrives on the STACK in ours (ret 0x14; game ESI, ret 0x10): not the driver (HarnessEntry62 removed: no score changes) and not Func_1239C0's CONV_STACK_THIS (removed: no change), so the body decides; the game keeps `ok` in CL, i*0x40 in [esp+0xc], and re-reads [esi+0x200] for the tri pointer where ours reuses cl; esc456: ROOT CAUSE of the stack `this`: ours homed
`this` in EBX, and a callee-saved param homed in EBX is never passed in a register when the caller is an aligned
(CVec4-local) function (Func_1239C0); in a call-free-context mini case (build/agent_esc456/mini*.cpp) the same body
takes `this` in EBX directly. Dropping the `cl` local (every access re-reads car+0x200, as the game's loop does) moves
`this` to EDI and i to EBX (game's EBX): register `this`, ret 0x10, 164 -> 113, 0x1239C0 594 -> 588. Left: this EDI/id
ESI (game ESI/EDI), `ok` spilled (game CL), and the tri's car+0x200 re-read that the game does after the Dot (ours
CSEs it with the loop's load; t/u/v at function scope and an out-of-line Dot did not give the reload; the out-of-line
Dot did produce the game's `xor edx,edx; mov dl; and edx,0xff; mov edi,edx` id load, so that idiom is regalloc-driven))
this=ESI, four stack arguments, ret 0x10 (caller 0x123CEF, CVehicle::Func_1239C0).
Casts top -> bottom through the car's contact triangles (+0x200); keeps the nearest hit (index, distance along the
segment in metres). While the car is driven (+0x215 in 1..3) only road surfaces (ids 0..20, 0x26) count; a crashed
car ignores triangles facing away from its up row. Surface 0x26 sets the part state's +0x324 to 0.2.

each corner is reached through +0x200 again (no local pointer to the triangle: see h1c above)

## 0x001239C0 CVehicle::Func_1239C0

FUNCTION: 0x001239c0 ?Func_1239C0@CVehicle@@
h1c 171 -> MATCH: CastWheelRay 0x123790 (this=ESI) 148; no `tri` / `cl` / `p` pointer locals: every access goes through
this->list->tris[i] or this->parts again (148 -> 76), the shadow normal is a memberwise operator= of a 3-float vector
(the game's fold of .x plus `lea` for .y/.z; a plain struct copy forms the address first: 76 -> 6), radius / rest height read
through one wheel record pointer (6 -> 0: as car + 0x870 / 0x894 accesses the sum loads +0x894 first in either order).
Earlier notes (superseded): (w57b 218 -> 171:the surface id is a type/flags union (`union { unsigned short w; struct { unsigned short type : 8, flags : 8; }; } sid`, `b = sid.type`, final test `(char)sid.w == 0x26`): the game's word store into a stack slot, dword read and `cmp byte [slot],0x26` (218 -> 173 -> 171, same view as 0x11AEF0's surf); the up-row select as if/else with a store in each arm (the ternary picked a pointer and loaded once), the ids re-read from a fresh [this+0x200] (218 -> 200 with these two); left: the spill slot ranking (game [ebp-0xc]=ecx wheel loop counter / [-8]=... ours numbered another way), CastWheelRay homes, the segment loop's list/offset registers. Earlier w49ac 219 -> 218: the hit's normal copy `*(CRow3 *)(p + 0x490) = *(const CRow3 *)&tri[3]` (a 12-byte struct copy: the game's `mov esi,[edx]; mov [eax],esi` x3 through two pointers, not three float stores); the game also RE-READS the list in the hit arm (`mov edx,[ecx+0x200]; mov eax,[edx+4]; lea edx,[eax+i*0x40+0x30]`): writing that (`CarAt<CContactList *>(this, 0x200)->tris[i].row[3]`) makes the arm identical bar ECX/EAX but scores 226 (380 insns vs 394), so it is not kept; tried w49ac, no gain: CastWheelRay `ok` as int (91 vs 92: dword slot, i*0x40 slot moves) or as if(driven) ok = ... (145), top.y = B + A (same), the loop test through a fresh [this+0x200] read without the tail `cl =` (244). Root of the `ok` spill in CastWheelRay (0x123790): the game keeps `ok` in CL because its Dot block takes EDX/EAX scratch (rule 6 scratch rotation), ours takes ECX; `this` ends in EDI because ours CSEs the [+0x200] list read across the Dot (one this-use fewer than id: w16a rule 1), the game re-reads it after the Dot (EAX was clobbered by `mov eax,[eax+4]`); the three frame spill slots [ebp-4/-8/-0xc] are ranked wm > n > ps in the game, ps > wm > n in ours; earlier w22c 588 -> 219: no `n` local (the game re-reads m_numWheels in every loop test and
bound), up0 copied first, MaxF/MinF (the inline-asm header helpers) for hi/lo, no `ps` local (the part-state pointer is re-read
per use), rad/rest read straight from memory in the two Y expressions (no register locals), the state-2 droop as a CVec4
temp (zero + .y) added with Vec4Add, topY/botY [6] (slot order of the game's frame), the ray direction length as
dir.Length() (CVec4's inline sqrt, not Sqrt(Dot)), the id range test with its `b >= 0` halves, `best = 1000` before the segment,
the segment end from m_matrix->row[3].y; left: CastWheelRay 0x123790 takes `this` in EDI in ours (game ESI) so the wheel
pointer is ESI/EDI swapped function-wide, the three spill slots [ebp-4/-8/-0xc] are numbered the other way round, the id is
a word stack local in the game (mov [ebp-8],dx; mov eax,[ebp-8]; cmp byte [ebp-8],0x26); tried: if/else for the up-row select
(shape matches the game but 384 > 369), chained topY[w] = top[w].y = .. (311), dist/idx declaration order (0))
Draft from the disassembly, harness-visible since p563.
Wheel ground contacts: keeps last frame's position/contact (+0x850/+0x860), casts each wheel from the top of its
travel to full droop (CastWheelRay); a hit stores the contact point, normal (the car's up row on steep triangles),
surface id and the compressed height +0x884, a miss hangs the wheel. Then a 30 m drop probe under the car for the
shadow (part state +0x490 normal, +0x49C height).

A car has up to six wheels (+0x820 + w*0xC0 ends at +0xCA0; trucks have 6). The game's frame holds top[6] at
ebp-0x140, bot[6] at ebp-0xE0, topY[6] at ebp-0x78, botY[6] at ebp-0x58 (w22c: [6], not [8], reproduces the game's slot order). With [4] here a crashed six-wheel
truck wrote top[4]/top[5] over the saved EBP and the return address (round 71: ret into a float at race+150).

The sine as the game computes it: P(x2) * (x2 * x) + x (0x124C3F, 0x124DF4). (m43y: `x` by reference in one of the helpers turns a tie of symbol
numbers in SuspensionStep the right way round, the operands of `dt * rate` at 0x124D73; all by value scores 2.)

m43y: the steering angle is read by value from a vector member, so the square multiplies one copy by itself (`mulss xmm0,xmm0` at 0x124C3B), as in
0x1792F0 and 0x117520. A plain float gives `mulss xmm0,xmm1`.

m43x: SpawnDebrisPiece 0x12FA40 (src/physics/partdamage.cpp) as the game expands it in SuspensionStep: the same statements. The constants of the
call fold the piece class test (`c`, 6..10) and the parts for `one` != 2.

case 1 and default are separate labels with the same body: the game keeps the `dec; je` test for 1 (0x1245DE; esc492)

`if (1.52587890625e-05f > D->m_17c)`
esc630: 1/65536 (0x384208 = 0x37800000, read at 0x124787); was 0.01f

i7v: the wheel record (its contact normal at +0x840) is indexed at every use, no walked pointer (372 -> 357)

`int w;`
m12v: one counter for all three wheel loops (one stack slot in the game)

esc490 behaviour fix: the impulse normal is the car's up row (ECX = [esp+0xa4] = m_matrix + 0x10
at 0x1243AD), not the wheel's contact normal.

0x1243DB: a crashed car's hard landing on a front wheel damages the parts (esc490: was left out).

`CVec4 &force = imp[w];`
m43x: named first, the game steps this pointer first (0x124C18)

h18v: indexed from the car at every use, no wheel pointer local (494 -> 465)

`if (w & 1) {`
m43y: each arm sets the whole vector (the right wheels mirrored); VC joins the equal beginnings

`CVec4 *r0 = &wm->row[0];`
i3v: through row pointers the stores keep the source order, as in the game

0x124F53 (esc490: was left out): a state-2 wheel is tilted 20 degrees about z.

## 0x00123FD0 CVehicle::Func_123FD0

m12v 338 -> 332: one counter for the wheel loops and the push product in lp. i7v 372 -> 349: indexed wheel records, `dy` named for both
velocity arms, the up row through a null fold, comp set before y1. (m43x: what both notes listed as left followed from the landing block.)
FUNCTION: 0x00123fd0 ?Func_123FD0@CVehicle@@QAEXM@Z (MATCH m43y: 475 -> 23 with the landing block as SpawnDebrisPiece 0x12FA40 expanded (SpawnDebrisPieceInl, m43x), 0 with SteerSin and the wheel's scale set as a whole in each arm. Older: m2v 345 -> 338: the harness links the real body of 0x12F8E0, which keeps ECX; i3v 407 -> 372: the last loop's matrix written through row pointers, m_17c clamped in place, `ca` in two steps (240 climbed forms; sumN's product in lp's slot is right for the code but moves the slots: 94.5 against 87.6 on the climb's measure; `bool doImp` fixes many slots but the game stores an int). h18v 555 -> 407 (link 528 -> 377): the spin records indexed at each use, the final wheel product copied from its own matrix, 0.25f / 0.75f of the travel written out where they are used again, the impulse's up part as `upr *= d; m -= upr`. Left: sumN's product in lp's slot (0x1241D4; that form alone moves the 0x40 slot, 431), two extra low scalar slots in ours, the N set-up after the loop test. h11v 616 -> 555: the scale matrix t at function scope (its slot is above the wheel loop's), `imp[w] *= ..`, `force -= upr * upr.Dot(force)`, `sumN += nrm * p`, travel * 0.25f written at each use, the part record's id stored after its car; a local for y0 in the airborne arm scores 546, but the game stores y0 at each step. Left: `lea edi,[ebx+0x840]` after the loop's second trip test (N computed from w inside the loop: 598), XMM order of rest / travel / comp; w53c 650 -> 616 (insns 943 of 938, skeleton diff 45, frame 0x2e4 = the game's): BEHAVIOUR FIX: the per-wheel flag bytes are N[0x92] (bump) / N[0x93] (contact) / N[0x94] (impulse) = this + 0x8D2..0x8D4 as the game (the draft wrote N[0x72..0x74] = this + 0x8B2.., 650 -> 619); `lp = nrm * p; sumN = Vec4Add(sumN, lp)` now reproduces the game's product store into lp's slot (619 -> 609; it scored worse in w48b before the flag fix); AddHit stand-in clobbers exactly XMM0/XMM1/EAX/ECX/EDX (xmmclobber.py MORE!: the game keeps `lim` in XMM2 across AddHit, ours spilled it; the region now matches, the score rises 609 -> 616 only because the freed slot shifts the slot numbering of the later rows); tried and reverted: `up` declared before N (620, no change), `depth` / `comp` split into two variables (626); left: xmm numbering (game rest/travel/comp = xmm1/xmm2/xmm3 and entry zero/one = xmm4/xmm5, ours xmm2/xmm3/xmm1 and xmm5/xmm6: comp wins the first XMM register in ours; the airborne arm then CSEs `rest - maxd` in xmm1 where the game recomputes it and stores y0 once at the join), `lea edi,[ebx+0x840]` after the loop's second zero-trip test, scalar slot ranks (game wm-IV slot 9 refs / N 8, ours 5 / 9); w48b 797 -> 650 (insns 943 of 938, frame 0x2e4 = the game's): the six part-damage callees (0x12C670 this=EAX, 0x12E450 this=ESI, 0x128A20 this=EDI, 0x12F8E0 type=EAX this=ECX, 0x12F9B0 dir=EDI hits=ESI, 0x12E4D0 this=EAX; all aligned but 0x12E450) and NormaliseLook 0x40AE0 were opaque cdecl calls in the harness (conv lines UNRES-REGS): stand-ins with the game's conventions in harness/vehicle/playercarphysics.callees.cpp, 797 -> 660; `CVec4 lp` at function scope for both wheel loops (the game's two TransformPoint arguments share one slot: frame 0x2f4 -> 0x2e4, 660 -> 655); `N = this + 0x840` declared after the early return (the prologue now matches, 650); tried and reverted: `lp = nrm * p; sumN = Vec4Add(sumN, lp)` reproduces the game's dead product store `movaps [esp+0x50], xmm1` (insns 942) but scored 663 and reuses a vector for two things; left: the game's `lea edi,[ebx+0x840]` sits after the loop's second zero-trip test (a compiler-made induction pointer; our explicit N is set before it), slot order of dir (game S=0x34) and lp (0x44), xmm numbering of rest/travel/comp (game xmm1/xmm2/xmm3, ours xmm2/xmm3/xmm1) and the zero/constant registers (xmm4/xmm5 vs xmm5/xmm6); older: w12c 1064 -> 801 (938 insns = the game's 938): the wheel loop walks an explicit pointer (`char *N = c + 0x840; ... w++, N += 0xC0`) so the induction pointer is nrm exactly (a compiler-made one picked the most-referenced field's address: y0/y1/pos), y0/y1/pos are macros over N (a named `float &y0` is an address value and became the candidate; 968), `float ycur = y1; y0 = ycur; lp.y = ycur` (float copy through xmm0, not an int mov: 897), the debris `hd` scale as `_mm_mul_ps(hd.v, _mm_load1_ps(&t))` (the header operator* call was out of line there: 882), ClampF for the two [0,1] clamps (822), `sumN` store before `pen++` (820), `wm` loaded before the scale locals (809), `p = lo - comp; comp = lo; y1 = ...` order (801); left: register permutation (game this=EBX, wheel pointer EDI, part object ESI; ours ESI/EBX/EDI: ~700 of the remaining rows are that and the displacements/frame slots that follow), frame 0x2f4 vs 0x2e4, the product temp `[esp+0x50]` the game stores before the sumN add, the loop-entry `jmp` over the alignment pad, the 2nd wheel loop's IV (game pf = c+0x878, ours exact pf with EBX); earlier w4c 1080 -> 1064: y0/y1 addressed from the wheel normal (`(char *)&nrm + 0x40/0x44`) moves the loop pointer from W+0x60 to W+0xB2 (the game's is nrm = W+0x20); all W[] fields through nrm (1078), bool/CONV_EXPOSE doImp (1094/1089: the game keeps doImp in a byte stack slot [esp+0x1b] and this in EBX, ours in a register and ESI) are worse; esc493 1134 -> 1119: operator*=(CVec4) 0x328B0 now has the game's convention (aligned, o pushed, ret 4) because the harness gives it a second caller (playercarphysics.callees.cpp HarnessDebrisScale, SpawnDebrisPiece's site shape), so the debris-scale argument is the game's push per arm; esc492 1143 -> 1134: float literals in the tyre-drag double expression give the game's fadd/fmul dword + fimul, case 1 and default as separate labels give its dec/je chain; open: operator*=(CVec4) 0x328B0 convention DIFF in this harness (game: aligned frame, o on the stack, ret 4; ours: o in EDX, caller-pop), so the debris-scale push stays a select; esc490 2467 -> 1139: rewritten from the disassembly (body = SuspensionStep above); left: frame 0x314 vs 0x2e4 (the game shares slots between the landing block's inverse matrix and the wheel loop's rotation, and returns T * wm into imp's dead slot 0x250), this in ESI where the game has EBX (wheel pointer EDI, part object ESI), `fild; fmulp` where the game has `fimul`, the debris-scale push selected into EAX, the switch compared against the CSE'd 2)
The game's this is on the stack (ret 8) but loaded once into EBX. CONV_STACK_THIS's dead asm pins `this` in memory
for the whole function (every use re-read [ebp+8]: 1439); with the body in a forceinline member the pinned `this`
is read once into a register (1139) and the callers keep their MATCH (without the pin it arrives in EAX and
0x11FC10 / 0x11C490 lose theirs).

## 0x0011AEF0 CVehicle::Func_11AEF0

m14v 144 -> 10, m15v 10 -> 0. m15v: the vector copied in front of the +0x194 store is read as `CarAt<CVec4>(c, 0x170)`, not through the
reference n: both addresses then start from the same base, so the compiler sees they do not overlap and moves the store between the
loads. Needed as well, each tested alone: the volatile store of the flat count (without it 352), equal arms on the extra triangles'
count (75) and on the racer's +0x15CC byte (33), the volatile last read (1); the mass in `fr` read through `this` (through c: 6).
FUNCTION: 0x0011aef0 ?Func_11AEF0@CVehicle@@
Older notes, from before the match (m9v 144, 15 forms: the volatile store with equal arms on `self`'s count / the racer test / `before` 116-156, with the
crash arms 242, with a do-while 364; the count stored through equal arms of its address 150-163. m6v unchanged, 53 builds: a volatile store of `acc.countFlat = 0` gives the
game's single zero and its reloads of the count (116); with the first contact loop as `if (n > 0) do {} while` 100, and `crash` as the
condition of equal arms on the two reads behind the crash test 94 (not kept). Left: the EAX / ECX / EDX turn from that loop on. i5v 168 -> 144: the contact counter declared first and stored as the
counts' zero, the self factor of vel.w loaded first. Left: the game uses ONE zero register (ESI, the counter) for the compare
and the counts, ours EAX and ESI, which rotates EAX/ECX/EDX to the end of the second loop; h18v 168 (link 558 -> 168): the driver's VelocityAt pinned a pointer the real one does not, which hid a crash record declared one scope too deep; ApplyForceCapped takes (point, force); TransformPoint kept a call at the contact point. Before: 189 (w57b: re-examined, no change: the only diff above the first loop is f23a's forwarded zero / ECX-EAX head swap; no struct-aliasing lead as in 0x104E20 since acc escapes through every AddContactTriangle call); f23a: ONE cause for the top of the function: our build forwards the `acc.countFlat = 0` store along the first loop's skip edge (its own `xor eax,eax` zero, kept in EAX to the join after the loop, a load only on the loop-exit path), the game does not (the store takes the shared ESI zero and countFlat is loaded at 0x11B04F and 0x11B0F9); the extra zero is one more scratch temp, which is what pushes the head pointer to ECX and swaps EAX/ECX through both loops. Diagnostic only, not kept: `*(volatile int *)&acc.countFlat = 0` makes every row up to +0x151 equal (156, 722 insns = the game's); left then: n ([self+0x3A50]) EAX / countFlat ECX swapped, the slot groups. No plain form blocks the forwarding: counts stored through a `CContactAccum *` local (all init through it 186, counts only 208), `int count[2]`, long / unsigned / union views (189-214), `__int64` and memset zeroing (189-236), chained or swapped stores (189-190), acc.type = 0 after the counts (186 but `and byte [..],al`), i declared outside or used as the zero (189, 194), `before` read after CONV_EXPOSE (189), self computed after the counts (217); docs/research/batches/f23a.md; w10d 189 (251 -> 189: the extra-triangle surface is a word store through a type/flags union view (247), the -1000 force and the a/b products broadcast named floats from their own stack slots, `_mm_load1_ps(&x)` (220, 189; the game's CVec4 * float t-copies are all stored before either product), the a/b sum in the game's operand order; left: head pointer [edi+0x200] loaded into ECX at the top where the game loads it into EAX after `cmp eax,esi` (the cascade of EAX/ECX swaps through both loops), `xor eax,eax` zero for countFlat where the game shares ESI, the countFlat load hoisted above `test self` (game reloads at the join: 9 bytes, every later jcc operand), slot groups (game rec own slot 0x30, point shares the TransformPoint buffer slot 0x40, imp 0x50, pv shares the VelocityAt buffer 0x70; ours point own 0x30, pv 0x40, rec 0x50, imp 0x70: no declaration/type/reference form moves them), crash bool AL vs CL, vel4.w operand order, the 0x194 store position; tried w10d: stmtsweep (40 moves, 0 gain), self/before/rec/loop forms, do-while, reference-bound point/pv (209), char-array rec, countFlat/countWall init order (190); w7c 251 (253 w4c; the -1000 force through named `mass`/`k` locals: 253 -> 251; left: the game stores both float temps before either multiply, the Dot temp copies (game a: temp 0xc -> local 0x10, b in place) come from MvpAdd's right-to-left argument order evaluating row2*b first, rec shares a slot with the 0x44 object in ours but has its own at the lowest address in the game (S 0x24); the head-pointer load [edi+0x200] is hoisted to ECX at the top, the game loads it after `cmp eax,esi` into EAX and reloads per iteration); w4c 392 -> 253: the first dir.Normalise() is out of line as in the game (per-statement inline_depth(0): 330; it moved this to EAX, so the driver pins the method, this=ECX as at both game callers: 321), pt.y stored through the car (c + 0x164: 313), the surface TYPE byte cleared through a bit-field view (`and byte [esp+0x15c],0`), surf kept in a stack slot (CONV_EXPOSE) and the extra-triangle test written `countFlat > before` (255); left: surf is stored as a dword (game `mov word`), the -1000 force's two float temps (game stores both before either multiply), the a/b Dot temp slots, rec/point/imp/pv slot order (game rec 0x30, point 0x40, imp 0x50, pv 0x70), `w *= k` operand order, crash bool in AL vs CL; tried: stack slot order of rec/imp/pv declarations (347), MvpAdd(row2*b, row0*a) (281) or named products (273), `vel4.w = vel4.w * k`, zero/mode declaration moves, CONV_STACK_ASM(surf) via `mov ax, surf` (312), permuter 480 s: 239 only with an extra copy `c0 = nHi` (not kept); draft from the disassembly, harness-visible since p563; esc183: first VelocityAt .v form 2042 -> 2038, the second (pv) makes it 2046 so it stays a slot read; esc193: driver at the game's inliner thresholds (-inlT57), TransformPoint 0x13CA0 now out of line as in the game: 2038 -> 1798; esc246: ddc's body (one if block, acc.car, MinF, Dot members) 1798 -> 400; best score 400; esc442 (392): the game
clears only the surface TYPE byte (`and byte ptr [esp+0x15c],0`, read back as a word at 0x11BB74): a bit-field view
`struct { unsigned short type : 8, flags : 8; }` with `->type = 0` produces that instruction (393, reverted: it lands
before the game's `mov eax,[edi+0x200]`, which ours hoists to the top as ECX; the game also reuses its zero register
ESI as the loop counter); the self loop's surf the game keeps in a stack word and pushes from it (`mov word ptr
[esp+0xc],0x20`): CONV_EXPOSE(surf) stores it as a dword, 405 with the bit-field)
Body contact: every contact triangle (+0x200 list) and, while the racer is player-driven (racer+0x1920 == 0), the
car's extra triangles (+0x1590, count +0x3A50, surface 0x20) are clipped against the body box by AddContactTriangle
0x11AC30. Flat hits (countFlat) give a side contact: kind 1 at +0x198, point +0x160 (box height 1/3), normal +0x170
= the horizontal wall direction, the push-out (+0x130) by the smallest box overlap, speed loss, the scrape friction
(+0x194, applied through +0x110 or ApplyForceCapped 0x1206D0) and the crash test (0x10DCA0). Only wall hits give
kind 2 with the impulse magnitude in +0x194. Returns the flat count.

esc246 (ddc body): the work inside one `if (!(flags & 5))` block, acc.car = this, the reserved +0x90
vectors zeroed, the flat/wall arms in game order.

`int i = 0;`
i5v: set first and stored as the counts' zero (168 -> 144)

the game stores this word into a stack slot (`mov word [esp+0xc],0x20`) and pushes the dword; the
type/flags view (as CContactAccum::surface) gives the word store (251 -> 247)

both scalars live in their own stack slots and are broadcast from there (the game's two
`lea; movss; shufps` loads come before either multiply: 247 -> 220)

a and b broadcast from their own stack slots (the t copies of CVec4 * float in the game: both are stored
before either product); the sum's operand order is the game's (251 -> 189 with the force above)

The rival's distance record at `at` (+0x1598 or +0x1690 of the racer it points to): unset, or passed by more than `slack`.
One test with its own returns, used four times: the game reads racer->+0x1198 again for each compare (esc427).

## 0x0011ECF0 CCarSlot9Base::Slot9

m12v (23 unchanged, 8 builds): the +0x152A flag stored in equal arms 23-69.
m21s (15 forms with m20s, 2 holds): unsigned / bool flags, the order of the `and` 2; the flags as a struct 4, compare order 12, helpers 72-81.
FUNCTION: 0x0011ecf0 ?Slot9@CCarSlot9Base@@UAEXXZ (MATCH, t4x 2 -> 0, plain C++: +0x13C0 stored in each arm, found with tools/scratchorder.py. Older: m16v 23 -> 2: CGearbox::Step takes (pedal, wheel, boost, autoBox), so
boost is evaluated in front of wheel (16), and `gearbox` is named right in front of the two Step calls (2). Left: `setne dl` for the +0x152A flag, ours AL.
The game takes one more single-use scratch value in front of the setne and none behind it: 43 forms of the flag and of the tests above it, 2-127. m9v unchanged, 63 forms: equal arms on single values 23-131, the box forms 96-191; `setne` stays in AL (game DL). m5v unchanged, 37 forms: the +0x152A flag in other
spellings 23-154, the gear compare through helpers 23-101, gearbox named in each Step arm 30. m2v 39 -> 23: GapShare called in each arm of the
choice of record, which places the gap read and `cc - a` in front of it. Left: `setne dl` (ours al) and the EAX / ECX / EDX turn after it. k1p 46 -> 39: gearbox named at the top; i6v 123 -> 46: the +0x152A flag stored as `a && b` inside the test of a (the second test costs no
code but takes one scratch register, which turns the whole EAX / ECX / EDX rotation back), x in two steps, +0x13C4 read by value. Left: the gap read before
the choice of record (12 forms with by-value helpers, edge / gap / b changed in place: worse), `setne dl` and the pad register at the two Step calls. h15v 246 -> 123: every gap test through InGap, the interpolation's share as its own value, AutoBox as an int, `MaxF(0.1f, brakeTh)`, an int `held`, the steering step inside each arm. The instructions are the game's except the gap read and `cc - a`, which the game does before the choice of record (locals for them move a / b / cc to other registers: 174). The other rows are one rotation of EAX / ECX / EDX from 0x11F18C on (`setne dl`, ours al; writing the +0x152A flag as a `?:` rotates it back but isn't the game's code: 120) and the branch offsets. Older: h12v 292 -> 246: spd read after the flags, nearB's
two arms written whole (no shared tail, no goto), the first gap test through NoGap / PastGap; older: 292 (h9v: the flags are not volatile); older: w60g 392 -> 319 (insns 571 of 573): the function-wide inline_depth(0) is gone: the first Dot (0x13C60 out of line in the game) goes through the depth-0 forwarding wrapper SlotDotOutOfLine, and the brakeTh clamp (`MaxF(brakeTh, 0.1f)`), the two fabs (`Abs`) and the powerslide dot product (`CVec4::Dot`) are the maths.h / vec4.h inlines instead of `__asm` / intrinsics copies; left: the flag bytes sit at [esp+0xd..0xf] in ours vs the game's 0xd/0xe/0xf with another meaning (nearB/nearA/useAlt order), spd is loaded into XMM3 before the gear loads in the game, the rival pointer is kept in a register (`mov ecx,eax`) where the game reloads it; w49e 594 -> 392 (insns 548 -> 569 of 573): (1) the Step call written whole in BOTH wheel arms, `if (9fc > abc) Step(.., 9fc, autoBox) else Step(.., abc, autoBox)` with autoBox computed inside each (the game pushes each wheel value from its own integer register and jumps to a shared `push ecx; movss [esp],xmm0; call` tail: 594 -> 513), plus the harness Step stand-in (harness/vehicle/playercarphysics.p517.cpp) returning in ST0 like the game's `fstp [+0x1520]` (an unsigned -> float conversion of m_result: -> 507); (2) arms in the game's polarity: steer slew `if (steer > last) {d > rate} else if (d < -rate)` (495), `steer > 0.9f && c1400 > 30/spd` += frameTime else 0, `held = spd > 43 && t > th` (450); (3) `int lockMax` (the game copies the three lock values 0x13F0/0x190 through EAX), the +0x141C store as an if/else with a bit copy arm (the ternary forced XMM; 426); (4) the 0x152A/0x152B launch tests as `if (left < 0.5f) { if (A && !B) {..} else if (A && B && x > 0.8f) {..} }` (the game re-tests A and B in the else-if: 487 -> 469); (5) CListCursor::Next/Prev `extern inline` (esc514: the game re-creates xmm4 with `xorps` after both calls, ours kept it: 426 -> 392). (w60g: the brakeTh clamp, the two Abs and the powerslide Dot are plain header inlines now (`MaxF`, `Abs`, `CVec4::Dot`) because the function-wide inline_depth(0) is gone; only the first Dot sits behind a depth-0 forwarding wrapper); left: flag byte slots and their init order (game stores 0xd/0xe/0xf, ours 0x11/0x12/0x13 plus a different spd/mph load order at entry), `cmp [0x14c0],edx` vs the game's load + test in the gear buttons. Older: this arrives in EDI where the game keeps it in EBX with the constant 1 hoisted into ESI at entry; xmm4/xmm5 (0 and 0.8) swapped; the three flag bytes and the slide dword are stack slots as in the game but nearA/nearB take the other bytes (game nearB=+0xd, nearA=+0xe); tried: volatile flags + int slide, flag declaration orders, fabsf for the Abs asm, hand-expanded second Dot, FAT instead of CarAt under inline_depth(0); esc450 940 -> 810: the two fabsf were calls under inline_depth(0), the game expands maths.h Abs (fld/fabs/fstp through a stack copy): written out; left: the game re-reads [this+0x1198] per use (esc427), ours caches it; esc467 810 -> 786: racer->+0x1198 re-read
per use (RIVAL), nearB's two arms tested on useAlt first as the game does. Left: xmm4/xmm5 swapped, the flag byte
slots;
w18a 770 -> 594 (this is in EBX now): the shift stores written in both arms (no thr/brk locals; the game lays the
shared tail out after the forward arm), mph read before spd (two [0xBC] loads, same value: no store in between),
`nearB = false; if (!(..)) nearB = true`, nearA as a three-way if/else (the false store duplicated, 461 vs 451 with a
`goto` past the tail), the gearbox box/powerslide arms as `if (bit) {..} else store 0`, the gear compare through the
CGearbox members (m_80 == m_count), the 0x152A if/else, no prev/rate locals in the steer slew. Forms measured and
removed as unreadable: `goto shifted` into the `else if` arm (451; both arms writing the stores: 451, no cost),
the `goto nearADone` form (451 -> 461 structured), inline `__asm maxss` MaxF (461 at that point; plain
`if (x < 0.1f)` 533; a MaxF() call was 74 worse than `if` earlier), the Step call written in both wheel arms with
the arguments pushed from memory (533 -> 461 with the asm MaxF; one call with a local `wheel` 594, `wheel` and
`autoBox` set in each arm 571). Tried, no change: a struct or array for the three flags (registerised:
705), `volatile` on every FAT read (889: 572 insns vs the game's 573, but the loads are then never shared),
CVehicle* typed re-read of racer->+0x1198.
Left: the game never shares a field load across a branch (the rival pointer [racer+0x1198], [1424], [1388] are
reloaded per use) where ours keeps them in registers; the c[0x152A]/c[0x152B] re-tests of the else-if arm are
kept by the game and folded by ours; stores of 0x14C8 vs the +0xB0 zeroing order)
(this=ECX; callers 0x104E1B, 0x10F762, 0x117FC5, 0x1183FF): after the pad update, the
steering lock against speed and the rival gap (+0x137C/+0x1384/+0x13C0), the gear direction (+0x14C8: -1 reverse,
0 neutral, 1.. forward) and manual shifts, the start-line launch (+0x1446), steer slew (+0x1408 toward the last
+0x1424 at rate +0x1388), the wheel angle +0x1164, the drive force +0x1520 from the engine, and the powerslide
entry (+0x1524) and blend (+0x1440).
The first dot product (0x13C60) is the out-of-line CVec4::Dot: only this forwarding wrapper sits under
inline_depth(0); the second (powerslide blend) is the same helper expanded in place.
esc680: the car family base's own slot 9 (playercar.h CCarSlot9Base): virtual, so thiscall in the whole program.

MATCH_VOLATILE: the game keeps this in a stack slot; a plain int scores 363 (h9v). The three flags are plain:
319 -> 292.

`float share;`
the call in each arm: VC joins the common start and end (m2v 39 -> 23)

`FAT(float, c, 0x13C0) = FAT(float, c, 0x13F0);`
t4x: stored in each arm (VC joins the stores): each load is then a scratch value

`CGearbox *gearbox = (CGearbox *)(c + 0x1448);`
m16v: named here, not at the top (16 -> 2 with Step's new parameter order)

m61x: the wheel angle read as a member: a load through the car's own pointer sorts in front of the constant (0x11C960, 0x11CEDD) whatever the
symbol numbers are; CarAt's computed address has one of four keys. TODO(merge): CPlayerCar +0x1164.

m61x: a matrix row times a scalar as a plain value, the same helper as render/blursetup's.

m61x: 0x001066A0 (CPlayerCar::VelocityAt; PS2: GetPointVelocity), which the game expands here: m_B0 + m_D0 x (p - position).

## 0x0011C7C0 CPlayerCar_TyreBicycle

FUNCTION: 0x0011c7c0 ?CPlayerCar_TyreBicycle@@YGXPAUCVehicle@@M@Z (MATCH, m61x 71 -> 0: the wheel loop reads the mount's velocity through the
expanded GetPointVelocity, the push and both torques add ScaleRow's values, the push's scalars go through CVec2's constructor; what was left then hung on two
symbol numbers of the four-step loop (0x11CB9F, 0x11C960); how: ltcg-matching.md "m61x". m43y 599 -> 71: the head, the four-step loop and the stack slots.
Older notes describe earlier sources. i9p 687 -> 599.
h11v 959 -> 687: `front` and `force` as CVec2 locals at function scope (the front axle's velocity; the rear tyre's force in the car's frame, summed BEFORE the front part is added: rounding fix), `vel` written member by member, slipMag without an initialiser (734 with one), the `spin < 0` arm first, at / f / the torque sums as separate statements, the parking tail through a scaled copy (`slow`) stored by component; left: XMM allocation and slots of the four-step loop; the game forms (1 / slipMag * g) twice, ours once; older: w48b 1067 -> 959 (insns 585 of 609, skeleton 297 -> 226): the sideways/forward velocity is a CVec2 pair `vel` built by a by-value helper (GroundVelocity: named local copied out through two integer registers) and advanced in place by the sub-steps, `const CVec2 vel0 = vel`, the force `dv = vel - vel0` (CVec2 operator-: its result copy gives the game's `mov ecx,[esp+0x8c]; mov [esp+0x9c],ecx` moves) then `dz = dv.y * k` (1067 -> 987); the four trig values built member by member in the temporary's constructor (`x = Sin(yaw); y = Cos(yaw); z = Sin(steerRad); w = Cos(steerRad)`: each fstp result moves to its member before the next call as the game: 959; the earlier argument-list form stored all four after the calls); the lever arm r as `(GetPosition() - up * arm) - GetPosition()` (two by-value row-3 copies through integer registers, insns 579; alone it scored worse until) the torque as `T += Vec4Cross(r, f)` (SIMD shufps form: 1074 -> 1015); the wheel mount point transformed in place (`p = TransformPoint(*m, p)`: the game's dead copy of the result into p's slot, 1015 -> 999); left: h / w / yaw slots (game h=[esp+0x18], w=[0x84], yaw=[0x58]; ours h at 0x100), the loop's xmm allocation, the first loop's scalar order (skeleton blocks at insns 126-330), frame; (older: w36a 1115 -> 1067 (wheel loop: mount row 3 copied as a `.v` (movaps) then lp.y, and the car position copied by value (`const CVec4 pos`) before `p - pos`, as in the game); tried w36a, worse: `ent->GetPosition()` twice in the torque arm (1123, skeleton 304 -> 320); left: calls 1 = 1 (TransformDirection), insns 554 vs 609: the game keeps dz/dx and the trig members in memory (int moves `mov eax,[esp+0x88]; mov [esp+0x98],eax`), frame 0x124; loop allocation differs; w9b 1124 -> 1115: the four trig values are ONE CVec4 built from a temporary, `CVec4 trig = CBicycleTrig(..)`: the game's slots 0x30..0x3c are the temporary's members, 0x60..0x6c the copy (the integer-move copies and the movss reload are the memberwise CVec4 copy); the constructor lists its arguments in reverse because they are evaluated right to left (sin yaw, cos yaw, sin steer, cos steer as the game); left: the game stores each fstp result straight into the temporary's member (`fstp [0xc4]; movss xmm1,[0xc4]; movss [0x30],xmm1`), the frame (0x124 vs ours) and the loop's register allocation)
(score 1129 -> prologue, Dot/TransformDirection call and first lines agree; frame is 0x20 smaller than the game's
0x124; the game keeps sin/cos/steer values in 4-byte stack slots and re-copies them with integer moves
(`mov edx,[esp+0x34]; mov [esp+0x64],edx; movss xmm4,[esp+0x64]`) where ours holds them in XMM registers, so the
whole 4-step loop allocates differently; tried: raw draft translation, Dot/Length/Vec4Cross helpers, int flag,
dot-direct vs copied v, -inlT56 -inlfcsw20 link flag)
0x0011C7C0 (car and dt on the stack, ret 8; called only from Func_11D460): the low-speed bicycle tyre model in the
car's frame, four sub-steps: front slip (clamped 8 degrees) from the wheel angle, rear slip (clamped 3 degrees)
against the rear wheel spin +0xABC driven by +0x1520 * throttle and braked by +0x138C * brake; writes the
force/torque, the rear spins, and the front wheels' free-rolling spins.
TODO(merge): the car's fields at +0x24 +0x9FC +0xAB0 +0xABC +0xB7C +0xC3C +0xCC8 +0x1370 +0x138C +0x13B0..+0x13CC
+0x1480 +0x149C +0x14A8 +0x14C8 +0x1520 are unnamed in CVehicle/CCarFields; CarAt reads them by offset.

`CVec4 p;`
the wheel mount, then its world position; m43y: declared here, it counts for every asm block of the loop (slot 0x20)

m43y: declared here, not in the loop: their numbers then lie below those of the trig values, which come first in the game's products

m43y: the sideways speeds get their first value between s and co (no code): their numbers then lie below those of co, ss and cs, as
the game's products have them (co * rx 0x11CBE0, cs * front.x 0x11CE1A)

`frl = 0.0f - rlat * g / slipMag;`
m43y: two divisions in the source: one 1 / slipMag, but g times it twice (0x11CCF2, 0x11CCF9)

`float grab = frn * CarAt<float>(c, 0xAB0);`
the ground's torque on the wheel; m43y: a product of its own (0x11CDCA)

m43y: the sums first, then the four steps, in the game's order

`CVec2 push(dv.x * k, dv.y * k);`
m61x: through the constructor: both products are values of their own (0x11D02C, y's in XMM2)

m61x: ScaleRow, not operator*: the products are temporaries and get their registers last (0x11D06F, 0x11D165)

m43y: the push at the axle's height, and both divisions by the inertia (0x11D169, 0x11D1C5), as in the game

`char *wr = c + 0x820;`
m61x: a walking pointer (0x11D202: the wheel's address first, then the mount's)

0x005A8054: runtime-initialised normaliser of the slip curve, 1 / (2 sin 0.4 - 0.8 cos 0.4) = 23.8164 (0x41BE87FD,
dumped from the original at the race start; the .data image holds 0). h18v: not const: the game reads .data (0x11E0D4);
its dynamic initialiser 0x2BA3C0 copies the folded value from .rdata 0x3B2338.

m25p: one factor per statement: in one expression VC multiplies by dt first, the game by 0.04 (0x11E245), another rounding

m43y: a yaw torque in the direction of a yaw momentum above the limit is cut to a tenth. A function of its own: written out in
both arms the register of the constant 0 is another one (XMM6 for XMM5, 19 rows).

## 0x0011D460 Func_11D460

m43y 592 -> 0. What the game does (i3v, l3v, m43y): the airborne point is flipped and transformed in place; the wheel mount
and its world point are one vector `p` at function scope, as are the airborne point and the wheel angle's rotation; the drag
and every force go through `fl`; lat is scaled in place, the force along the wheel is a variable of its own; the yaw target is
the dot itself; T = T0 + (dT + up * target), in that order. Its slots follow the reference counts: sumLat is added to at the
end of each arm, the car's name has 13 bytes. Two forms are only there for the match and are marked: `i < 2 ? pull : pull`
and the yaw limit in both arms of a test of `sl` (the game compares and uses the result for nothing, 0x11EAC4). The operand
orders at 0x11D5C2, 0x11DE91, 0x11E231 and 0x11E3F9 go by the number of an address temporary modulo 4 (ltcg-matching.md
"m43y"): a new named variable anywhere in this function changes them.
FUNCTION: 0x0011D460 Func_11D460 (m43y 592 -> MATCH)
n15x: also in the whole-program link (was 6: the reloads of 0.0f and M.row[1] at 0x11DB7A exchanged). Reload order = symbol order from the top down; the globals and
constants a function names share one chunk of 32 numbers. With 17 or more kMvp.. names in it 0.0f gets a number behind the locals', as in the game (ltcg-matching.md "n15x").
Older notes, all superseded: m25p 602 -> 592, the wheel spin's rounding (MvpWheel::Step); the slip sum first and then `g = (-1 / m2) * sum`, one variable for lon and slon, the zero tests: 600-622. m15s unchanged, 10 builds: M as an assigned or row by row copy 691-695, rot / fwd / sdr at
function scope 604; the slot of the wheel's fwd (game 0x110) is also the first arm's product, 0x11D944, ours has two slots. i9p unchanged: ~510 of the 674 are stack-slot rows. The callees
agree with the game's (no clobber difference; 678 in the link). The game's frame is 0x2F4 (ours 0x2E4) with six more vectors
before the matrix copy (0x160, ours 0x100). ~1,300 annealed forms: 658 at best but with a 0x2D4 frame (not kept); the load clamp as
MinF gives 0x2F4 but 723. In the slip curve the game takes -1 / m2 first, then multiplies the sum in (0x11E0F0). h18v 1128 (the old 1100 with the real VelocityAt) -> 1040: `a` computed before the clamp of s, then scaled; the signed push as its own local; +0x1440 read at each use; strcmp for the two car names; the normaliser not const. h11v 1289 -> 1100, frame the game's: the wheel's contact offset is built in pt itself (zeroed, scaled up row, then += p), pt and fl at function scope, TorqueAt's result a local of each arm (the game has two slots for it), sumLat declared before M; in the game the wheel mount and its world position are one vector too ([esp+0x40]: `p = TransformPoint(m, p)`), which scores a few more here; left: M / upAxis / sumLat above pt / fl in the game, below in ours, zero in XMM5 vs XMM7, induction pointer c+0x874 vs +0x87C; w48g 1228 -> 1289 BUT frame 0x344 -> 0x304 (game 0x2f4), insns 1285 of 1291: the game shares compiler-visible vector slots between the wheel loop's by-reference arguments: the application point (pA of the first ApplyImpulse, the wheel's `off + p` in both force arms, the tail's `pl`) is ONE slot ([esp+0x60]) and the force (the first impulse, `fl`, the tail's `flo`) ONE slot ([esp+0x90]) and TorqueAt's result `t` one slot, so `pt` / `fl` / `t` are declared once before the loop and reused (three slots saved: 0x344 -> 0x314 with pt and fl, -> 0x304 with t); the stack-slot rows rise (142 -> 192) because every slot above the shared ones moves, the frame is still one slot (0x10) high: ours has three more 4-byte dot temps (n=2: 20 vs 17 in the 0x0A4..0x100 band) and the game's rot (CMatrix Rotation return temp + copy) sits below v/M ([esp+0x110..0x150]) while ours puts it above M ([esp+0x180]); `CMatrix rot = Rotation(..)` (no temp) drops 10 instructions: 1318, reverted; also: the game's sdr/pt and fwd/flo share slots 0x60 / 0x70 (the int-copied fwd/sdr arms), the state-arm `t` lies in the airborne probe table's slots (disjoint scopes: [esp+0x1d0]) while ours keeps it above; older: w41a 1878 -> 1228 (insns 1284 of 1291, skeleton diff 390 -> 191; w41a kept: spd / steer / drive (+0x1520) as `const float &` re-read at every use, mph after the two entry dots, v as a `.v` copy, the dir arms written out twice (state 2 / state 1) with +0x13DC read in place, sq as if/else with `sq *= steer; sq *= steer`, the rolling drag as `if (drag off) rollF = 0 else rollF = v * k; F += rollF` (the game adds a zero vector; inverted condition `X > spd` gives its jbe), the probe table's z stores of entries 0/1 before zr, the probe loop's TransformPoint in two arms (`flipped.v = entry.p.v; flipped.z *= -1` / the entry address: the compiler tail-merges them into the game's ONE call, calls 14 = 14 in order) with `p = ..` and `pv = ..` copy forms in both loops, the powerslide yaw target as the game's decision tree (`-0.05f > steer` first, state 1 `steer > 0.05f` first, the compares as `a > b`) with MvpSlideTarget{,AbsFirst}: abs-before-steer only in the state-2 left arm, one statement per product elsewhere, `off` set in two arms (`if (i < 2) {if (c8d3 || c993) ..} else if (own) ..`, no bool `on`), `m2 = Sqrt(..); if (wv == 0) wv = 1e-6f; if (m2 == 0) m2 = 1e-7f`, `0.5f > s` clamp, the tail's `across = Vec4Cross(row1, dir)` before `back`; tried and reverted: a TU-local helper returning the probe point (RVO, 1673 -> 1711); left: frame 0x344 vs 0x2f4 (zero register xmm7 vs the game's xmm5, M at esp+0x130 vs 0x160), the game's dead `comiss sl, 0` before the yaw-limit tests, slot numbers of the dot temps, scheduling) (older: NONMATCHING w36a 2565 -> 1878 (insns 1264 -> 1249 of 1291, skeleton diff 536 -> 390), BEHAVIOUR FIX: the tail's nose-up test reads matrix row 2's y (+0x24) not row 1's, and its first gravity term is the vector F -= g_gravity4 * mass; kept: probe loop = TransformDirection(*m, d) (inline asm expansion) + the entry's address passed to TransformPoint (flipped copy only in the reverse arm) + `T += Vec4Cross(r, f)`; the probe table written by four forceinline MvpInitProbe calls (unrolled xyz-only stores; a for loop stays rolled), air drag as an (0,-drag,0) vector addps, maths.h Abs (x87 fabs through a slot) for rr and the slide target (`MvpSlideTarget`, expanded at all four sites, no hoisted slideK), steer re-read at every use (const reference), wheel loop: lp = mount row 3 as a `.v` copy then lp.y, radius read at its uses, T0 `.v` copy, latF = sdr * fLat inside the state arm and `fl = sdr*gd + latF*rest`, off zeroed BEFORE the `on` test in both arms, `own` byte tested in place, row 3 copied by value (`ent->GetPosition()`: pA and pl, 1996 -> 1878 with the pA arm); no gain: `TransformPoint` still EXPANDED in the probe loop (game: call 0x13CA0 at both loops, -inlT 30..200 and a two-call-site form do not change it; the game's two arms share one call instruction, two result slots), probe-loop `GetPosition` copy for pos, ent->GetPosition() in TyreBicycle's torque arm (1115 -> 1123); left: frame 0x304 vs 0x2f4, steer/mph/side scheduling at entry, stack-slot rows, the state-arm `pA` int copy, register homes; esc193: TransformPoint out of line at the game's inliner thresholds (driver -inlT57): 2738 -> 2576; older note: frame 0x344 vs 0x2f4 and every vector expression differs after the prologue: the game computes the whole body with CVec4 SIMD ops (mulps/addps, Dot expansion), keeps the car's +0xB0 velocity by reference and spills side/mph; the draft keeps scalar per-lane forms in the probe/wheel loops and has no out-of-line Dot (0x13C60 at 0x11E1E9, HEVYCAR block) / CMatrix operator* / Rotation shapes; score 2973 -> 2763; tried: SIMD MvpScale/MvpAddTo, Dot-expansion MvpDot3 macro, hoisted reverse flag, v by reference, xyz-only sumLat/upAxis))
Draft of 0x0011D460 (car and dt on the stack, ret 8; the body runs on past its `ret 8` at 0x11DB52 into the
chunk 0x11DB55..0x11ECEF). Air: rolling drag, then (all wheels off the ground) four damping probes and the
air-time bookkeeping; slow (below +0x13AC mph, or in reverse): the bicycle model 0x11C7C0; otherwise the
per-wheel slip model (front wheels in the steered frame), the powerslide yaw control, and a final gravity
re-aim along the car's up row.
The game's xyz dots are the CVec4::Dot expansion (mulps, shufps/addss chain, result stored through a slot).

n15x: the constants of the wheel model. That they have names is part of the match in the whole-program link (see the note above); the names
themselves are ours. (q37x) They are the function's, not the file's: the game's file has none of them among its constants.

`float pull = 0.0f;`
m43y: the slip formula's sum and its scale, first used here: VC numbers them

`CMatrix rot;`
m43y: the wheel angle's rotation, at function scope too (its slot stands before M's)

`const MvpProbe *pr = &probes[i];`
m43y: named: the operand orders of the wheel loop go by symbol number

m43y: indexed from the car, as the numbers of the address temporaries ask (0x11D5C2, 0x11DE91, 0x11E3F9)

`CarAt<CVec4>(c, 0x14E0).v = M.row[0].v;`
m43y: the first row before the matrix's address is formed (0x11DD04)

m43y: both walked as pointers, set up before the counter as in the game (0x11DDBD)

`g *= i < 2 ? pull : pull;`
m43y, for the match: read twice, the sum stays a value of its own and -1 / m2 keeps the product (0x11E0FC)

`lat *= g;`
m43y: before slon, as in the game (0x11E100)

`float lonF = slon * g;`
m43y: a variable of its own gives the order of the two reloads at 0x11E215

`char name[13];`
m43y: 12 characters and the end, as the slot order asks

`const float &grip = CarAt<float>(c, 0x142C);`
m43y: two references, so that `push` stands in front (0x11E3F9, 0x11E40C)

`MvpAddTo(sumLat, fl);`
m43y: summed in each arm (VC joins the ends; the slot order counts both)

`pt = MvpScale(M.row[1], CarAt<float>(c, 0x136C));`
m43y: the height first, then the position (fl in XMM1, 0x11E570)

m43y: the game compares sl with 0 here (0x11EAC4) and uses the result for nothing: the two arms are equal, VC joins them.

Func_10DCA0 0x10DCA0's body (crashdirector.cpp), which the game expands in 0x11BE50: starts the car's crash for `slot`,
or for the racer's own slot in a replay and in the shared-crash modes. (esc685: it also keeps the 0x10DD20 call out
of the aligned caller's own body, which would re-home that function's EBX `this` in the whole-program link.)

## 0x0011BE50 CCarSlot9Base::Func_11BE50

FUNCTION: 0x0011be50 ?Func_11BE50@CCarSlot9Base@@
h1c 64 -> MATCH: the slot choice before the 0x10DD20 call is Func_10DCA0 0x10DCA0 expanded inline (push order; 34 -> 28);
0x123000 is a member (no `xor edx,edx`; 28 -> 18); the half-step test is an inline helper that sets `half` through a
reference and returns it (18 -> 0: the second arm's `jmp` over the re-test); +0x1530 written as `x = x + dt` (the
game's late addss), the lit flag set in both arms, the +0x1920 state re-read through the racer (64 -> 34).
History: (esc448 494 -> 247; MVP draft (p564: harness-visible) from the pseudo-C/disassembly)
esc448: driver pins 0x11BE50 and 0x123000 (both plain thiscall/fastcall in the game: 463), stand-in for 0x10DD20
(harness/vehicle/playercarphysics.p10dd20.cpp; ours still pushes `this`, game EBX), model/racer pointers re-read per
statement (365), the crash record + slot re-read tail (BEHAVIOUR FIX, 328), `float &dt` on the argument slot
(266), the 0.6 s test as `> 0.6f` first and `half` as false/if-true (248), the lit test as one ternary condition (247).
w22c 233 -> 66: g_finishKind read as a dword array (the game's `mov eax,[edx*4+0x7353E8]`; BEHAVIOUR FIX: the byte read saw
only the low byte), the finish tail's mode tests in the game's order (session, mode, V36/V37 tests, then the +0x215 == 3
exit), the slot choice as `if (!(mode->V40() || (session && mode is one of three))) slot = idx; else slot = re-read`
with V40 called on a fresh g_session->mode read (the inverted if gives the game's else-first layout, 187 -> 175), `steps`
set in both arms of if (half) and copied to the loop counter (`left`: the game moves esi -> edi, 167 -> 78), the 0x179C
state read inside the || chain (91), the finish kind read once into a local (66).
Left: `half` store merge (ours jumps from the rs == 0 arm over the rs == 2 test), the lit test's polarity (game `jbe skip; jmp`,
ours `ja`), the push order of g_64ACE8 vs the record lea at the 0x10DD20 call, the 0x1530 += dt placement, the extra `xor edx,edx`
before the 0x123000 call (its second register argument; the game passes none), `sete` forms of `half = rs == 0` (worse: 167).
The player car's physics step (dt as float bits): crashed cars run the crash step 0x121560/0x123000; otherwise
contacts (0x11BC60), input (slot 9), the light/brake flags of the model, then one step (two half steps in the
normal race state, restoring the wheel positions) of drive, body contact, wheel contacts, suspension and
integration; wheel parts, the model, the definition copy, then the finish checks of the crash modes.

`void CCarSlot9Base::Func_11BE50(int arg)`
esc680: the car base's own slot 0 (virtual: thiscall without a pin)

`float &dt = *(float *)&arg;`
esc448: the game reads and halves/doubles dt in its argument slot [ebp+8]

`((CGearbox *)((char *)this + 0x1448))->Step(0.0f, 0.0f, 0, 0);`
m16v: parameter order

esc448: the model pointer (+0xCC0) and the racer (+0x13F4) are re-read per statement: the game reloads both
after every byte store through the model (char stores alias this) and keeps each `or` (no folding into
the zero store).

esc448 BEHAVIOUR FIX: the game passes a crash record (kind 1, surface 0x26) as zeroA (lea eax,[esp+0x14]
at 0x11C3F0), not 0, and takes the slot index re-read after V40 / the mode test (0x11C3B0-0x11C3EF).

## 0x00122D00 CarGatherContacts

FUNCTION: 0x00122d00 CarGatherContacts
h1c 96 -> MATCH: the surface byte is written by the surface id's setter `word &= 0xFF00; word |= type` (CSurfaceId,
collidingbody.h): after constant folding only `lea eax,[eax+edx*2]; mov byte ptr [eax],0x26` is left, the address kept in a
register by the (deleted) second access. All four copies are struct assignments; loop 2 steps `src` after the tail,
loop 1 before it (`add ecx,0x40` last / first in the game).
Earlier notes (superseded where they differ): (w57b 187 -> 96: the game's four copies are NOT one form: loop 1 (4 triangles) and the two extra lists are 64-byte STRUCT assignments (`((CContactTri *)h->m_4)[n] = src` with the list index `n` read once for the 0x60 test: loop 1 gives `add eax,[edx+4]` + the walk pointer's early `add ecx,0x40`, the lists give `[eax+ebx]` first), loop 2 (6 triangles) stays RumbleCopy64 (`mov ebx,[edx+4]`; [eax+ebx]); left: the four surface byte stores are `lea eax,[eax+edx*2]; mov byte [eax]` in the game (a typed CRumbleSurf element or a named element pointer folds the same: tried), loop 1 / loop 2 head pad (jmp over a pad in the game's loop 1, ours in loop 2), loop 2's count increment in EBX (ours EDX), the last loop's `[eax+edi+0x4b2]` operand order. Earlier esc463 867 -> 187: every statement re-reads the head at +0x200 (RUMBLE_HEAD/RUMBLE_TAIL), the fixed 4/6-triangle loops as `int i = N; do { .. } while (--i);` walking a src pointer (a counted for loop was unrolled: 4x, 6 by 3), the walk pointer biased +0x20 as the game's (c + 0x11F0, rows from src - 0x20), `count > 0` guards before the extra-list for loops; left: ours pushes EBP and keeps h->m_4 in EBP in loop 1 (the game adds [edx+4] straight into the destination there and uses EBX only in loop 2), the surface byte store is `lea eax,[eax+edx*2]; mov byte [eax]` in the game (ours folds it), loop-head pad/jmp (follows code size); car=ECX)
The contact gather of a crashed car (slot 4 of the car vtable, while +0x210 and not (+0x1353 & 5)): collects the
world triangles into the rumble list, adds the car's own front (+0x1350: 4) / full (+0x1351: 6) triangles at
+0x11D0 (surface 0x26) and, while +0x215 == 1, the extra lists +0x1590 (+0x3A50) and +0x2010 (+0x3A58) up to 0x60
(surface 0x21); then the contact pass 0x109EA0, the broken parts (state 2) 0x126D40, the wheels 0x1239C0 and
(+0x212) the part target 0x10ED30.

esc463: every statement re-reads the list head at +0x200 (the game reloads it after each store); the entry
is a surface id word, cleared and then given its type.

esc665: the CarMgrFind call in an inline candidate (see the note at the declaration of 0x123000 above).

## 0x00123000 CVehicle::CrashStep

0x123000 history (r1 5 -> MATCH: the part loop and the wheel loop are `i = 0; if (count > 0) { int off = K; do { ..
i++; off += 4; } while (i < count); }`: a SOURCE byte offset declared inside the zero-trip guard gives `[eax+ebx]`
(pointer, offset), `[ebx+ecx]` at the single-use load, and `mov ebx,K` after the `jle`; `off += 4` before `i++` or
`++i` in the condition: 12; a guarded `for` with off in its init: 94; docs/research/batches/r1.md. Earlier: f32a 5 -> 5: 37 more forms of the `[eax+ebx]` rows, none moves them (pointer name / type, struct and 2-D array views, element pointers, sum order, inline offset helper, in-loop `int off` even when read after the loop); a SOURCE induction variable gives the game's order at all three kinds of site (`[eax+ebx]`, `[eax+ebx+0x30]`, `[ebx+ecx]`) but its `mov ebx,0xf90` stays before the zero-trip test wherever it is declared (9); 0x12C860's wear loop has the same rows; docs/research/batches/f32a.md. f31a 16 -> 5 (insns 446 of 446):the drag force is a named CVec4 assigned with operator= (`dragForce = dir * drag; force += dragForce`): spd gets the game's xmm1 and the vector xmm2 (an unnamed temporary or a `CVec4 x = ..` initialiser gives the reverse), and the `[edx+esi+0x4ac]` row follows (that row flips with the number of locals declared before it); left, 5 rows of one kind: the float reads at pointer + strength-reduced offset are `[eax+ebx]` in the game (pointer first) and `[ebx+eax]` in ours at the three multi-use sites (the single-use site `[ebx+ecx]` matches); 25 source forms did not move them, only a second source induction variable does (`mov ebx,0xf90` then sits before the zero-trip test: not the game's); see docs/research/batches/f31a.md. Earlier (f30a/w44) 87 -> 16: the +0x1354 increment as `x = x + 1` on a signed char and `steps = 2; dt *= 0.5f` order. w43b 839 -> 87 (skeleton diff 248 -> 16): `f += d * k` and the 0.95f / 0.9f damps as CVec4 operators (the game's aligned frame, mulps), CVec4::Dot members + maths.h Abs + LengthSq in the settle tests, the matrix pointer re-read per use, all four counted loops as BARE `for` (the bound is a field of this: one entry test, the bound re-read at the bottom; `if (n > 0) do {} while` hoisted it: 179 -> 87), no `integrate` flag (`if (!+0x20E) Func_123FD0(dt)` after the big if: VC threads the 20E stores), `if (half) {dt *= 0.5f; steps = 2;} else steps = 1;`, g_crashSettleFrames a real global, `!(0.05f >= x)` for the game's `comiss c,x; jae`; left: spd in xmm1 (game) vs xmm2 (ours) at the head (~25 rows of register numbers), `[eax+ebx]` vs `[ebx+eax]` address order in the damage-load loops (3 sites, tried dmg+constant expressions: no change), `+0x1354++` is load/inc cl/store in the game (ours `inc byte [m]`; char/signed char same), steps merged through EAX in the game; earlier: MVP draft from the disassembly; esc485 850 -> 839: CCarView::Func_125CF0 real leaf (this=ESI) and g_trackAudio defined + escaped in harness/vehicle/playercarphysics.callees.cpp, conventions now all SAME; car=ECX, dt on the stack; harness-visible since esc59: it used to cost 0x1202A0 its match, which was a module-size effect on 0x1202A0's own inlining, fixed there with Vec4Add; see that function)
FUNCTION: 0x00123000 ?CrashStep@CVehicle@@QAEXM@Z
h1c: a thiscall member (was __fastcall with a dummy EDX argument, which its callers loaded with an extra
`xor edx,edx` the game does not have: 0x11BE50, 0x120F30).
The wreck step of a crashed car: wheel/part damage states (0x4AC wheels, 0x4B2 parts; detach, CarMgrFind),
quadratic air drag on +0xF0, then one step (two half steps in the 0x4D4FFC/0x4D5070 modes with 0x5A3759 set):
damping of the spin/velocity, the settle test (slow, low spin, resting on wheels or on a face for more than
0x3EBF88 frames: +0x20E set, car alarm), else the rigid-body step 0x123FD0; the integration 0x109560; finally the
broken-part steps 0x126520.

g16 (g9 / g11 link-only form): CVehicle::Func_11AEF0 0x11AEF0 has a plain thiscall entry in the game (this = ECX,
`mov edi,ecx`, both callers 0x11C0B7 / 0x11C571 `mov ecx,edi`). Nothing in the image explains ECX: no dword
equals the address (g12's scan: not address-taken, no vtable), and LTCG's own choice for this body is not ECX
(unpinned harness: this = EAX, w4c; whole-program link: this on the stack, loaded into EBX). So it is the
declared convention kept (R1) by something the linker removed. With this pin and the one for Func_126520 in
traffic/carbody.cpp, CPlayerCar::Func_11C490 0x11C490 MATCHes in the whole-program link (28 -> 0;
0x11BE50 111 -> 60). Whole-program link only: the harness driver pins the method itself (PIN_METHOD).
