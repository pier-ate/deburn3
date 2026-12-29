# Matching notes: src/fx/effectsmanager.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const float g_k3A35C4      = 24.0f;`
0x003A35C4 (q37x: the copy all code reads; from prompts.cpp)

`extern const float g_k3A35E4      = 20000.0f;`
0x003A35E4 (q37x: the copy all code reads; from crashcount.cpp)

(q18x) The three glow lists: how many particles each may hold, and its texture.

`#include "core/assign.h"`
AssignRef (esc631)

esc65: the effect bodies below hold CVec4s (and esp); called directly from them, the emitters' AddPoint
(CScrapeMgr 0x44EF0, CSkidMgr 0x3B350) lost EDX and their callees CScrapeMgr::Alloc 0x44E10 /
CSkidMgr::CopyPoint 0x3B0B0 lost EBX/EDX in the final link (esc57). Calls go through wrappers that hold no
aligned object.

`#include "render/trailcamhist.h"`
g_trailCamHist: 0x005492F0 is its first entry's time (k1t; was a second object, g_fxStamps)

## 0x0017E490 PlacementDirection

FUNCTION: 0x0017e490 PlacementDirection (i1p 14 -> MATCH: the components through the by-value accessors GetX() .. GetW(),
as in QuatRight, plain sums. Earlier notes: w20a 22 -> 14: written as CQuat::ToMatrix's third row (matrix.h, matched 0x13D10): product locals xx, yz, wx, xz, wy, yy in that order, then `CVec4 r` with r.x = wy + xz, r.y = yz - wx, r.z = 1 - xx - yy (w left unset, as QuatUp); left only x and y swapped between xmm1/xmm2 (game x=xmm1, y=xmm2, z=xmm3, w=xmm0); w20a variants 10-41: yy first 41, wy/xz first 24, xx last 31, locals x,y,z,w first 44, yy before xx 31, wx/xz/wy order 23; the old in-place form was 22; older: z/w in xmm0/xmm3 swapped, w*x scheduled late; tried: in-place s with w-first float locals = best, operand orders canonicalised, product locals wy/wx/xz, ry temp, store orders, decl orders; suspect: R8b reference-weight tie of z vs w; esc304: QuatUp's form (separate `CVec4 r`, w unset, its slot shared with s) with `r.x = s.y*s.w + s.x*s.z; r.y = s.z*s.y - s.x*s.w` scores 22 but leaves r.w uninitialised in source (kept the in-place form, which returns s.w explicitly as the game does); 18 other operand orders/product locals 10-23 diff lines, none moves w to xmm0: the game computes w*x in place right after w*y (w dies there), ours keeps z*y in place; best score 23; esc586 23 -> 22: declaring the locals y, w, x, z (the only lever: other declaration orders 23-50); operand orders, product/sum temporaries, `w *= x`, s.y first all 22 (canonicalised); permuter --gen mix 540 s nothing)

## 0x0017E600 RandPointInRange

FUNCTION: 0x0017e600
A random point in a box: three generator steps (z first) scaled to [0,1), then range->base +
range->scale * v.
esc516: `extern inline` (esc514's COMDAT form): callers spill XMM values across it (0x181F4E store / 0x181F61
reload; 10 of 23 sites spill, none keeps a value in a free register). Corona callers 9249 -> 8806.

## 0x0017E6E0 RandVec4InRange

FUNCTION: 0x0017e6e0
A random 4-vector in a box: four generator steps (w first) scaled to [0,1), then range->base +
range->scale * v.
esc516: `extern inline` like RandPointInRange (0 of 6 sites keep a value across it; 0x184BE0 649 -> 615).

## 0x0017E7F0 FxPlacePos

h9b: the components arrive as scaled float arguments (evaluated w, z, y, x: the game's load order).

## 0x0017E8A0 CB3EffectsManager::Construct

m4p (8): AssignRef on any one or all of the direction stores or on g_trailMemoryUsed 8-11, BLOCK_BORDER before dirs[4] / dirs[5] 8.
m22p: MATCH once the harness no longer escapes g_trailMemoryUsed (8 -> 0); in the link it also needs g_fxListNext not escaped (18 -> 0).
FUNCTION: 0x0017e8a0 ?Construct@CB3EffectsManager@@QAEXXZ (history: h9b 85 -> 8: FxSetColour takes the four scaled components as arguments (46), the three lists are set up in a loop (all count stores in the game's places), the directions through FxSetDir; left: `pop edi` one store later than the game's; per-direction styles and store orders all 8. Older: h2b 91 -> 85: FxAllocList stores items, end, start, then advances n (all orders measured: 85-155); left: 255.0 is loaded before the first def store in the game (tried: scale parameter by value / const ref, named local, def local, set-colour helper: all 85; def stored after colA 174). Older: esc567 102 -> 99: harness/fx/effectsmanager.p357.cpp no longer escapes &g_fxListNext (tools/escprune.py); esc542 161 -> 102: the spark colours go through a local `float t[4]` (FxScale255: load order w,z,y,x and store order z,y,x,w now the game's, 123) and colB is read through the def pointer (FxScale255B; a `const float *` to s.def->colB left a dead `add eax,0x24`, 102); left: m_ad70's lea scheduled above the 0x80 store, the list count stores (game: lists 0/1 counts after list 2's start), 255.0 loaded after the first def store; tried: FxAllocList orders end-first 151 / start,items,n,end 106 / all counts after the three lists 105, 255 and 1.75 as locals before the loop (no change), a CVec4 copy (557), the array inlined in the loop (233); older: convention (this=EBX direct, no stack), prologue, loops (pools EDI/ESI, 24 streaks, 6 trails), calls, ctor without null check and constants match; differs: the game stores m_ad78=0x80 before m_ad70, interleaves the three list set-ups differently (items/start/end store order and when n advances), and in the four spark colour blocks loads w,z,y,x then multiplies/stores z,y,x,w with xmm0=255 hoisted first while ours orders mul/store (z,x,y or x,y,z); tried: placement new (null check stays; explicit ctor call fixes it), FxAllocList helper, colour helper in z,y,x,w and x,y,z,w store order, args vs named w,z,y,x loads; esc408: m_ad78 stored before m_ad70 in source (the game's order, score-neutral 161, kept), the colour helper as a struct returned by value and assigned (581); the game hoists 255.0 (xmm0) and 1.75 (xmm1) across the four unrolled spark blocks and loads w,z,y,x before any store; the convention is right: this=EBX first read after the AllocTrailMemory call, which convprobe reports as regs[-])
CB3EffectsManager::Construct (this in EBX): the object's one-time set-up (trail memory, scrape
manager, list windows into the shared particle array, shape pools, layers, spark and trail
defaults, direction table).

`int *cap = &f->m_ad78;`
esc622: through a slot the 0x80 store stays before m_ad70 (99 -> 91)

HAND-ASM: three-operand MaxF (one asm block, `maxss` twice), as cg1/math/intersection.cpp's MaxF3; esc540:
FxInit17EE00 reads cz, cy, cx with no stored intermediate (0x17EF83..0x17EF8F).

## 0x0017EE00 FxInit17EE00

FUNCTION: 0x0017ee00 FxInit17EE00
esc631 7 -> MATCH: g_fxRng.a stored through AssignRef (core/assign.h; keeps `pop edi` below the f->rng stores, as in the game).
History (NONMATCHING esc628 22 -> 7: env colours read x, y, z (13); a_one plain and
a_src through `int *as` read from m_f4 at the store (8; the `src` local gave a_count/m_f4 the swapped EAX/ECX);
`mgr = fx` param copy (permuter, 7: SIB order in the a_items loop); left: only `pop edi` before the f->rng stores
(game after them); no effect on it: rng through fx/mgr/CRandom*/slots/seed local/struct copy, g_fxRng first.
esc622 67 -> 22:m_ambient written through a `CVec4 *amb`
(incl. w), a_one/a_neg/b_one through `float *` slots (b_neg plain: a slot stores it before the m_f4 load),
m_f4 read into a local before the a_* stores, rng.b stored before rng.a in source (the game's EAX/ECX pairing);
left: the env temporaries' slot/store order (5 !s, 4 !i), the `pop edi` before the rng stores, one ECX/EDX swap
in the a_items loop; no effect: a_last/b_last/b_src/m_bc slots, amb declared before the if, the zero arm through
the pointer, seed locals. History: esc540 135 -> 67: the max is ONE asm block over three operands
(FxMaxF3(cx, cy, cz): the game has no stored intermediate, 0x17EF83) and the test is `sum <= 0.001f` (gives the
game's hoisted `movss xmm4,[0.001]` + `comiss xmm4,sum; jb`); left: the env temporaries' store order, the
ambient x store after the 1/m (game before), and the layer loop's a_*/b_* stores, which ours sinks below the
b_count load / hoists the m_f4 load above (game: source order); tried esc540: MaxF3(cz,cy,cx) (69), cz/cy/cx
computed in z,y,x order (71-73), eps local (136). esc401: 144 -> 135 by declaring ey before ez: each
FxEnvColour() is its own CVec4 temporary (four dword copies) and the slot/load order follows the
declarations, the game's temporaries are z at +0x20, y at +0x30, x at +0x40 with the loads z,y,x,w; left: the
game hoists 0.001 into xmm4 (before the m_poolArg store) and compares `comiss xmm4, sum; jb`, ours
`comiss sum, [0.001]; ja`, plus the stores of the three temporaries in a different order; tried with the
new order: `!(sum > 0.001f)` (same code). Older: only the ambient-tint prelude differs: the game hoists 0.001 into xmm4 before loading the four environment dwords in z,y,x,w order and copies them to three CVec4 temporaries stored in a different order, then compares jb; ours loads y,z,x, keeps the 0.001 as a memory operand and orders the temporaries differently; the rest (lists, pools, layers, sparks, trails, skid/scrape init, seeds) matches instruction for instruction apart from jump offsets; tried: one env copy, three named CVec4 copies in both lane orders, per-lane temporaries, 0.001f < sum vs sum > 0.001f, swapped if/else arms)
CB3EffectsManager::Init: resets every pool and list, the ambient tint from the environment, the
textures, and seeds the generators.

`CB3EffectsManager *mgr = fx;`
esc628 (permuter param_to_local, 8 -> 7): the a_items loop's [items+offset] SIB order

`float ex = FxEnvColour().x;`
esc628: x, y, z (22 -> 13; the earlier y, z, x order was esc401's)

`CVec4 *amb = &f->m_ambient;`
esc622: the member through a named pointer (46 -> 40 with the slots)

`y.a_one = 1.0f;`
esc628: a_one plain, a_src through an int slot read from m_f4 there

`int *as = &y.a_src;`
(13 -> 8: the a_count/m_f4 EAX/ECX pairing; esc622's `src` local swapped it)

`f->rng.b = 0x02B9D6F8;`
esc622: b first in source gives the game's register pairing

`AssignRef(g_fxRng.a, (int)0xFD462907);`
esc631: the dead reference result keeps `pop edi` below the rng stores (a plain store lets it rise)

## 0x0017F290 CB3EffectsManager::EndUpdate

h2b: a by-value setter ending with z: the last field stored is where VC anchors the loop's walk pointer.
A car body's box, as the car record holds it (+0x1D0 / +0x1E0).

## 0x0017F360 CB3EffectsManager::Func_17F360

m4p (8): 21 forms with AssignRef / volatile / equal arms on time, old, def (8-481); a BLOCK_BORDER stops the unrolling (392).
m10l (8): 13 more forms, 8-481: volatile and equal arms stop the unrolling as well.
m22p (8): 31 forms: loop shapes, slot indexing, helpers, scopes 8-344.
FUNCTION: 0x0017f360 (MATCH, m27p 8 -> 0: `slots[3][8]` a member of the view, one reference per slot (54) and no local for s.def (0). Older: h15b 56 -> 8: written as 3 x 8 loops with a def local, each wobble in a named float (`def->scale * wx`) and the generator step in place (rng->Int() 26): every crossed mulss is the game's. Left: one movaps of the first unrolled copy a few rows early. h9b: 56 holds, 118 climber builds over 3 x 8 nested loops, walking / indexed / referenced slots, a def or scale local. h6b 75 -> 56: written out in the loop with the slot indexed (`s[i].`) and x / z computed straight into `old`: base, stores and head pad are the game's. Left: the two factors of mulss crossed in some of the eight unrolled copies (scale first / wobble first differs per copy) and one movaps a row early; ~250 climber builds over statement order, operand order, two-statement products and helpers give nothing lower. h3b: 18 more forms (references, parentheses, scaled helpers), 74 at best with a split product, not applied. h2b 163 -> 75: the slot pointer walks (`s++`), x and z go into `old` first and are stored back x, y, z by a by-value setter: walk pointer base and store order now the game's. Left: z's mulss operands crossed (game loads wobbleB, multiplies by def->scale) and the loop-head pad behind it; with z passed directly instead of through old.z the operands are right but x's cross and the registers swap (101 / 130); manual 8x unrolling 152-334. Older: w51f 172 -> 163 (the generator tail is CRandom::Int on a CRandom * at +0x64558, then `rng->a` copied to +0x64550: the game's `sar/shl/add edx,ecx/add eax,edx; store a; add eax,ecx; store b; reload a` tail now matches; the old local-copy form (`a = (a << 16) + ((a >> 16) + b)` in registers) gave the right sums but kept b in ECX and no reload: 172 -> 170 only); w49ah 181 -> 172: stores in the order z, x, y (`s->v.z = z; s->v.x = x; s->v.y = old.y`, x computed before the copy; the stores come out x, y, z in the emitted code, the game has x, z, y); the induction anchor follows the statement order, not a field: with time first it is slot1.def (+0x10C), with time last slot1.v (+0x170), the game's is slot0.v.z (+0x78); `unsigned i`, `i != 24` (no unroll: 385), nested 3x8 with `s += 8`: same loop layout; ours enters the loop with `jmp head; pad` (a jmp over the head pad: the game has no pad, its head sits at +0x35 unaligned); older: convention, frame (0x10, one shared CVec4 temp), call and tail match; the loop differs: the game walks slot 0 of each block (eax=this+0x138, +0x100 steps, z-store before the y-store, wobbleB loaded first) while ours rebases the induction pointer mid-block, pads the loop head and orders the x/z loads differently; tried: nested for, do-while 3x8 forceinline helper, per-element local CVec4 (0x80 frame), shared CVec4 reference param, z computed first, int-copy of the vector; esc422: a plain `for (i < 24)` loop is unrolled 8x by the compiler into the same 3x8 shape (200 either way); with it, z as a float local computed BEFORE the vector copy loads wobbleB first as in the game: 200 -> 181 (z after the copy 181, stores x,z,y 217, block-local CVec4 181); left: the induction base (game eax = slot0+0x78, ours slot1+0xC) shifts every displacement, the loop head gets an 11-byte pad (`jmp; lea esp,[esp]; mov edi,edi`; game none at the same +0x35 offset), XMM0/XMM1 swapped between the copy and z; best score 181)
CB3EffectsManager::Update: steps the sparks, latches the world time and stamps it on 3x8 slots whose
x/z get the wobble scaled by their def; then advances the additive generator.

`SFxWobbleSlot &s = w->slots[i][j];`
m27p: the slots as a 3 x 8 member of the view, s.def read at each use

## 0x0017FB10 FxSub17FB10

m4p (6): 17 forms with volatile / AssignRef / equal arms on def, state, uv, kind, and 4 places for BLOCK_BORDER (6 or 39-42).
m10l (6): 14 more of these with other conditions, 6-156.
FUNCTION: 0x0017fb10 FxSub17FB10 (MATCH, t4x 6 -> 0, from tools/schedorder.py: a load through a pinned (CONV_STACK) parameter has every later store to an address-taken local as successor, + 1 priority each. Older: j1b 8 -> 6: the third anchor's y in two statements. h8b 27 -> 8, and 366 -> 8 in the whole-program link: the loop is `while (count--)` over the byte with `&fx->flags[count]`; without an `if (count)` around it the inliner expands TransformPoint in the loop and calls it three times before, as the game does. Left: car->def loaded one row early and e[5] / e[1] of the third anchor crossed (36 declaration orders and spellings: 8 or worse). h6b 110 -> 27: the loop's point is an unnamed argument copy, `TransformPoint(m, CVec4(p->pos.v))` (110 -> 97, all stack slots are the game's), `step = dir; step *= dt` there (75), each anchor's box coordinates read into locals before the three component statements (47 -> 27, load order per anchor). Left: car->def is loaded one row early, the count in EAX (game ECX) with the loop's flag / counter set-up behind it, e[5] / e[1] of the third anchor in the other load order (hy first: 31). Loop forms on an index, a byte count, a while: 45-166. h5b 319 -> 110: pos / dir / pt / old / step declared once and shared by both arms (their slots are shared in the game), `old = Vec4Sub(pos, step)`, the point count as a byte tested around the loop, y / z / x of an anchor computed before the stores. Left: frame 0xe4 vs 0xf4 (the game's loop point has its own slot at 0xb0), kind and dt in each other's slot, the x/y/z register roles of the three anchors; h3b 342 -> 319: SpawnSparksAlongLine's pins and CONV_EXPOSE(kind) removed; dropping fxArg/carArg's pins as well is worse (326). w49h: no change (342; conv agrees, the only structural gap is the frame: 0xf4 vs 0xd4, two more 16-byte vector slots in the game); w25b 467 -> 333: the loop reads the point into a local first (`CVec4 pt(p->pos.v)`: a movaps copy, like the game's [esp+0xb0] pt) and passes that to TransformPoint: the game's loop expands TransformPoint inline (esc417's T60 left it a call here because the argument was the pointed-to p->pos) while the three straight-line calls stay calls; fx=EBX/car=EDI now match; hoisting pt above the do-while: no change; left: frame 0xf4 vs 0xd4 (the game's locals are spread 0x20 wider: kind [esp+0x1c], length 0x14, dt 0x18, uv 0x38, loop pt next to the matrix copy at 0xb0/0xc0) and the first anchor's load/spill schedule; earlier: transcribed from the disassembly (three anchor/TransformPoint/SpawnSparksAlongLine calls for state 1, per-point inline-transform loop otherwise) but not matching: the game keeps fx=EBX and car=EDI (both loaded from the stack at entry) and a 0xf4 frame with the 0x1c kind slot, while ours loads car into EAX/fx into EDI, frame 0xd4, reloads car->m_215 and car->def and orders the matrix copy and the scalar spills differently; tried: no pin, CONV_STACK on both stack params, SFxLineCar field padding fixed; esc443 486 -> 467: state (m_215) and def read once into locals before the matrix copy 480 (the game reads both once; `b = def->block` in the else arm 491, kept car->def), CONV_EXPOSE(kind) (the game keeps it in [esp+0x1c] and reloads it per call) 469, the first anchor's components computed into locals before the stores 467; left: the game loads fx into EBX before the m_18fa test and keeps car=EDI, frame 0xf4 vs 0xd4)
m13l (6, unchanged): equal arms on car->def and other uv / kind forms 6-180.
Sparks along the lines a car's wheels sweep this frame: three anchors transformed by the car matrix for
the car in state 1, else one per listed point.

t4x: no CONV_STACK here. A pinned carArg may point to `m`, so its loads get the stores into m as successors and are scheduled too early.

`const SFxLineBlock *block = def->block;`
t4x: `racer` and `block` as names put e[4] in front of e[0] in the third anchor (symbol number of e)

`pt.y = hy * 0.8f;`
j1b: two statements load e[5] before e[1], as the game does

t4x: the game reads car->def again here (0x17FE3B); plain forms take it from `def`, a pinned carArg moves the first read

`while (count--) {`
h8b: this form is what makes TransformPoint expand here and nowhere else

## 0x0017FFF0 FxSub17FFF0

FUNCTION: 0x0017fff0 FxSub17FFF0 (MATCH, k1p's form, landed by k1b 8 -> 0: `float scaled = sc * 0.19f; sc = scaled + g_k3A5600;`. Older: f18b 36 -> 8: two expressions of the loop split into two statements each move their x87 instructions to the game's places: `sc = (float)Int() * scale; sc = sc * 0.19f + g_k3A5600;` (36 -> 30: the fmul 0.19 lands after the h reload) and `v.z = (float)r1 * scale; v.z -= 0.5f;` (30 -> 8: the fsub/fstp sink into the fourth generator step); `v.z -= 0.5f` written after the sc statement 30, a float local for the product 36. Left (one moved row): the game's `movaps xmm5,xmm6` (h into AddPoint's register) is the last instruction before the call, after the v store; ours sits right after `add eax,0x39dd0`. No change (8): `trail` declared before sc / before the v.v statement, `v += vel * sc`, a `CVec4 dv = vel * sc` local, a `float hh = h` copy, `h += d.y`, `p += d`; h updated before p 30, h updated before the call 54. At the game's two other AddPoint sites (0x182C60, 0x18302A) the v store is last, so this is site-specific. esc248:decompdecomp's body (pool constants g_k3A69B8/g_k3B1B54/g_k3A5600/g_k3B1684/g_k3B168C[0], e80/e90 through one CVec4 pointer, body inside `if (1 == m_215)`) plus the AddPoint stand-in without an opaque call: 118 -> 40; left: in the loop the game sinks the v.z fsub/fstp and the 0.19 fmul below the fourth generator step and moves `movaps xmm5,xmm6` (h) after the v store; tried: r4 as a local before v.z (93), v.z after sc (93), z in a float local stored after sc (40); older notes: branch/FP/RNG/call structure and constants match (p setup, operator*= x2, Float, AddPoint call set-up); differs: stack layout, the game's frame is 0xb4 with the height float h at [esp+0x3c] inside an otherwise unused 16-byte slot (n at 0x14, count at 0x18) and the TransformPoint result sharing the vel slot, ours is 0xa4 with h/n/count in the scalar area, and the game takes edi=block+0xe80 once for the e80/e90 reads; tried: reverse/forward p stores, p from locals, `float *q = &b->m_e80`, h as CVec4.w (frame size matches then but a 7th slot appears), declaration order, dead named CVec4 temp; esc335: 40 -> 36: 0.8 is the named .rdata object 0x3A5600 in both reads (d *= and the loop's + 0.8) and 0.5 the pool literal 0x3B1684 in both (block->m_18 * 0.5 and the loop's - 0.5); one form per constant per function (foldaudit SPLIT))
f42a (8): ptrescape's ESCAPES-OURS row for CTrail::AddPoint is not the cause: a stand-in that reads pos / vel
through the references instead of storing their addresses leaves this at 8 (and 0x182920 158 -> 164; reverted).
f20a (8, unchanged): the late `movaps xmm5,xmm6` does not follow the call's source form or the callee's
declaration: AddPoint declared (height, big, ..) in header + definition + stand-in + every call site gives
identical code, as do a stand-in that reads height first or overwrites XMM5 at its end (the game's 0x365D0
does, at +0xC1), the v add written inside the argument list (comma expression / `CVec4 &` helper), a
forceinline wrapper around the call (with or without the v add), `fx->m_time` in a local and a `const float`
copy of h made at the loop top. `v += vel * sc` as the argument 134.
The crash smoke trail of a fast car: from the transformed trail anchor, a point per generator
round is added to the fx trail pool, drifting along the car's row 0 with a random velocity
that carries the car's own.

esc248: decompdecomp's body (pool constants as g_k objects, the e80/e90 reads through one CVec4
pointer q, the whole body inside `if (m_215 == 1)`, v block-scoped in the loop).

(q37x) The function's own constants: these three, and the like in five more functions of the file, stand among the strings (0x3B03E4-0x3B0408),
the last one written first.

`v.z -= 0.5f;`
f18b: its own statement (the game's fsub sits inside the fourth step)

`float scaled = sc * 0.19f;`
f18b: its own statement (the game's fmul 0.19 sits after the h reload)

`sc = scaled + g_k3A5600;`
k1p: the product in its own local (8 -> 0)

## 0x001803C0 SFxCrashCarEx::UpdateEffects

FUNCTION: 0x001803c0 ?UpdateEffects@SFxCrashCarEx@@
History: esc159 (FxWheelEffect's flag is a bool), esc219 (FxUpdatePoints convention via the Func18A170/Func_14D580
stand-ins and the (fx, car, pts) declaration: 35 -> 9; 0.1f from the object g_k3A69C4), esc221 (the final compare
as `_mm_comigt_ss(_mm_set_ss(k), _mm_set_ss(x))`: 9 -> MATCH; `_mm_load_ss(&..)` operands 12 (addresses
materialised in registers), `_mm_set_ps1` 9, C forms (float locals, k > x, !(x >= k), Less helpers) 9-10).
Matrix-carrying variant of FxCrashUpdate: with a racer matrix the wheel effect gets the car matrix
times it; the points are updated either with the crashing-vehicle effect or the racer's.

## 0x00180520 FxCrashUpdate

FUNCTION: 0x00180520 FxCrashUpdate
esc248: harness MATCH with this body once the callee stand-ins took decompdecomp's shapes (CStreak::AddSegment
as the real leaf body in effectsmanager.streak.cpp, CScrapeEmitter::AddPoint / Func_14E780 reading their EDX params,
GetFlame shaped like the real body; all four in one step, so which one removed the 4 spare frame bytes is not
isolated).
Earlier notes (esc221, score 2; the spare 4 bytes are ours, game frame 0xC = dmg + pts); tried: `int i` at the top, while-loop counter (2, tie, kept), dmg in a block (18), flip first (16), count local (27), no wheel local (3), dmg re-read (19), pts declared before a separately assigned dmg, `i ^ flip` without the wheel local and explicit true/(signed char)-1 (3); without the FxSoundSub call the 2 frame rows stay (diagnostic); esc219: best score 2, only the frame: sub esp 0x10 vs the game's 0xC (4 spare bytes at the top; slots, homes, SIB and call set-up match); fixed by the Func18A170/Func_14D580 stand-ins (53 -> 13), plain dmg/pts locals instead of the struct (13 -> 8) and FxUpdatePoints declared (fx, car, pts) (8 -> 2); tried: pts declared first, unsigned flip, no wheel local, dmg re-read (25), a non-aligned noinline driver helper; suspect: a dead spill slot)
sv19_09 (best score 53): cause is the callee 0x181900 FxUpdatePoints: ours takes pts on the stack (lea ecx; push ecx) where the game
passes pts=EDI direct, which pulls our car/flip homes (EDI/ESI) and fx (ECX->EBX) off; fix that convention first. Untried: swapping the
(fx, car) declaration order (needs entitymgr.cpp:2194 + header + driver edits).
p479: the wheel-state compare encodes base/index swapped: game `cmp byte [ecx+eax+0x4ac],3` (damage pointer as base), ours
`[eax+ecx+0x4ac]`; and the register homes are swapped: game car=ESI, flip=EDI (flip loaded after the first call), ours car=EDI,
flip=ESI; tried: wheel[table], signed/unsigned flip, struct-field vs pointer local, integer address arithmetic
(esc30 SIB form: no change), flip declared in the for-init.
esc46_sib: a plain `SFxDamage *dmg = car->damage;` local (with or without the struct) gives the game's `[ecx+eax+0x4ac]`
(re-checked) but the frame becomes 0x14 and the car=EDI/fx=EBX homes stay: the remaining work is the convention, not the SIB
Per-car crash update: refreshes the car's wheel points, runs the wheel effect for each wheel whose
state is not 3 (the wheel order flips with bit 0 of a counter), updates the crashing-vehicle
effect points and kicks the sound manager.

## 0x00180650 FxPoints180650

Tuning values, .data (q34x: statics of this function; LTCG lays them out last one first, the zero one in .bss)

## 0x001807C0 FxWheelEffect

FUNCTION: 0x001807c0 ?FxWheelEffect@@YGXPAUCB3EffectsManager@@PAUSFxCrashCar@@HPBUCMatrix@@PAUSFxPoints@@_NC@Z
i2p MATCH (3 -> 0): `t0 = sk->t0; t0 *= scale;` and the wheel's spin and radius in two locals before their product; each change alone
scores 107 / 9, both together put the three colour bytes in the game's order. History: (h5b 358 -> 3: 0x3B350 as a CSkidMgr member, `active` read twice from the record (doAdd and active each `= w->active`), the surface kind a 16-bit bit-field, `flag && wet` and `c * 2.0f` written in the call, positions declared then assigned, the push its own vector, `vl *= step` a statement of its own. Left: only the load order of the three colour bytes in the `!(a | b | c)` test (game 1, 0, 2; ours 2, 1, 0): all 6 orders x plain / grouped / named bytes / members / inline helpers / unsigned char, sum and mask forms give 3 or worse, 96 climber builds too. Older notes, superseded: w49h: no change (358; conv agrees; slotrefs: the whole frame order differs, 0x84 vs 0x94, not just old/new/vel); w18b: `unsigned short kind : 8` (+0xB0, esc557) in SFxWheelRec gives the game's `xor edx,edx; mov dl,[w+0xb0]; .. and edx,0xff` load but the score goes 368 -> 401 (kind then lands in EAX/ESI, `wet` is not kept in CL: `cmp byte [eax+0x215],1; sete [esp+0xf]`), so the plain byte stays; combine with the game's EDI for kind and ESI for sk only after the registers agree; structure/frame (0x84)/call order match; differs: the original keeps kind in EDI/sk in ESI/w in EBX and fx reloaded into EDI late (ours sk=ESI w=EBX but the XMM zero/vector registers are numbered differently), the three CVec4 slots are old=0x30 new=0x40 vel=0x50 (ours vel=0x30 old=0x40 new=0x50), and the first SpawnSparks call pushes the raw bool in EAX (ours movzx); tried: bool/int flag, shared e/d vector, local declaration order, SFxWheelRec field names; esc438: wet read before active 351 -> 345; the game loads kind as `xor edx,edx; mov dl,[ebx+0xb0]` plus a redundant `and edx,0xff` into EDI: `unsigned kind = w->kind & 0xFF` (351) and `(unsigned char)` cast (351) do not produce it)
Per-wheel crash effects: skid points for the surface the wheel runs on, then the colour fades
and the spark/smoke streaks along the wheel's last-frame path.

g11: TransformPoint / TransformDirection (core/matrix.h) expanded whatever the inline threshold. The game
expands both in FxSub180EE0 0x180EE0 and DoVehicleFire 0x181780, but at the game's own -inlT56 the
whole-program link calls the header inlines out of line there (106 / 65 instructions against the game's
140 / 93; the harness driver hides it with -inlT60, esc417). With these copies the whole-program bodies
are the harness ones (0x181780: 196 -> 60 there). Same bodies as the header's; merge item: a shared
forceinline form in core/matrix.h.

## 0x00180EE0 FxSub180EE0

FUNCTION: 0x00180EE0
MATCH h6b (62 -> 0): each transform's input is an unnamed argument, `FxTransformPointExpand(m, CVec4(pt->pos.v))`; the frame
time is read before the damage, `h = 1 - d` is a local, the block is read behind the float maths, and the loop is
`for (; count; count--, pt++)` over the byte. Notes from before the match (superseded): (h3b: ~90 more forms (statement orders, wear / damage locals, no block local), all >= 62. h2b 77 -> 62: each transform's input vector in its own block (vector slots now the game's); left: ours loads r->block before the matrix copy into ECX (game: after it, into EAX), so fx and the count byte sit elsewhere, k / intensity slots; tried: for loop 93, block load after d 85 or at count 77, d before the copy 100, int count 94, pt read inside the loop's if 124. Older: convention (racer=EAX, ret 8), the FP arithmetic order, constants, two inlined TransformPoint/TransformDirection, FxSpawnSteam call set-up and loop match; differs: the game reuses EAX for the block pointer (mov eax,[eax+0x50] after the matrix copy, byte count in AL, fx in ECX) where we take the block into ESI/CL and fx into EAX, and its scalar spill slots are intensity=[esp+0x24], k=[esp+0x2c] (ours the other way round; declaration order and inlining k into the call do not change it); tried: early return vs wrapping if, do-while with byte count, dt/k/intensity declaration orders, k inlined in the call; esc417: the driver's -inlT56 out-lined TransformPoint here (game expands it): T60 189 -> 81, count read after k 77; left: k/scale/n and p/q/pos slot permutation and loop-head padding; p/q/pos declaration orders, `vel *= scale` all 77; f10b: the register roles follow one choice: the game reads m_10bc into ECX and the block into EAX over the dying racer pointer (so its block load cannot move above the matrix copy), ours gives EAX to fx; count read before d 81 (block in ESI), the frame time read at its use in k 77, without the CONV_STACK_ASM pins 77)
A steam puff at every point of the racer's smoke list while it is not yet worn out (m_64 < 9) and the
damage counter is below 9999; the puffs grow with the damage, the intensity peaks mid-way.

`CONV_STACK_ASM(fx); CONV_STACK_ASM(pts);`
esc693: both on the stack in the game (ret 8); the whole-program link passed one in EDI (0x1803C0)

`static const float kBurnTime = 9.0f;`
0x003B03FC (q37x, like the next one: the function's own, among the strings)

esc501: FxDoVehicleGlass is aligned and passes its CVec4 locals by address (R11); a forwarding wrapper
with no aligned object is FxSpawnGlass's pre-inlining caller, so it keeps its scratch registers (esc497).

## 0x00181130 FxDoVehicleGlass

FUNCTION: 0x00181130 ?FxDoVehicleGlass@@YGXPAUCB3EffectsManager@@PAUSFxGlassCar@@PBUSFxPoints@@@Z
MATCH h6b (130 -> 0): each transform's input is an unnamed argument (`TransformPoint(m, CVec4(pt->pos.v))`: 130 -> 47),
both loops run on their byte counts, `car` is the parameter itself (no cast copy), and the matrix is copied row by row
with `car->def` read again for the last row. Notes from before the match (superseded): (h5b 191 -> 130 (~440 climber builds): the first loop's count in an unsigned local with do/while, pos and axis declared then assigned, the counts read through car->def->block (no block local), the second loop a `for` over a byte; h4b 226 -> 191: one vector for the point and its direction in the second loop (frame 0x114 = game, 214) and count0 read before count1 (191); the same reuse in the first loop, a second light product and do/while(--count) are worse (214-262). Older: w57a no change 226: the extra 0x10 of the game's frame is its fifth 16-byte slot at [esp+0x80] holding the 4-byte `&m` spill ([esp+0x8c]) below p, ours puts the `&m` / `&p` spills above the matrix ([esp+0x90]/[0x94]) and the loop counter is a dword ([esp+0x14]) where the game's is the byte at [esp+0xf], which frees [0x14] for `&p`; `do { .. } while (--count)` gives the byte counter and the game's frame 0x114 but car/def swap EAX/ECX and every slot reverses (261: p 0x60 .. ret-pt 0x90, the game has ret-pt 0x50 .. p 0x90); declaring q before p changes nothing; w23b 261 -> 226 (w49ab re-measured 226; a named `CVec4 lit = light * 1.75f` passed twice gives the game's 292 insns but frame 0xf4 and 243, declared at the top 293, one named + one expression 227: the game's frame 0x114 needs two more CVec4 slots than any of these): FxGlassSpray183140's convention is SAME now (its loop is a `for (; n > 0; n--)`) and the glass loop is `for (; count; count--)` instead of do/while(count): car/def are EAX/ECX as in the game (regalloc 57 -> 22); left: the frame is 0x104 vs 0x114 and the small slots sit elsewhere (the game keeps `count` in a stack byte [esp+0xf] around the loop, ours holds it in a register now: the do/while form had that spill but the old register homes), the loop locals' slot order; a for-loop for the second loop 229, do/while(--count) 261, light before m no change; older: score 261; esc501: FxSpawnGlass called through FxSpawnGlassCall (its conv now SAME), 285 -> 261; FxGlassSpray183140 still DIFF (ours kind=ECX tbl=EDX, game tbl=EAX->ESI kind=ECX: same count, so not R11); older: convention (3 stack args, ret 0xC), flow, constants, min via MinF, TransformPoint/Direction and both call set-ups match in shape; differs: frame 0x124 vs 0x114 and local layout (game: hoisted light*1.75 temporaries at the top above light, matrix, lighting pair; ours leaves a 0x20 hole between them), car loaded into ECX/def into EAX where the game has car=EAX/def=ECX, 1.75 in XMM3 vs XMM1; tried: MinF, named scaled locals (frame 0x104 but scaled at the bottom), temporaries via const CVec4& params, car->m_b0*1.75 instead of the light copy; esc436 298 -> 285: the frame is now 0x114 (= game) and `1.0f / total` is named (in one expression 1/t*100 folds to 100/t: the game's divss + mulss 100); left: car in ECX/def in EAX (game EAX/ECX), small slots packed 0xC higher than the game's (count/second byte at +0x3 in the game), FxSpawnGlass/FxGlassSpray183140 conventions DIFF (callee bodies, esc430); tried: the glass part in its own `{ }` block (285, no change))
Glass shards (and a second spray of fragments) from the car's glass points, then shards from the
two per-side point lists.

`static const float kMistShare = 125.0f;`
0x003B03F4 (q37x: the function's own, among the strings)

## 0x00181610 SFxCrashCarEx::DoVehicleSteam

FUNCTION: 0x00181610 ?DoVehicleSteam@SFxCrashCarEx@@
MATCH h6b (77 -> 0): `sd` read first, the matrix copied as four `m.row[i].v = def->m.row[i].v` statements through the
member (def is loaded twice, as in the game), the points and the byte count before the mask, and
`for (; count; count--, pt++, bit <<= 1)` on the byte. Notes from before the match (superseded): (h1b no change (77): a do-while form scores 49 but costs this = EDX and the match of 0x181900; exposing the matrix, _mm_store_ps row copies, a source reference and CONV_STACK_THIS never make VC reload this->def (54-105). convention (this=ECX, ret 0xC, FxSpawnSteam kind=EAX), frame, matrix movaps copy and the call set-up match; scheduling differs: the game reloads this->def into EDX before loading fx/damage and keeps the steam block in ESI (count tested in AL, loop mask in CL), we load fx into EDX and keep steam in EAX/EBX; also the pos result copy order; tried: CMatrix m = x (rep movsd), cached def pointer, p as copy-construct vs assignment, steam/mask loaded first, matrix first, k computed before the matrix (97), k after steam/mask (77), pos hoisted out of the loop (77), while/while-with-n-- (77), guarded do-while (79), for n>0 (79), unsigned mask/bit (89), int mask/bit (89), local steam def pointer (77); suspect: the game's early `mov edx,[ecx+0xcc0]` reload and fx/damage load order, and the pre-loop count test placement; best score 77; esc369: `unsigned char count = s->count;` read before the mask, pts after it, then `if (count) { int n = count; do {..} while (--n); }` scores 49 (the game's test al,al / movzx eax,al guard) BUT LTCG then gives `this` EDX (game ECX) and the caller FxUpdatePoints 0x181900 loses its MATCH (7), so it is not kept; with that order: k after the reads 83, explicit dmg/sd locals 49, row loop copy 49, a static inline CMatrix-returning copy 82 (none reload def or keep this=ECX); a for loop with the new order gives back 77/ECX; next: find what makes the do-while body want ECX for this (the game loads fx late into EAX, ours hoists it into ECX); f42b: in the 49 form `this` moves to EDX because the count takes CL: our steam block sits in EAX (the one merged def load), the game's in ESI because EAX (fx), ECX (damage) and EDX (a SECOND load of this->def, right after the matrix's first row load, no store between) are all busy. sd/dmg locals read right after the matrix copy 49, uchar index loop 97, int index over a uchar count 76, `s->pts[i]` 98: none loads def twice)
A steam puff at every point of the car's steam list whose damage bit is set.

`static const float kSteamRate = 9.87f;`
0x003B03F0 (q37x: the function's own, among the strings)

## 0x00181780 SFxCrashCarEx::DoVehicleFire

FUNCTION: 0x00181780 ?DoVehicleFire@SFxCrashCarEx@@ (MATCH h15b 54 -> 0: y, pt, mask, count, bit declared in that order, a for loop, `bit += bit` on an unsigned char (`bit <<= 1` 76), and the real SFxFireSys::Spawn in the harness (effectsmanager.fire.cpp; the stand-in kept &pos: 21). Older: h9b: 54 holds, 143 climber builds. h2b: 54, no gain from the flame as a forceinline helper 54, p in its own block 54, one vector for both 57, for loop 59 (byte bit 72), byte bit with pt / n / bit declared elsewhere 76-91. Older: score 191 (was 201): heat check uses g_k3B03EC (1.8f, now defined in harness/fx/effectsmanager.rdata.nogl.cpp), heat kept in a local, guarded do-while loop; remaining: regalloc (game keeps heat in XMM0 and the matrix copy in XMM1, we load row3.y into XMM0), pts pointer in ECX/ESI vs EBX, mask/bit spill slots; tried: heat inline vs local, y before/after mask, pts-first, for vs do-while vs guarded do-while, int vs unsigned char counter; suspect: the game's statement order around the pts/count loads and the bit/mask spill; esc417: driver T60 expands TransformPoint like the game (191 -> 76), `int bit` 54 (game keeps bit in BL and spills pts/mask; int mask 80, bit first 76, indexed pts 77))
g11 (root of FxUpdatePoints 0x181900 in the whole-program link, with 0x184BE0): TransformPoint through the
forceinline copy above (whole-program 196 -> 60, the harness body; harness 54 unchanged). Still open there:
`this` arrives in EAX, the game has ECX (plain thiscall shape: ECX + stack, like 0x184BE0 / 0x1871E0 / 0x181610 /
0x186E70; the two last get ECX in our link because their first statement loads `[this+..]` into EAX). The
game keeps dmg in EDX and never touches ESI/EDI outside the expanded asm; ours takes ESI for dmg (pushes at
the top). Harness forms measured (all keep pt in EBX and spill bit; the game has bit in BL, pt/mask/n spilled):
`unsigned char bit` 76 (pt++ before or after the shift), for-loop with a count-down n 72, `for (i < count)` 78,
indexed `pts[i].pos` with uchar bit 78 / int count 74 / int bit 64 / `f->pts[i]` 81, shift in the for header 78.
A flame at every point of the car's fire list (bits 4..) whose damage bit is set, until it has burnt out.

`static const float kBurntOut = 1.8f;`
0x003B03EC (q37x: the function's own, it stands among the strings)

`for (; count; count--, bit += bit, pt++) {`
h15b: `bit <<= 1` works on a promoted int and costs BL (76)

## 0x00181900 FxUpdatePoints

FUNCTION: 0x00181900 FxUpdatePoints
esc219: MATCH from two harness stand-ins (SFxCarRows::Func18A170 this=ECX, CTrackAudio::Func_14D580
this=ECX/car=ESI): with them in ESI/EDI the body had no register left for pts.
The per-point effects of one crashing car: steam and fire by how burnt it is, then whatever the damage
flags still have pending (sub effect, sparks, glass).

## 0x00181A80 SpawnSparksAlongLine

FUNCTION: 0x00181a80 SpawnSparksAlongLine
i1p MATCH (27 -> 0): the clamp reads the random pair through GetY() / GetX(). History: (h15b 29 -> 27, BEHAVIOUR: AddSegment's point and velocity were crossed (the game passes the point `at` in EDX, 0x18206A, and pushes &q last, 0x182058; ours passed q as the point), which was the `q / col in each other's slot` below. Left: the clamp only; 25 forms of it 27-155 (clamped in place in r2.y 62), 3,200 climber builds. h9b 36 -> 29: the start point is newPos + a named product, with r2 declared before j (one without the other 130). Left: the clamp of wd / inner as below, and q / col in each other's slot. h5b 301 -> 36: BEHAVIOUR: with `b` set the byte stored to *flag is the fraction left after n1 as well (+0xfb jumps into the shared cvtsi2ss/subss; ours kept the whole part); the counts clamped in place (`n0 = Min(n0, 8)`), the four ranges declared together and one block per range so hi/lo, c/d, e/f, g0/g1 share slots, g1.x/g1.y before g0's stores, step/p/q/col declared then assigned. Left: the game loads the 1.0 of the wd clamp after r2.y and sums in XMM4, ours before it and in place (eight forms of the clamp tried), and `*newPos + step * r` is added in the other operand order (eleven forms); h1b 484 -> 301: BEHAVIOUR: the inner loop stops when AddSegment refuses a segment (`test al,al; je` past the loop at +0x5F7; ours ignored the result); vh's and q's factors copied to locals before the products (_mm_load1_ps), up zeroed whole then y stored, `f = -e`, CRandom::Int for both generator steps, the wd clamp tested `>= 1` first with r2.x read in its else arm, `b = false`. Left: frame 0x1a4 vs 0x194 (e has a slot of its own at 0x70, the game shares 0x20 with g0/v1), the n0/n1 store after the if, the rcol set-up order (g_fxSparkRange[1] in a local first and g1.x before g0.y: 341), the generator step (game stores the shifted sum without the reload, `fild [edi]`; a word-local form 323). w52e 521 -> 484: `vh = *vel * m0c * 0.5f * 0.5f` is declared right before `rpos` (after the c/d stores), as the game's mulps chain sits there (the earlier "vh first" below was the older, worse placement); left: the game stores the three operator scalars (m0c and both 0.5s) to their slots ahead of the dt/up set-up while the loads and mulps stay late, ours emits scalar copies and chain together; dt is loaded first in ours (the game: after the scalar stores); w22d 585 -> 521:the loop's vector maths and the range set-up use the CVec4 header forms like FxSpawnSteam (`Vec4Sub(*oldPos, *newPos) * inv`, `Vec4Add(*newPos, step * r)`, `q = Vec4Sub(Vec4Add(Vec4Add(o, vh * r2.z), up * r2.w), j * 0.5f)`, `rpos.base = Vec4Add(c, vh)`: the game's per-scalar slot + `lea ecx,[slot]; movss xmm,[ecx]; shufps` pattern, 572 -> 521 with the rpos pair alone 544 -> 521), and vh / up are computed first (the game stores m0c and 0.5 to slots, then `up` at [esp+0x90], before the hi/lo stores; 585 -> 565); left: the game defers vh's `mulps` chain past the hi/lo and c/d scalar stores (ours multiplies at the statement), the temporaries' slots (game: three distinct slots 0x44/0x2c/0x28, ours one), frame 0x194 vs 0x184, AddSegment's raw a/b dwords; esc179: Rand*InRange called directly, v1/r2/j assigned (game reads EAX), o initialised (game reads the slot), 656->637;convention (kind=EAX, eleven stack dwords, ret 0x2c) and the first third (table lookup, x87 k, count split, frac byte, both Min calls) match; differs: the generator step stores a to the stack before the fild (game: fild straight from [edi], then the b store), the three range vectors are built in a different order/frame (0x154 vs 0x194), the CVec4 loop body is in intrinsics, and AddSegment gets a/b as bools where the game pushes the raw dwords; tried: CONV_STACK on all params, inline_depth(0) (kills Int inlining), scaled-first x87 order, SparkRngStep single-expression with/without local copies)
Spawns streak segments for a spark moving from oldPos to newPos: the number of segments comes from
the length, fade and kind density (jittered by the effects generator, the fraction carried in
*flag as a byte); with `second` set the work is done twice, once for each of the two counts.

t3 / h3b: no CONV_STACK pins: every pinned pointer escapes the caller's locals (0x186C20 11 -> 6, 0x186030 286 -> 238
for `uv` alone); the convention is the game's without them

`frac -= (float)n1;`
h5b: both arms keep only the fraction (the game's jump into the shared subss)

`CVec4 jit;`
h9b: a named product gives the game's operand order (newPos + jit)

`float wd = r2.GetY();`
by value: the member read `r2.y` gives other homes (i1p)

A refused segment (too soon after the last one) ends this pass (game: test al,al; je at +0x5F7).
h15b (behaviour fix): the point is `at`, the segment's velocity `q`; they were passed the other way round
(game: `at` in EDX = AddSegment's pos, stored at 0x18206A; q's address is the last push, 0x182058).

## 0x001820D0 FxSpawnSteam

FUNCTION: 0x001820d0 FxSpawnSteam
h1b MATCH (107 -> 0): AddSegment's stand-in repaired (96); the velocity is a {base, scale} range whose base store
is dead (the frame's two top slots); p really exposed (CONV_EXPOSE: the game stores it before the call and reloads
it after), and the size copied to a local before the jitter call but multiplied in after it.
History (up to 107): (esc552 157 -> 107: the loop's vector maths written with the CVec4 header operators (`dir * rf`, `p * r2.z`: their `float t = s; _mm_load1_ps(&t)` is the game's fstp + `lea ecx,[slot]; movss xmm0,[ecx]`), and the jitter add as ONE expression with the RandPointInRange call inside (`q = Vec4Add(p * r2.z, RandPointInRange(rng, &rjit))`, q a new local passed to AddSegment); the frame is now 0x114 like the game; left: the game stores p before the call and multiplies by r2.z after it (ours multiplies first and spills the product), and the slots of dir (game 0x110, ours 0x70), za and the three ranges; tried: `CVec4 dir = Vec4Sub(..)` (same), `p = za; p += dir * rf` (125). f12a: the game's order in the loop tail is store p, `t = r2.z` (the operator's scalar copy, 0x1c), the RandPointInRange call, then load p, splat t, mulps, and the addps in the middle of AddSegment's pushes (the sum is the argument temporary 0x70); tried: the sum nested in the AddSegment argument (same code as q, 107), `Vec4Add(Rand.., p * r2.z)` 108, `float rz = r2.z; jit = Rand..; Vec4Add(p * rz, jit)` 124 (the multiply moves after the call, but so does the scalar copy), a TU-local scale helper reading `&s` of its own parameter 107, `CVec4 p; p = ..` 119. esc430: frac computed in each arm of `if (one)` (no `last` local): the game's SSE cvtsi2ss/subss at the join + spill for the x87 byte conversion, 251 -> 223. esc179: RandPointInRange called directly and assigned, 283->264;convention (kind=EAX, one as byte, ret 0x28), flow, calls and constants match in shape; differs: our build hoists the 0.5 and 0.75 constants into XMM registers at entry (the game loads them from memory at each use), keeps frac-to-byte in x87 (fild/fsubr) where the game computes it in SSE and spills it, and the frame is smaller (0xd4 vs 0x114: the game keeps zeroA, dir and the three range pairs in separate slots); tried: ternary vs if/else base, bool params, zeroA local copy, declaration orders)
Spawns a burst of steam puffs: the number of puffs is the damage-scaled k (jittered by the effects
generator) times the kind's density, the fractional part going into the caller's byte. Each puff
is a streak segment whose velocity is zeroA + (zeroB - zeroA) * random, size and alpha drawn from
three ranges derived from the kind table and the lighting pair.

`CONV_EXPOSE(p);`
the game keeps p in its slot [esp+0x50] across the RandPointInRange call (h1b)

## 0x001824C0 FxSpawnGlass

FUNCTION: 0x001824c0 ?FxSpawnGlass@@
h1b MATCH (51 -> 0): the velocity and the size are {base, scale} RANGES like the direction and the life box. Their
`base` stores are dead (forwarded), which is the frame's "dead" 16-byte slot below rest and the float at 0x54 (the
second member of an 8-byte object in the box vector's dead slot); the box vectors in a block of their own; the
velocity summed in three steps (dv = base; dv += scale * r; v += dv); AddSegment's stand-in repaired.
History (up to 51): (f18b (51 holds, 30 forms, specs build/agent_f18b/g1..g4.py): the game's frame has 13 sixteen-byte slots, ours 12: game v 0x20, na/e 0x30, f/r 0x40, a 0x50, hv 0x70, rdir 0x80/0x90, rlife 0xa0/0xb0, RandPointInRange result 0xc0, RandVec4InRange result 0xd0, a slot 0xe0 that no instruction references, rest 0xf0; ours rest 0x70, hv 0x80, rlife 0x90/0xa0, rdir 0xb0/0xc0, second result 0xd0, first result 0xe0. So the game has one dead CVec4 object and ranks rest LAST (above the call results), and the pairs rdir/rlife and result 1/result 2 sit in call order where ours has them reversed; spread is at 0x54 = a.y's place. No form changed our frame (all 51 unless noted): `CVec4 w; w = *vel * s`, `CVec4 hv; hv = w * 0.5f`, `CVec4 hv(w.v); hv *= 0.5f`, `CVec4 w(vel->v); w *= s` (also `w.v = vel->v` / `w = *vel` first), rest as `Vec4Sub` assigned / `CVec4 rest = w; rest -= hv` / `CVec4 rest(Vec4Sub(w, hv).v)` / `const CVec4 rest` / `const CVec4 &rest = Vec4Sub(w, hv)` (also with `const CVec4 &hv`), a `CVec4 dv = rest * rf2` local in the loop, `dv = hv; dv += rest * rf2`; `dv = rest * rf2; dv += hv` 57; `v += Vec4Add(hv, rest * rf2)` and `Vec4Add(v, ..)` 64 (the game's v-first addps, frame still 0xe4); rest computed in the loop 127. Only `CVec4 w = *vel; w *= s` gave the game's 0xf4 frame, but through a memberwise copy of *vel the game does not have (181). Lead, not kept: spread as the y member of a new CVec4 local (`CVec4 life; life.y = def->m2c * intensity - lo;`) gives the game's 0xf4 frame and 13 slots (53; life takes its own slot 0x80 where the game's value sits at 0x54 in a's dead slot, and rest/hv/rdir/rlife stay in our order); spread stored into `a.y` itself 59 (a moves to 0x40, frame 0xe4). So spread probably is the second float of some 16-byte-aligned object that shares a's slot; which one is open (the game's scalar area also has 8 unreferenced bytes at 0x60). Open too: which object the dead slot 0xe0 is. esc668 92 -> 51:v declared at function scope (82: it keeps its own slot 0x20 below e/f and the negate temporaries share e's 0x30, as in the game) and the summed velocity written back into v, `v = Vec4Add(Vec4Add(hv, rest * rf2), v)` (51: the game stores the sum in v's slot and passes &v to AddSegment; there was never a p). Left: the frame is now 0x10 SMALLER than the game's (0xe4 vs 0xf4): the game keeps rest in a slot of its own above the call results (0xf0; hv 0x70, rdir 0x80, rlife 0xa0; ours rest 0x70, hv 0x80, rlife 0x90, rdir 0xb0), spread in a's dead slot (0x54) and lo at 0x18, and adds `addps v,sum` (ours sum,v; the v-first forms `Vec4Add(v, ..)`, `+=`, `.v =` give that add but 64). Tried esc668 (specs build/agent_esc668/s1824c0_*.py): v at function scope with a/na/rdir and/or e/f in blocks 124-125, e/f block alone no change, `CVec4 v = Rand..` 89, v block-scoped with the reuse 97, rest computed in the loop (`Vec4Sub(w, hv) * rf2`) 127-130, rdir/rlife declared at the top in either order 51, rest as `w -= hv` / `w.v = ..` / `w = Vec4Sub(w, hv)` 51, rest declared first 51, `CVec4 rest = Vec4Sub(w, hv)` 51. Before: esc552 116 -> 92: `p = Vec4Add(v, Vec4Add(hv, rest * rf2))` (header operator* = the game's `lea ecx,[slot]; fstp [slot]; movss xmm0,[ecx]`), and `(x * g_breakerRandScale) * spread + lo` parenthesised: unparenthesised VC multiplies by the spread local first (fmul [spread]; fmul [scale]), the game scale first; left: stack slots only (game shares a/na's slots with e/f/spread: a 0x50, na/e 0x30, f 0x40, spread 0x54; wrapping a/na/rdir in { } cost 97 -> 105) and the register choice in the AddSegment pushes. Older: score 194; esc501: the convention is the game's (tbl=EAX, kind=ECX, ret 0x24, conv SAME) once FxDoVehicleGlass calls it through the forwarding wrapper FxSpawnGlassCall: R11, the caller passes its aligned CVec4 locals by address (215 -> 194); left: frame 0xd4 vs 0xf4 and the stack slots of the float temporaries; esc430: frac computed in each arm of `if (one)` (no `last` local), 231 -> 215. The convention was NEVER the game's: esc179's own sources (a9ab3b70) built with today's harness give the same DIFF, so esc179's "matches" was a misreading. kind is register-INELIGIBLE in our body: declaration order (tbl, kind) gives identical bytes, CONV_STACK(tbl) leaves no register param at all (244); restoring esc179's driver CallGlass changes nothing. Cause open (FxSpawnSteam's identical kind use gets EAX). esc428: the convention is DIFF (ours tbl=EAX only, kind on the stack, ret 0x28) and it is NOT the driver's -inlT60: the same verdict at -inlT56 and at the default threshold; the esc224 order (stack params first, kind, tbl last) gives no register param at all (ret 0x2c), reverted. esc179: Rand*InRange called directly and assigned, 272->237;convention matched then (tbl=EAX, kind=ECX, ret 0x24, bool flags) and the loop shape is as the game; differs: constants 0.5/0.75 hoisted at entry, x87 frac conversion, smaller frame (0xd4 vs 0xf4), second-flag and force handling (game pushes the raw force dword); tried: kind/tbl declaration order, ternary base, bool zero/one)
As FxSpawnSteam, for the glass shards: the velocity is drawn from a symmetric box mirrored to the
side of `axis`, the velocity scale comes from vel, and the shard's size/alpha from a four-vector.

`CVec4 v;`
esc668: function scope, so it keeps a slot of its own below e/f (92 -> 82)

`v += dv;`
esc668: the velocity goes back into v (the game's slot)

## 0x00182920 FxSpawnImpact

FUNCTION: 0x00182920 ?FxSpawnImpact@@YGX_NPAXPBUCVec4@@222MM@Z
h4b: 22 -> MATCH once CTrail::AddPoint 0x365D0 takes `big` last (pos, vel, height, time, big). Older: ( h2b: 22, no gain from a `big` local, `n < count`, a ternary, trail / time locals (22), by-value __m128 wrappers 59-137, time before the vector 38. h1b 138 -> 22: the velocity is a {base, scale} range (dead base = the extra 16-byte slot), the box corners pmax/pmin through Vec4Add/Vec4Sub, `s` multiplied into vel after the RandPointInRange call through _mm_load1_ps(&s), vel += jitter, `push = u; push *= dot; vel -= push`. Left: only the AddPoint call set-up: the game loads fx->m_time into EDX before `movaps xmm0,[eax]` (the RandPointInRange result), ours copies the result first and takes EAX for the time; tried, all 22: a CTrail pointer local before/after, m_time in a local, copy-construction of pos, a __forceinline wrapper with const& / by-value-style pos, the pos temporary passed directly (26), fxArg re-read (30), exact clobbers in the AddPoint stand-in. esc219: best score 206: the x*0.25f+0.25f fold is gone with the multiply and the add in two statements (211 -> 206; LerpF(0.25f, 0.5f, r) 214, 0.25f + r*(0.5f-0.25f) 211); esc179: RandPointInRange called directly, w assigned from it then added to q*s (in-expression 230; game: call before the q*s product), pos assigned, 220->208; the game keeps x*0.25f+0.25f as fmul/fadd where ours folds it to (x+1)*0.25 (tried 0.25f+x*0.25f, quarter.x operands: no change);flow, constants, RNG/call sequence and the final FxGlassSpray call match; differs: frame (game 0xe4, ours 0xb4: the game keeps lo/quarter/hi/up/ranges/diff in separate 16-byte slots with diff at +0xe0) and XMM numbering (game: scale in XMM5, k in XMM3; ours XMM6/XMM2); tried: scalar vs Dot() for the plane test (Dot is right), LengthSq/Sqrt k, range build order; the extent starts a false function at 0x182AB0; esc367: score now 213 (frame 0xe4 vs ours 0xa4): scorebisect puts the 206 -> 213 step at 2c80462e, esc248's faithful CTrail::AddPoint leaf stand-in (the opaque call removed; xmmclobber finds no clobber-set difference), so the 206 was measured against an unfaithful stand-in)
The sparks of one impact: int(scale + carry) trail points (seven times the rate when `flag` is
set, the extra ones drawn big) from around p, drifting between the two contact velocities and
pushed out of the plane of `up`, then a glass-style spray at 0.6 of the scale.

h3b: no CONV_STACK pins: the vector pointers' pins made every caller's vectors escape (0x183EF0 33 -> 0)

esc219: two statements; in one expression VC factors `x * 0.25f + 0.25f` into
`(x + 1) * 0.25f` (fadd 1.0; fmul), the game keeps fmul 0.25; fadd 0.25.

esc499: FxBurst182CB0 and FxGlassSpray183140 hold CVec4 locals and pass them by address to
CSparkPool::Add (0x43FC0: pos=EAX, vel=EDI, height=XMM5); a direct call costs its register
params (R11). This wrapper holds no aligned object (esc44/esc497).

## 0x00182CB0 FxBurst182CB0

FUNCTION: 0x00182cb0 FxBurst182CB0 (h13b MATCH, 12 -> 0: `lo2 = c; lo2 *= k;` instead of `lo2 = c * k`. h4b 183 -> 12: one velocity vector `v` for the trail point and the spark (144, frame 0x144 = game), the A and C ranges filled after B (62), half before q (12); the CONV pins were not needed. Left: `c.y` store and the load of c come two rows early (c's store order, declaration order, separate assignments: 12-16; other product orders 63-242). Older: h1b 193 -> 183: the drift q..dir*0.5 is a {base, scale} range (its dead base is the extra slot); left: slots of the constant vectors (game a 0x70, b 0x60, c 0x50, d 0x20, quarter 0x30; own blocks per box 185-237), `half` as a named copy 185. w57a no change 193: the five constant vectors as ctor-built expression temporaries (`struct : CVec4 { ctor(x,y,z) }`, `SFxV3(-3, .5, -3) * k`) put all four in ONE packed temp slot (0x20) and quarter at 0x30 as the game, but the game's a/b/c sit in three distinct slots (0x70/0x60/0x50) with all constants stored before the products: 204; with only d a temporary 203; so a/b/c are named locals and d / nq share a lower slot than quarter for a reason not found; w49ab 228 -> 193 (insns 277 -> 269 = game, frame 0x144 = game): (1) `CVec4 nq = -quarter; rangeB.base.v = nq.v; rangeB.scale.v = sub(quarter, nq)`: the asm operator- copies r out through four integer moves into whatever it is assigned to (`rangeB.base = -quarter`, `.v = (-quarter).v`, `nq` read back through rangeB.base: 8 extra instructions, rangeB.base at 0x90 as dwords); a named nq read for both the base and the scale gives the game's `movaps [esp+0x20],xmm0 / movaps xmm0,[esp+0x20]` (228 -> 200); (2) a/b/c/d/quarter/lo/hi/nq in one inner block with the three ranges declared before it (200 -> 193, frame 0x154 -> 0x144: q/dq reuse the constants' slots as in the game). Left: quarter sits at 0x20 and d/nq at 0x30 (game d/r 0x20, quarter 0x30), step/p/inv slots 0x80/0x40/0x3c (game 0x30/0x50/0x4c), k in XMM1 (game XMM0); no change: declaration order of d/quarter, nq in its own block, `k` as a ternary; worse: d in its own block with hi2 assigned (248). Older: esc440 357 -> 297: the rate add per arm (`if (big) total = rate*7 + acc; else total = acc + rate;`: the game loads rate inside each arm, acc first in the plain one) and `p.v = pos->v` (movaps copy), 357 -> 322; `vec = Vec4Add(q, dq * r); CONV_EXPOSE(vec);` (the game builds vec BEFORE the first RandPointInRange call and adds it from its slot), 306, the same for vec2, 297; tried: the a..d constants and the lo/hi products in their own block (373); left: the range set-up slots (game a 0x70, b 0x60, c 0x50, d 0x20, -quarter's temp in d's slot) and frame 0x144 vs 0x134; esc179: RandPointInRange called directly inside the expressions, 371->356;convention (dir=EAX, fx on the stack via CONV_STACK, ret 0x18) and flow/constants/callee set-up are as the game, but the setup of the three random ranges differs: the game interleaves the four constant-vector products (k in xmm0, constants -3/13/0.5/0.25 held in xmm1/2/6/3) and spills to [esp+0xa0..0xf0] while ours keeps k in xmm1 and orders the movaps/mulps differently (frame 0x134 vs 0x144), which shifts the loop's stack slots; tried: ranges built directly, four named products then ranges, quarter vector before/after, CONV_STACK on fx)
Emits int(rate + carry) trail points (and, on every other random draw, a spark) spread along the segment
pos .. pos + vel, with random offsets scaled by the length of dir; run twice (the second time at
seven times the rate) when `big` is set.

`CVec4 lo2 = c;`
h13b: copied, then scaled: the last two rows (12 -> 0)

## 0x00183140 FxGlassSpray183140

m4p (6): range set-up through helpers, equal arms, AssignRef on the vectors 6-130; what is left is the order of two reloads at the loop head.
m12l (6): 17 forms: dead assignments 6, separate vectors 34, a scale-first range 7.
m9l (6 unchanged, 14 forms): an else arm or a self assignment 6; equal arms on n in the loop 122-235, and they break six neighbours.
m22p: MATCH with g_breakerRandScale not escaped in the harness (6 -> 0; escaped in the link: 6).
FUNCTION: 0x00183140 ?FxGlassSpray183140@@YGXPBUCVec4@@HPAUCB3EffectsManager@@0ABU1@02MM@Z (history: i7b: 6 in the harness, now with the real CSparkPool::Add 0x43FC0 linked; `vel` escapes through CONV_EXPOSE (without it 78, as the link gave: the old stand-in of Add stored its pointers and hid that). h2b: 6, unchanged by a separate product vector, assign then +=, intrinsics or an int loop; add operands swapped 77, scale product first 8. h1b 170 -> 6: the velocity is a {base, scale} range and so is the speed factor (SFxFloatRange), pmax/pmin through Vec4Add/Vec4Sub, k after the constants, s in two statements, the push form. Left: only the order of the two reloads at the loop bottom (game rangeV.scale then rangeV.base, ours the reverse); 40 forms tried, all 6 (local v0/v1 copies, scale before base, declaration order and names of the range, while / for, r inline, CONV_EXPOSE of vel). w49ah 172 -> 170: `w.v = _mm_add_ps(RandPointInRange(..).v, (q * s).v)` (the call operand first, q*s after it as in the game's `call; mulps; addps`: ours still multiplies before the call and sinks nothing); the game stores q = v0 + diff*r to its own slot ([esp+0x40]) before the second rng and reloads it after the call (that slot is the frame's 0x10 difference, 0x104 vs 0xf4); tried w49ah: a named `jitter = RandPointInRange()` 194 (q's add sunk below the call, v0 reloaded), `w = Rand..; w.v = add(q*s, w.v)` 176, `CVec4 q = Vec4Add(v0, diff * r)` 182; older: w23b 240 -> 172: the spark loop is `for (; n > 0; n--)` instead of `if (n > 0) do {..} while (--n)`: the conv verdict is SAME (tbl=EAX, kind=ECX; was ECX/EDX, the root of the DIFF(regs) lines in every caller: 0x181130, 0x1834E0, 0x182920, 0x1868A0, ...); the guard + do/while form made the allocator keep n in a callee-saved register and fx split around the Add call's EDI; left: frame 0xe4 vs 0x104, n/pool spill slots; esc224: (stack params..., kind, tbl) / (..., tbl, kind) / (kind, ..., tbl) all 244, callers +3..+5: the register params' homes come from the body (tbl copied to ESI), not the declaration; esc179: RandPointInRange called directly (in-expression for w; w-assigned-first and a named temp both 247), p assigned, 262->244;convention (game: tbl=EAX copied to ESI, fx=EBX, n and the pool pointer spilled to [esp+0x18]/[esp+0x50] because CSparkPool::Add takes vel in EDI; ours keeps tbl in EDX and pool/n in callee-saved registers) and frame (0x104 vs 0xc4); flow, constants and the call set-ups are as the game; tried: tbl first in the declaration, Dot() for the plane test, CSparkPool::Add stand-in fixed to vel=EDI; esc432: in the loop the game keeps fx in EBX and n in memory (`dec [esp+0x18]`) where ours keeps n in EBX and re-reads fx from [ebp+8] every iteration (EDI is Add's vel register); the game's frame keeps diff at +0x100 and two return slots at +0xd0/+0xe0 (its 0x30 extra); `w = RandPointInRange(..); w.v = add(q*s, w.v)` again 247)
A spray of sparks from around pos along the segment tbl..axis, one spark pool per kind: int(size + carry)
sparks whose velocities spread from the direction `vel` and are pushed out of its plane. Kind 3 scales the
spread by the length of `spd`, the others by the length of tbl.

`CONV_EXPOSE(vel);`
i7b: the real CSparkPool::Add keeps no pointer to vel; without this the sum moves behind the call (78)

esc499: FxBurst1834E0 holds CVec4 locals and passes &hi; calling AddParticle (0x3C0D0) directly
costs its third scratch register (R11). This wrapper holds no aligned object (esc44/esc497).

## 0x001834E0 FxBurst1834E0

FUNCTION: 0x001834e0 ?FxBurst1834E0@@YGXPAUCB3EffectsManager@@PBUCVec4@@11MMPBUSFxPoints@@_N1@Z (l1t: 46 -> MATCH: the unread r.y^4 is kept by a volatile store, not by exposing the local. History: k1b 99 -> 46: `start` volatile, hi before lo in the third range, the segment's base read from s. i3p: the unread r.y^4 below; 2,100 climbed forms, none better; exposing `start` gives pos its ESI (-13) but costs the callers. h16b 126 -> 120: AddParticle takes vel before spin, as the call at 0x1839A5 sets them up. h4b 174 -> 126: `idx -= idx / 4 * 4;` on the variable itself gives the game's `neg ecx; lea edx,[eax+ecx*4]` (every one-expression form gives shl / sub), and the ranges' scale is written before the base. Left: start in ESI where the game has pos (a tie: with one use of start less, pos gets it; wrappers with another parameter order do not move it), the 1.0f / 0.001f constants' XMM register, the dead r.y^4 store (removed in all of 14 forms, dead `v * y4` included). h3b 130 -> 174 ON PURPOSE: f43g's CONV_EXPOSE(start) removed; it made every caller's velocity escape, and 0x184590 and 0x185360 match only without it. Left on top of the list below: start sits in ESI and pos in [ebp+0xc], the game the other way round. Tried for that: no `s` / s from start->v / s later or earlier, start or pos through a second pointer, idx as % 4 / signed / later, CONV_STACK_ASM(start) (all 174-233; the pin also costs 0x184590 and 0x185360). h1b 229 -> 130: the position is a {base, scale} range (its dead base is the game's extra 16-byte slot: the frame is right now), q by copy-init from Vec4Add, Dot() for the plane test, `push = dir12; push *= dot; p -= push`, hi's constants before lo's. Left: (1) the game's `neg ecx; lea edx,[eax+ecx*4]` for idx (kept in EDX over the constants, ours `shl; sub` into EAX: every form of a0 - 4 * (a0 / 4), int / unsigned / inline helper / -4 * q, gives the same code; idx computed later 160-208), which shifts the registers and the schedule of the set-up block; (2) the dead `r.y^4` store at [esp+0x18]: an operator* with an unused result, a scoped CONV_EXPOSE and a dead _mm_load_ss are all removed; a function-level exposed `fade` keeps the four instructions but takes a slot of its own (129, frame shifted), not kept. f43g 279 -> 229: CONV_EXPOSE(start) for the dead CONV_STACK(start) pin: start is no longer enregistered (it was ours' ESI), `pos` gets ESI and start is reloaded from [ebp+0x10] at each use as in the game; the other seven pins exposed one at a time: fx 362, count 383, pos / dir / h / pts / flag 279 (same code), all eight 469; left: frame 0x134 vs 0x144 and the range set-up order below; w49m 279 unchanged (re-measured; conv verdict agrees): `a0 - 4 * (a0 / 4)` for idx = same shr/shl/sub; the game's slots: s 0x70, dir12 0x80, diff 0x140 (top slot, frame 0x144 = ours + one CVec4); the game computes r.y*r.y*(r.y*r.y) right before the AddParticle call and stores it to the 4-byte slot 0x18 (the (int)count conversion temp) where nothing reads it in the loop (0x183954..0x18396E: `mulss xmm0,xmm0; movaps xmm1,xmm0; mulss xmm1,xmm0; movss [esp+0x24],xmm1` at three pushes deep): ours has none of those four instructions (not guessed, no source form known); w23b 285 -> 279: the particle loop is `for (; n > 0; n--)` (was if/do-while); FxGlassSpray183140's convention is SAME now (tbl=EAX), so the spray call's set-up is the game's except that ours still homes `start` ([ebp+0x10]) in ESI where the game homes `pos` ([ebp+0xc]) (regwebs: the same 5-use web in the first segment, only the parameter differs; diff from `s` instead of `*start` no change); then the game's `mov eax,[ebp+0x10]` for tbl vs our `mov eax,esi`; esc499 346 -> 329: AddParticle (0x3C0D0) called through the esc44 wrapper FxAddShapeParticle and the driver's stand-in replaced by a copy of the real body: callee conv SAME (pos=EAX this=ECX vel=EDX spin=EDI height=XMM5, ret 0xC); left as below, FxGlassSpray183140's own conv DIFF (ECX/EDX vs EAX/ECX); esc442 375 -> 346: the conv verdict is SAME now (end=EAX, ret 0x20; esc440's DIFF did not reproduce); `hi` doubles as the AddParticle colour (the game stores r.z, r.z, r.w*r.z into hi's slot, w = rC's 0.75; no col local) and rE is built before s/diff (the game's order; rE-first alone 377); tried: r as `lo` (the game's r slot is lo's, [esp+0x20]) 355; AddParticle stand-in with a 3-register sink 379 (R11: the sink gets two scratch registers; 0x3C0D0 is in the esc19 exception cluster); CONV_EXPOSE(pool) in FxGlassSpray183140 no change; left: ESI holds start where the game keeps pos (FxGlassSpray183140 takes start in EDX in ours, EAX in the game: its own convention DIFF), idx as shr/shl/sub vs the game's shr/neg/lea, frame 0x134 vs 0x144; esc440: conv verdict was DIFF(regs+ret); tried: CONV_EXPOSE(dir12) + `s.v = start->v` + CONV_EXPOSE(s) (375 -> 380, reverted); esc179: Rand*InRange called directly and assigned, 467->405;convention (end=EAX, ret 0x20, FxSpawnSteam/FxGlassSpray call set-ups, rng step and loop flow match in shape); differs: our end/pos land in ESI/EDI the other way round from the game (pos=ESI, end=EDI, fx=EBX), the game keeps rng=ESI while ours takes EDI, ours hoists the 4/6/7-lane range constants into XMM4/XMM6/XMM7 and the dir*1.2 / start copies into XMM3/XMM5 where the game keeps them on the stack ([esp+0x80], [esp+0x70], [esp+0x140]) with a bigger frame (0x144 vs 0x114); tried: end as first param (lands on the stack), end last, end second, signed vs unsigned idx)
A burst along the segment start..end: four steam puffs, a glass-style spray, then `count` shape
particles whose positions are spread along the segment and pushed out of the plane of `dir`.

k1b: start is MATCH_VOLATILE: the game reads it from [ebp+0x10] at every use, and pos gets ESI (99 -> 83). Exposing
it (f43g's CONV_EXPOSE) does the same here but makes the callers' velocities escape (h3b); this form does not.

`static const float kBurstDragHigh = 0.66874f;`
0x003B03E8 (q37x, like the next one: the function's own, among the strings)

i3p (120 -> 99): the game computes r.y^4 here and stores it (0x183954..0x183970), but nothing reads it: a
leftover of the original. VC deletes the computation unless the store is volatile.
l1t (46 -> MATCH): only-matching form. A volatile STORE keeps the four instructions and lets the local share
the float conversion slot 0x18; an exposed local gets a slot of its own and moves every vector in the frame.

## 0x001839E0 FxUpdate_1839E0

FUNCTION: 0x001839e0 ?FxUpdate_1839E0@@YGXPAUCB3EffectsManager@@@Z
h2b 111 -> MATCH, the last 6 by CTrackAudio::Func_150480's parameter order (flag first), so the `Left` below is
closed. (One counting-down for loop per list with its own variable, s->type at every use (walk pointer based on field 0), case 2 first in the source, HitSound / FxTrailSparks / FxBurst186E70 with fx first. Left: the `push 1` at the Func_150480 call; a MATCH in a scratch build with that function's parameters as (bool flag, const CVec4 *pos, float t) (build/reports/h2b.txt, merge item M1). The older notes below are superseded: p551: flow, calls and conventions follow the game; differs: register homes (game keeps fx only in its stack argument slot [esp+0x10], the slot counts in [esp+0xc]/`push ecx`, car=EBX loaded per case, hit-slot pointer in EBP; ours holds the count in a register and car in EDI) and the jump-table/branch displacements; tried: fx as register param (EBX for the whole body), CONV_STACK(fx) (kept: score 162), volatile fx local (195, removed esc104), plain fx (171); esc408 158 -> 154: the root cause is FxCarEffects185360's convention: the game calls it `push 1/0; push fx` with car in EBX (its body reads car through EBX from the first instruction), ours gave fx the EBX register (pushing car), so fx sat in EBX for this whole body; declared now (car, fx, player): fx/player on the stack in the game's order, but our 0x185360 draft (2032) still takes car from the stack ([ebp+8]) rather than EBX; CONV_STACK(fx) in 0x185360 with the old order gave 152 (car on the stack too); the rest follows once 0x185360 takes car in EBX: probably needs that draft's body closer to the game; esc546: 0x185360 now takes car in EBX (conv SAME), 160 -> 111)
fx on the stack, ret 4. Contact cues -> FxHitContact; every live car slot of kind 0..2/4/6/7 with
car+0x198 set -> its effect by kind (7 also gets the cue sound and the scrape sparks; 7 always the
trail sparks); then the pending burst requests.

h2b: s->type written at every use (no local): the reference count picks the walk pointer's base.

FxImpact's spray (kinds 3, 5, 6, 8). vel2 comes in by value: as an expanded parameter it is a compiler
temporary, so it shares the VelocityAt return slot (the game's vel2 holds both returns and is copied
onto itself; a named CVec4 vel2 gets a slot of its own). From decompdecomp (esc248).

The hit effects are called through wrappers that hold no aligned object, so FxHitContact's aligned
body does not re-home their register parameters on the stack (esc44).

## 0x00183BD0 FxHitContact

FUNCTION: 0x00183bd0 ?FxHitContact@@YGXPAUCB3EffectsManager@@PAUCTrackCue@@@Z
h2b 12 -> MATCH: the parameter order of CTrackAudio::Func_150480 (bool flag, const CVec4 *pos, float t). The
scheduling explanations below are superseded. (Older: esc292: the 0x150480 stand-in given the game body's early-out shape moves pos to the stack (68-70: any early return in that stand-in changes its convention), so the push-late of the flag needs the real 0x150480 body (src/audio/trackaudio.cpp, whose callers 0x14E960 MATCH with the push after `add edx,0x30`) or a stand-in of the same register pressure; esc248: 290 -> 18 with decompdecomp's body (b loaded first, case 7 as FxImpactBody with kind 8, CueKind, HitCarSound taking const float &, empty case-6/7 blocks reading m_t), FxImpact declared kind-last, FxHitEffects car-first and no driver call to FxHitEffects; left: three scheduling swaps, `lea edx,[esp+0x20]` before `test ecx,ecx` in case 7 and `push 0` before `add edx,0x30` at both Func_150480 calls (the game pushes after, also at 0x183AFC and 0x14EA3D); tried for those: the 0x150480 stand-in with flag tested instead of CONV_STACK (76, convention broke), pos used after the opaque call (150), CONV_STACK_ASM(flag) (bool operand does not assemble); f4c (score 12 = only the two `push 0` / `add edx,0x30` swaps are left): the real 0x150480 body pasted into effectsmanager.p407.cpp, also with two more callers (plain frame + variable flag, variable this), takes this in ESI in this harness (146); stand-in with `__asm mov al, flag` instead of CONV_STACK (12), stand-in reading pos->x instead of forwarding pos (12), pos and t as locals in HitCarSound (12, same code); f6a (still 12): the real 0x150480 body in the harness WITH a Play 0x1CD8D0 stand-in taking player=ESI / params=EDI gets this=EAX as the game (R3f: the body writes ESI, so `this` is copied; f4c's ESI entry was the missing Play convention) and the caller still pushes before the add, so the callee is ruled out; stand-in without CONV_STACK(flag) (12, same code); HitCarSound with a `bool flag` or `char flag` parameter passed to both calls (FxUpdate 0x1839E0 passes 1 to both, 0x14E960 0 to both: one inline helper in the original) 12, same code; with the audio object as a `CTrackAudio *` parameter 110. The matching site in 0x14E960 differs only in having no `mov eax,imm` for `this` after the push (this is live in EAX there): a scheduling tie around the three one-uop instructions and the push; older notes: both jump tables (kinds 0..7, fall-through cases) are produced and the case bodies follow; differs: register homes (game: cue=ESI, secondary entity=EDI, primary car=EBX loaded late; ours cue=EBX, primary car=ESI loaded in case 0) and the 0x60-vector copies; tried: cached primary-car local vs re-reading p->m_car at every use (macro), if-chain vs fall-through switch)
Picks the lower-kind emitter of a contact as primary and spawns the effect for the pair: kinds 0..2 with
0..2 (FxHit183EF0), with 3/4 (FxHitEffects), with 6 (FxImpact), with 7 (a spray at the contact);
primary kind 6 with a car (7) only plays the cue sound. Every path then updates the track audio cue.

---- p357_phys: 0x184590 ----
CInput::JoltSmall / JoltLarge as the game expands them (header inlines; src/game/game_004.cpp).
h2b: `in` is a parameter (the members' `this`) and the level is indexed at every use: that is what keeps
`lea ecx,[eax*4+largeAmount]` for its two stores; a local `in` or a level pointer folds it away.

h4b: the amount is stored before the time and the fade. With it stored last VC merges the clamped tails of two jolts
expanded in one function (0x184590, 0x185360); the game keeps them apart.

## 0x00183EF0 FxHit183EF0

FUNCTION: 0x00183ef0 ?FxHit183EF0@@YGXPBUSFxHitSrcB@@PAUSFxRumbleCar@@PAUCB3EffectsManager@@1@Z
MATCH h3b (64 -> 0): FxSpawnImpact's pointer pins (CONV_STACK of its vector pointers) made vel1 / vel2 escape here,
so `vel1 - vel2` loaded vel2 on its own instead of folding it, and that load order also decides the slots of vel1, vel2
and the return temporaries. Without the pins: plain locals in one block, `n += 10` before the shift, axisB read
before -d. Notes from before the match (their slot theories are superseded):
h2b: 99 -> 64: FxJoltLarge takes the input object as a parameter and indexes largeAmount[player] at every use
(the game's `lea ecx,[eax*4+level]`; the JoltLarge notes below are solved). Left: vel1/d slots, carB's m_vec reload.
esc567: 129 -> 99: the driver no longer escapes &g_fxJoltFade0 (tools/escprune.py).
esc544: 140 -> 129. The middle (sparks/steam/kick-up, d = vel1 - vel2) is the forceinline FxHit183EF0Mid taking
vel2 as a by-value __m128 (FxImpact's esc248 form; a const& gives 140 back, unnamed by-value args 199, a CVec4
by-value param does not compile: C2719), frame 0x68 = game; vel1 at function scope (in the block: 137). Left:
the second VelocityAt temporary at +0x20 (game +0x60, vel2's slot), vel1/d slots swapped (declaration order
does not move them), the JoltLarge tail (esc193) and carB's m_vec reload in racer B's block.
esc434: 277 -> 140. The k/n block now matches: `!(dist <= 1500)` (comiss 1500,dist; jae to the shared k=0),
`dist >= 20000 ? 25 : compute` order, n as `dist <= 700 ? 0 : dist >= 20000 ? 24 : compute` from one dist
local; pts in an inner block (221 -> 146: frame overlay is by block scope) and vel1/vel2 in a block ending
after d (-> 140). Left: frame 0x78 vs 0x68: the game puts BOTH VelocityAt return temporaries in vel2's own
slot (+0x60; temp copied onto itself), ours gives the second its own slot; vel1 +0x60 vs game +0x50, so
the vel slots shift. Tried with no gain: `CVec4 d` declared right after p (no change at all), copy-init
of both velocities (frame right but RVO drops the game's copies: 168), copy-init vel2 only (161), a
__forceinline VelocityAt wrapper for vel2 (154). The JoltLarge note below still applies.
esc193: the rumble tail is CInput::Jolt expanded (FxJolt, int player: the dword m_27d0 load now matches): 264 -> 258;
left in the JoltLarge block: ours loads the fade global before the mode switch and drops the game's
`lea ecx,[eax*4+level]` (same with a level pointer before/inside the if, const-ref time/fade, mask/delay params);
best score 258.
p516_r3f: boundary fixed (src=EAX->ESI, carA=EBX direct): FxHitContact calls it through the CallFxHit183EF0
wrapper (esc44). Left: (older note follows) calls and push sets, the Steam/Burst/PlacePos/188600 call set-ups and the rumble tail logic match in shape; differs: frame 0x78 vs 0x68 (the game keeps vel2 at +0x60, d at +0x40; ours vel2 at +0x40, d at +0x60) so every later slot shifts, the k/n block is laid out differently (game: n computed once in a join after both k paths, hit arm placed in the middle), the game loads racer->m_27d0 as a dword where ours loads a byte, and the Jolt tail loads/stores differ in constant order; tried: three k/n layouts, int type, 1500<dist operand order, Length once, Dot(-d) without a named temp, open-coded jolt tail (CanRumble became a call))
Sparks, steam and rumble for a contact between two cars: like FxHitEffects (0x184590) but the
height of the contact is averaged over both cars and both racers get a jolt along the relative velocity.

h3b: the two tuning sets of 0x184590 (B while the racer is crashing). A helper each: the player index is then loaded
after the amount, as in the game.

## 0x00184590 FxHitEffects

FUNCTION: 0x00184590 ?FxHitEffects@@YGXPAUSFxRumbleCar@@PBUSFxHitSrc@@PAUCB3EffectsManager@@PAUSFxHitEnt@@@Z
MATCH h3b (134 -> 0): the callees' pointer pins removed (FxSub188600, FxBurst1834E0: vel1 / vel2 no longer escape,
134 -> 93); the two jolts' clamped tails stay apart (-> 8; h4b: from FxJoltLarge's store order, not two symbols); one helper per
tuning set (player loaded after the amount). Notes from before the match (superseded): (h2b 148 -> 134: FxJoltLarge takes the input object as a parameter and indexes largeAmount[player] at every use. Left: the game puts d in vel2's slot and subtracts vel2 from memory (d as a reference to vel2: frame right, vel1/vel2 crossed, 139-161 in 8 forms), and our two jolt tails merge. Older: w23b 153 -> 148 (frame slot order vel1 0x34 / vel2 0x44 now the game's, from the relative velocity going into its own CVec4 `d` instead of back into vel2: the in-place store counted as a vel2 reference and put vel2's shared slot below vel1's; left: d has its own slot (frame 0x64 vs 0x54; the game stores the difference over vel2's slot and loads vel1 first, subps with vel2 as the memory operand, and its racer/m_1920 loads precede the vel2 copy); tried: d declared before vel2 / at function scope 155, `CVec4 d(vel1.v); d -= vel2` 148 (same code), CVec4 vel2 = FxHitVelocity() 190, noRacer before hit 148; esc567 172 -> 153: harness/fx/effectsmanager.p357.cpp no longer escapes &g_fxJoltFadeA/&g_fxJoltFadeB (tools/escprune.py); convention (src=EAX, car=ECX, ret 8), call set-ups, frame 0x54 and the rumble tail logic are as the game but the register homes differ: game src=EBX (reused for h later), car=EDI, n=ESI, ours src=EDI, car=EBX, n=EDX; game loads dist into XMM0 before each compare (comiss xmm1,xmm0) and keeps 20000 in XMM2, ours compares against memory; the n/k blocks are scheduled differently; vel2 = vel1 - vel2 goes through xmm1 in ours; tried: if (alt) first, ClampF for both clamps; not tried: dist as a local, k/n helpers; esc193: the jolt tail as two FxJolt (CInput::Jolt) expansions with the int player: 350 -> 288, the JoltLarge block keeps the fade-load hoist / missing lea of 0x183EF0; best score 288)
esc549: 175 -> 172: the VelocityAt assignment in its own block and the rest of the body in a sibling block, so the
return temporary shares vel2's slot: frame 0x54 = game. Left: vel1 (ours +0x50) and the vel2 group (+0x40)
swapped against the game (vel1 +0x40, vel2 +0x50; vel1 declared before p, or a named block temp `t`: 172/193),
the JoltLarge `lea ecx,[eax*4+level]` (a float& setter helper: no change) and its untail-merged copies.
esc434: 276 -> 175 with 0x183EF0's k/n form (`if (hit) { dist local; if (!(dist <= 1500)) {dist >= 20000 ? 25 :
compute} else 0 } else 0`, n from its own dist local as `<= 700 ? 0 : >= 20000 ? 24 : compute`): the k/n block now
lines up. Left: frame 0x64 vs 0x54 and slot order: the game has vel1 +0x40, vel2 +0x50, the VelocityAt return temp
in vel2's slot and the FxHitVelocity/FxPlacePos temps at +0x20; ours swaps vel1/vel2 and gives the second temp its
own slot (same symptom as 0x183EF0). Declaring vel2 before vel1 changed nothing (slot order is not declaration order).
Sparks and steam for a contact (scaled by its distance), the kick-up of 0x188600, and the
controller jolt for the player's car when the relative speed is high enough.

`vel1 = ((const CPlayerCar *)car)->VelocityAt(&p);`
esc549: own block (temp shares vel2's slot)

`if (!(dist <= krSteamMiddle)) {`
esc434: as 0x183EF0 (comiss 1500,dist; jae to the shared k=0)

## 0x00184AD0 FxImpact

The generator step as the game inlines it on the effect objects' own generators (w51f: moved up from the
spark code): one expression, so the compiler adds b to the high half first (`mov ecx,[b]; sar; shl;
add edx,ecx; add eax,edx; store a; fild [a]; add eax,ecx; store b`).

## 0x00184BE0 SFxCrashCarEx::DoVehicleSub184BE0

m4p (38): 22 forms of the count sums and of dx, 38-76; both fraction globals read as volatile 35 (not kept).
m10l (38): 20 more forms 38-100; n, the fractions or the box corners copied out with memcpy 82-170.
m12l (19): 11 forms: age / vel declaration order and `* one` on the box differences 19-79, on row 0 187.
m11l 38 -> 19: `float one = 1.0f` inside BOTH products of the counts (either one alone 38): the second accumulator is added from memory as in the
game. Left: box.hi.x in XMM3 and the product in XMM6 (ours exchanged, 7 rows), age reloaded one instruction early. 51 forms, 19-187.
m14l (19): the half sizes named or by getter, `* one` 19; the centre in two statements 181; age by a ternary 40; 8 forms.
m22p: MATCH: x offset splatted from its own float behind the z offset (19 -> 6), g_breakerRandScale not escaped (6 -> 0; escaped in the link: 6).
FUNCTION: 0x00184be0 ?DoVehicleSub184BE0@SFxCrashCarEx@@QAEXPAUCB3EffectsManager@@USFxPoints@@@Z (history: h15b 99 -> 38: the body corners are one {lo, hi} box (the game's frame and slots), the width is clamped in place in r.z, a while loop. Left: the count's second accumulator is added from a register in ours, dx / center.x registers, the loop's pad. 1,100 climber builds and 20 written forms of the counts, dx / dz and the centre give no less. h6b 210 -> 99: the first block and the loop are the game's (car->damage read at every use, z clamped into a local, `up.v =`, the spans through FxSetRange / FxRandInRange, the z term's product in a named `dz`). Left: frame 0x124 vs 0x134 (the game gives `a` its own slot 0x60, shared with RandVec4InRange's result; ours puts it in p's and the result in one of its own), which moves every slot and the loop's pad; 1.0f loaded after v2 in the game, before it in ours. ~1,200 climber builds; p / up at the top 193, p reused as lo 213, a / b constructed 111. h1b 608 -> 210: three {base, scale} ranges (hi product before lo), center summed in two statements around r0/r2, the segment write is CStreak::AddSegment inlined (force = false), the generator through `fx->rng` and not a CRandom * local (302 -> 216: the game reloads both words per step), r.x copied before the third step, streak set before the count test, p built in place. Left: frame/slot order, `lea` register rotation from the first block (game ECX, ours EAX for car->damage), the first-block temporaries. w51f 615 -> 608 (the three per-particle generator steps through SparkRngStep (hi + b first, locals) instead of rng->Int(): the game's `mov ecx,[b]; sar; shl; add edx,ecx; add eax,edx` order; left: ours spills the step's value to [esp+0x14] before the fild, the game does `fild [esi]` straight from the stored word (SparkRngMem, Advance + `rng->a`: 615 / 608); the same row as SpawnSparksAlongLine's); esc179: RandVec4InRange called directly and assigned (game reads the result through EAX), 650->649; first half transcribed and this=ECX/pts/0x180650 call match; differs: frame 0x134 vs ours 0xd4 (the game spills the b0/v60/c0/v40/d0/v20 vectors to stack slots 0x80-0x130), the 0x18ab50 stand-in takes this on the stack/ESI instead of EAX (so its call-site differs), and the loop body is not compared past the emit-count split; tried: movaps copies via assign, PIN_METHOD for this=ECX, stand-in this-first/after/shift-busy-ECX)
A burning car's flame sparks: once the burn flag is set the flame object is placed at the car's
damage point, then for the rest of the burn (fading with its age) streak particles are emitted
across the car's body box into the two streak rings, trailing the car's own velocity.

`float one = 1.0f;`
m11l: in both products, no instruction; the sum then lands in n's register

`SFxBodyBox box;`
h15b: one struct (99 -> 60, the game's frame and slots)

m22p: the z offset first, the x offset splatted from its own float (19 -> 6: hx in XMM3, the product in XMM6)

`if (r.z >= 1.0f) {`
h15b: the width clamped in place in r.z, no local for it (60 -> 38)

The surface byte of the car record (+0x190) as an 8-bit bitfield: the game loads it xor edx/mov dl and adds
`and edx,0xff` (esc557; SCarBody::m_190 is a plain unsigned char in the shared header).

h1b: one random number in [0, 1) from an object's own generator, written out at the use. A macro, not an inline taking
a CRandom *: through a pointer local or parameter VC forwards the two words between steps, while the game reloads
both (0x186030 394 -> 286, 0x185360 604 -> 483, 0x184BE0 302 -> 216).

h3b: the car-against-world jolt, one helper per tuning set (see FxHitRumbleB / FxHitRumbleA).

## 0x00185360 FxCarEffects185360

FUNCTION: 0x00185360 FxCarEffects185360
MATCH h3b (469 -> 0): the callees' pointer pins removed (SpawnSparksAlongLine, FxGlassSpray183140, FxBurst1834E0:
all slots right, 469 -> 117); `size = a * 0.25f; size += 0.75f;` in two statements where the game keeps the x87 add
apart; the jolt tails as in 0x184590. Notes from before the match (superseded): (h2b 483 -> 469: the FxJoltLarge form of 0x183EF0. h1b 604 -> 483: FX_RAND (`tf->rng.Int()` written out) for every inlined step, no CRandom * local (smoke arm alone 493, `FxRand(&tf->rng)` 514); left: stack slots (192 rows). w51f 672 -> 604 (the smoke arm's five generator steps through FxRandLoc (`int av = r->a; r->a = (av << 16) + ((av >> 16) + r->b); r->b += r->a;`, the w51a hi + b first form): plain FxRand (CRandom::Int) forwarded EAX/ECX between the steps while the game reloads both words per step; with both words in locals and `r->b = bv + r->a` 643; all in memory (`r->a = (r->a << 16) + ((r->a >> 16) + r->b)`) 698; the first step stays plain FxRand; left: the game's steps keep `add eax,ecx; store b; reload a; test` (ours `add ecx,eax; test eax`) and read the next fild after the b store); w39c 696 -> 672 (skeleton diff 96 -> 84): `float speed = vel.Length();` BEFORE `bool flag = ..partsLocked` (the game reads the flag byte early but stores it after the sqrt: the prologue, the first generator step and the surface/count block are now equal up to slot offsets); tried, no gain: the step as references / members / `v = (float)(unsigned)a` before `b += a` (the game's `add eax,ecx; mov [esi+4],eax; mov eax,[esi]; test` order is reproduced by plain FxRand for the FIRST step only; the four steps of the smoke arm schedule differently: 691..766, reverted), `FxRandAt(fx->rng)` (reads b through ebx: 766), JoltLarge's `level` pointer declared inside the if (696, same); left: the two FxJolt expansions: the game keeps `lea ecx,[eax*4+0x4aed78]` after the compare and does NOT tail-merge the two identical clamped tails (ours: no lea, `jmp` into the first copy, 744 vs 760 insns; the same untail-merged copies are noted in 0x184590); frame 0xa8 vs 0xb8 and the slot order below; w29a 661 -> 645: the car's surface byte is read through SFxCarSurfaceByte (esc557's bitfield: the game's `xor edx,edx; mov dl,[car+0x190]; .. and edx,0xff`, as in 0x186030); w29a slot table (tools/slotrefs.py): the game interleaves scalars with the aggregates (U, surf, h, share, count, share, Q2, t, pts, A, vel bottom to top) while ours puts surf/h/count/t above A/U/vel as spill slots; stmtsweep 0x185360 found no gain; esc546 rewrite from the disassembly, 1496 -> 662: CVec4 copies through operator= (movaps), vel.Length()/Dot()/MinF/ClampF as the game expands them, the skid block's locals in their own scope (frame 0xd4 -> 0xb4), V0.z written before each MinF; car arrives in EBX (conv SAME, caller 0x1839E0 160 -> 111) once the rumble block reads car->racer FIRST: read after the dots, racer reused car's EBX (`mov ebx,[ebx+0x13f4]`) and LTCG then passed car in EAX; SpawnSparksAlongLine's a/b are bools (raw dword pushes); left: frame 0xb8 vs 0xa8 and the slot layout (game shares 0x40 between off/upY/Q1/N/W and 0x60 between P/V0/V1), the redundant `count = 0` store for t <= 700 (tried: ternary 750, else count = 0 772), the smoke arm's generator steps (game reloads [esi]/[esi+4] per step), surf as xor/mov dl/and 0xff via EDX (esc456: regalloc), the JoltLarge `lea ecx` level pointer; best score 662; w5c: slot order does not follow declaration order, scope, local names (U/A/pts renames) or the vel declaration form: ~25 variants all 662; `CVec4 vel = VelocityAt(&A)` makes the frame 0xa8 (= game, the return temp disappears; the game keeps the temp and vel in ONE slot with a movaps copy through eax) but scores 668; game slots bottom to top (G = esp0-relative): 4 asm float temps 0..0xc, sv 0x10, flag 0x14, U 0x18, surf 0x30, h 0x34, share-slot 0x38 (Length temp/off/upY/Q1/N/W), count 0x54, share-slot 0x58 (P/V0/V1), Q2 0x68, t 0x7c, pts 0x80, A 0x88, vel 0x98; ours: temps 0xc, pts 0x1c, sv 0x24, share 0x28/0x38/0x48, flag 0x64, A 0x68, U 0x78, vel 0x88, surf 0x98, h 0x9c, count 0xa0, t 0xa4; harness conv line: callee 0x183140 game regs[eax ecx] vs ours [ecx edx])
car=EBX, fx and the player flag on the stack, ret 8 (kinds 0/1: false, kind 2: true). A racer's
per-frame effects: the skid trail (scrape manager), surface smoke/dust along the car's path
(SpawnSparksAlongLine kinds 2/3/4/surface), the glass spray when sliding hard, 0x187E40, the
scrape-spark burst by car+0x194, the car audio step and (player) the side-jolt pad rumble.

esc486: the player and dust arms call CRandom::Float 0x48760 (0x18566E.., 0x185A17..); the
smoke arm between them expands the step (0x185813..).

`if (0.707f > vel.Dot(N) && t > krSparkHotTime) {`
literal here and twice below: the value's address is the pool's (q24x)

CInput::Jolt once per tuning set (esc193: two expansions in the game, 0x185E13 and 0x185F1A).

The same step with the rotate and the add in one expression: VC then re-reads `a` from memory for the sign test
and converts it before `b` is stored, as in the later steps of 0x186030 (h4b). In a longer function FX_RAND gives
that code by itself: VC stops forwarding stored values once the function has too many expressions.

## 0x00186030 FxCar186030

FUNCTION: 0x00186030 ?FxCar186030@@YGXPAUCB3EffectsManager@@PAUCCueCar@@@Z
m22p: MATCH in the harness with g_breakerRandScale not escaped; a link that still escapes it gives 6 (config/data_noescape.csv row needed).
h4b 22 -> MATCH: FxRandAt with the one-expression step (6), then 0x44EF0 as `CScrapeMgr::AddPoint(CScrapeEmitter *, ..)`
(the `lea edx,[fx+0x5b9b0]` / `add edi,0x11b0` order at the scrape point). Older: (h3b 286 -> 22: SpawnSparksAlongLine's and this function's CONV_STACK pins removed (286 -> 146, the slots); `scaled` a CVec4 of its own for the spray (frame 0xa8 -> 0x98: 84 -> 42); r / size / size3 in two statements (`x *= ..; x += 0.75f`); the random number in a local before the arithmetic for the smoke arm's x, z and both sizes (42 -> 22). Left, scheduling only: `lea edx,[fx+0x5b9b0]` before instead of after `add edi,0x11b0` at the scrape point, and `fild [fx+0x64558]` after instead of before the `b` store in the two size steps (+0x5E2, +0x6B9). Tried: 9 FxRandAt bodies (22-55), FX_RAND at any of those five steps (42-122), manager / emitter locals, mgr through fx / fxArg / int, p by Vec4Add, += or as a temporary, size2 split (all 22); permuter 330 s nothing. The slot notes below are superseded. h1b 394 -> 286: FX_RAND (`fx->rng.Int()` written out) for the FxRand(rng) sites; FxRandAt kept after the first SpawnSparksAlongLine call (FX_RAND everywhere 358, `FxRand(&fx->rng)` 316); left: stack slots (113 rows). w51a 476 -> 394 (500 -> 495 insns of 492): FxRandAt reads BOTH generator words into locals first (`int av = a, bv = b; a = (av << 16) + ((av >> 16) + bv); b = bv + a;`): the game reloads a and b from memory at every step and adds hi + b before the shifted word, where the reference form (a and b read where used) forwarded EAX/ECX between the steps; steps 2+ of the smoke arm now match row for row. Only `av` local: 476; `b += a`: 488; `volatile` words: 480; hi/b/shl reassociation spellings of the old form (three statements, `b + hi + shl`): identical code; the first step after the SpawnSparksAlongLine call as FxRandAt: 398 (game's first step has `add ecx,eax` before the stores and the test before them; steps 2+ use the matched shape); `V = car->vel * 0.75f` for `V0 * 0.75f`: no change (the game keeps car->vel in XMM2 across the `-U` build, ours XMM0 + a reload from V0's slot); V before h/surf: 426. Left: frame 0x98 vs 0xa8 and the slot ORDER (game puts A at the top 0x88..0x98 with U/Q1 below, ours A at 0x38: same reference counts, last use 471 vs 474), the early hoist of def/damage/vel loads above the first store, the -U temporary slot. Older: w18b 486 -> 461: the car's surface byte +0x190 read through `struct { char pad[0x190]; unsigned short kind : 8; }` (esc557's bitfield) gives the game's `xor edx,edx; mov dl,[car+0x190]; .. and edx,0xff` exactly (SCarBody::m_190 in cardamage.h is a plain unsigned char: merge item); left: frame 0x98 vs 0xa8 (the `-U` temporary of V.Dot(-U) sits in its own slot 0xa0, the game puts it in Q1's slot 0x70, Q1 reused as the temp 486 -> 537; the game's Q1 has 3 pointer uses + the temp), slot order, and the rng steps: the game reloads BOTH generator words from memory at every step (`mov eax,[fx+0x64558]; mov ecx,[fx+0x6455c]` after each fild), ours keeps the stored `a` in EAX after the first FxRandAt; esc248: decompdecomp's body, 803 -> 486 (in ddc's own build 395, where the fx offsets are D_ symbols); esc446: `*(signed char *)..+0x190 & 0xFF` still movzx (486); the conv verdict's FxGlassSpray183140 DIFF is that callee's own body convention)
fx=EBX, car on the stack, ret 4. A car sliding on its roof/side: a scrape point on the ground
(when fast and upright), the spark / smoke / dust streaks along the movement (kinds 0, then 4 or 3),
the glass spray when it is hit from above hard (car+0x194 > 3500), then the body sparks and the cue sound.

esc248: decompdecomp's body (locals declared up front, V/V0/Q2 reused as the game reuses their slots;
the smoke amount is MinF(1, m * 2 + smoke), not m2 * 2).

`Q2.x = r;`
m22p: Q2 before V0 (0; V0 first 6) with g_breakerRandScale not escaped; escaped it is the reverse

`Q2.z = r;`
o5x: y last: 0 at all 64 symbol pads (6 at 8 of them with x, y, z)

## 0x001868A0 FxHitSparks1868A0

FUNCTION: 0x001868a0 ?FxHitSparks1868A0@@YGXPAUCB3EffectsManager@@PAUSCarBody@@@Z (MATCH, h10b 12 -> 0: the half range `halfScale` is a named local, `v += halfScale`; that moves the push of &at and the EDX load at the AddPoint call. Older: h4b 138 -> 12 with 0x44EF0 as a CScrapeMgr member: the offset and the point are two vectors (slots), the Func_187E40 call written in both arms (tail-merged). Left with the merge item: around the AddPoint call the game pushes &at after `fst [off.x]` and loads EDX after the addps, ours does both earlier; ~35 forms of the offset, the sum, the factor and named mgr / emitter locals do not move it. h3b 143 -> 138 (callee pins removed); AddPoint wrapper / direct call, a velocity local, heat inline: no gain (138-145). The permuter reaches 87 only with junk (a copied generator, dead vector copies), not applied; its hint is that `car` wants a second pointer from `pos` on. h2b 170 -> 143: the scrape point's offset is its own vector (v, 0, v): the old draft reused `vertical` with y = 1 and laid the points a unit too high. Left: car in EDX here (game EDI), slots of pos / up / vel2. Older: w49ah 178 -> 170 (insns 194 -> 196 = game): `float v = r * K; v += K * 0.5f;` in two statements: the one-line `r * K + K * 0.5f` was FACTORED by VC into (r + 0.5) * K (`fadd 0.5; fmul K`), the game reads K twice (`fmul [K]; fld [K]; fmul [0.5]; faddp`); left: slot positions (game p at +0x3c/+0x44 above the 0x20 temp, ours at +0x1c/+0x24), the game keeps the car in EDX (ours EAX, then EDI reloaded after VelocityAt), `xorps xmm2` zero shared with a second store of 0 to vertical.x before `fst` (the game writes x = 0 again before x = v: a dead store ours lacks), the Length temp slot 0x30 vs 0x40, declaration order of p/pose/vertical (pose first 188, vertical first 170); older: frame now 0xb8 like the game (esc47: p/pose/vertical in their own block, so their slots are packed with the later locals); stack slot order and the interleaving of the rng/x87 chain with the vector adds differ; body, calls and call set-ups (FxGlassSpray x2, FxSpawnSteam, Func_187E40) are as the game; tried: CVec4 copy by assignment vs construction, reusing the vertical vector as the offset (the game does: x = z = r*s + s*0.5, y = 1))
Scrape sparks: while the car sits roughly upright (its up row within 30 degrees of vertical) a scrape
point is laid at the car's position, nudged by a random offset; then, depending on the car's contact
state, the hit spray and steam are spawned when the car is hit hard from above.

h2b: the offset is a vector of its own with y = 0 (the game's `movss [y],xmm2` at +0xF9), and the sum
goes over it; the draft reused `vertical` and laid the scrape points 1 unit too high.

`}`
p, pose and vertical end here: the game packs their slots with the later locals (frame 0xb8, esc47)

esc593: HitSound's aligned frame (its CVec4 pos, the game's own `and esp,-16`) carried the aligned context
into Func_14E510 and took FindSound 0x1C9E50's EBX id away in the whole program (keep-ddmin culprit on the
audio/trackaudio path, esc591). Called through this call-free-context forceinline wrapper (esc500/esc575: wrap the
call when the holder's aligned object is the game's own) the path keeps EBX.

## 0x00186BB0 SFxHitCar::HitSound

CVec4::Length as a function: src/camera/blendcamera.cpp still calls it by this name, and only the play build
links it (h3b: this file no longer uses it).

## 0x00186C20 FxTrailSparks

FUNCTION: 0x00186c20 FxTrailSparks (h3b 11 -> MATCH: SpawnSparksAlongLine's CONV_STACK pins let uv and the frame time
escape here; without them the plain `vel * dt` and `scaled.Length()` match and the w57a frame-time temporary is gone.
Notes from before: w57a 13 -> 11 (the harness scored this annotation as `Vec4LengthPlain` = 248 while that declaration sat between the annotation and the function: helpers go above the FUNCTION line, annbind.py): the instruction stream is the game's (76 insns, only stack-slot rows); the frame time is an 8-byte expression temporary (`ScaleBy(vel, SFxFrameTime(fx))`, ctor-built, one movss store like the game's `t`), uv a named local; left: the game keeps the frame-time temporary and uv in ONE slot at [esp+4] below k ([esp+0xc]), ours puts the temporary on oldPos's first dword ([esp+0x10]) and uv at [esp+0x28] (frame 0x5C vs 0x4C); tried w57a: uv as a ctor temporary in the call's argument list (`SFxPointsOf(src)` + a const-ref call wrapper, the game evaluates FxPoints180650 inside the argument list right to left: 19, the by-value helper return copies it 49), the frame time as a `const float &` temporary of a forceinline ScaleBy (19, same slots), a plain `vel * dt` (19); older: the game keeps oldPos as dword copies at esp+0x10 (from [ecx], ecx = m_vecs+0x30) and dt as a stored local it reloads via lea; ours uses movaps copies and a different slot layout (frame 0x5C vs 0x4C); tried: dt before/after k, vel by assignment vs copy, _mm_set1_ps(dt), oldPos first, newPos copy-ctor, length before uv, inline_depth(0) with intrinsics; suspect: the scalar dword copy of the CVec4 from m_vecs and the dt address-taken local; best score 62; esc369: `vel * dt` (CVec4::operator*, its `t` local is the stored dt) + Vec4LengthPlain (0x13C10 twin) instead of inline_depth(0) 62 -> 59, same as dt in its own block; left: the game's dt slot is shared with uv (both [esp+4], frame 0x4C), ours keeps them apart (frame 0x5C) - tried dt block + uv block siblings, a static inline scale helper with an address-taken param: no sharing; best score 59; esc617 59 -> 55: dt and uv in one union (frame 0x4C as the game); left: the union sits at +8 and the spilled k at +4 (game: dt/uv +4, k +0xC) and k's spill store is scheduled early; tried: union declared first/after vel/outer scope/late, k computed after dt or late (67-69), k a struct member beside the union (slots right, 62: k no longer in a register), float[2] buffer and a double member (55), operator* with u.dt (65), a `float s` param-address helper (59))
While the car's trail timer (0 .. 1.5 s) is running, spawns a spark line from last frame's
position along the car's velocity; the effect fades with the remaining time.

## 0x00186D50 FxCrashSparks

FUNCTION: 0x00186d50 (NONMATCHING esc565: vel read first into an `__m128` temp (with or without a `const CVec4 &` / pointer to def->pos) 6, so the load order does not follow the source; CVec4 value copies 109; 600 s permuter 6; only the order of the two movaps loads: the game loads car->vel (xmm1) before def->pos (xmm0), we load pos first; everything else (convention, frame, constants, loop, call) matches; tried: pos/vel statement order, scaled temp, constant folding split, dt re-read, vel-first copy (worse, 13 lines), operator-= on a newPos copy, raw _mm_sub_ps/_mm_mul_ps, Vec4Sub on car fields directly (worse); sv67_04: _mm_sub_ps with inline vel*dt, newPos=vel*dt then sub, .v copies, both decls first (all same 6), def-pointer local / vel-first assignment / car->vel*dt (worse); suspect: scheduler tie between two independent movaps, maybe a different helper shape for pos - vel*dt; esc322: the game fills the def-pointer load's latency with the vel load (load-fill, address use); vel statement first (with or without a `const CVec4 &` to def->pos) loads vel before the def pointer (26), `_mm_load_ps` both (12), `const CVec4 &` to car->vel / to def->pos in place, a `float &` to fx's dt: all 6; class: load-fill tie (esc281), best score 6)
f3a (8 forms, none kept): a `SFxFlashDef *def` / `const CVec4 *src` local with the vel copy between it and the
pos copy 26 (the def load is forwarded to its use, vel then loads before it), vel copied after newPos 23, dt read
in the product 27, pos and vel through `__m128` locals in the game's store order 6, newPos reused for the scaled
velocity 6.
While a crash is under 5 s old, leaves a spark trail along the car's path over the last frame
for each of three spark kinds; the trail fades out between 2.5 s and 5 s.

## 0x00186E70 FxBurst186E70

FUNCTION: 0x00186e70 ?FxBurst186E70@@YGXPAUCB3EffectsManager@@PAUSFxBurstReq@@@Z
h1b MATCH (106 -> 0): the velocity is a {base, scale} range (its dead base is the extra 16-byte slot), each box
has its own hi/lo pair, rng is taken right before set, the ring slot is an `index` local (its own register: the
game copies EDX to EBX for the point pointer) and the point is written as two CVec4s.
History (up to 106): (esc544 113 -> 106: the segment's velocity stored in index order seg[4..7] (the game stores v.z before the second v.y); left: frame 0xd4 vs 0xe4 (game keeps extra at the top slot 0xe0; an __m128 extra changed nothing), list->count loaded into EBX with set spilled; esc438 331 -> 153: the dead speed clamp of FxBurst182CB0 written out (LengthSq/Sqrt, result unused: the game keeps Sqrt's address-taken store) 291; vel loaded with `.v` before the switch 225; full/base through CVec4::operator*(float) (address-taken splat) 179; vb = Vec4Add(base, extra * r) 156; CONV_EXPOSE(vb) 153. Left: the game keeps pos/base/extra in memory across RandPointInRange (frame 0xe4, ours 0x94; rangeA 0x90, rangeB 0x70, extra 0xe0); tried: CONV_EXPOSE of base 175 / pos 175 / extra 156 / extra+pos 162 / all three 179, hi/lo in their own block (no change); older attempts in build/attempts/0x186e70)

## 0x001871E0 CB3EffectsManager::Func_1871E0

FUNCTION: 0x001871e0 Func_1871E0
MATCH h6b (539 -> 0): the colour spans are SFxRandRange structs set by FxSetRange(lo, hi) (hi computed first), the
exhausts an indexed array whose byte count runs down beside the index, the bones car->bones[b].row[k] at every use,
and the point / direction copies unnamed arguments, `TransformPoint(R, CVec4(list[i].pos.v))` (a named local 202, as
argument 22). TransformPoint / TransformDirection are hand-asm inlines, so the slots of their named arguments follow
identifiers and declaration forms (esc670): `CVec4 Pw; Pw = ..` 22 -> 0.
this=ECX, car on the stack, ret 4 (only caller 0x17F75E). Below an intensity of 0.01 nothing.
Otherwise, for each exhaust of the car's model (model+0x1684, count model+0x16B4, 0x30 each: point,
direction, two bone weights at +0x24/+0x28 and bone indices +0x2C/+0x2D), the point and direction are
skinned by the two bone matrices at car+0x590 (rest weight on the identity) and placed with the
car's matrix (car+0x10); three glow sprites go into glow pool [flame type] along the exhaust
direction (0.08/0.14/0.18) with colours flame*0.5..1, 0.28..0.56, 0.14..0.28 picked by a generator
seeded from fx+0x64550 (local copy; the fx state is not advanced).

`((const CBoostBar *)car->boostBar)->GetFlame(&fl, car->m_1901);`
esc459: the byte pushed as is

`CMatrix M;`
esc450: four movaps row copies (the aggregate copy was rep movsd)

`CMatrix Id;`
esc459: the identity built from g_vecX/Y/Z/g_vecOrigin, four row copies to the stack

## 0x00187BE0 FxGlowStreak

Glow streak velocity/colour vectors for 0x187C70 (.data 0x4161A0-0x4161FF; 16 bytes each).
dp1: vectors with a constructor, in the order of the addresses. The four in front of them come first: nothing reads the three of q38x.

## 0x00187C70 inline_depth

h8b: the negation in an else arm of 0x187E40, expanded in the game; the plain `-dir` is a call to CVec4::operator- in
the whole-program link (180 there and at -inlT54, 40 with this).

The distances of a point from the box's six planes (fx+0x644D0). h8b: a __forceinline of its own: written out in
0x187E40 the whole-program link (and the harness at the game's -inlT56) calls CVec4::Dot six times, 356 there and
444 in the link; plane 1 comes before plane 0, as in the game (0x188009). A loop is not unrolled the same way.

## 0x00187E40 SFxHitCar::Func_187E40

esc496: the game CALLS TransformPoint 0x13CA0 (x3) and TransformDirection 0x31330 here. matrix.h's inline asm
bodies, expanded, write ESI/EDI (`mov esi, m; mov edi, p`), so no value can live in ESI/EDI across them: `this`
was homed in EBX, and an EBX-homed param is never a register param on an aligned call edge (esc456), so the
table took EAX and `this` went to the stack (HitSound 0x186BB0 lost its MATCH). Called out of line through
these depth-0 wrappers (esc444's form), `this` arrives in EAX -> EDI as in the game (mini case
build/agent_esc496/mv6.cpp: HitSound MATCH, 1007 -> 878).
esc496: built everywhere now (was `#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)`, esc64/p565); TU build: 877
(drafts build 1006 before), HitSound 0x186BB0 MATCH, 0x1868A0 unchanged (195), conv SAME (this=EAX -> EDI).
h6b: the wrappers are gone: the plain inlines are called out of line here now, the convention and HitSound hold.
f35a (160, no change; 10 variants): source order of the case 4 / case 5 arms swapped 158 (not kept: no slot moves, two rows of
arm layout), x reads before the z read in arms 4/5 (160), `speed` reused as the amount (`speed = tbl[3]` .. `speed *= rate`,
or `float amt = speed * rate`: 161, the amount still goes to 0xf8 and the mulss operands cross), hh declared before amt (160).
Open, in the order worth trying: (1) the L call's result is read by its slot because FxTransformPointCall is a depth-0
__forceinline wrapper; the game reads through EAX, as a real out-of-line TransformPoint copy gives (compare 0x126D40, which
calls core/matrix.h TransformPoint directly and matches); (2) the game's amount is stored into 0x9c, the slot of
CVec4::Length's address-taken `r` (speed), and hh gets a new slot 0xdc; ours gives 0x9c to hh.
FUNCTION: 0x00187e40 (MATCH h15b 40 -> 0: `rate` multiplied inside each arm of the amount, not after the join, and `face` set between the box's two corners. Older: h8b 54 -> 40, and 444 -> 40 in the whole-program link (FxPlaneDots, FxNegate): the box is one struct, which gives the game's box slots. Left: stack slots of the amount (game 0x9c, the slot of Length's temporary) and hh (game 0xdc) and with them the frame, 16 bytes short; 8 forms of the amount x 6 of hh (helpers, out parameter, ternary, speed reused) 40-162. h6b 149 -> 54: TransformPoint / TransformDirection used directly, not through the FxTransform*Call wrappers (the wrappers' result was read from its slot instead of through EAX), B0 loaded first, `amt = rate * amt`. All 413 instructions are the game's; left are stack slots only: B0 0xb0 / B1 0xc0 crossed, amt 0x9c / hh 0xdc crossed, the frame one 16-byte slot short. Tried: a box[2] array 95, amt / hh / speed shared or renamed 54-77, case 4 written after case 5 52 (not landed). h5b 160 -> 149: Ul assigned, B1 loaded before B0, the pull towards the centre as `S1 += Vec4Sub(Pm, S1) * 0.2f` (no t1 / t2), `dir *= k`; 139 only with the six E[] stores in the order 0, 5, 3, 2, 1, 4 (~250 climber builds), not landed: no reading of the game's code asks for it; f34a 167 -> 160: `CVec4 L; L = FxTransformPointCall(inv, A);` (assigned: the game's return slot for
the call is a temporary at 0xe0 that the D[] array then reuses, it reads the result through EAX and stores L at 0xa0 after five of the
six dots; ours still reads the wrapper's result by its slot, `movaps xmm0,[esp+0xa8]`, because the __forceinline call wrapper's
return value is the named temporary: `L.v = ..v` is the same 160). Tried f34a: `float x0 = B0.x` read first in arms 4/5 so that B1
has the later last reference (no change: B0 0xc0 / B1 0xb0 stay crossed). w48e 219 -> 167 (413 of 413 insns): the face switch is six separate arms, each a full S1 then S2 store group
(S1.x,S1.y,S1.z,S2.x,S2.y,S2.z) with the varying value in a one-use float local (`float x = B1.x;` / y / z): this gives the game's six-target
jump table AND its shared tails (the x/y stores shared by faces 0/1 and 2/3, the z stores shared by 0..3), the shape w48c could not find
(the first draft's direct `S1.x = S2.x = B1.x` arms had no shared tails; ternary pairs gave a compare chain). Left (167): the B0/B1
slots (game B0 0xb0 < B1 0xc0, ours B1 < B0: the six E loads and the arm loads are the 48 stack-slot rows; slot order = reference count,
ties by last use: writing case 5's S2 group before S1 swaps them (34 slot rows) but loses the shared tail, 180), the t1/t2 sub order
(`t1.v = (t1*0.2f).v; t2..` before the adds: 178, worse), frame 0x144 vs 0x134, vel/temp/Pm slot order. Older: w48c 876 -> 219 (413 of the game's 413 insns; fx in EBX, face loop rolled, jump table, as the game): the cause of the whole "fx in EBX / loop unrolled" problem below was `fabsf`: the game uses core/maths.h Abs() (x87 `movss [esp+0x18]; fld; fabs; fstp; movss`) for the six E[] values and the compare loop's |D - E|; the intrinsic fabsf kept them in registers, so ours had 12 more EBX uses and an unrollable loop (876 -> 441 with Abs alone; the six `D` dots stay straight-line); then the surface byte through SFxCarSurfaceByte (xor/mov al + and 0xff, as 0x186030), surf declared before A/U/Pm (the game's prologue order, 369), S1/S2 left uninitialised (the game writes only their x/y/z in the switch arms, 315), CVec4::Dot for dir . U instead of scalar FxDot3 (222), the transformed ends written back into S1 / S2 in place (the game stores them to the same stack slots; 219), `bool flag` pushed as the byte (no setne), `int ct` with `ct > 0` (movsx/test/jle), `rate` read before the `tbl[0] >= speed` test; left (219): frame 0x144 vs 0x134 and the slot order of the vel / return temp / Pm (game vel 0x120 < temp 0x124 < Pm 0x134, ours Pm 0x124 < vel 0x130 < temp 0x134), amt/hh/speed slots (the game keeps amt in speed's 0x9c slot: renaming speed to amt moved hh into it and made the mulss operand order worse, 225), the face switch (game: six jump-table targets with shared tails `movss xmm1,[B1.x]; jmp` into common x/y then z stores; `case 0: case 1:` pairs with a ternary give a compare chain, six separate full arms give the table but no shared tails: 321 vs 315), the t1/t2 sub order (the game forms both Pm - S before either mulps); older: w43d 877 -> 876 (moved rows 351 -> 139, insns 395 -> 441 of 413): the six plane dots as straight-line statements (index 1 before 0, as the game: [ebx+0x644E0] first) and the fabs values likewise instead of a rolled loop, `rate` read before the speed ramp; the game's compare loop (face/best) stays ROLLED (face in [esp+0x5c]) where ours is fully unrolled (face in EBX); the cause is the register home: the game has fx in EBX for the whole body (every plane operand is [ebx+0x644D0+16k], `mov eax,[ebp+0xC]` loads tbl late into a scratch), ours loads tbl into EBX at entry (`mov ebx,[ebp+0xC]`) and re-homes fx in ESI after the call, so a register is free for face and VC unrolls; tried w43d: `rate` local first, six dots: the fx/tbl homes did not move; next: make fx the more-used parameter (all six plane operands and the planes[face] negate through `f` directly, not a `planes` pointer local); p565: harness-visible it differs, but then the matched caller 0x186BB0 HitSound (and the 0x1868A0/FxCar callers) lose their match: the real body is compiled with this on the stack (`push edi` after the table, no `mov eax,edi`; the game has this=EAX), also with CONV_STACK(fxArg/tblArg), CONV_STACK_ASM, and with no pin (then fx/tbl go to registers); 4 runs)
p574 (lab build/agent_p574/c, stand-in removed): ours takes fx in EAX (copied to ESI) and `this` ([ebp+8]) on the stack;
the CVec4 loads of car+0x160/0x170 are dword copies, not movaps, so the whole body allocates differently (game: this EAX
copied to EDI, fx EBX, surf ESI). Tried: no named `f` local (macro for fxArg), no named `car` local (macro for this):
no change (12/54 vs 13/54: HitSound lost). Needs the body's CVec4 copies matched first (checklist b).
esc471: the copies are movaps now (`A.v = ...->v`): 1284 -> 1144 with /DB3_FINAL_DRAFTS, conv still fx=EAX,
this on the stack, so HitSound 0x186BB0 still 9 (its call pushes this and passes the table in EAX: the conv
line says SAME because it counts registers, the caller diff shows WHICH parameter is in EAX).
esc479 (drafts build 1144 -> 1006): the speed and the six plane distances are CVec4::Length/Dot (mulps + shufps
0x39), not scalar FxDot3; the car matrix is re-read per TransformPoint. The EAX param is still wrong, and it is
the TABLE, not fx: ours tbl=EAX (copied to EDI, read tbl[0..3]), this=[ebp+8] -> EBX, fx=[ebp+0xC]. With fx
replaced by a global, `this` still stays on the stack; with the body cut after `amt`, this=ECX (VelocityAt's
register, R3 first use). Open: what in the face/transform half pushes `this` to the stack. HitSound still 9.
this=EAX (the car), fx and the speed table on the stack, ret 8. Body-scrape sparks: when the
ground surface allows them (surface +0xD) and the car is faster than tbl[0], the spark rate is
tbl[2]..tbl[3] over the speeds tbl[0]..tbl[1] (x fx+0x6457C). The car's position in its own frame
(car+0x70) picks the box face (car+0x1D0/+0x1E0) closest to one of the six planes at fx+0x644D0;
that face's edge, pulled 20% towards the car's centre and scaled by dot^4 of the up vector with
the plane, is where FxBurst182CB0 lays the sparks (callers: 0x185C75, HitSound 0x186B9B/0x186C0F).

`CVec4 A, U, Pm;`
esc471: movaps copies (`.v =`), as the game

`const SFxSurface *surf = FxSurface(((SFxCarSurfaceByte *)car)->kind);`
w48c: xor/mov al + and 0xff (esc557)

`#define FX_CARMAT (*(const CMatrix **)(car + 0x204))`
esc479: re-read per use, as the game (0x188416, 0x188431)

`float speed = vel.Length();`
esc479: mulps/shufps 0x39 at 0x187EBC (CVec4::Length), not scalar

`bool flag = *(const bool *)(car + 0x210);`
w48c: the game pushes the byte as is (no setne)

esc479: tbl is first read here, after the surface test (game `mov eax, [ebp+0xC]` at 0x187F11): declared at the
top it took the EAX param (and EDI) from `this`, which then went to the stack and cost HitSound 0x186BB0.

`float rate = *(float *)(f + 0x6457C);`
w43d: the game loads it before the speed ramp (fx is EBX throughout); w48c: before the tbl test

`if (speed >= tbl[1])`
h15b: the rate multiplied in each arm (amt then takes the game's slot 0x9c)

`SFxBodyBox box;`
h8b: one struct, not two vectors (the slot order: 54 -> 40)

`L = TransformPoint(inv, A);`
assigned, not constructed; the inline itself, no call wrapper (h6b)

`#define FX_PLANE(k) (*(const CVec4 *)(f + 0x644D0 + 16 * (k)))`
w48c: through fx at each use (a `planes` local took the uses)

`E[1] = Abs(box.lo.x);`
w48c: the game's x87 helper (movss [esp+0x18]; fld; fabs; fstp), not the intrinsic

`float dn = Ul.Dot(np);`
esc479: mulps/shufps 0x39 after the xorps negate (0x1882F1)

`CVec4 S1, S2;`
w48c: the game writes only x/y/z of each, in the arms (no copy of L first)

w48c: the game dispatches through a six-entry jump table whose arms share tails (`movss xmm1,[B1.x]; jmp` into
the common x/y stores, then the common z stores); these pairs give a compare chain (315), six separate arms give
the table but no shared tails (321)

w48c: the game transforms the two edge ends in place (the returned point is copied back into S1 / S2's own
slots at 0x20 / 0x30, and the pulled-in ends are stored there again before the dot test)

`if (dir.Dot(U) > 0.0f) {`
w48c: CVec4::Dot (mulps + shufps 0x39 at 0x1884DE), not the scalar FxDot3

## 0x00188600 FxSub188600

FUNCTION: 0x00188600 FxSub188600
esc219: MATCH once the register params vel2/tbl are declared after the stack params p/vel1 (with
vel2 first among them the stack vel1 load takes EDX and vel2 ECX, as in the game).
Maps the faster of the two contact speeds through the table (below tbl[0] nothing, above tbl[1]
the maximum, linear in between), scales by the frame time and the factor, and spawns the effect.

## 0x0018AB50 SFxFireSys::Func18AB50

h1b MATCH (213 -> 0): the tail is CStreak::AddSegment inlined with force = true (its colour copy `c` is the slot at
+0x50); the three factors are copied to locals before the products (_mm_load1_ps of each); u assigned, not
initialised; loD.w = epoch before hiB/loB (their slots no longer overlap); rng and streak set before rangeD.
History: esc557: 225 -> 213: g_fxEpoch read into a local first (the game loads 0x60DF78 at +0x48 and keeps it in XMM2
until loD.w; read where used it comes after t.lifeSpan); loD before hiD 233. Left: stack packing (game hiB at
0x50 and loD at 0x30, ours both at 0x20; frame).
FUNCTION: 0x0018ab50?Func18AB50@SFxFireSys@@QAEXPBUCVec4@@00@Z
Notes from before the match: (score 213 (w57a, no change: the three products as separate named statements `sd = d * outScale; su = ..; sv = ..` then the nested Vec4Add 218; the game stores its three operator* float temps first (outScale [0x64], w.x [0x68], w.y [0x6c]) and multiplies right to left with the vector loads late, ours loads d/up/vel early and interleaves store+mul per operand; the hi/lo slot sharing: the game shares hiB with v (0x50) and loD with d (0x30), ours shares hiB/loD with d (0x20) and keeps v at 0x60; (w49ab: hiB/loB and hiD/loD each in an inner block = 213 unchanged: function-scope hi/lo pairs already share three slots (0x10/0x20/0x40) where the game uses four (hi 0x10/0x10/0x50/0x30, lo 0x40/0x40/0x10/0x10)); esc179: Rand*InRange called directly, w/q assigned (game reads EAX), u initialised (game reads the slot at 0x18AE1D), 465->450; esc443 439 -> 310: own hi/lo pair per range with w left unset (the game never writes it) 347, q.Normalise() (the game's inline 0x11640 body) for Sqrt/1/len, rangeC.scale * r through CVec4::operator*(float), pos = d updated in place 340, CONV_EXPOSE(d) 339, v as nested Vec4Add (args evaluated right to left: vel*w.y first, as the game) 334, the list choice (t.second) inside the loop 310; left: ours keeps rangeC (base/scale) and segWidth in XMM5-7 across the Rand calls, the game reloads them from slots 0x40/0x120 (frame 0x124 vs 0xf4), which also reorders the range setup; tried: CONV_EXPOSE(loC)+(scaleC) as plain vectors 325, CONV_EXPOSE(rangeC) 336, lo/scale through a by-reference inline helper 310 (no change))
this=EAX (g_fxFireSys; the generator is at +0xF0), p/up/vel on the stack, ret 0xC. Lays g_fxFlameTune.count
segments into a streak: the start is p plus a random outward direction (a random point on a +-0.5 box,
normalised, scaled per axis), the colour field carries the velocity (outward * -1.5 + up * w.x + vel * w.y +
a small random push), the 4-vector w gives alpha (z) and the segment time (w).

`loD.w = epoch;`
h1b: written before hiB/loB, so hiB and loD get slots of their own

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`int g_trailMemorySize = 0x1AC00;`
0x003F7314 (q27x: nothing reads it)
