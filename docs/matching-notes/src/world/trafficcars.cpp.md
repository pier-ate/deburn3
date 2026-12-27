# Matching notes: src/world/trafficcars.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const float g_k3A5A58 = 0.28f;`
0x003A5A58 the largest lane offset as a share of the segment's width (q37x: the copy all code reads)

## 0x0019E6D0 CTrafficLight::Update

FUNCTION: 0x0019e6d0
Phase timer: 0 -> 1 -> 2 -> 0, skipping phases with no time set.

## 0x0019E860 CTrafficLights::QueueCars

FUNCTION: 0x0019e860
h10c 12 -> 0: the loop bound through the inline LaneCount. Older history (same blocks and order, but the int conversion of stopAt is hoisted out of the car loop, which costs a register and shifts the allocation; esc135: the lane car's `ahead` read through GetTrafficCar(last)->ahead, as the game computes the car pointer (290 -> 281); dds2: the whole body in ddc's form, 47. esc671 (47 holds): the only real rows are the lane-car read, game `movzx eax,[laneBase]; mov esi,[g_laneCars]; add eax,edi; mov al,[eax+esi]`, ours with ESI/EAX exchanged (5-byte `mov eax,[abs]`, which shifts every jump after it); tried: an inline accessor over g_laneCars (49) or over the local (47), an index local with the global (49), `*(laneBase + approach + laneCars)` (47) / `+ g_laneCars` (49), `(laneBase + approach)[laneCars]` (47))
f9a 47 -> 19: the lane byte read twice (in the test and again for the car; VC merges the loads) 35, the lane base in
an int local 19; a second block-local copy of the laneCars pointer gave 7 but is a redundant alias of the local
(not kept). Left at 7 with that copy, 3 rows:
the game adds in place and keeps the table in ESI (`mov esi,[g_laneCars]; add eax,edi; mov al,[eax+esi]`), ours
forms the index in ESI (`lea esi,[eax+edi]; mov eax,[g_laneCars]; mov al,[esi+eax]`). No change from: the index
operand order, `(lane + base)[approach]`, mixed forms for the two reads, unsigned base; worse: an index local
(35), `base += approach` (35), one read into a local (47), a slot pointer (49), g_laneCars read in the block
(14), base read before approach (14), the else arm first (26).
f38m 19 -> 12: the table pointer is a block local read from g_laneCars BEFORE approach and base (no function-level
local): the lane read matches (table ESI, `add eax,edi`). Left, 12: the loop tail picks numLanes EAX / the i offset
ECX, the game the reverse. The tail is right (and the lane read wrong, 7) only when a function-level
`laneCars = g_laneCars` exists and the block copies it: the place of the first g_laneCars reference (before the
loop or inside) decides the tail. No change (12): ++i, i declared outside, if/else instead of the continues, a
guarded do-while, `cars` / `car` / `i` declared at function level and assigned in the block; worse: the copy
after approach or base (14), `numLanes > i` (14), `i <= numLanes - 1` (28), an unsigned char i (154).
While the light is not in phase 0: on each lane, keep the queued car's distance to the line up
to date, or find the first car approaching the line that can still stop and queue it.

0x00417390: the two 4x4 coefficient tables of the cubic spline used by GetFrame (rows: t^3, t^2, t, 1 weights
for position; then the same for the derivative). Row r, column c weights point c. 16-aligned like the original:
esc62: NOT the same object as include/ai/aispline.h's g_splineBasis (0x00415BA0, read by AISplineEval 0x1792F0):
the game has two identical copies, and SplineBasis reads this one (it was named g_splineBasis here, so the
harness, which masks addresses, matched while all 32 operands addressed 0x415BA0's name).
(q34x) Vectors made by a constructor: LTCG puts them into the game's block of such objects, a brace list of floats among the plain values.

esc60: Advance holds an aligned frame (the CVec4 lane offset), so a direct call from its body re-homes the
register parameters of the callee (R11/esc44): UpdateLaneLink 0x1A0B00 lost offset=EDX/car=ESI to the stack and
CTrafficRoute::Attach 0x1A09F0 its this=EBX. Called through these wrappers (no aligned object) both keep the
game's convention, and then Advance's own `this` arrives in EAX and is copied to ESI as in the game (R3f: it
is forwarded to UpdateLaneLink's ESI parameter); before, it came directly in ESI.

## 0x0019F030 BuildRouteFrame

FUNCTION: 0x0019f030
Builds a route frame: the position row is the weighted sum of `a`'s rows, the forward row the weighted sum
of `b`'s rows (normalised); then up = forward x ref and right = up x forward, each normalised.
esc392: the header inlines (operator*(float), Vec4Add, Vec4Cross) expand at inline_depth() while each
CVec4::Normalise call sits at inline_depth(0): the pragma switches per statement inside the body, so the
game's out-of-line 0x11640 calls and its inlined vector maths come from one function. The convention
(w=EAX, b=ECX, a=EDX, out=ESI, ref pushed) needs GetFrame's call to go through BuildRouteFrameAt (R11).

## 0x0019F3B0 CTrafficCar::SettleOnLane

FUNCTION: 0x0019f3b0 ?SettleOnLane@CTrafficCar@@QAE_NXZ
f39b 34 -> MATCH: Place 0x1A03F0 takes `mode` as its LAST parameter (path, param, offset, mode) and the mode
byte is passed directly at both sites: evaluated first (right to left), it holds EAX while m_34 / pathParam load
into ECX / EDX before the pushes, and at the occ site its load stays below the path select. History:
(NONMATCHING near-miss, best 34: esc332 wrote the found loop's test `lane[..] != occ->m_49` (the game's cmp cl,dl has the lane byte as the left operand and loads lane from its stack copy first: 43 -> 34); left: the occ->Place set-up hoists the mode load above the path select (game loads it right before the pushes; mode passed directly in the call, a route pointer local, a path local: 55; the else-site form makes no difference) and the else-site Place pushes m_34/pathParam from eax/ecx instead of ecx/edx; esc258 declared i before lane (48 -> 43, now g_laneCars ESI / i EDI as the game); left: the occ->Place set-up loads mode before the path select (game after; passing occ->mode directly or a path local first: 48) and the last loop folds [esp+0x14]; older note: CTrafficRoute::Clear (0x1A0600) is this=EAX in the game but ECX in our build, so both Clear sites differ; the regalloc diff is in the lane loops (game: g_laneCars in ESI, i in EDI; ours swapped); g_laneCars index order (lane+laneBase)[i] kept; tried: lane local vs global, i declared first vs lane first (both 64), dec-before-store, do-while ancestor walk, row local, (laneBase+lane)[i], lane[i+laneBase] (all 64: the add order is canonicalised), CTrafficRoute local for Clear/Place (no change); suspect: the callee Clear's convention (fix 0x1A0600 first); best score 64)
f9a (34 holds): the game loads m_34, pathParam and mode into registers before the first push at both Place sites
(ECX/EDX/EAX at the else site), ours interleaves loads and pushes. Tried: a __forceinline PlaceCar(car, path,
param, m34) helper that reads car->mode itself at both sites 55 (else site only: 34, same code), one taking only
the path 55, float locals for m_34/pathParam at the else site in either order 34 (same code), at the occ site 55,
mode passed directly 55.

## 0x0019F560 CTrafficCar::UpdateSpeed

i9v 357 -> 320: `fr` is computed after the early return as in the game (0x19F5F0), which only pays (alone: 419) with the second
half reading its own copies of the frame and driver pointers (the game loads the frame into ESI there: 0x19FA1D, 0x19FB63) and a
counter per loop.
m7s: one driver variable for the whole function and numFlow reused for the racer count.
m11s 320 -> 249: TrafficCarGap is a plain function again (as an inline copy it clobbers every XMM register, so no zero could live in
XMM3 across its calls), and the driver escapes g_trafficFrozen (the game reads it after the m_18 store, 0x19FDEB).
m12s / m13s 249 -> 0: equal arms on c around the m_1C store and on drv around `mode = 4` and `lat`. The weight for drv must not sit on
a vector value: around the d.v statement it exchanges XMM0 and XMM1 (26-100).
FUNCTION: 0x0019f560 (MATCH m13s. History: m11s 249; i9v 320; h17c 379 -> 357 (link 462 -> 448): h16c's climbed body with both Func_111750 calls in
BrakeForRacer, now that the parameters are (mgr, other, racer, zero) as at 0x19F824 / 0x19F9EB; frame and homes of drv and c
as the game's. Left: the game keeps fr ([esp+0x14]) and both loop counters ([esp+0x24], [esp+0x1c]) in memory only; a
counter per loop 368, fr after the early return 419, references / struct members for them fold. In the link `this` is
EAX (game EDI). h13c 371 holds: the BrakeForRacer wrapper on this form 472, with the racer loop's length
called out of line as in the game 414 (the call alone 400), 396 after a climb of about 100 builds; c still takes EBX there,
the game keeps drv in EBX and c in ESI. h12c 505 -> 371: one `d` for the function, the racer count kept in numFlow, the lateral
Dot calls out of line, and the car behind read as g_trafficFrames[behind] (0x19FA31: the frame of that index, not of its
m_49). Three climbs ended at 371. w49y: wrapping BOTH Func_111750 calls in `static __forceinline void BrakeForRacer(CRacer *, CB3TrafficVehicle *)` (esc568) gives the stand-in the game's convention (racer=EBX, mgr=ESI, ret 8; one wrapped site alone changes nothing), but the score goes 505 -> 599: c then coalesces with the precoloured EBX (game: c in ESI + `mov ebx,esi`, drv kept in EBX through the loop, i and fr in stack slots, frame 0x58 vs 0x48). `inline __declspec(noinline) float LengthOf(const CVec4 &)` on the racer loop's d.Length() (the game calls 0x13C10 out of line there, expands it in the flow loop) takes the wrapped form 599 -> 531 (557 insns, game 531) but is still 26 worse than this 505 (LengthOf alone on the direct calls: 518); tsweep -inlT 40..64: only T40 moves it (521) and loses 3 MATCHes. Reverted to the direct calls; variants in build/agent_w49y/tm_wrap_lenof.cpp. esc435: 0.153846160f (2/13, pool 0x3B1E38; was the rounded 0.153846f) and `mps = m_00 * krMphToMps` named before the * 0.55 / * 1.45 (ours folded the two constants into one): 524 -> 510; instruction stream, branches and constants follow the original, but registers differ: game keeps this=EDI, driver=EBX, loop car=ESI and the frame pointer in a stack slot reloaded at each use (mine this=EBX, frame=ESI, driver spilled), has a 0x58 frame (two CVec4 temporaries) vs mine 0x48, and inlines CVec4::Length only in the flow-car loop and the behind-car block (out of line 0x13C10 in the racer loop and the owner block) while inlining Dot(forward) in both loops; tried: plain, volatile frame pointer (stack layout closer, registers still differ), fixed racer view offset)

Equal arms, here and at `lat`: no instruction and no effect, but each compare counts as one more use of
drv (EBX) or c (ESI), which gives them the game's registers (m13s).

`CTrafficFrame *frame = fr;`
i9v: the second half's own copy of the frame pointer

`CB3TrafficVehicle *&lead = drv;`
one driver variable for the whole function (m7s); from here on the car ahead

`m_18 = f * 0.285714298f;`
2/7: game 0x3B1E30 (esc308)

## 0x0019FEC0 TrafficCarJitter

`return ClampF(r, krLaneSpreadDown, krRoadEdgeC);`
(q37x) the file's constants by name: final-link.md "q37x"

`#pragma inline_depth(0)`
UpdateFrame: GetFrame stays out of line (esc550: GetFrame itself is outside the region)

## 0x0019FF80 CTrafficCar::UpdateFrame

R11/esc44: GetFrame's CVec4 locals would limit BuildRouteFrame to two scratch register params; the
game's call comes through a helper with no aligned object (w=EAX, b=ECX, a=EDX, out=ESI, ref pushed).

esc550: GetFrame out of the depth-0 region; the game calls only GetX/GetZ (0x11540/0x116D0), SplineBasis and
BuildRouteFrame out of line, through these wrappers.

## 0x0019FFA0 __declspec

h3d (3 holds, 8 forms): the square / cube stepped through a `float &` 3 or 17.
FUNCTION: 0x0019ffa0
(k2v 3 -> MATCH: t squared and cubed through tv's by-value accessors. Earlier notes: h19c: 3 after 90 more forms of that set-up, small arrays included. h10c: 3 after 41 forms of the square / the whole {t^3, t^2, t} set-up as inlines; h2d 239 -> 3: the four blended points are one array in an inner block (slots), `idx = i + k - 1; idx = Clamp(idx, ..)` on one variable (the game's dead store of idx, i spilled), `count - 1` written at each use instead of a `last` local, maths.h Clamp / vec4.h Lerp instead of the TU-local copies, t squared in place. Left, 3 rows: ours squares the copy (y in XMM1, stored after z), the game squares t itself (y in XMM0, stored before z). Tried about 150 orders of the {t^3, t^2, t} block: storing z after the product gives t in XMM1 and the lat.x store below its load (14-17))
Frame of the route at parameter t, shifted sideways by m_34: samples the lane-edge vertices of the four
path points around t, blends them across the lane, fits the cubic spline and builds the frame from it.

k2v: each power is read back through the by-value accessors (3 -> 0).

## 0x001A03F0 CTrafficRoute::Place

FUNCTION: 0x001a03f0 ?Place@CTrafficRoute@@QAE_NPAUCTrafficPath@@MMH@Z
f39b/f39c: `mode` is the LAST parameter (SettleOnLane 0x19F3B0 34 -> MATCH; this body stays MATCH).
esc395 123 -> MATCH: each neighbour link store goes through trafficlight.h's GetTrafficCar after the
explicit 0xFF test (its redundant null check keeps the `add reg,0x63DCB0` pointer unfolded; in the
second/third arms the pointer is taken before the self->ahead store), the distance pair through an
element pointer (the game's dead `lea`), `j` declared before the firstCar test, and the last loop indexed.
Puts the car on the lane of `path` at path parameter `param` (lateral offset `offset`) and links it into
the lane's car list, ordered by path parameter.

## 0x001A0750 CTrafficRoute::FindLink

h1d 93 -> 83: `l` is read inside each arm and the point table is read as table->m_08 at each use: the loop body matches.
Left: the game copies cur EAX -> EBP and loads keep into AL after _ftol2, ours loads keep into BL before the call, so
count / table sit in EBP / EBX+spill instead of EBX / EBP; `mov cx,bx; dec cx` vs `lea`. Tried, about 160 forms: cur as
ushort / int / through __int64 (115, 246), end as if/else (84-102), `table->count - 1` re-read (the game's dec, 105+),
guarded do-while (83), CONV_EXPOSE(cur), side as nested ?:, min as ?: (all 83).
FUNCTION: 0x001a0750
h3d 83 -> MATCH: (1) the clamp re-reads the member and steps the 16-bit local (`last = (unsigned short)table->count;
last--;`, not `count - 1`): the `dec cx` and every register home follow (83 -> 18); (2) the distance clamp as if / else
with a store per arm, not `?:` (18 -> 0). History: f13a 230 -> 93: `w` is read in each arm after its own 0xFF test (the game has two `mov si,[esi+edi*2]`), the isLast arm comes first with `w > back`, and p is `&points[i]` inside the loop (VC's own strength reduction gives the `sub esi,0x12` walk and frees a register: frame is now the game's `push ecx`). Left: the game moves cur EAX -> EBP after _ftol2 and loads keep into AL after the call; ours keeps cur in EAX and loads keep into BL before the call (so count EBP / points EBX+spill instead of EBX / EBP), and `mov cx,bx; dec cx` is still `lea`. Tried f13a: `unsigned short last = keep ? ..` without `end` (keep in AL, count/points right, but cur coalesces with last in ECX: `inc ecx`, frame 8: 109), `int cur` (cvttss2si, 243), table->m_08 read inside the loop (149), `last = count; last--` (same lea). Older note, esc427 230: the game clamps `last` with a 16-bit `mov cx,bx; dec cx` where ours has `lea ecx,[edi-1]`; `last = (unsigned short)count; last--;` folds to the same lea (no change, reverted); instruction stream equivalent, same shape (walking pointer p, separate points[idx] check), but register homes/spills differ: orig count=EBX, points=EBP, p=ESI, side=EDI, isLast kept in AL, frame is push ecx; mine spills count/isLast/cur (sub esp,8) and keeps side in EBP; tried: ptr-walk vs indexed, HasLaneLink helper (setne materialised), inline check, cur as ushort)
Finds the first point (searching down from the car's position) of the lane table where this lane joins
another path; *link receives that path, *dist and *pos the offset into it and the point's position.

## 0x001A09F0 CTrafficRoute::Attach

f38m/f38o: the last three rows (19) were NextTable's parameter order: declared `NextTable(bool minus, int base,
unsigned char offset, unsigned char *outCursor)` the call is evaluated right to left as offset (ECX), base (path
reload into EAX), minus last (EDX, pushed after the link is ready). Other orders: mcbo 0, cmbo 6, bocm 19
(docs/research/batches/f38m.md, f38o.md). Earlier levers kept: minus/pt/off locals for the k select (esc332).
`path` is really the junction the route attaches to (its links list nodes and the points along them).
FUNCTION: 0x001a09f0

## 0x001A0B70 TrafficCarLaneOffset

h3d 0x1A0B70, 23 -> MATCH: `gap -= m2` through a `float &` local. VC then treats the difference as a register
variable (loads it early, multiplies without destroying it), which no by-value local or helper gave. Merged-arm
forms (each m2 arm with its own result) 157-207.
FUNCTION: 0x001a0b70 (history: 23; f29a (23 holds, 29 more forms, specs build/agent_f29a/tm1.py..tm4.py, docs/research/batches/f29a.md; the w41 whole-program link also scores 23): reading of the rows: VC hoists the load of the Abs result as early as its register is free; the game's sits in XMM2 right after the fstp because d2 is still live in XMM0, ours waits for XMM0 (after the sign's first store), and the game then loads the sign into XMM0 and multiplies sign * difference without destroying XMM2, as VC does for a register VARIABLE (block 1's `over`) but never for an expression temporary. Same code (23): the difference kept in `result`, `lim2`, `param` or a function-wide `over` shared with block 1 (one statement or `= Abs(d2); -= m2`), `(a2 -= m2)` inside the product, `(Abs(d2) - m2) * UnitSignOf(d2) * 0.15f`, `0.15f * (..)`, a by-value `SignedF(sign, v)` helper, a `LaneSteer(d, m)` helper with an `over` local, the same helper with a constant dead-zone flag shared by both blocks, a pointer-cast sign that writes its parameter in one statement. Other: `(Abs(d2) - m2) * (UnitSignOf(d2) * 0.15f)` 20 but the wrong product (the constant times the sign first: not kept), `result = (..) * 0.15f; result *= sign` 31, `d2 = sign * (..)` 40, a pointer-cast sign with a `u` local 52-56, a named sign local 52, an inline-asm sign helper (mov eax / and / or) 195-220 (EAX is saved around it; the game's sign is plain C). f18b (23 holds, 16 more forms of the last product, specs build/agent_f18b/tm1.py / tm2.py): VC always computes `Abs(d2) - m2` into a fresh register and multiplies by the sign from memory (`subss xmm0,xmm1; mulss xmm0,[sign]`); the game has the difference in a register VARIABLE (XMM2, loaded while d2 is still in XMM0), loads the sign into XMM0 and multiplies sign * difference, exactly the shape of the first block, where `over` is a two-use variable. Same code (23): `a2 -= m2` as its own statement, `0.15f * (sign * a2)`, a `const float &` sign helper, a `SignedOver(d, over)` helper, `m2 = Abs(d2) - m2`. Worse: `ad` + named sign local 52 (the sign gets a second slot, frame +4), sign helpers that write through `*(unsigned *)&x` 52, `sign * 0.15f * (Abs(d2) - m2)` or a helper taking (d, m) 40 (sign body before the fabs), `d2 = UnitSignOf(d2)` 52, an in-place `ToUnitSign(d2)` by reference 38 (d2 homed in memory), `result = sign; result *= a2; result *= 0.15f` 79. What keeps a single-use difference a variable in the game is open. f16b 29 -> 23:the neighbour loop reads `((CLaneLimits *) car->m_38)->behind[car->m_47]` / `->ahead[..]` in each arm with no `t` / `idx` locals: VC hoists the two common loads itself, m_38 into ECX and m_47 into EAX as the game ((1) below is done; a `t` local alone or an `idx` local alone: 29). Left: only (2), the last product. f16b tried for it without change (same code): `float ad = Abs(d2); result = UnitSignOf(d2) * (ad - m2) * 0.15f`, `(ad - m2) * UnitSignOf(d2) * 0.15f`, the product then `result *= 0.15f` as two statements, `ad -= m2`, function-scope `over` and `m` shared with the first block; a named `sign` local 52-58. The first block's product matches because `over` is already in XMM2 for its compare. Older notes: near-miss, structure/branches/callees/x87 helpers right:orig keeps the 0.0f constant in XMM6 (hoisted) and spills result at S+8 with the Abs temp at S+4, ours result at S+4/Abs temp S+8 and zero reloaded from XMM0/memory; tried: own = *limit local, count/result declaration order, result=0 in both else arms; esc310: datacheck says the game reads 0.44704/0.12/0.15 from const objects outside the float pool (0x3A5958, 0x3A5A44, 0x384A80), but opaque nogl externs score 55-64 against the literals' 29, so keep the literals; f5b (29, no change): what is left today is (1) the neighbour loop's hoisted loads, game t = m_38 in ECX then idx = m_47 in EAX, ours EAX / ECX (`idx` declared before `t` gives the registers but loads idx first: 48 together with (2)'s one-expression form), (2) the last product: the game loads Abs(d2) into XMM2 right after the fstp, builds the sign, then `subss xmm2,m2; mulss sign,xmm2`; ours loads it after the sign's first store and multiplies by the sign from memory. `UnitSignOf(d2) * a2 * 0.15f` = same code (29), `UnitSignOf(d2) * (Abs(d2) - m2) * 0.15f` evaluates the sign first (48), an `ad` local 29, a named `sign` local 58)
Steering offset toward the closest slower car on this car's lane (and, unless one was found on the lane itself,
on its two neighbouring lanes), averaged over the cars found and clamped to +-12% of the car's m_00.
