# Matching notes: src/race/flowrecord.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

race/flowrecord. Part of crashcamera.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x00164080 CFlowRecord::Func_164080

esc593: the game's 16-aligned frames of 0x164200 and 0x166DA0 from a call-free forceinline helper, not a dead
CVec4 in the body (an __m128 holder in the whole program, esc591's 0x828F0 rule).

## 0x00164200 FlowEntryScore

FUNCTION: 0x00164200
esc287: MATCH with plain `100.0f` literals for both 0x3A2928 uses (the opaque g_k3A2928 object made
`score += k` load k into a register; a literal is added as the memory operand).
History (esc203 213 -> 14: RacerAhead stand-in with the game's body (104), no car local: e->m_car reloaded per use as in the game (68), the LapDistance stand-in clobbers XMM0-3 like the game (55), the .rdata const objects g_k38994C/3A2928/3A2808/3A340C opaque in the harness (19; mph loaded once into XMM0), pa before pb (17), one return of `score` (14); left: `score += g_k3A2928` loads the object into XMM0 and adds XMM4 where the game adds the memory operand into XMM4 (`score = g + score` same); earlier esc40: the plain GetLapProgress 0x194400 (R6e))
Scores how interesting an entry's car is for the flow camera (e=EAX, rec on the stack, ret 4).

`float mph = e->m_car->m_speed * g_k38994C;`
a value of its own: `speed * k * 2` folds k * 2 (q19x)

The contact table g_fxContactTable 0x731FC0 (SFxContactRec, fx/fxtypes.h; esc564 made it the one definition,
fxtypes.h's g_fxContacts is its +4 view).

## 0x001643B0 CFlowRecord::ApplyContacts

FUNCTION: 0x001643b0
esc562: 4 -> MATCH: the record table seen from its real start 0x731FC0 (stamp first, a g_fxContactTable symbol
the driver defines) with the two entity pointers as NAMED members e0/e1, read in source order (a = e0 first,
inner test e0 first). The same order through the e[2] array keeps the loop pointer anchored on e[1] (14-19);
named members anchor it on e0 like the game. A cast `(SFxContactV *)((int *)g_fxContacts - 1)` is 54 (SFxContactV = today's SFxContactRec).
History (esc257: ddc's split if/else inner test with two store orders, kinds computed e[1] first and tested active && b && a: 30 -> 4, registers and instruction count match; left: ours still anchors the contact IV on e[1] (ecx = c+4: [ecx-4] e[0], [ecx+4] active, [ecx-8] stamp), the game on e[0]; the game-order form (a first, e[0] tested first) is the same with the anchor unchanged, 14-19; single `||` inner test 21; earlier: index loop, count-down pointer, stamp views, SFxEnt** walk; best score 4)
For every active contact between two flow-kind objects, resets the entries whose car is one of the
pair and stamps them with the contact's leading dword (this=EDI).

## 0x001645A0 CFlowRecord::Func_1645A0

FUNCTION: 0x001645a0
h3g / h3s MATCH (79 -> 14 -> 0): the last 14 went with the CONV_STACK pins on c and d in FlowSegDist 0x164480 (a pinned
pointer parameter makes this caller's locals escape). History: (h3g 79 -> 14: the kind test is an inline bool helper (the fill then falls through,
-38; every open-coded form is clear-first), FlowSegDist's parameter order (outT, outDist, vel a, pos a, vel b, pos b)
(-13), the car read through the entry at each use (-14). Left: the vel store one row late in the fill, and the entry
loaded before the closeness in the last unrolled write-back pass; about 40 forms and AssignRef on each store: 14.
esc505 104 -> 90: the pair loop's bound is `j < m_numEntries` itself (FlowSegDist is a real body that writes only its out params, so LICM hoists the load after the n>0 test like the game; a `total` local read it before); esc505 also tried: if/else swapped, a switch on the kind (97), n++ in the fill (161), write-back without the `e` local (181, the entry is reloaded per store); old note: the game falls through into the table fill after the kind tests (ours places the clear branch first, so the entry walk is based at +0x50 not at m_car), loads the entry count after the n>0 test, and orders two loads in the write-back; tried (mvploop77): negated test, inline helper, continue, walked table pointer, pointer- vs index-based pair loop (pointers: 154 -> 44), count hoisted inside an n>0 guard, write-back through a pointer / no local; esc367: score now 104, the same at b2727769 (mvploop77) under the current harness: the 154/44 figures above are diff-line counts, not scores)
Near misses between the record's cars (this=EAX): for every pair of racing cars (kind 1..4) the
closest approach along their relative velocity; when it comes within the sum of the two squared
sphere radii, each car keeps the closest partner. Results go to the entries (+0x50 closeness,
+0x54 time, +0x44 partner); the other cars' entries are cleared. The pair loop's inner bound is the
record's whole entry count, not the number of table rows (the game reads stale rows past them).
f10a 90 -> 79: the fill writes `prox[n].field` (no row pointer local): the table walker is based at the pos
row as in the game. Left: the game lays the fill out on the fall-through (`cmp dl,4; jne clear`), which bases
the entry walker at m_car; 17 forms of the kind test (positive / negated / switch / continue / n++ after the
if / int kind / re-read byte) all give our clear-first layout; the FlowSegDist push order; two load pairs
in the write-back (stores in another order: 117).

## 0x00164830 FlowFastestEntry

FUNCTION: 0x00164830
esc314: the loop walks a view based at the entry's car member (best = t - 0x40), counts with a
copy of n (rec then arrives in EDX), and the ==4 test reads t->m_car->m_kind, not car->m_kind:
the different expression tree is what makes the game reload the kind byte.
The entry of the record whose car is fastest (above 20 in display units), among cars of kinds
1..4 that are inside the [0, 1.5) window; null if none (this=EDX).

## 0x00164A60 CFlowRecord::SumWeights

esc66 (esc44 wrapper): called straight from the aligned bodies of 0x164C80 and 0x166DA0,
CSphereQueryTree::Query 0x1BF640 lost its ctx=EDX in the final link (tools/ebxhunt.py).

## 0x00164AD0 FlowQueryCb

FUNCTION: 0x00164ad0
h1k 105 -> MATCH: the entry's score is named (`float *score`) BETWEEN the two guards. Two adjacent ifs on `live`
are merged by the compiler (the kind byte hoisted, `live` threaded); any statement between them keeps them apart
(`w = score` there 34, `f = 1.0f` there 53), and a pointer local leaves no code of its own.
History (all the forms below had the guards adjacent; mvploop79: the game calls the out-of-line CVec4::Length 0x13C10 (this=EAX) where this uses the header inline; esc382 (score 105): a LengthOf noinline COMDAT wrapper (audio/trackaudio's) gave the same 105; the game reads the kind byte lazily in each guard (`test cl,cl; je` then `mov al,[edx+0x215]` in both arms, plus a re-test of live before the second kind read) and keeps node in EBX, e in EDI (three saved registers, frame 0x14); tried: the kind test written inline in both guards (an inline helper; unsigned char for the second read; `if (live) {..}` then `live || !racer`): our compiler hoists and CSEs the one load, 129 each; best score 105. f12a: the game's first guard jumps to the FINAL `return true` (pop edi; pop esi; mov al,1), the `test cl,cl; jne` after the first kind test is the second condition's own `!live` test, and A's `je` skips it: the game's optimiser did not know `live` there, only late branch chaining did. Tried: `if (!live || IsRacer(car)) { .. } return true;` with the helper in both conditions 129 (same code as the two-guard form), the helper reading `e->m_car` itself 129, `q->m_live` re-read in every test 129, a second helper with another access width (no hoist, but the live+racer path is threaded past the second test and laid out first) 123, a switch helper (93, but a range test `jle`/`cmp 3`, not the game's 2/3/1 chain: not kept))
Sphere-query callback of Func_164C80 (cdecl): adds a node's flow weight to ctx->m_best. The owner's own
car counts 10. Other entries weigh their +0x60 score, or 1000 for racing cars (kinds 1-3) outside live
play (in live play only racing cars count, with their score); outside live play the weight also falls
off with the distance from the owner (x2 within 10, x1.5 within 20, x1 within 40, x0.25 within 100,
none beyond). A node fully inside the query (result 2) adds weight x1.2; a partly inside one adds it
in proportion to the overlap (box +0x20) over the node's diameter.

## 0x00164DB0 CFlowRay::Reach

FUNCTION: 0x00164db0
h3g MATCH (51 -> 0): the difference vectors are elements of a CVec4 v[2] (51 -> 6; as named locals VC drops the game's
`movaps xmm1,xmm2` copy and swaps two XMM pairs), and a plain indexed loop over g_flowSlots (6 -> 0).
Sums the weights of the attractors that lie ahead of the ray (this = origin) and close to it: for every enabled
slot with positive projection t on `dir` from the origin, the squared distance from `pos` and the squared
distance of the entity from the ray each give a falloff factor; the kind picks the weight (dir=ESI, ret 8).

## 0x00164FB0 CFlowRecord::Func_164FB0

FUNCTION: 0x00164fb0
esc203: the RacerAhead stand-in with the game's register params (95 -> 53), the car read before the m_keep
test (the game loads it above the branch: 53 -> 8) and the +0x54 store after m_keep (8 -> MATCH).
Per-frame update of an active record: drops the entries whose cars left the flow, scores and
re-seats the leaves of the others, advances their timers by dt and refreshes the tree weights
(this=EAX, dt on the stack, ret 4).

## 0x001650D0 CFlowRecord::Clear

`CVec4F g_414BE0(1.0f, 1.0f, 1.0f, 0.0f);`
0x00414BE0 (q38x: nothing reads it)
