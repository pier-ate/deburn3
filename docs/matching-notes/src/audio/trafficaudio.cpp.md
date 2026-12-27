# Matching notes: src/audio/trafficaudio.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The field reset at the top of Init. It holds Init's deleted CVec2 (the game's `and esp,-8` frame): an aligned object
in a forceinline helper realigns the caller, but the calls Init writes itself carry no aligned context, so
CSoundBankList::Load 0x1C9C80 -> 0x1C9660 keeps its EBX parameter in the whole-program link (esc570; esc73/esc500).

## 0x00142990 AmbientLoopStart

FUNCTION: 0x00142990 (NONMATCHING w21b 50 -> 48: `CSound *snd = r->sound` read before the max/min distance stores (the game loads [ebp+0x48] right after the z load); with snd before the z store 59; the twin 0x135C80 (StartIdle, MATCH) has the same kept-default ctor stores but no position copy, so it does not show the store/push interleave; left: the game's `push ebx` sits after the first 6 default stores and the rest (volume/min/max/zero stores, `xor ebx,ebx`) after `mov eax,[ebp]`, ours puts all of them before the pushes, and the z store follows the sound load in the game; instruction set and registers match; the game emits the CSoundParams default stores interleaved with `push ebx`/the stack-arg load (pan/max/min/volume first, then velocity/sound/flags through EBX), ours schedules most of them before the push; tried: local sound, pos pointer before params, CVec3f copy, field-store order, volume before/after flags; esc405: the real cause is esc21's dead stores: the game KEEPS every overwritten ctor default (xyz = FLT_MIN, sound 0 via an EBX zero, looped 0, volume/min/max) because params escapes; with the Play stand-in storing params (g_abEscapeParams = params) this function goes 150 -> 50, but 0x147EA0/0x147F90 (same TU, same Play) lose their MATCH (they need the drop), so it was reverted; a `CSoundParams *p = &params` access path is folded (150); next: find what escapes params only here (both Play calls are 0x1CD8D0); esc419: CONV_EXPOSE(params) (exposed in this function only, Play stand-in unchanged) 150 -> 50 with 0x147EA0/0x147F90 kept; left: the game emits push ebx/push ebp between the pan/max/min stores and the zero stores, ours after all of them (store scheduling vs the pushes))
Starts the two pitched voices of an ambient loop (the same sound at 2x and 2.05x its rate), at the owner's position.

## 0x00142CD0 AmbientLoopStartSkid

FUNCTION: 0x00142cd0 (NONMATCHING instruction set, sound pick and call match; esc163: CONV_ALIGN_NEED() (callsiteaudit alignfix `callee`) 201 -> 191, the frame total now agrees (game sub 0x48 + 4 pushes, ours sub 0x4c + 3 pushes). Left: the game keeps the CSoundParams ctor's dead stores (x/y/z = FLT_MIN, volume = -1, looped = 0, all later overwritten) with a zero in EBX (4th push) for the byte/dword zero stores, and pushes EBX/EBP between those stores and ESI/EDI after the CRandom division; ours drops the dead stores (no EBX); suspect: params' address escapes earlier in the original (an out-of-line/visible use before the position loads) so its DSE is blocked; tried: store order x4 variants, CVec3f copy, m_24/m_2c before the params, params address taken early via CSoundParams* (191, kept), pos stores after the random step (238), owner kind load before the random step (217); best score 191; esc417: the dead stores come back when params is address-exposed in THIS function only (an escaping Play stand-in gives 129 but costs 0x147EA0/0x147F90): `if (0) { __asm lea eax, params }` + the sound/frequency tail written per arm = 75 (not kept: the TU had no __asm, needs a conv.h CONV_EXPOSE macro, merge item); CONV_STACK_ASM(params.m_20) + per-arm tail kept = 161; mov-form on m_x also 161; esc419: landed as CONV_EXPOSE(params) (core/conv.h), 161 -> 75)
Starts one skid voice of an ambient loop at the owner's position: picks a small or large skid
sound by the owner's kind and a random length of 30..59 frames (loop on the stack, ret 4).

`CONV_EXPOSE(params);`
esc417/esc419: params address-exposed here only (the game keeps the ctor's dead stores)

f10c: an `owner` local read before params pulls the pushes and the loop load ahead of the ctor stores
as in the game, but the zero register then comes last (85; kept at 75).

## 0x00145F00 CAmbientSlots::Reset

j1a: the slot is the first parameter (a slot member in all but name): it is worked out last, so the free-slot index stays
alive across the driver address in EAX and takes EDX, as in the game (0x145F60 32 -> 2).

## 0x00145F60 CAudioGame1A90::Func_145F60

FUNCTION: 0x00145f60 ?Func_145F60@CAudioGame1A90@@QAEXXZ
(history: m11s 2 -> MATCH: the car loop's counter gets its first 0 at the top of the racer loop, before `count`, so the compiler numbers
it first and reloads count before the counter after the call; before that j1a 32 -> 2, AssignAmbientSlot's parameter order. Older: i3a unchanged, 176 generated forms; h12a unchanged, 69 forms (FindFree helper as for / do-while, one index variable for both searches): 32; h9a 34 -> 32: no `raw` pointer local, the count
loop casts r->slots in place (every other one-step edit is neutral or worse); h2h: 34 holds over 42 forms (build/agent_h2h/fs.py); h1h 40 -> 34: the racer's fade level through one `level` pointer (the lea ebp / mov edi order at the loop head). Neutral h1h: driver / slot locals before AssignAmbientSlot, continue instead of nested ifs, `r->slots + freeIdx`; the id list in a named pointer 147; f10c 65 -> 40: FindAmbientSlot takes `r->slots` (CAmbientSlot *) and casts per element, so the walk pointer is one `lea ebp,[this+0x21c]` (53); `found` exposed by a byte read, CONV_EXPOSE_BYTE, sits at [esp+0x13] (46; `volatile` puts it there too); `found` declared before `r->m_e0 = 0` gets the immediate 0 store (40). Left: the free-slot search's index/pointer in EAX/EDX where the game has EDX/EAX (one index variable for both searches: same code; a FindFree helper with a pointer walk: 254), two scheduling swaps (lea ebp / mov edi at the racer loop head, the j reload after AssignAmbientSlot). esc675: 142 -> 65 by the harness alone: the FindBankSound 0x1C99D0 stand-in carried an ALIGN_NEED the game's function does not have, which made AssignAmbientSlot NEED (its 0x1c frame) and this function pad to 0x20 and push EBX/EBP at entry; the frame, the late pushes and the early-out now agree. Left: `found` at [esp+0x13] set with an immediate 0 (ours [esp+0x10] from AL), the id search's slot pointer as `lea ebp,[this+0x21c]` (ours add edx,0xf0 first), index/pointer in EDX/EAX in the free-slot search (ours EAX/EDX). Tried esc675: `(const SAmbientSlotRaw *)r->slots` at the FindAmbientSlot calls 251, no CONV_EXPOSE 160, raw after found 251. Older notes, partly against the old harness: structure, loops, callees and the dead `found |= active` stack byte follow the game; the game keeps `this` in EDX (loaded from the stack arg, reloaded after the calls) with the racer slot index in EBX, rec pointer EDI, count ESI, d8 pointer EBP, ours homes `this` in EBX and the slot index in EAX/stack so every later instruction shifts; tried: shared `found` variable, FindSlot as forceinline helper; not tried: volatile this, pointer-walk forms for r->m_d8; esc437 318 -> 291: CONV_EXPOSE(found) (the dead `found |= active` byte at [esp+0x13] is back, 309), active read as a bool (no setne, 304), `break` after `found = true` in the retire scan (291); tried esc437: CONV_EXPOSE(this) 371; left: the game's `this` is EDX reloaded from the arg slot after each call with EBX/EBP pushed only after the m_d0 early-out, ours homes this in EDI and pushes all four at entry; esc558 291 -> 142: the retire scan reads carId/racer and calls Retire through ONE `slot = &r->slots[s]` pointer (with `raw[s]` + `r->slots[s]` VC strength-reduced two pointers and spilled one; this is EDX now, every register agrees), `raw` defined after the m_d0 early-out (144 -> 142); left: frame 0x20 vs 0x1c (a dead dword at [esp+0x10], found at 0x14 where the game packs it at byte 0x13), all four pushes at entry where the game pushes EBX/EBP after the early-out and pops them after the retire scan, `found = false` stored from AL; tried esc558: numLocal read into a local at the top of the s loop (no change), FindAmbientSlot on `(const SAmbientSlotRaw *)r->slots` (272), m_c8 count through r->slots (269), CONV_STACK(found) instead of CONV_EXPOSE (142, same), CONV_STACK_THIS removed (142, conv still SAME))
Per-frame update of the ambient traffic sounds (this on the stack, ret 4): fades the per-racer levels
(+0xD8) towards 1 while the racer is active and towards 0 otherwise, gives every near traffic car of
each racer a slot (+0xF0, sixteen), retires the slots whose car is no longer near, counts the slots in
use (+0xD4) and updates the slots and loops (+0x13F0, sixteen).

esc558: one pointer for the reads and the Retire `this` (the game walks EDI only)

`break;`
esc437: the game leaves the k loop at the first hit

## 0x001464D0 CAmbientVoice::Reset

esc214: the closing-speed measurement of AmbientSlotUpdate. Every vector object of 0x146530 lives in this
helper, so the FindSound 0x1C9E50 calls of the caller's own body are not made from a function holding an
aligned object (R11; FindSound keeps id in EBX only then). The region runs at inline_depth(2): the helper is
inlined at depth 1 and the header CVec4 operators, Abs, ClampF and CRandom::Int at depth 2, as the game
expands them; Dot goes through AmbDot so that it sits at depth 3 and stays a call (0x13C60), as in the game.

The volume by distance; the whoosh multiplies it by the kind's own level (m15s, 0x146953).

## 0x00146530 AmbientSlotUpdate

FUNCTION: 0x00146530 ?AmbientSlotUpdate@@YGXPAXMPBUCVec4@@100H@Z (MATCH m20s 52 -> 0, plain C++: the whoosh in a block of its own)
m15s 64 -> 52 (56 builds), BEHAVIOUR FIX: the whoosh's level is AMB_F(0x170 / 0x174) times the volume by distance, not times t.
`mulss xmm0,[esp+0x20]` at 0x146953 stands in front of `add esp,0xc`, so it reads slot 0x14 (the lerp stored at 0x146803, called
"dead" in the notes below), not t's slot 0x20. No second kind test. All instructions agree and all scalar slots; left: d in its own
slot (0x60, frame 0x10 too large), in the game it shares 0x30 with name. (`level * ratio * t * param` in one sum: 45, but t,
ratio and level then have the wrong slots.) No effect on d: name[16], name at function scope, memset on it, dead stores to d.
m13s 64 unchanged (10 builds): the second kind test replaced by an edge that folds late (`v == v`, `arg == arg`, a known state) 79:
it folds too early and the store to `base` is lost; a flag 104.
l1a 69 -> 64 (36 forms), CONV_EXPOSE(t) and CONV_EXPOSE(base) are gone: with `k *= t` / `base *= t` as statements of their own and
prevClosing set after pitchRate every instruction agrees, and the "dead" lerp store at [esp+0x14] is `base`, kept because the
compiler sees a path that still reads it: the kind test repeated on the else arm. The game folds that second test, ours
emits its cmp / je / cmp / jne (4 rows). A bool flag, __assume(0), a goto, a dead conditional fold it but lose the store (92).
Left besides: slots only. In the game t ranks behind the vector a and shares its slot, so d2 gets 0x50 and d 0x30.
k2a 69 unchanged (~100 forms). In the game t is an ordinary float spilled into a's slot (a's last use is the Dot in front of it), which
pushes the second `d` into the owner's direction's slot; ours needs t exposed to keep its store (not exposed 111), so it cannot share.
i1a 69 unchanged (17 forms): the raw offset first and its normalised copy second 68; the owner's direction in a vector of
its own (also in a block) 119; base not exposed 92, t not exposed 111; the distance volume as an ignored argument of a call 93-150.
h7a 90 -> 69: the "dead" lerp(+0x15C, +0x160, c) at [esp+0x14] is `base`, the variable the volume choice below assigns
(same slot): computed in the measuring block and exposed with t (base alone 92, its store deleted). ~250 climbed forms: 68.
h4h 107 -> 90: the distance range in a named local (`range`) before the clamp. No effect: dropping any or all of the
CONV_STACK pins, t squared in place, d2 declared at the top. A branch on the dead lerp with two identical arms emits its
store (107 -> 96, 89 with the range), but its threshold would be invented: not used. 92 generated forms.
h1h 163 -> 107 (about 25 forms): the base volume multiplied in each arm (155 -> 115), the owner's direction and the
listener offset in one vector `d` (163 -> 155), ratio as an out parameter (115 -> 107). Left: d2 packs into a's slot (the
game packs t there first, so d2 gets a new one), and the dead lerp(+0x15C, +0x160, c) store at [esp+0x14] (7
instructions): a plain or CONV_EXPOSE'd helper / block local is deleted, an exposed function-scope one is emitted
but gets its own slot (135), MATCH_VOLATILE 113 (not used). t returned instead of ratio 133, dp squared in place 128-133.
w50a (no change, 163): slot analysis with slotrefs (the stack-slot rows are 40 of 100). Game frame: {a, t} at [esp+0x20], {b, d} at [esp+0x30]
(d = the normalised offset reuses b's slot), d2 at [esp+0x50], k at [esp+0x18]; ours {a} 0x30, {b, d2} 0x40, d alone at 0xA0: the game ranks d above
d2 (d is first-fit into b's slot, d2 gets a new one), ours d2 above d. Not yet tried: a source form giving d more references than d2
(d is read three times, d2 twice in AmbSlotMeasure); t shares a's slot in the game (a float spill), ours keeps t in the caller's frame.
NONMATCHING: esc214 368 -> 163. The vector work is in AmbSlotMeasure (inline_depth(2) region, header operators,
Abs, ClampF, Int; Dot out of line through AmbDot), which gave the game's frame (0xA4), homes (v=ESI, vel=EBX,
matCol30=EDI, 0x3C in BL) and FindSound's EBX id. Left: stack-slot layout (params at 0x58, game 0x68; the
game spills ratio/lerpA/cx into 0x48..0x50 and keeps t at 0x20) and the c/pitch load order before the random
step. tried esc214: `CVec4 d2 = d` (memberwise int copy, 185), `v->pos.v = Vec4Add(..).v` (187); before: nested
scopes for a/b, newPitch local (single x87 expression), volatile pos (reloads it three times, worse).
Per-frame update of the voice of one ambient slot (a passing traffic car's whoosh): while the car is
close enough it keeps a "cardry1" voice at the slot's position; otherwise it measures the closing speed
(dot of the car's heading with the direction to the listener, the lateral offset against the car's
right vector scaled by the distance tuning) and, when the car has just passed (closing < 0 after
being >= 0), starts a one-shot "bstpsl0N"/"bstpss0N" whoosh whose volume and pitch come from them.
voice = &slot.m_voice (CAmbientSlot +0x10, layout SAmbVoice), param = the update's rate (the caller's
level), matCol30 = the car matrix's row 3, vel = the car's heading (normalised in place), pos = the
slot's position (+0xB0, aligned), owner90 = the owner's direction (+0x90, aligned) and arg = the
distance to the listener (a float passed in an int slot; the caller's Raw view calls it int).
The Abs/ClampF calls are expanded and Dot kept out of line as in the game (see AmbSlotMeasure).
lerp(+0x15C,+0x160,c) is the volume by distance, read at 0x146953 (m15s; earlier notes call its store dead).

m20s: the whoosh in the block of its own test, not behind an early return: `name` is then in a scope beside AmbSlotMeasure's
`d` and shares its slot (0x30), as in the game.

`float level;`
m15s: the kind's level times the volume by distance

`float volume = level * ratio;`
m15s: in the game's order; as statements they fix t's slot too

## 0x00146A70 CAmbientSlot::InitTuning

`c->m_0c = g_k3A2808;`
500.0f; n11x: every reader in the game uses the named constant (AIAddSweptBox 0x16D420 needs it in the full link)

## 0x00146DD0 CAmbientSlot::Reset

`SoundCurveSetDefaults(&SLOT(CSoundCurve, 0x50));`
f37a: the two response curves (+0x50, +0x7C)

## 0x00146FA0 CAmbientSlot::UpdateSlot

FUNCTION: 0x00146fa0
h1h 71 -> MATCH: the car-to-slot vector for the distance in its own local `off` (65: p and c30 get the game's slots); the horn
level in its own variable `horn` instead of reusing `along`, k not exposed (44); the dead byte as `MATCH_VOLATILE bool ahead`
declared at the top of the function (29; in the block it packs behind the floats); the last row (the zero reloaded after
CRandomGen::Next) was the harness: Next is a COMDAT (harness/audio/trafficaudio.p338.cpp).
History, superseded: f43k 91 -> 71: CONV_EXPOSE(k), the game stores k to [esp+0x2c] and reloads it into xmm1 (0x14726B/71; w stays in a register); w19c 121 -> 91 (53 with the volatile dead byte of (2), not kept: volatile only where it is the one matching form): (1) the speed helper takes the SLOT and reads `g_slotCars[slot].car->velocity` itself: the game's
reload of [car+0xB0] for the speed test (121 -> 91; passing `car` or a non-const car was CSE'd to a second store of vel's load at
entry, 121); (2) tried: the game's dead byte at [esp+0x17] as `MATCH_VOLATILE bool ahead = false; if (toward > 0) ahead = true;` before
UpdateParamsC (-> 67 as `= toward > 0`, 53 as the if form with the game's `mov byte,0 / jbe / mov byte,1`). Left: the speed test's
`p` is the geometry's p slot in the game (0x70, c30 0x60), ours p 0x60 / c30 0x70 (declaration order `p, c30` no change); scalar
slots 0x14.. vs game 0x18.. (the bool sits at 0x13 vs 0x17: the game has one more dword below it, same frame size).
Earlier: esc214 145 -> 121: vector work moved into AmbSlotGeometry/AmbSlotCarSpeed under inline_depth(1) (FindSound keeps EBX), header ClampF, `along = 0` when the car is slow (missed before); left: the car-velocity copy for the speed test is stored to its own slot at entry (CSE with vel's load; game re-copies [car+0xB0] into p's slot 0x70, so its aligned slots are 0x30..0x70 and ours 0x20..0x70), scalar slots shifted with it, and the dead `bool` byte at [esp+0x17] is missing; tried esc214: speed helper as `CVec4 p = car->velocity`, CVec4(..).Length() (234), a body-local p (re-homes FindSound), the helpers at inline_depth(2) with operator= copies and Length/IsNearZero behind depth-3 wrappers (121, same code); before: switch vs if-chain, named locals p/c30/rel order, reusing p and along as scratch, hi/lo/x declaration order)
Per-frame update of an ambient traffic-sound slot (this=EDI, level on the stack): derives the
closing Doppler values, starts the horn when a car is about to pass, keeps the squeak/rails voices
of a train slot going and finally hands the car state to UpdateVoice.

## 0x00147800 AssignAmbientSlot

FUNCTION: 0x00147800 AssignAmbientSlot
f16b 30 -> MATCH: `r->m_114 = 0;` is written BEFORE `r->m_12c = (char)racer;`. The zero's web then starts while
racer still sits in EBX, so the zero register is EDI (no byte form: the byte zero stores become immediates) and
the flags temp gets EBX; VC still emits the m_12c store first. Notes from the rounds before (esc675: 53 -> 30, the 0x1c frame was the harness (an ALIGN_NEED in the FindBankSound stand-in; frame 0x18 now); esc214 127 -> 57 (FindSound id in EBX again, see 0x146530/0x146FA0/UpdateVoice) and the id as a plain CgsID local; left: 0x1c frame (game 0x18: 4 unreferenced bytes at the top; a dword-pair id gives the same), zero in EBX (game EDI, imm byte stores, flags temp EBX), the m_e8 store before the second FindSound; earlier notes: body, float/x87 math, switch and jump table match; the game keeps the zero constant in EDI (byte zero stores are imm) and ours in EBX (bl byte stores, EDI as the flags temp), and ours has a 0x1c frame (game 0x18: an extra 8-byte CgsID temp); tried: char/bool byte fields, id as {lo,hi} dword pair, name[12]/[16], local order, swapped m_12a/m_12b stores, zero-store move (hk4_04: 57), per-call CgsID temps (hk4_04: 57 -> 53, kept; name[12] 73, m_127 reorder 58, inline rate 58); suspect: game zero in EDI doubles as the FindSound flags push, ours in EBX; frame 0x18 vs 0x1c; best score 53; esc211: case 7 stores +0x129 (was m_128), 127; the frame/EDI differences are FindSound 0x1C9E50 taking id on the stack in our build (game EBX), caused by 0x146530's and 0x146FA0's bodies: with their calls bypassed this scores 57, ltcg-matching.md "esc211")
Hands a traffic car to a free ambient slot: driver=EAX, carId=ECX, racer=EDX, slot=ESI. Randomises the
slot's flags and rate and, by the car's type (+0x173 of the driver), picks its tuning and bank sounds.

## 0x00147CE0 CAmbientSlot::Retire

esc214 (R11, esc44 form): UpdateVoice holds the CVec4s a/b, so a direct call from it would make AmbientSlotUpdate
(and FindSound 0x1C9E50 below it) an aligned holder's callee; this wrapper holds none and is the direct caller.

## 0x00147EA0 AmbientSlotStartA

FUNCTION: 0x00147ea0
g17: the stack pin is CONV_STACK_ASM, not CONV_STACK: CONV_STACK takes &slot, so `slot` is a memory variable and
a load through it (r->m_110) may alias `params`, whose address escapes through the real Play -> StartVoice ->
RwSoundSetVec in the whole-program link; that kept the constructor's dead `m_voice = -1` store there (6 -> 0 in
the relink; the harness Play stand-in keeps no pointer, so it matched there either way).

## 0x00148080 AmbientSlotStartHorn

FUNCTION: 0x00148080
h1h 48 -> MATCH: NextHornSoundId and FindSound are called in each switch arm (VC merges the tails, but ESI is then
pushed before the jump table, EDI after the merged calls, and r->sound is reloaded); the params are set in the order
max distance, sound, volume, x, y, z.
Starts the horn of an ambient slot (kinds 1-3 the high horn, 4-5 the low one).

## 0x001481A0 CAmbientSlot::UpdateParamsC

FUNCTION: 0x001481a0
(esc659 6 -> MATCH: 0x1CA270 is a member, CListenerSet::Find(pos): `this` is evaluated last (R9), so the pos register
is loaded before the set constant, and unpinned LTCG gives the game's pos=ECX, this=EDX by itself.)
(formerly NONMATCHING 2 operand, 2 moved, 5 regalloc: FindListener args set up edx before ecx (game ecx first), the Dot result's `lea ecx` is scheduled before the second shufps (game after the first addss) and the sound-data pointer chain uses eax/edx/eax where ours uses edx/eax/ecx; frame, body and calls match; tried: owner*speed through _mm_load1_ps(&speed), pos as a const CVec4 &, &r->pos.x as the FindListener arg, CVec3f temp reused for listener pos/vel, frequency before velocity, sound-data local, ratio local, listener-set local; esc125: FindListener(&pos.x) through the reference 19, the Dot written out with zwxy before the first add and stored into speed's slot 28, a shift-ratio local 19; suspect: scheduling only (the same FindListener expression matches in 0x148400-area callers); best score 19)
Doppler-shifts the slot's voice at +0xC8: the pitch follows the closing speed between the listener
(its velocity) and the owner (+0x00, velocity +0x90 scaled by its speed), along the line from the
listener to the slot; volume is the slot's +0xE8 times `level`. Only for slots with flag 8 (+0x114)
that have a sound (this=ESI, level on the stack, ret 4).

## 0x00148520 AmbientPlayAt

FUNCTION: 0x00148520
(esc659 6 -> MATCH: CListenerSet::Find(pos) as a member, see 0x1481A0.)
(formerly NONMATCHING esc565: FindListener args as `0x520 + (int)&g_soundMgr`, the pos inline in the call, an id local first, a pos pointer local, a car-cast pos: all 6 (the game sets ECX first at 0x148285 too, but EDX first at 0x1CD935); esc424 204 -> 6: CONV_ALIGN16_OBJ() gives the game's `and esp,-16` frame (Func_1486D0's form), CONV_EXPOSE(params) keeps the CSoundParams ctor's dead stores, m_sound stored after m_minDistance. Left: FindListener's args load `mov edx,const; mov ecx,esi` where the game loads ecx first (pure order); tried: pos declared before params (17). Older: ALIGN_NEED in the Play/Alloc/FindListener stand-ins and CONV_ALIGN_NEED in the body (frame stayed unaligned)
Plays `sound` as a looped 3D voice at the car's position with the listener's velocity (sound in
EAX, the rest on the stack, ret 0x18); without a sound it only reserves a voice slot.

## 0x001489B0 CAmbientSlot::UpdateDoppler

FUNCTION: 0x001489b0
h1h 109 -> MATCH: the racer index read before the slot car; the speed's own address given to the splat (no
operator*(float) copy); `dist` read back from m_dc after the speed; the closing speed in a local; the curve
through a pointer.
Doppler/distance response of an ambient slot's traffic car: derives the closing speed (+0xFC)
between the listener car and the traffic car along their line, then feeds the slot's curve (+0x50):
*pitchOut = EvalPitch(closing speed, distance), *gainOut = Eval(|distance|, |speed in mph|).

`const char *g_modelSuffixLow = ".l";`
0x003EC2D4 (q31x: with g_voiceJitter*, from vehiclesoundset.cpp)

`float g_3EC2F8 = 0.5f;`
0x003EC2F8 (q27x: nothing reads it)
