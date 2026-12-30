<!-- docsplit:part 3 -->
# ltcg-matching, part 3 (archive)

Era: esc400 to esc532, dated headings 2026-11-04 .. 2026-11-06; sections 279-410 of the doc in its original order (`esc400: inlined helpers on a sub-object; out-pointer stand-ins that hide memory effects; values per case, one call (2026-11-04)` to `esc532: R11 in the driver for a "this=EAX" convention note, __m128 copies, int locals for ushort fields (2026-11-06)`).

Archived verbatim from [ltcg-matching.md](ltcg-matching.md) by `tools/docsplit.py` to keep each file under the merge gate's 1 MB limit. Citations keep naming the main file (`ltcg-matching.md "<section>"`); its [section index](ltcg-matching.md) maps every heading to the file that holds it. Do not add sections here: new sections go at the end of ltcg-matching.md.

<!-- docsplit:header-end -->

## esc400: inlined helpers on a sub-object; out-pointer stand-ins that hide memory effects; values per case, one call (2026-11-04)

1. **`add reg,K` then small displacements in an inlined copy = the helper takes a pointer to the sub-object.**
   CB3SatNavComponent::Func_DAC70 0xDAC70 expands SetPhase 0xD7730 twice; the game computes `add eax,0x20` once
   and stores at `[eax+4]`/`[eax+8]` (CFeFlashParams m_24/m_28 at sprite+0x24/+0x28), where ours folded
   `[eax+0x24]`. The out-of-line SetPhase uses `[eax+0x24]` (folded). The fix is a forceinline helper taking
   `CFeFlashParams *` called with `&spr->p` (139 -> 124). Then copy the out-of-line copy's statement form: SetPhase
   stores m_24 in each arm, and our helper's single store of an `a` temporary gave other XMM homes (124 -> 53).
   Finally the sprite pointer is a local tested at the loop head (`mov eax,[edi]; test eax,eax`, not `cmp [edi],0`)
   and used for the else arm's two stores, while the m_2c stores keep `Spr(i)` (re-read). Result: MATCH, including
   the game's `jmp head; lea esp,[esp]` loop-head pad, which follows from the code size in front of the loop (esc166).
2. **A caller that re-reads a member pointer after a callee that only writes `*out`: make the stand-in's memory
   effect unknown.** CB3TableComponent::Func_ED6C0 0xED6C0 calls FeTextCharPos 0x1C3380 and FeTextCharSize
   0x1C34A0. Both game bodies only store through their out pointer, yet the game reloads `m_18` and `m_18[i]` after
   each call. With the real bodies as stand-ins, LTCG proved the widget unchanged and kept `&m_18[i]` in ESI. One
   `*g_wild9 = 0;` per stand-in (a store through a `static int *volatile` pointer: no call, no XMM clobber) gives
   the game's reloads (140 -> 96). The game's LTCG evidently does not see these callees' writes as precisely as ours
   does. Then the two `k * 38`/`k * 19` products written inline in place of the k19/k38 locals: 96 -> 73.
3. **Per-case values with one call after the switch.** OpenDetail 0x80730's inlined switch has three
   `Setup(first, lo, hi, 0, 1, 0)` calls in our source; the game's default arm is `xor eax,eax; xor ecx,ecx; jmp`
   into the shared call, and its zero arguments are pushed from ECX. That is `int lo, hi;` set per case
   (default 0/0) and ONE call after the switch (140 -> 48). Also, of two cases with identical call tails the one
   written LAST keeps the tail and the earlier one jumps into it: the caption switch matched once case 1 was written
   before case 2 (the game's case 2 falls into the SetText and case 1 jumps back), 48 -> 33 -> 11 after a goto-shared
   tail was replaced with plain calls.

## esc401: copy kinds name the source form; two slots from one lea; temporaries in declaration order (2026-11-04)

1. **The instruction kind of each struct copy tells construct from assign.** C_vt_003A94FC::V02 0x15F0A0 (orbit
   camera Enter) had a frame 0x30 smaller than the game's. The game's tail is LookBasis 0xBFB50 writing its result
   slot (EBX = `lea [esp+0xd0]`), `m.row[3] = q` stored INTO that slot (so `m` is the slot: `CMatrix m =
   LookBasisCall(..)`), a `rep movsd` of m into a second matrix (the compiler-generated copy constructor:
   `CMatrix r = m;`), then four `movaps` rows into a third matrix that CQuatPos::FromMatrix's GetQuatOf 0x11B10
   reads (an assignment: `CMatrix r2; r2 = r;`), the pose position coming from r.row[3]. Ours had `CMatrix m; m =
   LookBasisCall(..)` (an assignment: movaps rows out of the slot) and one `CMatrix r = m`, so the copies came out
   in the opposite order. Same for vectors: `CVec4 d = live->m_pos;` copy-constructs with four dword moves, the
   game's `movaps [edi+0x30]` is `d.v = live->m_pos.v`; and the game reads TransformPoint's result through
   `[eax]` and keeps q in its own slot (`CVec4 q; q = TransformPoint(..)`, the esc179/retslot rule). 143 -> 98 ->
   73; the same three changes on the twin Update 0x15F270: 217 -> 147. Left in both: slot packing.
2. **One `lea` stored into two slots is two locals.** RenderLobbyCube 0x3FEE0 computes `lea eax,[ebx+0x580]` once
   and stores it to [esp+0x34] (XGMatrixMultiply's out) and [esp+0x3c] (the inlined XGMatrixTranspose's input).
   A second local `char *transIn = gm + 0x580;` declared after viewProjT and used only for the transpose: 139 ->
   122, and the frame is the game's 0x64. (On the twin RenderEnvCube 0x3FA20 esc386 found the same change worse,
   138 vs 103, so score it per function.)
3. **Per-call temporaries follow the declaration order.** FxInit17EE00 0x17EE00 reads three components of a
   by-value `FxEnvColour()` (`return *(const CVec4 *)&g_environment..`), one temporary per call, each a four-dword
   copy. The game's temporaries sit at +0x20 (z read), +0x30 (y), +0x40 (x) with the loads in z,y,x,w order;
   ours had y first. Declaring `ey` before `ez` (the sum stays `ez + ey + ex`): 144 -> 135.
4. **A stack `this` that survives a plain caller is the body's.** FeListScroll 0xEAC60 (game this=ESI, ret 4)
   comes out with this on the stack (ret 8). R7d says a callee-saved parameter's home follows the caller's
   alignment context, and its only caller Select 0xEAA10 is `and esp,-16`. Probe: a second call from a plain
   `static __declspec(noinline)` driver helper with no aligned object: still ret 8, so the cause is the body (ours
   homes this in EDI, reuses EDI for locals and reloads [ebp+8]; the game never writes ESI). Run this probe
   before reshaping callers.

Negative results (score unchanged, for the next attempt): CTrail::AddPoint 0x365D0 (big=ECX/height=XMM4 vs the
game's AL/XMM5) does not depend on the dead-asm pins' register (`mov edx, this` instead of `mov eax`), on
dropping CONV_STACK_THIS, or on a ternary pool select. 0x14F690's in-line CRandom steps: an inline
`StepSeed(int *)` plus the member read `(unsigned)m_randA` gave the game's `(hi + b) + lo` order (139 -> 129), but
the game's B-into-A's-register and m_randA reload for the sign test did not follow from `seed[1] = seed[0] +
seed[1]` or a helper returning `(unsigned)seed[0]`.

## esc406: fieldcheck.py --codeargs (code addresses used as data) (2026-11-04)

esc404 found by reading that 0xEBE20 passed `g_2dTextDraw[1]` (Draw2DTextShadowA 0x1C2110) as a sprite's draw
callback where the game pushes Draw2DTextB 0x1C51A0. The harness masks addresses, the harness table was `{0, 0}`,
and `--args` (esc393) compares only integer constants, so no tool saw it.

- **`python tools/fieldcheck.py --codeargs [--tu S] [--va 0x..] [--matches]`** (tests: `tools/test_fieldcheck.py`
  class CodeArgs). Per NONMATCHING function, every code address used as data on both sides: immediates of
  `push`/`mov`/`cmp` (a pushed callback, `mov [reg+k], F` = a field store such as `spr->draw = F`, `mov reg, F`),
  and 4-byte loads from an absolute address that holds a function pointer in the game (`push [0x3A7AE0]` =
  g_2dTextDraw[1]; ours through the harness map and the symbol's game address, AbsMap as in esc389). The game's
  immediates count when they are a function start (start lists, symbols.csv function rows, FUNCTION annotations,
  prototypes with an address comment); ours are mapped to game VAs through the TU's annotations, the names of the
  functions the game uses (retslot.resolve), then the undecorated name in that index (`?Draw@CFoo@@..` ->
  `CFoo::Draw`). Both listings are clipped at the next function start (disasm_func only stops at int3). Each
  reference gets a slot: (callee, n-th site of that callee, push position) or the store displacement.
  Comparison as multisets: same function and form = fine; same function, direct vs table load = TABLE; the rest
  pair by slot, then by context in address order: DIFF (another function), DIFF/T (one side a table load: the
  esc404 shape), UNNAMED (ours has no game address: a driver stub), NULL (ours has the constant 0 in the same
  slot: a zero `const` harness table folded into the push), UNDEF (game-only, and the harness defines no symbol for
  it: our push/store holds 0 under /FORCE:UNRESOLVED, read the source), MISSING, EXTRA. Hidden: count
  differences (the game keeps `mov ecx, offset F` in a register for two stores), references found inside a callee
  the other side calls instead of expanding it (game body of the callee, two levels: SetupBar/SetupPanelEx
  inlined in the game, called here), the identical-folded empty constructor 0x1A9C40 (`mov eax,ecx; ret`) the
  eh vector constructor iterator takes, integer immediates outside push/mov/cmp (0x1A4710 `add edi, 0x363C0`), and
  a slot where ours has the same integer (0x22F60 stores the size 0x20800 = CGameOptions::Apply's VA).
  Output build/reports/codeargs.tsv, about a minute tree-wide, no compile.
- **Validation.** The pre-esc404 widgets/recordlist (9d408934~1, built in a scratch harness dir: score 762 as recorded)
  gives `0xebe20 NULL 0x1c51a0 Draw2DTextB push@0xec046  ours: 0`. `--matches` over 3292 MATCH functions gives
  only UNNAMED rows (9 in 5 functions: NetSessionLobbyCallbackA/B for Func_FD710/NotifyLobbyEvent 0xFD710/0xFD720,
  LobbyStateCallback for LobbyLoginCallback 0x1BA500, DvdFFlush for the folded return-0 body 0x24B90): names
  without an address, not bugs.
- **Result at HEAD: one behaviour bug.** 0xBA1C0 CB3BackgroundComponent::Func_BA1C0 (background.cpp,
  BA1C0Sprite) gave the +0x3C/+0x40 icon quads DrawFeQuadIcon90 (0xF9650, texture 0x90); the game loads
  `mov ecx, 0xF96A0` (DrawFeQuadIcon92, texture 0x92) at 0xBA5D0 and stores it at 0xBA5D5 and 0xBA68C. Fixed, plus a
  distinct DrawFeQuadIcon92 stub in the driver; score 377 -> 377. Remaining 15 rows in 8 functions are false
  positives: UNDEF (0xA9D10/0x9CB60 g_2dTextDrawB[1], 0xEF600 Draw2DTextB, 0xD2020 cell callbacks and
  DrawFePanelEx: the source names the right function, the harness defines none), UNNAMED/EXTRA naming
  (0x98E80, 0x9D580), 0xC1BD0 (source stores DrawFeCellFitB in both arms), 0x1659A0 (FlowKindCallback passed to a
  stand-in Cast that LTCG specialised into a direct call).
- **Split lesson.** symbols.csv rows from the ps2 map can sit inside a function: 0xA1C90
  CB3OnlineLobbyPage::SetupTableData is mid-0xA1AC0 (one `ret`, at 0xA2639). Clipping at symbols.csv addresses lost
  the whole second half of 0xA1AC0; function ends now come only from the start lists and FUNCTION annotations.
- **Rule.** Give every callback a source passes a harness definition with a distinct body (ICF folds identical
  stubs into one address, so DIFF cannot be seen), never a `const` table of zeros (esc404).

## esc404: a stack param from a body with too FEW memory re-reads; const draw tables hide wrong callbacks; untrusted calls for providers (2026-11-04)

Func_EBE20 0xEBE20 (widgets/recordlist, 762 -> 224). The game takes page=ECX and keeps `w` on the stack (ret 0xC);
ours took page=EAX and w=EBX (ret 8). This is the mirror of esc402: there our body held one value too many
(a hoisted `m_cc`); here it held too few memory accesses. The game's body re-reads the widget rows at every use
(`mov eax,[ebx-4]` for w+0x80+i*12 after each store through another pointer, `[ecx-0x14]` for the node row),
builds every position as a by-value CVec2 operator temporary (`CVec2(left, y + 3) - size * CVec2(0, 0)`,
`off = spr->size * CVec2(0.5f, 0.5f)`, `node->pos = spr->pos + off`, `spr->pos = CVec2(0, 0) - off`: each
result goes through a stack slot and two integer moves) and expands CGt2dFrame::AddChild in place (a
`static __forceinline` copy of the 0x1C1530 body with the parent stored first, the per-TU FeAddChildInline
that 13 widget TUs already carry). Our draft kept `a`, `b`, `n1`, `n2` in locals and wrote scalar float
statements: with fewer loads and no temporaries the allocator had room for `w` in EBX. Writing the
member-re-read form put `w` on the stack (544, then 251 with the inlined AddChild); the last step to page=ECX
was the owner select as a ternary (`d4 ? d4 : d0`, one store after the join, esc402): the if/assign form
stored per arm into ECX and pushed page into EAX. Further: uv0/uv1/pivot/anchor.x as CVec2 locals set once
before the loop (the game copies them memberwise from their slots into each sprite: the stores are hoisted
only because they are declared outside the loop), and `float left = g_fe_571B24` before the loop with the
global ESCAPED in the driver (the game keeps it in XMM7; unescaped, LTCG re-reads the global at the use and
the local costs nothing: 251 -> 237). Declaring `left` first was worse (245): the remaining difference is the
choice of which of five invariants (0, 1, 0.5, left, x0) loses an XMM register, plus `i` vs `owner` in EDI.

BEHAVIOUR FIX found by reading the operand, not by a tool: the game pushes the immediate 0x1C51A0
(Draw2DTextB) as the label sprite's draw callback; ours passed `g_2dTextDraw[1]` (Draw2DTextShadowA,
0x1C2110). The harness defined `const g_2dTextDraw[2] = { 0, 0 }`, so our build pushed the constant 0, an
immediate that fieldcheck --args and datacheck cannot pair with an address. Rule: a harness that defines a
const function-pointer table as zeros hides which entry (or which direct function) the source names; give
such tables distinct stub entries (as render2d/sprites/C_vt_003AB5D0 do), and treat a `push imm` of a function
address in the game where ours pushes 0 as a wrong callback.

Caller effect: FeListScroll 0xEAC60 went 417 -> 437 with the callee's right convention (ours now homes `cur`
in EBX from entry, frame 0x94 vs 0xa4). Kept: the callee gained 538.

C_vt_003ABEE4::Activate 0x7BE00 (149 -> 52): alignscan says realign8+pad (a provider: `and esp,-8`, `push ecx`
pad, every call aligned), ours had no frame at all, kept a zero in EBX and `this` in EBP. The driver called
Activate directly from HarnessEntry, which made it AE (no realign). Calling it through
`ALIGN_UNTRUSTED_CALL(g_ee4Screen.Activate())` (align.h) gave the game's prologue, this=EBX from [ebp+8] and
immediate zero stores; the rest is scheduling. Check `python tools/alignaudit.py <src>` for AND-MISSING on
every NONMATCHING provider before register work: the zero-register and `this` homes follow from the frame.

DrawFeIconBox 0xED280 (96, unchanged): separate `CVec4 white` / `CVec2 at` locals give the game's frame size
(0xc4, the Vec4Min result then shares `at`'s dead 16-byte slot) but a worse slot order (121); the one-struct
form stays the best score. MSVC canonicalises `a + b` / `a * b` of two CVec2 memory operands: swapping the
operands in the source did not change which one is loaded first.

0xE0080 (no edit): the `&m_isVehicle` value is stored into the second dword of the first GetLayoutPointAt
result slot in BOTH arms (and pushed as an extra cdecl argument in the reverse arm), but not for the later
calls, so it belongs to the temporaries passed to FeSlotSlideTo/From, not to the callee's declaration.

## esc403: memset intrinsics do not feed the zero register; tail-merged return blocks (2026-11-04)

**Small memset blocks.** C_vt_003B122C::Init 0x17D790 (149 -> 12). The game's per-player loop clears a 3-byte
flag group twice as `mov ecx,ebp; xor eax,eax; mov word ptr [ecx],ax; mov byte ptr [ecx+2],al` (x2), with a fresh
`xor eax,eax` right after `mov eax,9` and a pointer copy into ECX. That is the inline expansion of
`memset(p, 0, 3)`: the intrinsic makes its own zero and its own destination register. Our source wrote the block
by hand (`*(short *)p = 0; p[2] = false;`), and those four zero stores pushed the function over esc50's
">= 4 zero stores" threshold: ours had a function-wide `xor ebx,ebx` (`push ebx` in the prologue, `bl`/`bx` in
every store), and the loop walkers were moved off EBX/EBP. With two `memset(m_flags3[k], 0, sizeof m_flags3[k])`
calls the EBX zero disappears; the first loop then zeroes through a per-loop hoisted EDX (`mov [ecx-0x108],edx;
mov [ecx],edx`, byte store as an immediate) and the tail through `xor edi,edi`, exactly as in the game. Left: the
mode-object reloads before the three vcalls pick EAX where the game picks EDX/ECX (12; inverted if/else 46).
Signature to look for: a `xor eax,eax` rematerialised in the middle of a block next to word/byte stores through
a register copy of a pointer, in a function whose game version has no callee-saved zero register.

**Tail-merged return blocks.** CNetSession::IsClockStable 0xFE6F0 (36, unchanged). The game keeps the shared
`xor al,al; pop esi; ret` block right after the first `jge` and has the two later float `ja`s jump back to it.
Ours sinks the merged block to the end in every form that merges it (if/else, early return, two ifs, goto to a
label inside the early block: all 36). With `return !(avg > .05f || avg < -.05f)` the two returns differ (int
form) and are not merged: the early `return false` then stays inline (54, other rows worse). So the position of a
merged block follows the merge, not the source position of its first copy; the game's layout needs a form that
merges into the early copy, still unknown.

**Negative results.** OpenDetail 0x80730 (11): as a member `bool CDetailView::Open(int a, int b)` the homes stay
swapped (this=EAX); CONV_STACK_THIS sends `a` to the stack as well (75), so in ours `a` is a stack param on its own
merit (R2), while the game gives it EAX. The SetCurrentScreen inline (screenmgr.h) is the same code as the
open-coded block. DrawCollisionTris 0x116E30: moving the colour g/a stores into the loop (to get them sunk past
the loop guard by store hoisting) keeps them in the loop (156 vs 145).

## esc402: a stack `this` from one hoisted member load; explicit switch cases; macro vs function arg order (2026-11-04)

FeListScroll 0xEAC60 (widgets/recordlist, 0x94F bytes) came out with `this` and `cur` on the stack (ret 8, `this`
homed in EDI and reloaded from [ebp+8]) where the game has this=ESI for the whole body (ESI never written or
saved; `ret 4`). esc401 had shown it is a body effect (a plain noinline driver caller gave the same). The
bisection: `#if 0` around switch cases, re-scoring the convention line of `harness.py --show`: with only the
mode 3/4 case `this` became a register param; adding mode 0 alone put it back on the stack. Mode 0's loop
held a `char *buf = Raw<char *>(0xCC)` local hoisted above the loop (and a `dst = buf + k*0x20` pointer),
which the game does not have: it re-reads `[esi+0xcc]` at every use (`mov eax,[esi+0xcc]; add eax,ebx`),
three times per iteration. One extra long-lived value in a loop that already used EBX/EDI/ESI was enough for
LTCG to give up the register `this`. Writing the cell address as an accessor (`ListCell(this, k)`) in all
three record modes: convention SAME, 949 -> 527.

Rule: a param that our build puts on the stack while the game keeps it in a callee-saved register is a
register-pressure verdict on the body. Look for values the game re-reads (a member or global loaded at each
use) that our source caches in a local, and bisect by case/block with `#if 0` to find the block that flips it.

Other levers from the same function:
- `switch (m)` with a 5-entry jump table and `cmp eax,4; ja exit` where entries 3 and 4 point at the same
  block: the source has `case 3: case 4:`; `default:` gave a compare chain and also ran the block for every
  other mode (behaviour fix, 1190 -> 949).
- The one-line `LS_SIGNED(dst, val)` statement macro fixed `p = dst; v = val` order; the game reads the value
  first (`mov ecx,[rec+0x18]` before `mov eax,[esi+0xcc]`). A `static __forceinline` function evaluates its
  arguments right to left: value first (513 -> 500).
- Record loops: the game's loop pointer sits at row+0x13 (`lea ecx,[edi+0x13]`, fields at [eax-1], [eax],
  [eax+5]) in modes 1 and 2. A typed `const SResultRow *rows = ...events[idx].results.rows;` indexed
  `rows[k].colour`/`rows[k].name` reproduces it in mode 2 (494 -> 417), mode 1's `SRecordRow` the same
  (500 -> 490); the full `((SRecords *)&g_progress)->events[idx]...` expression per access was worse (506).
  include/profile/records.h's SResultRow got its fields (name, car, colour, value, name2; layout unchanged).
- Mode 2's default-name arm stores no `frames[k] = -999` (0xEB133-0xEB13E): behaviour fix.
- Neutral: declaring the six arrays at the top or in reverse order (slot order did not move at all);
  worse: moving `m_5c = spr` above the `anchor` CVec2 in ListPanel (462).
- Caller Select 0xEAA10 139 -> 136 from the callee's convention alone.

0x1489B0 (audio/trafficaudio, CAmbientSlot::UpdateDoppler): the game loads `r->m_driver` once right after the
`r->m_dc = dist` store (`mov edx,[eax]`) and uses it for m_speed, m_pos and m_at; a `Driver *drv =
r->m_driver;` local at that point gives that load, EBX for the pos copy and the third callee-saved push
(145 -> 109). A `const float *pd = &dist` for the `_mm_load1_ps` was neutral.

## esc405: a spilled result flag means one shared exit; ECX stand-ins; dead stores that disagree per caller

**One `return flag` at the end (0x1A9600 ApplyNiceOncomingBehaviour, traffic_005, 152 -> MATCH).** The game
stores `mov byte [esp+0x13],0` at entry and its failure exits read it back (`mov cl,[esp+0x13]`), falling into
the success path's own exit block (`mov cl,1; ...; jbe exit; ...; exit: pop edi; mov al,cl`). That is a phi at
one exit, not early `return false`s: the source had `bool dodged = false; ... if (!ok) goto done; ...
dodged = true; if (..) StartHorn(i); done: return dodged;`. The flag is live across the GetFrame call, so MSVC
spills its 0 instead of rematerialising it. Early `return dodged;` statements fold to `xor al,al` per exit;
neither `bool dodgedSlot[1]` nor CONV_STACK(dodged) changed a byte (96 both). The same function's other levers:
- the `side` test the game writes as `comiss side,[-20]; jbe fail; comiss 20,side; jbe fail` is
  `if (!(side > -20.0f && side < 20.0f))`, not `side <= -20 || side >= 20` (`comiss -20,side; jae`): 50 -> 38;
- `lea edi,[edi+ebx+0x30]` and later `movaps xmm1,[edi]` = a `const CVec4 *racerPos = &racers[i].pos;` pointer
  (the old note's "racers[i].pos instead of the racer pointer: worse" was measured with the wrong GetFrame
  convention): 38 -> 1;
- the frame (0x68 vs our 0x78) = the GetFrame out-local is a CMatrix: GetFrame 0x19FFA0 writes only `out->m`,
  and the game reserves 0x40 bytes, not the 0x50 CTrafficFrame: 1 -> MATCH. Caller 0x1A9170 60 -> 38.

**ECX for a stand-in's `this`.** The GetFrame stand-in read `this` after its opaque `g_fp()` call, so LTCG gave
it ESI (callee-saved); reading the fields first gave EAX (R3, first scratch); `g_sink = 1 << (int)this;` as the
first statement (a shift count must be in CL) gives ECX, the game's register. 0x1A9600 152 -> 96 from the
stand-in alone (harness/traffic/traffic_005.drv.cpp).

**Dead stores can disagree between callers of one callee (0x142990, audio/trafficaudio).** The game keeps every
overwritten CSoundParams default in AmbientLoopStart (xyz = FLT_MIN, m_sound 0 through an EBX zero, looped 0,
volume, min/max distance), i.e. params escapes there (esc21), but AmbientSlotStartA/B 0x147EA0/0x147F90 in the
same TU, also calling Play 0x1CD8D0, drop theirs and need a non-escaping Play stand-in. Making the stand-in
escape (`g_abEscapeParams = params`) took 0x142990 150 -> 50 and cost both MATCHes, so it was reverted. Since
escape is flow-insensitive, something in 0x142990's own body must expose `&params`; not found yet.

**Smaller ones.** 0x1C99D0 FindBankSound 149 -> 133: the game's 64-bit compare starts `cmp keyhi, ekeyhi`
(key first), which is `if (key < ekey) .. else if (key > ekey)`; `ekey > key` puts ekey first (135); and
`if (!target || !entries[0x3A9]) return 0;` with the count read after gives the game's single early-exit block
(133). 0x1B2CE0 Utf8ToUnicodeChecked 153 -> 99 with esc68's `kTrailingBytesForUTF8[(UTF8)*src]` index.

## esc408: a call inside another call's argument list; a register param chosen by the callee's body; symstarts.py (2026-11-04)

**A call the game makes BETWEEN the pushes of another call is written inside that call's argument list.**
FlushLink 0x1A6A30 (src/world/trafficsystem.cpp): the game pushes SpawnOnLink's last five arguments
(arg[2], arg[1], arg[0], m_times[link][type], nodeValue), then calls CCurve::ParamAt 0x19E160 (path in EAX, param
in XMM0), then pushes its XMM0 result and the remaining arguments (0x1A6AC3..0x1A6AFA). MSVC evaluates the
arguments right to left and pushes each as it goes, so a call that sits among the pushes is an argument
expression; a `float t = path->curve.ParamAt(ev->param);` local put the call before every push (163). Written
inline: 163 -> 103. Signature: `call` with pushes on both sides that belong to one later call. Also: a value the game
derives with a compare on MEMORY (`cmp byte [esi+0x18],4; setne`) while it loads the same field into a register
separately (`movzx edi,[esi+0x18]`) is computed from the field, not from the register local (`mask` from
`ev->type` declared before `int c0 = ev->type`): 103 -> 101.

**Which of a callee's params gets the register is decided by the callee's BODY, so a wrong register at a call
site can be the callee's fault.** FxUpdate_1839E0 0x1839E0 (src/fx/effectsmanager.cpp) kept fx in EBX for its whole
body; the game keeps fx in its stack slot and loads car into EBX per switch case. Cause: FxCarEffects185360
0x185360 is called `push 1/0; push fx` with car in EBX (its body reads [ebx+0x160] first), but our draft of it
(same TU, so LTCG chose from its body) gave EBX to fx and took car on the stack. CONV_STACK(fx) in the callee
moved fx to the stack but car did not take the register (it stays [ebp+0x10]: 158 -> 152); declaring the callee
(car, fx, player) gives the game's stack order fx, player and 154, with car still on the stack until the
callee's own body is closer to the game (its draft scores 2032). Check `conv callee` lines of `harness.py --show`
*and* the pushes: convprobe reports a register param of an aligned-frame callee by its first read.

**Smaller ones.** RoadLinkReaches 0x178630 157 -> 125: the game's two walks are plain loops (`while (id != 0xFF)`
with a break for the blocked link-0 walk, `for (;;)` returning false for link 1), not done-flag loops; the
loop-invariant `seg->m_track->m_nodes` is a local above the loop (the game's [esp+0x14] reloaded at the latch),
while link 1 re-reads it through seg (ours CSEs it: the remaining difference). Construct 0x17E8A0: a colour
scale written as a struct returned by value and assigned costs 161 -> 581 (four dword copies through a temporary).

**tools/symstarts.py** checks every `func` row of config/symbols.csv against orig/default.xbe: a row that is no
known start (Ghidra's functions.csv, function_starts_vtable_agent.csv, `// FUNCTION:` annotations) is
MISALIGNED (not an instruction boundary of the containing function's linear disassembly), MID (a boundary inside
a function, not after ret/jmp/padding), FALLIN (a Ghidra-only start where the previous function falls through:
a false split), MERGED (a boundary after ret/jmp/padding inside a Ghidra function: a real start Ghidra merged),
GAP-PAD / GAP-RET (outside every Ghidra function after padding or a ret/jmp: library code such as DSOUND is packed
without padding). On 2026-11-04 (after esc406 dropped 0xA1C90): 2813 START, 23 GAP-PAD (D3D render-state
setters 0x354980.. and 0x34E530, 0x3574A0, cilmatch rows), 3 GAP-RET (0xFD7D0 HandleFD7D0 after `ret 4`,
0x94DD0 LobbyAddDone after `jmp`, 0x2F8CA1 ApuInterruptDpcRoutine after `ret 4`), no MISALIGNED/MID/FALLIN.

## esc407: an unsigned short register param goes to the stack; index-form reads escape CSE; in-place float helpers (2026-11-04)

**A small-integer param that the game's LTCG-custom body uses unextended is `int`.** CRoadSeg::FindFreeRoadNode
0x18E2F0 (src/vehicle/vehiclemodel.cpp): the game takes node=ECX, this=EDX, ret 0x10 and indexes with ECX directly
(`lea esi,[ebp+ecx*4]`, no movzx). Declared `unsigned short node`, our body read it as `movzx ecx,word [esp+4]` and
LTCG left it on the stack (ret 0x14) whatever the body did; `int node` gave the game's convention at once (72 -> 27).
The callers (0x1709F0 in src/ai/b3aicar.cpp, the MVP-only 0x18C940) pass their int node WITHOUT the old
`(unsigned short)` cast, so they emit no movzx either: 0x1709F0 stayed MATCH. (esc293 had tried `int node` but kept
the casts at the call sites, which cost 0x1709F0 a `movzx ecx,si`.) Signature: convverdict DIFF with ours one
stack dword more, and a `movzx r,word [esp+k]` as the body's first use of that param.

**Before that, in the same body (146 -> 72):**
- the esc405 shape for a search loop: the game stores `found` (0) into flag's dead arg slot and the loop exit reads
  it back (`mov al,[esp+0x1c]`) while the early exit returns `mov al,cl`; ours folded to `xor al,al`. Source: `found
  = true; break;` on success, then `if (found) { *outSeg = s; *outNode = nextNode; } return found;` with `s`
  declared above the loop (146 -> 112). The success stores and `mov al,1` still come out as their own tail.
- MSVC does not CSE `g_roadSegs[next].m_track` (scaled-index addressing `[ebx*8+0x60ea30]`) with `s->m_track`
  (`s = &g_roadSegs[next]`, `[ebx+4]`). The game reads the node flags through the index form at the loop head
  and re-reads `s->m_track->m_nodes` at the latch after a read-only callee (IsRacerIdFree 0x18E2A0; rocallee
  SAME-RO); ours, with both through `s`, kept the head's pointer across the call: write the head read in the
  index form (112 -> 87). Same symptom as esc408's RoadLinkReaches 0x178630 latch re-read (untested there).
- `int dir = !flag;` before `nodes = m_track->m_nodes;` gave the game's entry (`xor eax,eax; test bl,bl; sete al`)
  and moved our `this` out of EAX (87 -> 72).
- A third harness call site (the game has three) changed nothing here: the convention came from the body.

**An inline float helper that returns its modified argument (`h = Boost(h, s)`) costs a fresh XMM for whatever
follows; one that updates the caller's variable through a reference keeps it in place.** CMenuInput::Update
0x19A10 (src/input/menurepeat.cpp): after StickBoost the game clamps h in XMM1 itself (`movaps xmm1,xmm0` in the
-1 arm); ours copied h to XMM0 before the branch, which pushed every later XMM number up by one. `static inline
void StickBoost(float &digital, float stick)` called as `StickBoost(h, sx);`: 109 -> 28. Also: the second clamp
written `if (v < -1 || v > 1) v = v < -1 ? -1 : 1;` re-tests; the game's is `if (v < -1) v = -1; else if (v > 1)
v = 1;` with both arms tail-merged through one constant register (154 -> 109).

**Not solved (notes in the source):** FeTextRectsB 0x1C4FA0 152 (n and ctx swap EAX and the arg slot); the
FormatWithText-style ordering items of 0x9D580/0x8E8D0 were not reached; Func_2A180 0x2A180 155: removing the
`volatile` from the mode param puts mode in ESI as in the game but loses the game's four -1 registers (166), and
a payload store loop (197) fully unrolls through one register; CNetSession::Func_1B7AB0 0x1B7AB0 153: the game
hoists `mov dl,1` and tests `test byte [m],dl` / clears `and byte [m],0xfe` in memory (untried lead: the test
written against a non-constant mask variable).

## esc409: one local per index offset (rematerialised, not folded); escaped globals keep a store first (2026-11-04)

**An index the game computes as `lea ecx,[reg+k]; shl ecx,4; lea edx,[ecx+base+4]` (the +k NOT folded into the
displacement) is a named local `int layerK = layer + k;`, one per offset.** CB3VOptionsSelectComponent::Release
0xF0910 (src/frontend/widgets/voptionsselect.cpp) frees four item columns on layers +1..+4 through the inlined
FeFree (`&m_layers[layer].blocks`, 16-byte elements). Written as `FreeInline(p, layer + 1)` MSVC folds the +1 into
the address (`shl; lea [ecx+edx+0x14]`) and, with nothing to hold, homes this/layer differently (this=EBP); with
`int layer1 = layer + 1, layer2 .., layer3 .., layer4 ..;` declared at the top, the spilled one (layer2) gets its
stack slot and the others are REMATERIALISED from the layer register at each use as `lea ecx,[ebp+k]`, which is
the game's code, and this goes back to EDI: 164 -> 20. Shift arithmetic in a local copy of the helper
(`(char *)m_layers + (layer << 4)`) still folds (164, tested). The game's E3980 sibling (`rowLayer*16` hoisted,
+4 in the loop lea) is a related but different case (90, untested with this form).

**A plain global the game loads AFTER a member store (`mov [edi+0xa],bl` then `mov eax,[g]`) while ours hoists
the load above the store is address-taken in the game:** escape it in the driver
(`void *volatile g_escape4C8[] = { &g_feScreenPhase };`, the same as eventsummary.drv.cpp); then put the store
right after the first statement the game schedules before it (`int layer = m_layer; m_active = false;`): 20 -> 4.

Negative results: CSurfaces Func_114730 0x114730: `do { if (!(mask & bit)) break; bit <<= 1; } while (++i < 16);`
is the game's loop shape but moves slot ESI -> EBX (196 vs 159 kept); `while (i < 16 && (mask & bit))` unrolls.
SampleLight 0x19D400: `(c-a)*v + ((b-a)*u + a)` builds the same code as base/s/t temps. CastWheelRay 0x123790:
`this` on the stack in ours is body-driven (driver entry removal and the caller's CONV_STACK_THIS: no change).
CMaskScreenView::Func_87600 0x87600: dropping the `items` pointer local (cast at each use) frees the bit register
(161 -> 155); the hoisted constant 8 (EBX) is left.

## esc410: member displacement folded into a scaled index; inline pops that return 0; bool locals (2026-11-04)

**A field displacement folded INTO the scaled index** (`lea edx,[ebx+ebx*2+0x21]; mov eax,[esi+edx*4]`, no
displacement) is a pointer table indexed from `this` with the constant inside the index:
`((CFeSpriteDef **)this)[band * 3 + 0x21]` (0x84 = 0x21*4). Every struct or array form off a `this+0x80` base
(`bands[band].bar` on a `SGoalBand *`, a flat `CFeSpriteDef **bands = &Raw<..>(0x80); bands[band * 3 + 1]`)
folds the constant into the displacement (`lea edx,[ebx+ebx*2]; mov eax,[esi+edx*4+0x84]`). The same function's
`[esi+edx*4+0x80]` icon read stays a struct/array read (C_vt_003AB520::Slot0 0xEA220 145 -> 110). The mirror of
esc409 (+k kept outside the scale = a named `layer + k` local).

**Two induction variables in a short scan** (`cmp byte [eax],0; inc ecx; inc eax`) come from the index form
`g_savedGoalMet[n * 5 + i]`; the hand-written pointer walk (`for (; i < 5; i++, met++) if (!*met)`) is the one
that collapses to `[eax+ecx]` (0xEA220 107 -> 100). A `char` local the game tests as `test cl,cl` and compares
as `movsx edi,cl` is `char`, not `int` (110 -> 107). A by-value `CVec2(w + 1, w + 1)` the game builds (and
spills) BEFORE an earlier statement's stores is a named local declared above that statement (100 -> 52).

**An inline pop that returns 0** (`cmp eax,ebx; jne L; xor eax,eax; jmp tail` with the found block already in
EAX) is its own `static __forceinline CFeBlock *Take(list) { if (!block) return 0; ...; return block; }`: the
explicit `return 0` re-zeroes EAX, where one inline with `if (block) {...}` around the unlink falls through with
no zeroing. Keep the list head in a local (`CFeBlock *used = list->used;`, no re-read after the block->next
store) and the empty test first (`if (!used) block->next = 0; else {..}`): Rebuild 0xDD250 154 -> 96 -> 74.

**`setne al; test al,al; jne` inside a pad scan** = `bool pressed = false; if (p) pressed = p->rep[n].pressed != 0;
if (pressed) ...` (as messagereply.cpp's matching loops), not `if (p && p->rep[n].pressed)` (Slot0 0x9D580
140 -> 97). Three if/else arms that each load a string into EAX, ECX, EDX in turn and share one push tail = one
call per arm (`if (..) F(a, ..); else if (..) F(b, ..); else F(c, ..);`), not a `text` local or a ternary
argument (97 -> 95).

**A stand-in whose game body keeps a caller register** (xmmclobber --gp: 0x1B81B0 game clobbers eax/edx only;
the caller's `mov edi,ecx` after the call): a register-only leaf loop that reads `this` each iteration (so ECX is
not strength-reduced into a pointer) plus `PIN_METHOD` so LTCG keeps `this` in ECX (unpinned, the body moves
`this` to EAX/EDX and a sibling MATCH is lost). Faithful but score-neutral here (95 -> 109 overall, because the
2-byte `mov edi,ecx` shifts every later jump while the FormatWithText difference is left).

Negative results: eatos 0x8E8D0 moving the `badmail:` block after `check:`/return in source builds identical code
(block order is the compiler's); C_vt_003AB4D0 0xDD250 a `*(short *)(this + 0x252) = 12` store (other type than
the `unsigned short &Count()` read) still forwards 12 into the loop guard.

## esc411: indexed arrays, not hand-walked pointers; recomputed loop bounds; inline wcscat shape (2026-11-04)

**Hand-walked pointers and offset counters cost the callee-saved homes.** CVehicleSoundBank::Play 0x149510 walked
`Stream **sp = r->streams; ... sp++` and `unsigned off = 0; ... off += 16` beside `i`. The game: `lea ebp,[esi+0x68]`
/ `add ebp,4` in EBP all through, `this` in ESI with a spill around the inner channel loops (where ESI is the
counter), `off` initialised AFTER the zero-trip `jbe` (inside the push block), `i` before it. Ours gave `this` EBP
and spilled `sp`. Writing `r->streams[i]` at every use (the compiler's own induction pointer outranks a named one)
took 157 -> 22, `entries[i * 16 + 0xD]` instead of the counter put the strength-reduced IV in the preheader
(22 -> 14). A count read `mov al,[eax+0x2c]; movzx edi,al` (byte load, then a separate extend) is an
`unsigned char n` local compared against an int counter (170 -> 157). Rule: when the game has a register stepping
by the element size that no source variable explains, write the array index, not a pointer local; when a byte
counter's zero store sits after the loop's zero-trip test, it is `i * k`, not a second counter. Left (14): the
tuning-tail constant preloads (source order of the stores does not move them: same 14).

**A loop bound the game recomputes while the body indexes with a register.** SetupSingleRace 0x5F0A0: the game
holds `slot = m_used + i` in EDI (`lea edi,[eax+ebp]`, `test edi,edi`, `[ebx+edi*8+0x80]`, `m_colours[slot] =
best` after the loop) but builds the j-loop's down-counter from `mov eax,[ebx+0x14]; add eax,ebp` again. That is
`for (j = 0; j < request->m_used + i; j++)` with `slot` used only for the indexing (160 -> 122); `j < slot`
copies slot into the counter and changes the allocation. Also a stand-in convention fix: PickEventCar 0x5EC40
takes request on the stack (`push ebx` at both sites) and the driver's stub took it in EDX: `CONV_STACK(request)`
(172 -> 160, picks back to ESI as in the game). Left: one EDI/EBP swap (stage/slot vs i), permuter.

**Inline wcscat with a global source** (0x84570, three line-break appends): the game sets the source pointer
first (`mov ecx,0x3EAFE0` BEFORE the end scan `mov eax,edi; add eax,2 ..`) and copies with two walking pointers
(`mov dx,[ecx+2]; add ecx,2; add eax,2; mov [eax],dx`). The header `WStrCpy` gave the `sub ecx,eax` offset form
here; `const UTF16 *src = g_lineBreak; while (*s) s++; *s = *src; while (*src) *++s = *++src;` gives the game's
(166 -> 104; declaring `src` after the scan: 66). Then `g_textBank`, which the game re-reads after every inline
copy (stores through `UTF16 *`), was CSE'd into ESI in ours: escape it in the driver (esc409's rule; 104 -> 49).
And a CVec4 colour whose x/y/z the game stores from the splat BEFORE computing w (`movss [esp+0x30..0x38],xmm0`
then cvtsi2ss/mulss/subss) = `color.x = color.y = color.z = one` first, `color.w = one - k*d` last, not a
`float a` computed above (49 -> 17).

Negative results: 0x38D10 Render_Begin `CVec4 negCol = -col` direct or assigned builds the same 174 as the
NegatedColour helper (the operator- temp still shares lightB's slot); 0x103950 `{ }` blocks round the Vec4Max /
Vec4Min statements leave the asm temps in two slots (game: one shared slot 0x50), 174. IntToWStr stand-in in
soundtrack.widgets.cpp: a shift-count body (`<<` and the shared common/inttowstr_leaf.h `>>`) and `value / 10`
both move `value` to the stack in this TU (17 -> 30..54); the old body keeps EDX (game ECX).

## esc412: CVec2 temp-then-copy, per-arm calls give the packed frame, push-driven 0x10 shifts (2026-11-04)

**A float pair the game stores to one stack slot and then copies by dwords to another** (`movss [esp+0x30],xmm0
.. mov edx,[esp+0x30] .. mov [esp+0x38],edx`, reads later from the copy) is a CVec2 declared, then assigned from a
temporary: `CVec2 v; v = <CVec2 expr>;`. Draw2DTextBoxA 0x1C2BC0: `CVec2 scale2; scale2 = spr->size *
ctx->invSize;` plus `CVec2 origin(0.0f, y)` scoped in the draw block (134 -> 43). The same shape was what esc398
read as "helper param homes" in Func_C0230 0xC0230 (`movss [esp+0x10],a-b; mov edx,[esp+0x10]; mov [esp+0x20],edx;
divss xmm0,[esp+0x20]`): `CVec2 v; v = CVec2(a, c) - CVec2(b, d); k = 1.0f / v.x; AtanDeg(k * v.y)`, with the later
`k * a * v.y` reading [esp+0x24] (122 -> 96, the SSE ReciprocalOf/ScaleBy helpers dropped). Copy-init (`CVec2 v =
..`) has no copy; declare-then-assign does. Not universal: DrawFeCellTextXformA 0x1C3DB0 got worse with it (126 ->
131/137).

**A pointer member the game re-reads at every use** (`mov eax,[esi+0xc]` three times for ctx->params in 0x1C2BC0)
is written `ctx->params->x` each time, not a `p` local (163 -> 134).

**Frame too big by 16 with separate CVec4 slots** (0xE1CA0: game 0x34, ours 0x44) where the game writes the zero
CVec2 pairs in BOTH arms of the final if/else and tail-merges one call: two calls, one per arm, each with its own
block-scoped `CVec2 origin(0, 0), scale(0, 0)` (164 -> 96). The block-scoped pairs then share slots with the colour
temporaries; scoping colour/scale/origin in an inner block of the one-call form did not change the frame. Same
function: `colour.x = colour.y = colour.z = 1.0f` for the game's z, y, x store order; `list = &m_list` assigned
inside each arm (the game's `lea edi,[ebx+0x294]` per arm) and the post-join stores through `this` (`mov
[ebx+0x2a0]`, the arms' pointers are not one value); a member the game loads before an unrelated early-return test
(`mov ecx,[ebx+0x264]` before `je`) read into a local there (58 -> 50 overall).

**Every game local 0x10 higher plus one more callee-saved push** under `and esp,-16`: one extra push costs 4 + 12
bytes of pad (0x1C3DB0: game sub 0xb4 + ebx/esi/edi = 0xc0, ours sub 0xa8 + esi/edi = 0xb0). It is not a missing
16-byte object: fix the register that needs the extra callee-saved home (here pivot in EBX) and the frame follows.
The same holds for 0x12CEF0's spilled `n`: ours spills it and reuses EBX, which shifts every aligned slot by 0x10.

**if/else arm order**: `test dl,dl; je L` with the slot-0-empty case falling through = `if (empty[0]) { .. }` first;
writing `if (!empty[0])` first flips the whole block layout (NewestSaveSlot 0xD29C0 170 -> 110; stamp before empty
in the unrolled fill loop 104). A shared tail the game keeps in the MIDDLE with a later arm jumping back (esc33) did
not reproduce: the two source copies differ by one register (`cmp esi,[mem]` vs `cmp esi,eax`) and do not merge
(112).

## esc413: one-path param reassignment, single stores after a conditional, switch on a global (2026-11-04)

- **A param reassigned on one path only.** CB3PostEventComponent::Func_E84E0 0xE84E0: the game adds dt to the
  state clock, tests `m_134 == 1`, and only on that path stores the new clock value into dt's own slot
  (`movss [esp+0x2c],xmm0` at 0xE85DD); the other path reloads the ORIGINAL dt (`movss xmm0,[esp+0x2c]` at
  0xE868E) for the later `ClampF(dt, ..)` / `dt <= 1.0f` tests. Our source had `dt = *clock + dt; *clock = dt;`
  before the test, so the m_134 == 2 path used the clock where the game uses the frame delta. **Behaviour fix**:
  `*clock = *clock + dt; if (m_134 == 1) { dt = *clock; ... }` (177 -> 140), then the 0x571A7C test as
  `if (g > dt) frac; else { flag; 0 }` (arm order) and the loop's `d0` as dt again (the game spills it to the dt
  slot). Signature: a param slot that is re-read at a join and written on only one of the incoming paths.
- **comiss operand order.** MSVC emits `comiss <right>,<left>` for `<`/`<=`/`>=` against a constant, so
  `0.0f <= dt` and `dt >= 0.0f` both gave `comiss dt,0; jb`; the game's `comiss 0,dt; ja` came from `!(0.0f > dt)`
  and its `comiss 1,dt; jb` from `dt <= 1.0f` (0xE84E0 140 -> 134).
- **One store after a conditional update.** AILaneStep 0x1772A0: `xor edx,edx; mov dx,[ebx]` before `if (back)`,
  the false arm jumping straight to `mov [ebx],dx` = `na = *a; if (back) na = Wrap(..); *a = na;` (the store in
  the if gave a second copy: 177 -> 146). The per-arm `xor ecx,ecx; mov cx,ax` after `_ftol` came from declaring
  the sum `unsigned short total = extra + base` (the widening is then don't-care in the upper half: 146 -> 139);
  na/nc as `int na = (unsigned short)*a` 135. Not: a `base` local with the add after the join (156), ternary
  stores (139), the wrap returning int (140).
- **switch on a global with a leftover `dec eax`.** C_vt_003AC10C::OnMessage 0x64580: results 0x30/0x31/0x32 load
  the save-screen state with `mov eax,[0x55C508]; sub eax,2; jne` and 0x31/0x32 jump into 0x30's `dec eax; ret`
  = each is `switch (g_flowSaveScrState) { case 2: ..; case 3: .. }`, case 3 empty. With truly empty cases the
  compiler deletes the switch (`cmp [g],2` or nothing, 173); a call to an empty static helper in the empty cases
  keeps it (149). Left: 0x30's `je` to the common exit and its `dec eax`.
- Tried without effect (recorded in the notes): 0x1742F0's walks as esc164 do-whiles (178 -> 198), 0xD5AD0's
  layer-list expression forms (179), 0x163A90's non-const `three`/`half` locals (propagated, 183); 0x163A90's tail
  stores index `k[path->m_964 - 1]` / `k[path->m_964 - 2]` (the game re-reads m_964: 183 -> 179).

## esc414: real leaf bodies for MORE! callees, hoisted conversions, per-arm call first (2026-11-04)

- **xmmclobber `MORE!` with a MATCHing call-free game callee: put its real body in the driver.**
  CB3TrafficVehicle::Update 0x1A6B40: xmmclobber listed Clear 0x1A0600 as `MORE!` (game writes xmm0,eax,ecx,edx;
  the game keeps the loops' zero in XMM2 across it into the inlined FreeRoute's zero stores) and Unlink 0x1A06F0
  as MORE (eax,ecx,edx). The `g_fp()` stand-ins clobbered everything, so ours re-made the zero and shifted the
  XMM homes of the whole near-racer block. Both game bodies are leaves and MATCH in src/world/trafficsystem.cpp:
  copying them into harness/traffic/trafficvehicle.drv.cpp (plus definitions of g_trafficCars/g_laneCars) gave
  184 -> 128. This respects esc346's caution (no register-only clobbers for a memory-writing callee): the real
  body writes the memory it writes in the game.
- **An instruction above an unrelated branch = its statement precedes the branch.** The game's
  `cvttss2si edx,[eax+0x30]` sits between `cmp byte [eax+0x46],bl` and its `je`: `(int)route->pathParam` is a
  local computed before `if (route->mode)`, not inside the arm that uses it (MSVC does not hoist a conversion
  above a branch on its own): 0x1A6B40 128 -> 97. Then `if (m_brakeTime >= 0) { float brake = m_brakeTime +
  g_frameTime; ..}` 97 -> 93 (a by-value `brake` local before the test, `+=`, or `g + brake` were 97).
- **Ours hoists statements both if-arms START with above the branch.** COnlineScreen3ABECC::Func_9AFE0 0x9AFE0:
  body3's arms both began `title = ..; style = ..;`, so ours stored them before `cmp [+0x210],1; jle`, the game
  in each arm. The game's then-arm calls BodyDisabled first: `char d3 = BodyDisabled(..);` as the arm's first
  statement (184 -> 136). Then each style source (`*(int *)(p + 0x11C)`, `+0x210`) read into a local before the
  title store, matching the game's load-before-store schedule (136 -> 121 -> 114). The same blocks in 0x9B530:
  322 -> 283.
- **Two-bit merge as plain masks.** CNetPlayer::Func_1B6E10 0x1B6E10's inlined SealMsg: the game keeps
  `flags & 1` / `flags & 2` (`and dl,1; and bl,2`, bit 1 unshifted) and rebuilds with `and al,0xfe; or al,dl;
  and al,0xfd; or al,bl` = `s = (s & 0xfe) | k0; s = (s & 0xfd) | k1;` with unsigned char masks. The bitfield
  struct form shifted bit 1 (`shr al,1` / `shl al,1`); the masks also fixed `msg->flags |= 2` into the game's
  `or byte [ebp],2` (184 -> 182).
- **Byte extraction through a union.** An IPv4 address printed as `shr 24; and 0xff` / `shr 16; movzx dl` /
  `movzx ah` / `and 0xff`, with the dword stored to a stack slot nobody reads = a `union { unsigned addr;
  unsigned char b[4]; }` local passed as b[3]..b[0] (182 -> 181; the shift-and-mask form gave no `and` at all).
- **declared-then-assigned CVec2 (esc412) in the siblings.** Draw2DTextBoxShadowA 0x1C2D90: scale2/off declared
  then assigned, lineH right after scale2, the shadow origin a block-scoped declared-then-assigned local and the
  plain origin a separate direct-constructed one (250 -> 199). Draw2DTextBoxOutlineA 0x1C3020: `p` kept for
  size/font but lineH/off re-read ctx->params (the game reloads after the scale2 copy; 206 -> 182); dropping `p`
  entirely was worse (245). Not universal, measure per function.

## esc420: which copy of a shared block survives; duplicate stores and calls the game keeps (2026-11-04)

Block placement of shared code. MSVC merges IR-identical blocks (and the single block behind a `goto` label) into
one copy and lays it out after its LAST predecessor. Copies that differ at the IR level but end in the same
machine code are cross-jumped late, and the late pass keeps the FIRST copy: the later arm ends in `jmp` back to
it. So a game arm that jumps BACK to an earlier copy was written out in full (not `goto`, not one shared arm)
and differs from the first copy in the IR:
- 0x6D4C0 (flow/gamelobby): `else if (c == 2) { Show(0x81, 0x44F, 2); return; }` with its own `return` (the other
  arms fall to one `return` after the chain): the game's `cmp eax,2; je <c==0 block>`; 143 -> 122. goto into the
  c==0 arm and a switch (jump table) did not help.
- 0x7F1E0 (screens/saveprofile): result 3's close tail and result 2 case 13's FeStartScreenBack written in full instead of
  `goto close` / `goto leave` (each first copy sits behind a statement in its own block, so the copies are
  IR-distinct): 193 -> 164 -> 100. It does not always work: result 11's `goto test` (the test, then the have/else
  arms) as a full copy was worse (153; `if (empty) goto have;` + an else copy 310), because the copied arms
  are identical to the labelled blocks and merge back with them.
- 0x6D4C0's Joined block vs the first arm (both GetGameParams, |= 1, 0x13A8 = 1, m_done = 1, Open): with the
  same text they merged whole; writing one block's two byte stores in the other order keeps two blocks, and the
  late pass cross-jumps their common tail as the game does (156 -> 143).

Switch cases the game keeps apart although their source is identical (`case 4: st->JoinResult(b); case 5:
st->JoinResult(b);`: two `push ebx; call 0x6E060; epilogue` blocks, ours one) called two DIFFERENT functions
with identical bodies, which the linker's identical-code folding then gave one address. 0x6D4C0's case 5 now
calls CLobbyFlowState::RejoinResult (a copy of JoinResult's body, a member so that it gets the same stack-this
convention; the harness link folds the two the same way): 193 -> 156. A free `static noinline` copy got a
caller-pop convention (165).

Duplicate stores. Two identical member store pairs in a row (`rectMin.x = 0; rectMin.y = 0;` twice) fold into
one in our build, but the game keeps both (0x526C0 CB3HUDManager::Construct, `movss [esi-4],xmm2; movss
[esi],xmm2` twice per loop). One pair written through a `CVec2 *r = &players[i].rectMin` pointer keeps both, and
the removed pair had freed a register: this moved from ESI to EDI, the zero from a rematerialised EAX to EBX and
the loop counter to a stack slot, all as in the game: 191 -> 31. A dropped duplicate store is worth checking
whenever the instruction counts differ by a few and the registers are shifted everywhere.

Float operand copies. `fld [esp+a]` for one ATan2 operand read straight from the vector and `movss xmm0,[d+8];
movss [esp+b],xmm0` copying the other to its own slot first = that operand is a named local (`float dz = d.z;
ATan2(d.x, dz)`): 0x15A030 195 -> 134 (frame repacked too). A dir->x the game loads first and keeps in a register
for a second use = `float dx = dir->x;` (0x5DD40 196 -> 194).

Stand-in: a thin wrapper the game forwards `this` through (Func_D0860 = `Func_D0890(flag, a,
g_textBank->strings[textId], b, c)`, this=EBX) needs its real body; an opaque stand-in put this in EAX (0x7F1E0
100 -> 96 with CONV_STACK on the four stack params; textId still lands on the stack/EAX, game EDX).

## esc418: working the strict live-across rows (xmmclobber --gp `!`) (2026-11-04)

Every `!` row of `xmmclobber.py --gp` filtered to the strict predicate (`(game_live - our_live) & extra` or
`(our_live - game_live) & missing`; build/agent_esc418/strict.py), stand-in changed, whole TU re-scored
(build/reports/esc418.txt has the table):

- **Strict rows on a stand-in mostly pay** (7 kept of 10 tried, 0 MATCH change): CLOB_XMM1-4 in GetChannelRisk
  0x16FCD0 (0x16AAC0 450 -> 439), CLOB_XMM2/3 in the MeasureFeText 0xF67B0 leaf (0x58F80 1282 -> 1259),
  XmmBusy4 -> XmmBusy3 in AILaneLength 0x1742F0 (game leaf writes XMM0-2; 0x16D420 1734 -> 1725), the game's set
  in the SetupFontText textpanel stub (opt-in `#define TP_FONTTEXT_CLOB` before textpanel_stubs.h: 0xA9D10
  376 -> 374, 0x9CB60 716 -> 705). Neutral or worse: CLOB_ECX in CFeTexDict::Alloc (0xF0EA0 291), VelocityAt
  CLOB_XMM3 alone in surfaces (0x113960 -19, 0x1121F0 +20: esc346's split again; 0x1121F0 is 0x947 vs 0xC75 bytes,
  so its score moves with any regalloc shift).
- **esc346's "never replace an opaque call for a memory-writing callee" is not absolute: measure.** Two callees
  that write memory and call out, but whose transitive set is narrow, gained from exact register clobbers in place
  of g_clob(): SetupTextBox 0x1C2790 in C_vt_003AB508 (xmm0-5/ecx/edx; XMM7 live across it: 0xBC4F0 329 -> 310)
  and CB3TableComponent::Func_ED140 0xED140 in C_vt_003AC094 (eax/ecx/edx; XMM4 live: 0xAF090 215 -> 211).
  SUiPanel::Init 0x1C0520 in C_vt_003AB4D0 went the other way again (TU 11696 -> 11773, 0xE1CA0 50 -> 91), also
  with a store through an unknown pointer (`*g_anyPtr = this`, int *volatile) for the memory side. That store made
  no difference in 0xAF090 (211 with and without); kept for faithfulness.
- **Not levers:** rows whose callee is our own src function (0x104E20 -> Func_104890 0x104890, NONMATCHING;
  0x194EE0 -> DetectNormalNearMiss, same TU), and `order`-paired rows (0x4C390: the game callee PlayBoostGain
  0x140DF0 was UNRESOLVED in the harness; a this=EAX stand-in fixed the convention, score 6053 unchanged;
  0xD0890: structural, ours 157 vs 321 insns). Live registers inside the game callee's own set stay mis-scans
  (esc416).
- **Tool fix (xmmclobber.py):** a switch's jump table emitted inside the function's range was decoded as code
  (`jmp <far>` entries), so the function came out ALL: Utf8ToUnicodeChecked 0x1B2CE0, a real leaf in
  C_vt_003AB508's harness, showed as a MORE! row. The write-set scan now stops at the lowest in-range table
  address (both sides).

## esc416: real leaf bodies for xmmclobber MORE rows: only live-across rows move (2026-11-04)

A systemic pass over esc414's lever (put a MATCHing game leaf's real body in the driver instead of a `g_fp()`
stand-in) and its mirror (give a stand-in the game's exact clobber set). 19 trials over 16 TUs, every TU
re-scored whole (build/reports/esc416.txt has the table):

- **Rows without a live-across difference never moved.** Real bodies with the game's exact size and convention
  (Orthonormalise 0xFF270 + AbsVec 0xFF090: 0x2D5 bytes, matrix in ESI, in cameratuning, C_vt_003B1188, players,
  playercarrumble; Utf8ToUnicode 0x1B2C60: 0x6A bytes, eax/edx, in screens/posteventpage, screens/groupboard, online_002,
  C_vt_003ABFAC, C_vt_003ABEBC; NormaliseLook 0x40AE0 in physics/partdamage, C_vt_003B1188) changed no score at all:
  in those callers nothing is held in a caller-saved register across the call, so the clobber set is unused.
  One was worse (cameratuning: NormaliseLook real 0x15F5E0 1021 -> 1012 but 0x162440 83 -> 143). Don't apply
  real bodies wholesale from MORE rows.
- **The predictor is a register the game keeps live across the call** that the stand-in's set contradicts:
  `(game_live - our_live) & extra` (MORE) or `(our_live - game_live) & missing` (FEWER). Small wins, all from
  such rows: CRaceClock::Update 0x1B5AC0 real (+ApplyRate; game set has no ECX, ECX live) 0x15F10 424 -> 420;
  SphereInFrustum 0x1B06E0 + NormaliseLook real (XMM6 live) 0x1A4710 1899 -> 1897; CLOB_ECX/CLOB_EDX in
  FindTrackIndex's call-free stand-in (game writes eax,ecx,edx; ours kept EDX) 0x521F0 269 -> 266; the same in
  AcquireSlot's (game ALL; ours kept ECX) 0x1674B0 493 -> 491. Live-across rows that did not move: Clear/Unlink
  in surfaces (below), CurrentEvent 0x19A030 noinline (EDX live, 0x18F060 1880 -> 1881), WorldSectionAt
  CLOB_XMM1-3 (0x105BD0 328, neutral), GetTrackInfo 0x1586F0 real in C_vt_003AB4D0 (XMM6 live, 0xDB4E0 1406, neutral).
- **xmmclobber.py now finds those rows**: live-across follows a jcc's fall-through (it stopped at the first
  branch, so most live values were missed: 10 -> 35 `!` rows with --gp), and `--gp` adds ECX/EDX (partial
  cl/dx reads count) with `!` when a live register is in the extra/missing set. A live register INSIDE the game
  callee's own set (e.g. `ecx` live after a callee that writes ecx) is a mis-scan (an address re-derived after
  the call, an `edx:eax` return), not a lever.
- **A real body is specialised by its harness context: check the `conv callee` line.** Clear 0x1A0600's real
  body in surfaces' driver built 0xC0 bytes with this=ESI (the game's and traffic/trafficvehicle's: 0xEE, EAX), also with a
  second exported call site against single-site specialisation (esc154); 0x114910 131 -> 132, reverted.
- **Facility**: real-body headers under harness/ (`#include "<dir>/<name>_real.h"` in place of the stand-in;
  keep in step with src/, as esc186's normaliselook_real.h / utf8_real.h): new
  harness/cg1/timer/raceclock_real.h (used by gameobj), harness/world/trafficroute_real.h (Unlink + Clear; the
  including driver defines g_trafficCars/g_laneCars/g_trafficSystem) and harness/net/orthonormalise_real.h
  (Orthonormalise + AbsVec), the last two ready but unused after the trials above. A TU that `#include`s a whole
  src file under `#define X X_real` (nameentry.unicode.cpp) gets a real body by dropping the rename.

## esc415: per-arm tails, member-array views, fresh zero temporaries, exact-clobber stand-ins (2026-11-04)

**Per-arm tails vs one shared tail.** C_vt_003AC150::Func_6A130 0x6A130's racer loop: `if (kind == 0 && has &&
!SENT(i)) {A} else if (kind == 1 && has && !SENT(i)) {B} else continue; <Key; ResetResultWidgets; SENT(i) = 1>`
gave net=EBP / this=EDI / the slot pointer in EDI everywhere (186). Writing the Key/Reset/SENT tail inside each arm
(the game cross-jumps arm A's end into arm B's copy: `jmp +0x214`) gave the game's homes net=EDI, this=EBX,
slot=EBP: 186 -> 61; plain `if` + `if` and `if` + `else if` build the same code. The sibling 0x6A480 (tail ends in
a screen vcall) went 97 -> 161 with the same change, so measure. Left in 0x6A130: our compiler threads arm A's
has/SENT failures straight to the latch, the game re-tests `kind == 1` (so its SENT test is `cmp [..],al` with AL =
kind = 0); and the player loops' i/out2 take the two dead param homes the other way round.

**Member-array view.** C_vt_003AB4B8::CreateEntry 0xC2FC0 wrote its text-box params through
`CFeTextBoxParams *all = (CFeTextBoxParams *)m_20; all[slot].f`, which folds +0x20 into a pointer (`lea esi,
[ebx+ecx*8+0x20]`, every store off ESI). The game: `lea eax,[ebx+ecx*8]` then `[eax+0x20]`, `[eax+0x24]`.., the
pointer `lea esi,[eax+0x20]` only for the call argument, and the font through `lea edx,[edi+edi*2+6];
mov [ebx+edx*8],ecx`. A local `struct SBadgeView { char pad[0x20]; CFeTextBoxParams params[2]; };` and
`((SBadgeView *)this)->params[slot].f` give all three (192 -> 137, with the next item).

**Fresh zero temporary for a later call.** The game's inlined Place multiplied the pivot by XMM7 (a zero kept
since before SetupTextBox), ours read the `pivot` local from the stack: its address had escaped to SetupTextBox.
`Place(anchor, CVec2(0.0f, 0.0f), size, black, ..)` instead of `pivot`. For XMM7 to survive the call the stand-in
must not clobber it: xmmclobber listed SetupTextBox 0x1C2790 `MORE!` (game XMM0-5 + EAX/ECX/EDX, ours ALL), so its
g_clob() became CLOB_XMM0..5 + CLOB_ECX/EDX + a store through the escaped pointer; that moved the stand-in's `this`
from ESI to EAX (convention DIFF) until `__asm { xor eax, eax }` sat before its field reads. Then `pad * 2.0f` as a
local computed before `CFeSprite *label = m_label[slot]` (the game loads label after pad.x*2): 104 -> 76.
Negative results (0xC2FC0): white/pivot in a block scope 114, `number` in a block scope 132, `offset =
CVec2(1.1f, 1.1f)` 118; operand order of the size add and y-then-x stores are neutral.

**Negative results, Slot0 0xAA4D0 (186):** the game cross-jumps case 1's Pressed10 back tail into the MenuBack copy
and keeps case 2's PlayFeBackSound enabled arm as its own fall-through copy with an epilogue; ours cross-jumps case
2's arm into case 1's. A goto-shared tail builds identical code with the label in either arm (218: block layout is
the compiler's), and escaping g_fe_557A68 in the driver without the volatile casts keeps the backStarted load above
the store (186).

## esc417: driver inliner threshold per TU, per-function address exposure, dead-param slot reuse

1. **A TransformPoint call where the game expands it = the driver's `-inlT` is too low for this module.**
   effectsmanager.drv.cpp had `/d2:"-inlT56 -inlfcsw20"`; at T56 (and T57) the module calls TransformPoint 0x13CA0 out of
   line in 0x180EE0 and 0x181780, whose game copies expand it. T60, T66 and T72 give identical full-TU builds that
   change only those two functions (189 -> 81, 191 -> 76; 22/54 matches kept). Check the inline-vs-call shape of
   every NONMATCHING function in a TU after a threshold is chosen for one function; sweep with
   `HARNESS_LINKFLAGS='/d2:"-inlT<n> -inlfcsw20" /FORCE:UNRESOLVED'` (it replaces the driver's flags).
2. **The game keeps an inline ctor's dead stores (overwritten later in the same block) = that local is
   address-exposed in that function.** AmbientLoopStartSkid 0x142CD0 keeps CSoundParams' FLT_MIN/-1/0 stores across
   loads through `r->owner`; the sibling 0x147EA0/0x147F90 drop theirs, so the reason is not the callee (an escaping
   Play stand-in gives 0x142CD0 129 but costs both siblings their MATCH). A dead `if (0) { __asm lea eax, params }`
   in the function itself exposes the address with no code: 191 -> 129, and with the sound/frequency tail written in
   each arm (the game duplicates it) 75. `CONV_STACK_ASM(params.m_x)` (`mov eax, member`) is NOT equivalent (161):
   the asm-read form changes more than the exposure. Not landed: the TU had no `__asm` (gate), so the lea form needs
   a conv.h macro (proposed `CONV_EXPOSE(x)`; merge item).
3. **A local in the dead `this`/param slot (`mov [esp+argslot], k`) means the param is NOT pinned.** CONV_STACK_THIS
   (dead `__asm mov eax, this`) pins the slot; dropping it in UpdateHints 0xA30D0 kept the stack convention and let
   our build reuse the slot (score-neutral, 191, ours puts a different local there).
4. **esc402 confirmed for a draft with the wrong convention.** 0x82FC0's `SMenuBody *body = (SMenuBody *)m_08` held
   `lea esi,[edi+8]` all function long; re-addressing from `this` at every use moved `this` from the stack to EAX
   (the game's ret 4) at once, 186 -> 155. Then: a game store our source lacked (columns = 4, BEHAVIOUR FIX, 144), the
   loop index written as the existing `player` variable (the game stores its final 4 into player's slot, 111), the
   header pointer assigned in each arm (`lea eax,[edi+4]` per arm, 96), g_textBank escaped in the driver (the game
   reloads it every loop iteration, esc399: 64).

## esc419: CONV_EXPOSE, and the -inlT57/58 boundary (2026-11-04)

Report build/reports/esc419.txt. Its scripts were promoted by tools1104b: `tools/tsweep.py` (compile a TU once,
link it per -inlT, score every function, MATCHes lost/gained against the driver's own setting), `tools/inlcmp.py`
(inline-vs-call candidates -> build/reports/inlcmp.tsv, with the driver's -inlT per row) and
`research/esc27/harnessn.py` (hn2.py, the re-calibrated probe; it replaced the esc27 version).

1. **`CONV_EXPOSE(local)` (include/core/conv.h) = a dead `if (0) { __asm lea eax, local }`.** It makes one local
   address-exposed in one function and emits nothing. Use it where the game keeps an inline ctor's dead stores
   (overwritten later in the same block) while sibling functions with the same callee drop theirs: the exposure
   belongs to that function, not to the callee stand-in (esc21's escaping stand-in moves every caller at once).
   AmbientLoopStartSkid 0x142CD0 161 -> 75 (esc417's proven number; the macro replaces CONV_STACK_ASM(params.m_20)),
   AmbientLoopStart 0x142990 150 -> 50 (esc405's escape gave the same 50 but cost 0x147EA0/0x147F90; with
   CONV_EXPOSE both keep MATCH, audio/trafficaudio 38/53). Adding the macro alone changed nothing (audio/trafficaudio rebuilt 38/53).
   The gate accepts it: its inline-asm rule looks for the `__asm` token, which only the header has.
   - **Limit: each exposed local gets its own frame slot.** OpenOnlineScreen98E80 0x98E80's two dead `[ebp-8]`
     stores (the CgsID low dwords) come back with CONV_EXPOSE on two locals (exact instruction shape) but the frame
     grows 8 (0xd4 vs 0xcc: the game's slot is shared with an earlier float temporary): 10 -> 14. One reused
     exposed local 22, two `{ }`-scoped ones 20 (scopes do not share slots of exposed locals), the exposed local in
     a static inline helper 21 (the exposure is lost when the helper is expanded). Not kept. So CONV_EXPOSE fits a
     local the function already has its own slot for (a struct like CSoundParams), not a shared spill slot.
2. **The driver threshold boundary is T57/T58, and it cuts both ways.** Single-step sweeps
   (`HARNESS_LINKFLAGS='/d2:"-inlT<n> -inlfcsw20"'`, now `python tools/tsweep.py <tu> --t 56,57,58,60`) on the TUs where the three
   threshold changes are known:

   | TU | T56 | T57 | T58 | T59/T60 | needs |
   |---|---|---|---|---|---|
   | fx/effectsmanager | 0x180EE0 185, 0x181780 194 | same | 77, 54 (TransformPoint expanded) | same | >= 58 |
   | ai/aiplanner | 61/82 | 61/82 | 60/82 (CheckForDrift 0x171BE0 expands a cross product the game keeps) | 60/82 | <= 57 |
   | vehicle/playercarphysics | loses 0x11A330 (esc193) | 33/58 | 32/58, 0x11AEF0 392 -> 718 | 32/58 | = 57 |

   Different callees flip at the same step, in opposite directions relative to the game, so no single harness
   threshold reproduces the game's per-site decisions (its `count` and running expansions differ from a harness
   program's). The program-size bracket is NOT the reason: a re-calibrated esc27 probe (research/esc27/harnessn.py, bisection, fcsw 20)
   flips at T19 alone, in corona's harness and in physics/partdamage's: every harness link is in the same bracket.
   **Rule for choosing a driver's threshold:** keep T56; when a NONMATCHING function's harness build calls a header
   inline out of line that the game's copy expands, try T57 and T58 (then 60 and 64: 64 loses physics/partdamage matches)
   and keep the lowest that expands it, only if no MATCH in the TU moves and the TU's other NONMATCHING scores do not
   get worse (score every NONMATCHING va of the TU at both settings: tools/tsweep.py prints LOST/gained/better/worse
   per setting and a table of the functions that change). The
   converse (ours expands what the game calls) means lower it, down to T49 (esc27's 0xF3000 bound).
3. **Sweep results (no driver changed).** Candidates came from tools/inlcmp.py (game call targets by
   disassembly over build/map/functions.csv sizes vs our last harness DLL, names via symbols.csv; build/map/calls.csv
   misses many callers, so do not use it for this): physics/partdamage (T60 same 35/58, T64 loses 3), vehicle/hullcollision (T60-68
   same, 0x10B500 874), C_vt_003B1188 (T60-68 same, 0x126D40 523), physics/vehicledamage (0x1270D0 already 1), C_vt_003AB4D0
   (T60 same matches, 0xDB4E0 1406 -> 1447), surfaces (T60: 0x112E70 400 -> 384 but 0x113960 313 -> 428; not kept).
   Most inlcmp rows are not threshold cases: TUs without a driver threshold run at the default (T74, effectively
   higher than the game's), so their extra out-of-line calls are stand-ins or source shape, not the inliner.

## esc421: char loop counters, one zero register per unrolled loop, shared flag blocks (2026-11-04)

Report build/reports/esc421.txt; scratch build/agent_esc421/.

1. **`char` counters keep small loops rolled.** Func_8D790 (0x8D790) fills `CPad *players[4]` with a runtime loop
   (`lea ecx,[esp+0x18]; mov eax,0x4AE724; mov edx,4; L: mov [ecx],eax; add eax,0x188; add ecx,4; dec edx; jne L`) and
   then null-tests each entry in a second rolled loop. With `int i` both loops unroll and the array folds into four
   constant-address stores (199); with `char i` (the form CInput::GetPads 0x17BB0 and OnlineReadPadChar 0xB4100 use)
   both stay loops (190 -> 94). Lookup: byte pattern `05 88 01 00 00 83 C1 04 4A 75` finds the other copies.
2. **esc44/R11 + esc57 on the same function.** SetupFull 0xC7F10 (leaf, this=EAX, pivot=ECX, anchor=EDX) came out
   with `this` on the stack until the call went through a `static __forceinline` wrapper (the caller owns CVec2
   locals, R11): 91 -> 84. C_vt_003AB510::Func_EE710's stand-in got EBX with two volatile-loaded locals live across
   its calls (rule line 321): 84 -> 17; the last 17 were the inlined SetMode's `m_mode == 4` re-test, gone with
   `#define MUSIC_MODE_VOLATILE` (empty) at the top of the TU: MATCH. The wrapper alone did not move EE710.
   **Behaviour fix:** the draft passed (0,0) as the anchor and (0, y) as the pivot; the game's ECX (pivot) points at
   the (0,0) pair.
3. **One zero register per fully unrolled loop.** HudResetSigns 0x4DA90 zeroes three arrays with EAX/ECX/EDX zeros;
   the 20 ECX stores are ONE loop of 20 (the draft's 11 + 9 split gave two registers), the 17 EDX stores one loop of
   17. The 1.2 pad pair copied with `movss [esp+8]; mov eax,[esp+8]` = a CVec2 local struct-assigned. 200 -> 69;
   left: the five scalar texture stores take B's EDX zero in ours (game: tex's EAX) in every order tried.
4. **A flag the game re-tests inside a merged block** (`call CCC90; ...; test bl,bl; je`) = one block both arms reach
   by `goto`, so the flag is not constant there: LobbyGameInfoCb 0x95190 `if (alt) { if (pal) goto regionOk; } else
   if (!pal) goto regionOk; CCC90(); text = alt ? B28 : B27; goto prompt;` 202 -> 117 (ternary condition 172 with a
   sete; per-arm copies 229).
5. **DrawGlowPool 0x42BC0**: colours of the four vertices first, each corner stored into its vertex right after it
   is computed, uvs last (199 -> 106); `g_k384208 >= Abs(range)` for `comiss k,abs; jae`; g_2dBoundTexture escaped in
   the driver because the game re-reads `pool->max` after storing it (-> 98). Its 70 stack-slot rows do not move with
   the declaration order of c0..c3 or hoisting p (all 106).
6. Negative: CCarControls::Receive 0x18FFB0's `mov ecx,edx; sub ecx,edx` (base - base unfolded) is not source
   arithmetic: Tell/Seek helpers, unsigned forms and explicit `(int)base - (int)base` all fold (200).

## esc422: compound CVec2 assignment, per-member writes, an aligned driver that moved `this` (2026-11-04)

Seven ~200-score near-misses; no MATCH, six improved (scores from `harness.py --only`, knob runs in
build/agent_esc422/).

1. **`v += expr` vs `v = expr + v`.** DrawFeRowText 0xE3B70: `r.size = (r.size * p) * k + r.size` builds the sum in a
   temporary ([esp+0x20], int copy-out) and reloads it; the game keeps both halves in XMM0/XMM1, subtracts them from
   spr->size while still in registers and stores them into r.size afterwards. `r.size += ..; r.pos += ..;` with
   CVec2::operator+= (x += o.x; y += o.y) gives that: 209 -> 89. Member-wise `r.size.x = g.x + r.size.x` (both
   blocks) 135, first block only 122. Left: the first block's add order (game: temp + register) and a second copy of
   grow in block 2.
2. **Per-member pos writes.** CB3HUDPos::Init 0x53ED0: both compact arms wrote `pos = CVec2(a, b)` (temp + copy);
   the game stores the halves straight into pos: `pos.x = ..; pos.y = ..;` 185 -> 106 (the rest is a 0x10-larger
   frame).
3. **R7d in the driver, found by the conv verdict.** The same Init had `this` on the stack (game EBX) through four
   declaration orders (esc228). The driver's HarnessEntry also ran `g_out = ..PivotPos(g_pivot)` (a CVec2 result),
   which aligned HarnessEntry and re-homed Init's EBX param. Moving the Init calls alone into a noinline helper did
   nothing (HarnessEntry is still up the chain); moving the PivotPos call into its own noinline helper gave this=EBX
   (`conv target .. SAME`, 206 -> 185). harness/hud/hud_010.drv.cpp.
4. **Twins.** Draw2DRects 0x1C7430 is the textured twin of Draw2DFlatRects 0x1C75C0 (esc265/esc340): room computed
   ONCE before a do-while (later passes see n = 0 and flush; count <= 0 still queues one rect), MinU, `*corners++`,
   a second pointer `w = v + 2`. 204 -> 86. The corners the game builds as `mov ecx,[x]` (int) plus `movss xmm0,[y]`
   come from `float x = src.x; float y = src2.y; dst.x = x; dst.y = y;` (the y load crosses the x store, so it stays
   a float load): 86 -> 83. Left: batch count in ESI with the entry jmp (as 0x1C75C0), second base v+0x54 vs v+0x40.
5. **The compiler unrolls a plain 24-loop 8x.** 0x17F360's `mov edx,3` loop of 8 inlined bodies is what
   `for (i = 0; i < 24; i++)` produces (score identical to the hand 3x8 do-while). Computing z into a float local
   before the CVec4 copy loads wobbleB first as in the game (200 -> 181). Left: induction base, an 11-byte loop-head
   pad the game lacks at the same +0x35 offset (loopcmp: game "need 11, > 8", no pad).
6. **Slot packing by declaration.** FeTextBoxRectsA 0x1C28E0: `int n = 0; CVec2 sc;` declared first (sc assigned
   later) gives n its own top pair and lets sc reuse base's slot as in the game (210 -> 197); `sc = ts * base`
   (reversed: the game loads base first) 195.
7. Func_18E3E0 0x18E3E0: road-point indices read as four `unsigned short` locals after the switch, T after them
   (211 -> 153). Left: the game reloads m_seg->m_track after the switch; frame 0xE4 vs 0x104.

## esc423: how far the aligned-driver lever (esc422) reaches; a param the game re-reads from its member (2026-11-04)

Systemic follow-up to esc422 item 3 (0x53ED0: `this`=EBX on the stack because HarnessEntry was aligned by a CVec2
call for another case). Logs and scripts in build/agent_esc423/.

1. **tools/alignconv.py** (new, test tools/test_alignconv.py). For every NONMATCHING target in progress.py's
   harness builds it compares convprobe.analyse on the game and on our DLL and keeps those with a game register
   input ours lacks (`lost`; `ebx(fwd)` = the game only forwards it to a callee, convprobe's fwd tag). It
   disassembles our whole DLL for `and esp,0xfffffff0/8` prologues and the direct-call graph, so each row shows
   the aligned functions ABOVE the target (`_HarnessEntry@1` = direct caller, `@2` = one helper in between),
   whether our HarnessEntry is aligned, and the game callers' frame kinds (alignscan: aligned/total).
   cand=yes = lost register + an aligned ancestor in ours + at least one plain game caller. The target's own
   frame is NOT a criterion: 0x53ED0 is realign16 in the game and in ours, its game caller 0x52D50 plain; a
   rebuild of hud_010 with the pre-esc422 driver (`/DKH0`) shows it as `lost[ebx] entry=yes direct=yes`, the
   restored driver as no row. `--any` adds cand=ctx rows (same registers, aligned ancestor, all game callers
   plain); cand=rehome is the reverse R7d side (ours has a callee-saved register param the game reads from the
   stack while every game caller is aligned). ~50 s tree-wide, no compile.
2. **The lever is nearly exhausted.** Tree-wide: 55 NONMATCHING targets lose a register; 8 are cand=yes; 0 rehome.
   One driver build each (TU MATCH counts unchanged in every probe):
   - 0x8C920 C_vt_003ABF1C::Start (mode EAX in the game, ours stack + ret 4; HarnessEntry has ALIGNED_FRAME):
     a plain noinline call site shaped like the game caller 0x6A100: 585, still DIFF; the same site as its own
     export (no aligned ancestor at all): 658, still DIFF. Not R7d (see 3).
   - 0x1434E0 CAudioGame1A90::Init (this EAX, ours stack; HarnessEntry realign8 from its `CgsID` (__int64)
     uses): the Init helper moved to its own export: every score in the TU identical. Reverted.
   - 0x57FA0 ShowBarEntry (game EAX+EBX, ours EAX+ESI; HarnessEntry has ALIGN_PROVIDER for PlaceBarGauge): the
     provider moved into a noinline helper and the direct ShowBarEntry call dropped (the real StepBarWidget
     0x57040 is its one caller, as in the game): every score identical. Reverted.
   - 0x1AA100 / 0x1AB1A0 under the esc163 FrameStepAligned helper: without its ALIGN_PROVIDER 0x1AA100 368 -> 376,
     0x1AB1A0 unchanged. Reverted. (0x1AA100's `ebx` is a convprobe artefact anyway: `inc edi; add ebx,4` loop
     increments reached through a jump-table path, 0x1AA52E; the game pushes EBX at entry.)
   - same-convention ctx rows: InitBlurView 0x2EBE0 (6), SetView 0x2F380, InitBlurEffects 0x2EF90 called from a
     separate plain export instead of the aligned HarnessEntry: all 28 radialblur scores identical.
   - not driver-shaped: 0x1C6660 (the driver's constant 0xF0 argument and the known dead totalSize: esc293/374),
     0x1A6680 (the game's chain is aligned too: Advance 0x19F1C0 realign16), 0x183140 and 0x1AB1A0 (scratch
     register swaps: esc224/mixconv), 0xD0890 (7 of 26 game callers aligned).
   So: run one driver build to prove R7d before chasing it. The convention changes only for `this`/params of a
   function whose CALLER chain in ours carries an `and esp` the game's does not, and in the current tree that is
   no longer the common cause of a lost register.
3. **A param the game stores into a member and re-reads from there.** Start 0x8C920 begins with
   `mov [esi+0x20],eax` and later reads `mov eax,[esi+0x20]` (0x8CD27) for the switch; our C stored the member but
   switched on the `mode` param, keeping it live across ~40 calls, so LTCG left it on the stack (ret 4). Reading
   the member (`switch (*(int *)(p + 0x20))`) gives the game's convention (regs[eax esi], caller-pop: conv SAME)
   and 585 -> 579. build/agent_esc423/storeread.py scans every lost-register row for the shape (store of the
   register in the first 16 instructions, later read of the same [base+off]); no other target has it today, but
   check it first for any new "param in a register in the game, on the stack in ours" verdict.

## esc424: a sibling's alignment+exposure pair, a dead copy-out, struct copies from stack locals, 64-bit ids (2026-11-04)

1. **A function whose MATCHing sibling uses CONV_ALIGN16_OBJ() wants it too.** 0x148520 AmbientPlayAt
   (audio/trafficaudio) runs in `and esp,-16` like its sibling Func_1486D0 0x1486D0 (MATCH with CONV_ALIGN16_OBJ());
   CONV_ALIGN_NEED in the body and ALIGN_NEED in the stand-ins (earlier attempts) never realigned it. The
   macro alone: 204 -> 152 (frame layout now identical). The rest was the CSoundParams ctor's dead stores
   the game keeps: CONV_EXPOSE(params) (esc419) right after the declaration: 152 -> 13; a store order
   (m_sound after m_minDistance): 6. Left: FindListener's `mov edx,const; mov ecx,esi` vs the game's ecx
   first. Rule: before inventing an alignment lever, copy the sibling's macros.
2. **A by-value matrix result copied row by row into a local, with the 4th row overwritten right after,
   is `m = A * B; m.row[3] = ..`** (the copy of row 3 dies), not a `t` temp plus 3 row copies (0x1019B0
   loop 2, 211 -> 198).
3. **A struct copy from an address-escaped stack local became 16 `mov` dword pairs where the game keeps
   4 movaps**: a forceinline `*dst = *(const SMat4 *)&m` whose source is a stack local (passed to
   Orthonormalise first). Writing the four rows one by one (`dst->r[0] = m.r[0]; ..`) restores movaps
   (0x1019B0 198 -> 98). The same helper copying from a member (`&e->a`) used movaps; only the stack
   source degraded.
4. **Two id halves compared with both loads before the first `cmp`** (`mov eax,[ecx+8]; cmp eax,lo;
   mov ecx,[ecx+0xc]; jne ..; cmp ecx,hi`) = one 64-bit compare (`unsigned __int64 id == 0x..ui64`), not
   `lo == a && hi == b` (which compares the high half from memory): 0x154A70.
5. **Slot order of escaping CVec2 locals is set by where they are first constructed, not by declaration
   order.** 0xAF090: v1/v2 constructed after the item loop (as the game stores them, right before the row
   loop) kept all three CVec2 in stack slots (211 -> 163); reordering declarations at the same point did
   nothing (163), declaring them uninitialised before v0 and assigning later was worse (196). Likewise
   0x1B1370's scalars in the game's slot order: no change.
6. **The harness conv verdict "DIFF(regs)" on a real CgsIDToString (ours regs[edx ebx edi]) is a false
   positive**: the body calls __aulldvrm, which returns the remainder in EBX:ECX, and the probe counts the
   reads after the call as incoming registers. Not a stand-in lever (0x9BF20).
7. Negative: CSparkPool::Add 0x43FC0 (pos=EAX, vel=EDI, height=XMM5, pool+time on the stack): esc224 order
   `Add(time, height, vel, pos)` + CONV_STACK(time) put everything on the stack (216), a second driver call
   site changed nothing (216). 0x154A70's flow-stop block placement (game: after the shutdown block) resists
   a negated condition, a goto to a later label and an inline bool helper.

## esc425: inline_depth(0) vector copies, a per-unit stand-in convention, shared loop counters (2026-11-04)

Eight gameplay near-misses (scores 88-228); six attempted, 0 MATCH, five improved.

1. **Under `#pragma inline_depth(0)` a CVec4 copy the game does with an inline `movaps` while it still
   calls operator- out of line = the `__m128` member assigned (`dir->v = (-*dir).v;`, `a->v = b->v`)**, not
   `*dir = -*dir` (that calls the out-of-line CVec4::operator= under depth 0, and in a loop also pushes
   the counter onto the stack). CEnvironment::LoadStep 0x1888F0 225 -> 173 (the m_entries copy loop got the
   game's `mov ecx,2 ... dec ecx; jne` shape back). Look for `call` to a CVec4 operator in our build where
   the game has movaps pairs in any inline_depth(0) region.
2. **A shared stand-in that gets the wrong convention in one unit: give that unit its own copy behind a
   guard macro** (`#ifndef HUD_SETTEXT_OWN` in harness/hud/hud_standins.h; takedowns.standins.cpp defines it
   and the hud/scorelist form with CONV_STACK_THIS/CONV_STACK(pos) etc.). The conv verdict for CFeSprite::SetText
   0xF68E0 went DIFF(regs+ret) (ours this=EBX, then pos=EDI) -> SAME, 0x5A010 119 -> 110, and only then did
   the statement-order fix in item 4 pay (-> 92). Other units' preprocessed text is unchanged.
3. **A loop counter in the same stack slot as an earlier loop's counter = one variable for both loops**
   (`int i;` declared once, `for (i = 0; ...)` twice), and floats written in both loops declared once at
   the top before it (`float dist, time; int i;`). CheckNoGoZones 0x16F6C0 220 -> 213 (shared i alone with
   per-loop floats: 240, worse: the declaration order sets the slots).
4. **Per-call CVec2 temporaries** (extends esc415): when the game re-stores a zero CVec2 before each of two
   calls and rebuilds pos with y kept in an XMM register, give each call its own `{ CVec2 zero(0,0);
   CVec2 pos(x, y); call(&pos, &zero); }` block and compute x before the next member load the game does
   after it (`float nx = (float)(int)(..); spr = m_nextCount;`): 0x5A010 221 -> 92 together with esc203's
   `g_k3A7F34 * g_k3A7F34 + g_k3A7950` (the game keeps 10.0 in XMM1 and multiplies twice; a literal folds to
   one `mulss 100`) and the label's pos.x/size.x read into float locals first (game loads both, adds late).
5. esc373's aggregate (`struct STri3 { CVec4 a, b, c; } p;`) applies to the sibling StreamDebugCallbackLines
   0x116520 as well: 88 -> 71 (copies at the game's +0x40/+0x50/+0x60).
6. SetCubeFaceView 0x40CF0: building the three rows into r0/r1/r2 and storing them after the switch puts
   the first two rows in XMM2/XMM1 as the game does (218 -> 216); the remaining gap is the build hoisting
   0.0/1.0 into XMM3/XMM4 for the whole function (game: per case and again after NormaliseLook), with no
   clobber-set difference in xmmclobber. Negative: BoostFlameSide3 0x4A470 places pts below uvs whatever the
   declaration order (228 unchanged).

## esc426: member pointers never cached, values beside address-taken copies, one in-place temp (2026-11-04)

1. **A member pointer the game re-reads after every store through it is never held in a local.**
   0x122830 (Func_122830, carbody.cpp) loads `[esi+0xCC4]` (the damage block) again before each
   store through it: MSVC separates `this+k` stores from `this+0xCC4` (same base, other offset), but not a
   store through the loaded pointer. Writing `CarField<char *>(c, 0xCC4)[k] = 0` at every use instead of
   `char *d = ...` once, plus each 4-float group as one pointer local (`float *z = d + 0xFF0; z[0..3] = 0`:
   the game keeps the pointer's dead `add eax,0xFF0` after the group, and ours does too), took 187 -> 77.
   A `memset(d + 0xFF0, 0, 0x20)` there was two such groups. The same function's call arguments came from
   the members (`BindPartFx(m_cc4, m_cc0)`), not the params, after the wheel loop.
2. **An undefined callee in the harness is an opaque cdecl call**: Func_1318F0 (game fx=EAX, two stack args,
   aligned) had no stand-in in the C_vt_003B1188 harness; defining one (CONV_STACK both args, ALIGN_NEED)
   was score-neutral here, but the conv verdict only reads "agree" with it.
3. **SIMD values kept in registers beside address-taken copies**: SphereBoxClass 0x1B1F90's asm helpers
   (Vec4Min/Vec4Max/AbsVec4) take their operands by address, so the CVec4 locals live in memory; the game
   still squares d1/d2 from XMM copies made before the stores (`movaps xmm4,xmm2` next to
   `movaps [esp+0x60],xmm2`). Source: `__m128 v1 = _mm_sub_ps(..); d1.v = v1;` and `_mm_mul_ps(v1, v1)`
   for the squares (236 -> 175). One stack slot written three times (|lo|, *big, min) = one variable
   updated in place: `below = below * big; below = Vec4Min(below, one);` (175 -> 108; the asm results'
   shared slot then needs the copy-out the game has).
4. **esc44 again**: UpdateLights 0x18BF70 (vehicle/eventmarkers) had `this` in EBX because CModelFx1::Update
   (this=EBX) was called straight from its aligned body; the `static __forceinline` wrapper
   `UpdateFx1(fx, player)` restored the callee's EBX and moved our this to ESI as the game's
   (237 -> 32). A stand-in that ignores `this` shows `regs[-]` in the conv verdict (SetColour, game ECX):
   use `this` in it. Then esc414 (the material load sits between the `on` test and its jcc: a statement
   before the if) and the indexed form -> 10 (regalloc only).
5. **A float the game initialises at entry and overwrites on one path** (`movss [esp+0xc], 1.0` beside the
   sign vectors, the quotient stored over it) is `float inv = 1.0f; if (!IsNearZero(det)) inv = 1.0f / det;`,
   not an if/else (MatrixInverse 0x32930 246 -> 242); exposing inv with CONV_EXPOSE was worse (244).
6. **Pair differences built in a temp slot and copied as ints** into a struct's dx/dy = a CVec2 operator-
   result assigned through a CVec2 view: `*(CVec2 *)&segs[0].dx = pt[1] - pt[0];` after the origin copies
   (UiItemDrawLeaf 0x1C0BD0 242 -> 146; before the origin copies 189). Operand order of a scalar product
   did not change its load order there.
7. Negative: FxSpawnGlass 0x1824C0's convention is now DIFF (ours kind/tbl one register + 10 stack, game
   tbl=EAX/kind=ECX + 9 stack); the esc179 note recorded SAME, so the corona driver's -inlT60 (esc417) or a
   later change moved it; not chased (budget).

## esc427: re-read fields, one full-expression per return pair, out-of-line arms (2026-11-05)

Eight gameplay targets (scores from per-TU harness builds; 0 MATCH change in every TU).

1. **Re-read the field at each use.** DrawFeCellTextFit 0x1C4030 cached `cell->params` in a local; the game
   reloads it (`mov edx,[ebp+0x18]; mov eax,[edx+0x24]`) after WStrCopy, every HudFontTextWidth call and the
   `buf[n] = 0` store (an unsigned short store may alias it). Writing `((const CFeTextBoxLayout *)cell->params)->x`
   at every use: 244 -> 65 (the ellipsis as the `L"\x2026"` literal at .rdata 0x3A7B60 alone had made it 228 ->
   244, because the old stack array had hidden the aliasing). Then DrawFeCellFitB 0x1C3750's `buf[--n] = 0` loop
   (65 -> 22) and the xf tail as `out.pos * xf->scale`, `scaled + xf->offset` (-> 19/20). The CVec2 operand
   order flips with unrelated edits there (`cell->pivot * *limit` fixes the off product but flips the tail:
   37, 57), as esc371 saw in the sibling. StepLink 0x1A5910: the game reloads ring->tail after the
   `data[tail] = g` byte store: store through `ring->tail` and read tail/count after it (217 -> 210).
2. **Two by-value results in their own slots.** Func_12A8B0 0x12A8B0's frame was 0x40 smaller than the
   game's: its two PartMatrix (64-byte) results shared one return slot, as a separate statement each.
   `d.v = _mm_sub_ps(PartMatrix(b).row[3].v, PartMatrix(a).row[3].v)` (MSVC evaluates the arguments right
   to left, so a is still called first) keeps both temporaries alive to the end of the full-expression:
   frame 0xe8 as in the game, 249 -> 210; the PartPos pair likewise, and the clamp's hi/lo declared (hi
   first) before the Length calls, because the game stores 1.0/0.0 before them (-> 205).
3. **An arm laid out at the end that jumps back.** CBoostBar::UpdateEffects 0x1797F0: when the flag is
   clear, the game tests m_self->m_boosting at the END of the function (0x179A0B) and either jumps to the
   grow arm or runs the 2.0/0.0 arm and jumps back into the shared MaxF store tail (0x1798F2). A `bool grow`
   merged into one if/else lays both arms inline. `if (flag) {..} else if (!m_self->m_boosting) { ..; goto
   flame_done; }` followed by the grow arm gives the game's layout: 250 -> 103. What is left is XMM
   numbering only. CFrameTimer::Update 0x1B58E0: an early return the game places after the main path (jle
   forward to the return block) = `if (m_pending > 0) {..} else { ..; return }` (254 -> 210); the accum sum
   through an `__int64` local gives 177 but grows the frame by 8 (accum lives across __allmul).
4. **hud/buttonprompt (0x51230 259 -> 88).** esc425's per-unit SetText stand-in (HUD_SETTEXT_OWN; conv
   DIFF(regs+ret) -> SAME, 225). The boost icon's `pos = (label.x - 4, 19) - (size.x, size.y * 0.5)` is the
   header-inline `CHudSprite::Place(anchor, CVec2(1, 0.5f), s_iconSize, white, fn)`: its by-reference
   arguments get the game's 0x44 frame (was 0x34, 145). The chained `white.x = white.y = .. = 1.0f` stores w
   first; four statements store x..w as the game does (94); the declaration order of `recent`/`pad` follows
   the game's entry stores (88).
5. Negative: FindLink 0x1A0750's 16-bit `mov cx,bx; dec cx` clamp is not reproduced by
   `last = (unsigned short)count; last--;` (folds to the same `lea ecx,[edi-1]`). RunLink 0x1A6070: a
   `CTrafficCar *car` pointer for the next-car lookup gives the game's single `add ecx, base` (256 -> 246),
   but the game's re-test of the computed `sc` pointer (`test ecx,ecx`) survives only there: ours threads the
   `c == 0xFF` branch with either the ternary or the if form. InitCamTuning 0x160B90 (store/push scheduling)
   was not attempted.

## esc428: do-while loops, short fall-through arms, element-wise CVec2 stores (2026-11-05)

1. **No zero-trip test = do-while.** StrikePipDrawNear 0x55150: the game loads the count into EBX, jumps
   into the middle of the loop body (`jmp +0x153`) and closes with `dec ebx; jne`; there is no `test/je`
   before the first iteration. `for (; n; n--)` gives our `je` past the loop and a different layout;
   `do { .. } while (--n);` gives the game's (269 -> 243). Behaviour: identical for count > 0, which is the
   only case this callback serves (the count == 0 marker uses StrikePipDrawFar).
2. **Copy the MATCHing-or-closer sibling's set-up shape.** 0x55150's uv/corner arrays were built from
   CVec2 temporaries (dword copies through slots); the game stores them with movss element by element in
   StrikePipDrawFar's order: `uv[1].x = uv[1].y = 1.0f` first, then `corners[1] = spr->size` and the
   `corners[0]`/`uv[0]` zeros after the half/centre maths, all hoisted above the loop although the loop
   body overwrites `corners` (243 -> 202). A value the game keeps in XMM1 across the loop, recomputed from
   `[esi+8]` beside the CVec2 `half` temp, is a separate scalar `float hx = spr->size.x * 0.5f` (-> 170);
   `(float)ctx->count` read before `int n = ctx->count` gives the game's `cvtsi2ss xmm0,[edi+8]` (-> 168).
3. **Short fall-through arm.** CB3HUDPos::Refresh 0x542D0: `xorps xmm0,xmm0; comiss xmm0,[ebx+0x4c]; jb
   long-arm`, with `t = 1.0` as the fall-through, is `if (m_leadFlash <= 0.0f) t = 1.0f; else {..}`; our
   `if (m_leadFlash > 0.0f) {..} else t = 1.0f;` cached the member in XMM2 and inverted the jump. Together
   with pos/pivot written as member stores in the game's movss order (compact arm pos.x, pos.y, pivot.x,
   pivot.y; other arm pos.x, pos.y, pivot.x, pivot.y with height last) and the closing
   `m_sprites[POSITION]->pos/size` update read at every use (the game reloads `[ebx+0x2c]` after the pos
   store): 231 -> 67 -> 48; the text digits in the game's order (m_posText before m_totalText) -> 32; the
   else arm's pos.y before pivot -> 23. Left: dword-copy store order of colour2 and a late pos store.
4. **Member pointer at every use (esc426/427 again).** CLetterboxWidget::UpdateTransition 0x50F60: the
   game reloads `m_prompt` (`[edi+0x34]`) for the colour store: dropping the `prompt` local and storing pos
   after the colour is built 261 -> 251. The real problem (the game keeps fadeIn in EBX and spills the view
   pointer; ours gives the view EBX) is unsolved; declaring `pool` before `view` changed nothing.
5. **Negative results.** CSfxPlayer::Init 0x13FE10: interleaving `vol[i] = SFX_F(..); *vol[i] = v;` per
   element (the game's visible order) scored 376 vs 261. CCarView::Func_125490: shared `sk`/`nk` products
   for D and G scored 285 vs 245 (the game does not CSE them; it CSEs only the splat of k, kept at
   [esp+0x20]). FxSpawnGlass 0x1824C0: its convention verdict DIFF (ours tbl=EAX only, game tbl=EAX,
   kind=ECX) is the same at -inlT56 and at the default threshold (HARNESS_LINKFLAGS='/d2:"-inlfcsw20"'), so
   esc417's T60 is not the cause; the esc224 order (stack params first, kind and tbl last) gives no
   register param at all (ret 0x2c).
6. **Merge item applied.** CVehicle::Func_122830 returns bool (`mov al,1` at 0x122C11; esc374):
   vehiclesim.h, the definition (`return true;`) and both harness stand-ins; 0x122830 77 -> 73, no status
   change in C_vt_003B1188, playercarrumble or surfaces (the only TUs that reference it).

## esc429: per-unit stand-in conventions, library calls that LTCG re-registers, k-indexed loops (2026-11-05)

1. **A stand-in's convention is per unit (esc425 again).** hudscore.standins.cpp carried its own copy of
   the full CFeSprite::SetText body, which LTCG built as this=EBX, ret 0x1c; the game's 0xF68E0 takes this
   and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX. Replacing it with hud/buttonprompt's CONV_STACK form
   (guarded `H12_SETTEXT_OWN`) gave conv SAME and CB3HUDScore::Refresh 0x585B0 252 -> 185 and ShowBarEntry
   0x57FA0 344 -> 339 with no source change. Check every unit's `conv callee` line for SetText-like shared
   bodies copied into a unit file: the copy does not inherit the fix made in hud_standins.h.
2. **d3d8ltcg.lib functions get register conventions too.** render/menutext's driver linked the LTCG
   D3DDevice_SetPalette and LTCG passed stage 0 in EAX (`xor eax,eax; push ecx`) where the game pushes both
   (`push ecx; push 0`, 0xF2AD7). render_007's driver already pins it with
   `void *volatile g_keepSetPalette = (void *)&D3DDevice_SetPalette;` (address taken = stays __stdcall);
   adding that line moved DrawFeMenuText 0xF29B0 283 -> 280. convverdict only lists game-code callees, so
   this does not show as DIFF: look for `push 0` vs `xor eax,eax` rows at library call sites.
3. **A loop whose tail indexes by the counter.** CEnvironment::PrepareView 0x1891F0 writes the last band
   after the loop as `[esp+edi*8+0x54]` (edi = k = 24): the source indexes corners/uvs by k, not by 2*i,
   and carries `(float)k` in a float (`y`) from one band to the next (the game stores XMM1 from the
   previous `cvtsi2ss` at the top of the body). k-indexed `while (k < 24)` with `y` 259 -> 244; a for-i body
   with only the k-indexed tail scored 254. Also: a value the game stores on the fall-through of a pointer
   test (`jne compute; movss c; store; jmp`) is `if (!p) u = c; else u = ...`, not `u = c; if (p) u = ...`
   (279 -> 259 with the `> 0` byte test that gives `jbe`).
4. **Behaviour fix from a register trace.** CB3TrafficVehicle::Drive 0x1A7910: XMM2 holds g, then is
   reloaded with g_frameTime (0x1A7A86) for `step = (m_speed + g) * ft`, and is then multiplied by 225.0
   (0x1A7AE7) for the k test: the test is `g_frameTime * 225 > m_speed * step`, not `g * 225`. The source
   had read the register as still holding g. Score 276 -> 289 (the game re-reads g_frameTime for the k arm;
   ours keeps it in XMM7); kept for behaviour.
5. **Negative results.** Physics BuildHull 0x128180: a __forceinline helper returning the unused `p + base`
   does not keep the game's dead `add eax,base` (281 unchanged; even the live `t += 3; t[1]` is folded into
   [eax+4] by ours). UpdateEngine 0x136610: `(signed char) & 0xFF` and unsigned char locals compile like
   the plain unsigned char read (the game's `xor edx,edx; mov dl,..; and edx,0xff` is not reproduced).
   CShotTree::Cast 0x1AFC90: per-axis float locals for the SlabClip args 284 -> 289. Refresh 0x585B0:
   function-scope pivot/pos shared by both SetText calls 185 -> 285. Drive: a `ft` local 289 -> 297.

## esc430: old convention claims, SSE-vs-x87 fractions, memory-operand truncation (2026-11-05)

1. **Re-check a convention claim older than convverdict before bisecting it.** esc179 (a9ab3b70) recorded
   FxSpawnGlass 0x1824C0 as "convention matches (tbl=EAX, kind=ECX, ret 0x24)"; esc428 read today's DIFF
   (kind on the stack, ret 0x28) as a regression. Building a9ab3b70's own src/include/harness/config with
   today's harness (`git archive a9ab3b70 src include harness config | tar -x -C build/<scratch>`, then
   `B3_SRC_ROOT=<scratch> B3_INPUT_ROOT=<repo> python tools/harness.py ...`) gives the SAME DIFF; harness.py
   changed only in reporting, CRT stubs and support.lib pool constants since. So the old claim was a
   by-eye misreading (the driver comment `eax = 0, ecx = 0xc` describes the game's call site). Notes written
   before 2026-11-03 (tools/convverdict.py) that say "convention matches" are unverified. In our body kind is
   register-ineligible: (tbl, kind) declaration order gives identical bytes and CONV_STACK(tbl) leaves no
   register param; the sibling FxSpawnSteam with the same single `&g_fxSteamKinds[kind]` use gets EAX. Open.
2. **A fraction the game computes in SSE at a join and spills for an x87 conversion** (`cvtsi2ss xmm1,eax;
   subss xmm0,xmm1; movss [esp+k],xmm0` before `if (tbl)`, then `fld [esp+k]; fmul; call __ftol2` inside it)
   while ours does `fild [last]; fsubr [sum]` inside the arm = the subtraction written in EACH arm of the
   preceding if/else (`frac = sum - (float)n1;` / `frac = sum - (float)n0;`), not once after it from a
   `last` local: FxSpawnSteam 0x1820D0 251 -> 223, FxSpawnGlass 0x1824C0 231 -> 215 (no other corona score
   moved).
3. **Each lerp stored to its own stack float and converted with `cvttss2si eax,[esp+k]`** (the result moved on
   to ECX/EDX at once) is core/ftoi.h's FloatToInt (asm-named argument), not `(int)expr` (ours: x87 + _ftol2)
   or `(unsigned char)`: DrawSkids 0x3BA10 267 -> 221. The game's byte-register pack after it (`xor ebx,ebx;
   mov bh,al; mov bl,dl; movzx`) comes from unsigned char components and a Horner expression
   `((c3 << 8 | c1) << 8 | c2) << 8 | c0`, which reproduces those forms but scheduled the pack later (232):
   kept the int form.

## esc431: duplicated stand-ins with the wrong convention (2026-11-05)

A sweep of `tools/standinaudit.py --conv` (build/reports/standinaudit.tsv) for unit files that carry their own
copy of a commonly stubbed game function, compared with a copy that is SAME elsewhere. 116 DIFF rows have
NONMATCHING callers; outside the low-priority TUs, 15 copies were re-tried (per-copy table: build/reports/
esc431.txt). Kept: 7 copies in 5 TUs; reverted: 6; no MATCH changed.

1. **A stand-in that never uses some of its stack parameters loses them.** LTCG drops dead parameters, so the
   callee's `ret` shrinks and the caller pushes less than the game: hudscore.step.cpp's CSfxPlayer::Play
   (`g_stepSink = channel + (int)id;`) came out ret 8 where the game's 0x141010 is ret 0x18. fe_standins.h's
   FE_STANDIN_PLAY form (CONV_STACK on every stack parameter, all of them summed after the call) fixed it:
   0x57040 StepBarWidget 1948 -> 1911. A DIFF:ret row whose build side has FEWER stack slots than the game is
   this case.
2. **A library stand-in (d3d8ltcg.lib, RenderWare) gets register parameters from LTCG** like any of our
   functions. Where the game pushes every argument, take the stand-in's address (esc429's SetPalette line):
   viewrender.cube.cpp's CreateTexture2 / CreateSurface2 / GetCubeMapSurface2 / LockRect, `void *volatile
   g_pinCube[] = { (void *)&.. }`, 0x40B90 292 -> 270; viewrender.blur.cpp's RwXbDrawWithState (cdecl), 0x41EC0
   914 -> 877. A game function whose arguments are all pushed and caller-popped can also take CONV_STACK on
   each parameter (track/roaddebug's DrawShadowConst5 0x43EC0: 0x2C640 1413 -> 1409). The address pin is not free
   for game functions: OpenCarShow 0x717B0 pinned in flow/gamelobby cost 0x6DE50 217 -> 229 (reverted).
3. **Copy the SAME body exactly, including its loop shape.** C_vt_003AB374's own SetVisible (a `for` loop)
   came out this=ESI; C_vt_003AB32C's if + do-while copy of the same body is this=EDI like the game's 0x4E300:
   0x50F60 251 -> 231. C_vt_003ABEFC's leaf ButtonAPressed (player=EAX, edge=ECX, ret 4) -> the gamemodes/crashmode
   / C_vt_003ABF14 form (player sunk, opaque call, edge + *this after it, m_b38 store): 0x787C0 97 -> 95; its
   Func_154A0 -> flow/awards.stepb's esc77 form (a local loaded before the first of two calls takes ESI, `this`
   keeps EDI): 95 -> 93.
4. **A SAME convention does not always score better.** hud/scorelist's SetText in hud/hudscore's form (CONV_STACK(pos),
   text/pivot into an own sink, own call) is SAME but moved 0x58AD0 429 -> 424 and 0x58F80 1259 -> 1278: kept
   off behind `#ifdef H13_SETTEXT_SAME`. Summing into a shared sink with `+=` (`g_initI += (int)pivot`) put
   pivot on the stack too (ret 0x24): esc366's own-sink rule applies to stand-ins copied between units. Neutral
   (reverted): AC06C ButtonAPressed (137), hud/hudscore.show SetupTextBox reading this before the call (339),
   screens/messagescreen SetupFull leaf form (27); AB508 SetupTextBox with `xor eax,eax` in its asm clobber 310 -> 313.

standinaudit false positives seen in this sweep (the VA comes from a comment that names two functions):
CB3BackgroundComponent::Start paired with 0xBA100 (Update; six rows), IntToWStr with 0x4F630 (that is
CB3HUDCrashStyle::SetCount; four rows in hud_standins.h), CSfxPlayer::PlaySwoosh with 0x141010, and hud/scorelist's
CFeTexDict::Alloc 0x1C6850 (convverdict pairs the game's call with our FreeInline; Init inlines Alloc in the
game, and an unpinned noinline Alloc cost 0x58AD0 426 -> 612).

Consolidation (proposal, not done): the most-copied stand-ins are C_vt_003AB4B8::Release 0x20CD0 (42 files),
Utf8ToUnicode 0x1B2C60 (37), CFeTexDict::Alloc 0x1C6850 (36), IsShowingReplay 0x17310 (32), CSfxPlayer::Play
0x141010 (31), Flush2D (31), Draw2DSprite (28). Almost all copies are SAME already; the DIFF ones with
NONMATCHING callers are listed above. A shared header per callee with an opt-in macro (fe_standins.h's
FE_STANDIN_PLAY, hud_standins.h's HUD_SETTEXT_OWN) is the pattern to copy, but each copy's sink names and
clobber sets are tuned to its unit (esc366, esc418), so moving them is a per-unit measured change, not a bulk
rewrite.

## esc432: caller-pop register-`this` functions, double identity, by-value component copies (2026-11-05)

1. **conv `DIFF(ret)`: game `ret` (caller-pop), ours `ret 4`, same registers = a free function, not a member.**
   0x3C390 takes the pool in EDI and the time on the stack; its one caller 0x17F790 pops the argument
   (`push eax; call; add esp,4`). Declared `void CShapeParticlePool::Draw(float)` it is callee-pop (R1: members
   are callee-pop). As `void DrawShapePool(CShapeParticlePool *pool, float time)` LTCG still gives the pool
   EDI and the verdict is SAME. effectsmanager.cpp already called it as a free function (non-MVP path); the header
   member was removed and a free declaration added (include/render/shapeparticles.h).
2. **A matrix the game fills with a full identity before an opaque XG call and again after it** (12 zeros and 4
   ones at [esp+0x20..0x5c], then after `call 0x1CF251` nine zeros, two ones, the translation, and the last
   two ones) = `XGMatrixIdentity(&world)` written twice, the translation stored after the second. The first set
   is dead but stays because `world`'s address escapes to XGMatrixMultiply later. This removed the 0x40 frame
   difference esc430 reported (0x178 = ours with the axis copies below).
3. **An XGVECTOR3 built from three movaps copies of one CVec4** (copies at +0x150/+0x160/+0x170, x read from
   one, y from another, z from the third) = three by-value accessors inlined, one per component. CVec4 cannot
   be a by-value parameter (C2719, align 16), so the accessor takes `__m128` and copies it:
   `static inline float Vec4X(__m128 v) { CVec4 c(v); return c.x; }`. Named `XGVECTOR3 dir(..)` before the
   first identity gave the game's slot layout (74); the same temporary in the argument list scheduled the
   identity zeros first (101).
4. **Three clamped components computed z, y, x into slots, then stored x, y, z, w** = three locals in that order
   (`float tz = MinF(..); float ty = ..; float tx = ..;`) followed by the member stores; a CVec4 built with
   `_mm_setr_ps` adds a movaps copy.
5. **0x104E20:** `movsx ebx, byte [..]; test bl,1` = an `int` local loaded from the signed char, not a
   `signed char` local (ours tested the byte with a constant held in BL); `comiss xmm4(0),[m]; jb skip` =
   `if (0.0f >= m && ..)`, not `!(0.0f < m)` (287 -> 280). Still open there: the game shrink-wraps EBX (its
   early return pops only ESI/ECX and keeps a separate copy of the tail's three stores), ours pushes EBX at
   entry for the byte constant 1 and tail-merges the copies.

## esc433: `0 - a*K` folding, CMatrix assignment through a pointer, forceinline helpers (2026-11-05)

Report: build/reports/esc433.txt (filed under docs/research/ by the coordinator).

1. **`0.0f - a * K` in one expression folds to `a * -K`.** VC 7.1 rewrites the subtraction from zero of a product
   with a literal into a multiply by the negated literal, so ours reads `-57.29578f` from the pool where the game
   keeps `57.29578f` and does `xorps r,r; subss r,x`. Name the product first: `float p = ATan2(..) * RAD_TO_DEG;
   float pn = 0.0f - p;`. Signature: `tools/constset.py` lists `-K` in ours_only and `K` in game_only (or as a
   count difference). Cases: CCamRig::Prepare 0x15A970 (two sites, 247 -> 213, constset clean), DrawGlobe
   0xF31E0 (`latScale = 0.0f - latDeg * 1.1428572f`, 2535 -> 2524). Not every row is this: water 0x41EC0's
   `0.0f - (..) * tapX * 0.05f` split fixed the constant but scored 877 -> 890 (reverted; its expression shape
   differs elsewhere), and playercarrumble 0x117F90's `b + (int)(x * 31.0f)` -> `b - (int)(x * -31.0f)` is an
   integer add/sub rewrite that a temp does not stop (esc262).
2. **CMatrix assignment `look = m_mat;`** copies the four rows with movaps through a pointer register
   (`lea esi,[edi+0x40]; movaps xmm0,[esi+0x10]`); four `look.row[k].v = m_mat.row[k].v` statements address the
   rows off `this` (`[edi+0x50]`). A load the game hoists above the copy (`mov ebx,[..+0x204]` before the rows)
   is a pointer computed before it in the source (0x15A970 290 -> 247).
3. **CVec4 copy-construct vs `.v` assignment** (esc401 again): `CVec4 A0 = *c1;` gave four dword moves through
   EBX where the game copies with movaps; `CVec4 A0; A0.v = c1->v;` matched the instruction count (0x130C80
   289 -> 206, 564 -> 548 instructions = the game's).
4. **A `static inline` helper the game expands at every use** (three FrameHold calls: inline strlen + atol) may
   stay out of line in ours under /Ob1 and LTCG; `__forceinline` (0x19B1E0 292 -> 176). Escaping the globals
   the function stores (g_texAnimTick/Phase) then reproduced the game's re-read of `owner->set` and its
   duplicate `numActive > 0` test (176 -> 124); the driver note that blamed the escape for an EBX home was the
   out-of-line call.
5. **CONV_STACK on a pointer param the game reads from [ebp+8]** (DrawGlobeQuads 0xF59B0: ours had it in EDI,
   290 -> 269, frame then 0x24 = the game's).
6. **tools/standinaudit.py pairing** (Part A): slash lists `0xA / 0xB Name1 / Name2` pair by position; an
   address paired with the definition's own name wins anywhere in the comment block; a fallback address must
   be a game function start (functions.csv), and a prose address must not be symbols.csv's name for another
   function. DIFF rows 588 -> 462 (105 call-site/prose rows on driver caller helpers dropped, ~20 re-paired).

## esc434: block-scoped frame overlay, range-test layouts, CVec2 operand load order (2026-11-05)

1. **DrawShapePool's time is a float everywhere.** effectsmanager.h's CB3EffectsManager::m_poolArg (+0x64578) is a
   float (0x17E490 stores 0.0f); effectsmanager.cpp's local int declaration and its B3_MVP #ifdef are gone, the driver
   stand-in takes `float time`. The game's call site `mov eax,[esi+0x64578]; push eax` (0x17F790) is the
   ordinary push of a float in memory: every corona score is unchanged (0x17F770 MATCH in the harness and in
   ltcgfull; both objects reference ?DrawShapePool@@YAXPAUCShapeParticlePool@@M@Z).
2. **The frame overlays by block scope.** MSVC 7.1 gives two locals/temporaries one slot when their *block
   scopes* are disjoint; liveness alone does not do it, and the declaration point within a block does not
   move a slot (0x183EF0: declaring `CVec4 d` right after p gave the identical build). Evidence: FxHit183EF0
   0x183EF0: the game's FxPlacePos return temporary uses SFxPoints pts's slot ([esp+0x20]); with pts in its
   own `{ }` block (FxPoints180650 .. the last FxSpawnSteam) our frame shrank 0x88 -> 0x78 (221 -> 146); the
   game also puts the `-d` temporary of the rumble tail in vel2's slot, and a block holding vel1/vel2 that
   closes after `d = vel1 - vel2` (d declared outside) took it to 140. Still open in both 0x183EF0 and its
   sibling 0x184590: the game puts the FIRST VelocityAt return temporary in vel2's slot (vel2 declared after
   it) and orders vel1 below vel2; ours gives that temporary another block's slot and orders vel2 below vel1
   (copy-init removes the game's copies via RVO: 168; declaring vel2 first: no change).
3. **Range tests.** For `k = dist <= 1500 ? 0 : dist >= 20000 ? 25 : (dist - 1500) * c` the game has
   `comiss 1500,dist; jae k0` (k0 shared with the not-hit path), then `comiss dist,20000; jb compute` with
   the 25 arm falling through: written `if (!(dist <= 1500.0f)) { if (dist >= 20000.0f) k = 25; else k = ..; }
   else k = 0;` from a `float dist = src->dist;` local (one load for all tests). The n block,
   `comiss 700,dist; jb more` with `n = 0` falling through, is `if (dist <= 700) n = 0; else if (dist >= 20000)
   n = 24; else n = ..;`. 0x183EF0 277 -> 221, 0x184590 276 -> 175 (same block). Behaviour is unchanged
   except for NaN, where the new form is the game's.
4. **CVec2 operator*(a, b) operand order.** With both operands in memory the inline `r.x = a.x * b.x` loads b
   and multiplies by a: `spr->size * ctx->scale` gives `movss [ctx+0x10]; mulss [spr+8]` where the game has
   the opposite, so the game's source is `ctx->scale * spr->size` (or the operator's operands are the other
   way round). 0x1C23E0: the swap fixed the first products and the style->outline register hoist, but the
   shadow products then come early (289 vs 288; reverted, note updated).
5. **InitCamTuning 0x160B90** stays at 250: its game store order (f[22] before f[20]/f[21]) in the source
   gave 248 only; the difference is where the scheduler puts the RegisterVector pushes.

## esc435: constant folds within one expression; `constset.py --signpairs` (2026-11-05)

Report: build/reports/esc435.txt. esc433 found that `0.0f - a * K` written as one expression compiles to
`a * -K`. The cause is general: within ONE expression our compiler rewrites the constants of a float chain, and the
game (whose source evidently wrote the steps as separate statements, or whose compiler pass ran differently) keeps
them apart. A named intermediate (`float p = a * K;` on its own statement) stops every rewrite seen so far:
1. **`x + a * -K` becomes `x - a * K`** (the inverse of esc433): the game reads `-K` from its pool and adds
   (`mulss r,[-K]; addss r,x`); ours reads `+K` and subtracts. Fix: `float p = a * -K; x = p + x;`.
   0x1A7910 Drive (`m_bc` sway, -0.05 at 0x3B1A84, game 0x1A80DB): 289 -> 255; 0x15B320 CamReseed (`d += s * -360`,
   esc385's open item): 108 -> 98; 0xC6720 (`(c + 1) * 0.5 * -0.75 + 1`): 2217 -> 2210.
   Not for integer casts: `b + (int)(x * K)` -> `b - (int)(x * -K)` resists every source form (esc262, 0x117F90).
2. **`a * K1 * K2` becomes `a * (K1*K2)`** even though `*` is left-associative: ours reads the product (7.5 for 2.5 *
   3, 0.245872 for 0.44704 * 0.55), the game multiplies twice. Also across a non-constant middle operand
   (`dt * 2.5f * m * 3.0f` -> `dt * m * 7.5`, 0xEFF90). Fix: `float t = a * K1;` then `t * K2`. 0x19F560 524 -> 510,
   0x16D420 (SweepFill, a forceinline helper) 1725 -> 1719, 0xB6F90 917 -> 915, 0xEFF90 1746 -> 1745.
   Counter-case: 0x585B0 (`inv * 19 * 0.14210526`) became constset-clean but 185 -> 188; reverted. Measure each.
3. **A component-wise `/ 255.0f`** where the game builds the vector and divides by a splat
   (`shufps xmm0,xmm0,0; divps`, 0x1A1E0 at 0x1A45A): ours folds each constant component (255/255 -> 1, and reads
   1/255). Fix: assign the raw components, then `v.v = _mm_div_ps(v.v, _mm_load1_ps(&k))` with `float k = 255.0f`:
   398 -> 361. Same values, not a behaviour difference.
4. **Folded literals hide behind 6-digit rounding**: 0x136610's pitch factor is 0x3B1BE4 = -0.14999998 =
   `0.85f - 1.0f` (a lerp from 1 to 0.85), not -0.15f (0x3A5A08 also exists in the pool); constset's default
   rounding showed it as -0.15 vs our 0.15. `v * (0.85f - 1.0f)` 281 -> 264, plus the named product 259. And
   0x19F560's literal 0.153846f was a rounded 2/13 (pool 0.15384616 at 0x3B1E38; the four .data copies are
   0.153846): 0.153846160f (esc208's 9-digit rule).

`tools/constset.py --signpairs` lists these directly (build/reports/constset_signpairs.tsv: va, tu, kind, game,
ours), with EXACT values: a value the game reads more often than ours paired with one ours reads more often, as
`neg` (g == -n: items 1 and esc433), `neg~` (negated up to a few ulps: item 4), `ulp` (same sign, other bits: a
folded or rounded literal), `recip` (g ~ 1/n: item 3, esc208's `c/K`), `prod` (n ~ g1*g2: item 2) and `sum` (n ~ g1+g2
or |g1-g2|, noisy). Tests in tools/test_constscan.py. 2026-11-05 tree-wide: 18 functions; all real leads fixed above
except 0x15E550 cameratuning (prod: 2.2369*0.02 and 0.5*pi/180; esc434's file at the time). Spurious rows: counts
only (0xF8B90 -0.005, 0x12A210 -1: both sides read both signs, a CSE difference), independent 0.5 / 2.0 uses
(0x1797F0, 0x13FB30, 0x1659A0, 0x48C00, 0x112E70 `recip`), a rewrite (0x5CA10), a stale build (0xEF600 `sum`).
Read the game disassembly for each row before editing.

## esc436: inline_depth(0) blocks __forceinline; stand-ins that never read `this`; unsigned rng (2026-11-05)

- **`#pragma inline_depth(0)` also blocks `__forceinline`.** Regions put under inline_depth(0) so that the game's
  out-of-line CVec4::Normalise (0x11640) is called also lose every header inline and every `static __forceinline`
  helper. Symptom: many `!<` rows where the game has a helper's body and ours a `call ext` (the harness diff shows
  ours 30+ instructions shorter). Write the helper out in the body (the TU's other inline_depth(0) regions already
  spell out Dot/Cross); a helper made of `__asm` (core/maths.h ClampF) is written as its four `__asm` lines with
  the params as named locals in the game's store order (hi, lo, x). 0x1778C0 CalculateNearEdgePosition: the
  NearLaneCheck loop copy 313 -> 214, ClampF 214 -> 176; stepping `rnode` itself in the flat-link fix-up instead of
  a copy (`if (rnode > 0) rnode--; else rnode++;` = the game's `test di,di; jbe; add edi,0xffff; jmp; inc edi`)
  -> 170. AILaneOffset 0x1754B0 stays MATCH.
- **A stand-in that never reads the object it is given lets LTCG delete the caller's stores into it.** The
  track/neartrafficdebug driver's CLine3D::Draw (this=EDI) wrote a.x/b.y and never read a/b, so DrawNearTrafficBounds 0x2C140
  lost every `line.a = p[i]` movaps copy and the p[] array itself (frame 0xE4 vs the game's 0x114, 43 `!<`):
  `g_linePtr = this;` (a `static CLine3D *volatile`) at the end of the stand-in, 309 -> 180. Look for this when the
  game's frame is BIGGER than ours and the missing rows are stores into a local passed by address. The other
  CLine3D::Draw stand-ins (assets/hulldebug/005 drivers, harness/vehicle/debugdraw_standins.h) read only a.y/b.y: a lead,
  not measured.
- **Frame overlay (esc434) again:** in 0x2C140 the game's loop puts q1 in green's slot, so the racer-box part
  (green, p[]) is its own `{ }` block: frame 0x114 = game, 180 -> 155. In 0x16EC70 the movaps copy of a member
  vector is `dir.v = r->m_1af0.v` (esc433), and m2's rows read from m1 (the game forwards m1's registers): 295 -> 223.
- **`(float)rng.a` is signed; the game converts CRandom::a as unsigned** (`fild; jge; fadd 2^32`, and the whole
  expression around it then runs on x87: `fld f; fsub 14; fmul 0.1; fdivr 1.0 ... fmulp`). 0x10CD10 had
  `(float)table->m_rng.a`: behaviour fix to `(float)(unsigned)`; together with the Func_125100
  point re-read through `car->m_matrix` (the game reloads [esi+0x204]), m_D0 copied to a local before Length() (the
  game's dword copy into the slot the later `CVec4 v` reuses) and `m->row[2].Dot(contact)` (0x13C60 this=ECX is the
  row): 309 -> 8 (one build). A grep of src/ for other `(float)...rng.a` without `(unsigned)` found none.
- **`1.0f / (float)n * K` in one expression folds to `K / n`**: the game's `movss 1.0; divss; mulss K` needs the
  reciprocal named (`float inv = 1.0f / (float)total;`), 0x181130 298 -> 285 (esc435's in-expression fold family).
- Not solved: 0x1AF980 CCollMesh::Query (304): the game copies seg->to.c / box.a.c / box.b.c to stack slots with
  int moves before each SlabClip call; block-scoped float locals give the game's frame but `to` still loads straight
  from seg (310).

## esc437: exposed loop counters, inline_depth(0) ctor calls, out-param helpers (2026-11-05)

1. **A loop counter kept in memory = `CONV_EXPOSE(i)`.** CEnvSlot::Update 0x17C170: the game stores `i` at
   [esp+0x14], reloads it at every use and rebuilds `i*48` for `g_slotCars[i]` each pass (`lea ecx,[eax+eax*2];
   shl ecx,4; mov edi,[ecx+0x64b38c]`, inc/store at the bottom 0x17CB6C). Ours strength-reduced the index into two
   pointer IVs kept in stack slots (`mov [esp+0x20],0x1007734a`, `mov [esp+0x24],0x1007763c`). `CONV_EXPOSE(i);`
   as the loop body's first statement makes `i` address-exposed, which kills the strength reduction: 323 -> 230
   (TU MATCH count unchanged 16). Then the `m_00` point pointer read in each arm after the `m_08` test (game reads
   [ebx] after the car-position copy): 212.
2. **A dead `flag |= x` kept in a stack byte = `CONV_EXPOSE(flag)`** (0x145F60: `mov cl,[esp+0x13]; or cl,al;
   mov [esp+0x13],cl` every pass, the slot reused by the second loop's `found`): 318 -> 309; the bool read as a
   bool (`*(const bool *)(racer + 0x11EE)`, no `setne`) 304; the retire scan's `break` after `found = true` (the
   game jumps out of the k loop on the first hit, 0x14618F) 291. Exposing `this` (to imitate the game's `this` in
   EDX reloaded from the argument slot) made it worse: 371.
3. **`#pragma inline_depth(0)` turns ctors and CVec4::operator= into calls.** ShowBarEntry 0x57FA0 is compiled
   under inline_depth(0) so Lerp (0x340E0) stays a call, but the same pragma kept the static SBarBoxParams ctor and
   `colour2 = g_hudManager.colourHi` out of line (`call` the game does not have; convverdict paired our ctor with
   the game's 0x1C2790). The game expands the guarded static init in place (0x581B6: movss from .rdata
   1.5/30/-5, guard bit 0 of 0x754C60): an aggregate initialiser `static SBarBoxParams s_box = { 1.5f, 1.5f, 30.0f,
   -5.0f, g_font, 0, -1 };` (dynamic because of g_font) gives that with no call, and `colour2.v = ...v` copies with
   movaps. With the 8 sprite stores through one pointer local: 339 -> 293.
4. **An inlined helper that compares against the caller's stack slot writes through the caller's pointers.**
   0x105BD0: the game initialises `best = FLT_MAX` at [esp+4] and `nearest = 0` at [esp+0x10] at entry and the
   inlined NearestRacer loop compares and stores those slots; ours had the helper's own `best`/`nearest` locals
   (FLT_MAX loaded inside the arm, nearest in a register). `void NearestRacer(car, s, float *best, CRacer **nearest)`
   with `*best > d2`, `*nearest = ..`: 328 -> 287; a `const CMatrix *m` held across the Slot5 vcall keeps the
   instruction count at the game's 249.
5. **The loop's pointer IV is the first address the body uses.** 0x166790 builds `&cand[i]` (pushed to
   FlowShotSetup) then `cand[i].data + 0x70` (KeyLookup); ours walked `+0x70` and rebuilt `&cand[i]` with
   `lea ecx,[esi-0x70]`. `CFlowSnapshot *cs = &cand[i];` used for both: 269 -> 195 (after `pos.v =
   e->node.m_sphere.v` for the game's single movaps copy, 327 -> 269). Not it: CFlowShotCtl padded to the 0x50
   bytes the game's frame suggests (228), the set-up locals closed in a `{ }` block (211).

## esc439: forceinline views under inline_depth(0), driver argument order, folded addends (2026-11-05)

1. **A `__forceinline` view member becomes an out-of-line wrapper under `#pragma inline_depth(0)`.**
   hud/hudwidget.h's `CHudSprite::SetText` is a view that calls `CFeSprite::SetText` 0xF68E0. esc437 put
   ShowBarEntry 0x57FA0 under `inline_depth(0)` (for Lerp), and the harness verdict then showed SetText
   DIFF(regs+ret): ours this=ECX, 9 stack params, ret 0x24. That row's symbol was `?SetText@CHudSprite@@`, the
   view's own out-of-line copy, not the stand-in. hudscore.standins.cpp's CFeSprite::SetText (esc429's
   CONV_STACK form) reads SAME in Refresh 0x585B0, which is outside the pragma. Calling
   `((CFeSprite *)e->m_00)->SetText(..)` at both sites made SetText SAME and took 0x57FA0 from 293 to 274.
   **Rule:** when a convverdict callee row has a view or wrapper's mangled name inside an `inline_depth(0)`
   region, bypass the view; don't edit the stand-in. This is the same mechanism as esc436 (inline_depth(0)
   blocks `__forceinline`), but the symptom is a convention DIFF rather than missing body rows.
2. **Check the driver's argument order against the game's push order.** assets/skin's driver called
   `Skin(out, g_bones)` with g_bones = 0x5A8120, but the game's site (0x12EB25) pushes edx (computed) first
   and then 0x5A8120, so the constant is the FIRST stack param (out) and the computed one is bones. With the
   names swapped, LTCG registered the wrong param (ours: this=EDI, or bones=EBX after a half-fix; game this=EBX).
   With the corrected driver and the body as `m.row[r] += b.row[r] * w` (CVec4::operator+=), the bone copied
   through one `const CMatrix &`, and CONV_EXPOSE(m) (the game stores the blend rows after every bone), the
   score went from 353 to 326. Not it: CONV_STACK(bones) (this also went to the stack, 352), zero/m/&m hoisted
   before the loop (328), CONV_EXPOSE(pm) (337).
3. **A "folded" constant beside a missing addend is a behaviour bug.** SFxFireSys::Spawn 0x189D50 had
   `hiD.y = 1.0f + 0.8f` and `x = rand * 0.4f * (intensity * dt)`. The game stores 1.0 ([0x3B168C]) to both
   hiD.x and hiD.y, and does `fmul [0.4]; fadd [0x3A5600 = 0.8]` before multiplying by intensity*dt. Fixed to
   `x = (rand * 0.4f + 0.8f) * (intensity * dt)` and `hiD.y = 1.0f` (370 -> 349). Then: dirScale.x/z stored
   at the top of the kind loop as the game does (311), and `CVec4 q2; q2 = RandPointInRange(..)` (the game
   copies it out of `[eax]` into its own slot; esc179's initialised form was right only in the older
   context: 281). Not it: writing p into q1's slot (288), `off = q1 * dirScale` with operator* (288).
4. Not solved, for the next round: Func_105340 0x105340. The game re-materialises 0.0, 1.0 and -1.0
   inside the countdown block (`xorps xmm0,xmm0`, and it reloads `[0x3B16C0]` after the ClampedDotR call),
   while ours hoists `xorps xmm3,xmm3` to the entry and keeps xmm5 (-1) live across the call. Untested lead:
   the MAIN body as a forceinline helper, with the countdown left in the function (the helper form already
   tried had it the other way round).

## esc438: dead sibling clamps, depth-0 wrapper definitions, folded `x*0.5+0.5` (2026-11-05)

1. Dead computations the game keeps only partly. SFxBurstReq::Burst 0x186E70 has a game-only
   `dot(vel,vel) -> [esp+0x14]; comiss [0x395D58 = 2500.0]; ja skip; sqrtss -> [esp+0x1C]` whose result is
   never read. It is FxBurst182CB0's speed clamp (`float lenSq = LengthSq(v); float k; if (lenSq > 2500.0f)
   k = 1.0f; else k = Sqrt(lenSq) * 0.02f;`) with k unused: written out verbatim, the dead `k = 1` and the
   `* 0.02` vanish and only Sqrt's address-taken temporary store survives, exactly as in the game (331 -> 291).
   Then in the same function: vel loaded with `vel.v = p->v` before the switch (game `movaps xmm1,[edx+0xb0]`;
   the struct copy gave four dword moves): 225; the two splats through `vel * 1.15f` / `vel * 0.55f`
   (CVec4::operator*(float): `movss [esp+k]; lea; movss; shufps`), full first: 179; `vb = Vec4Add(base,
   extra * r)` (the game builds vb before the 2nd RandPointInRange call and keeps it in a slot): 156;
   CONV_EXPOSE(vb): 153. Exposing base/pos/extra too was worse (175/175/156).
2. One header inline out of line, others expanded. Func_10D490 0x10D490: the game calls CVec4::Dot
   (0x13C60) for `dist` but expands the later Dot, Abs and the vector operators. playercarrumble's
   esc265 form (wrapper at default depth, function under `#pragma inline_depth(1)`) changed nothing here:
   the Dot was inlined into the wrapper's own body first. Defining the wrapper under
   `#pragma inline_depth(0)` (so its body keeps the call) and the function under inline_depth(1) gives the
   game's `mov ecx,row; lea eax,d; call 0x13C60` (350 -> 269). Remember: a `// FUNCTION:` comment binds to
   the next definition, so put helpers above the comment (`symbol not found` otherwise).
3. Same function: `x * 0.5f + 0.5f` is rewritten by VC as `(x + 1.0f) * 0.5f` (ours `addss [1.0]; mulss
   [0.5]`, the game `mulss xmm3; addss xmm3` with 0.5 in XMM3): name the product (`float half = .. * 0.5f;
   float k = half + 0.5f;`, 223 -> 211; the esc435 rule for another fold). A value the game keeps in its
   stack slot and re-reads before each test (`movss xmm2,[esp+0x10]` after an fstp) = CONV_EXPOSE(a)
   (265 -> 223). A global the game loads once into XMM1 before a branch chain = one local (269 -> 265).
   `comiss 15,dist; jbe return` = `if (!(dist < 15.0f)) return;` (205 -> 202; `dist >= 15` lays out jae).
4. Leads not solved: 0x10D490's k is computed before the `speed < g_flowTune[0]` test in the game (ours sinks
   it into the if); 0x186E70's frame (0xe4 vs ours 0x94: the game keeps pos/base/extra in slots across
   RandPointInRange, which clobbers only XMM0/XMM1); 0x173790's merged return tail (game after arm 1, arm 2
   jumping back; IR-distinct copies via a named `float r` in either arm did not move it, 342);
   0x1807C0's kind load (`xor edx,edx; mov dl,[..]; and edx,0xff` into EDI; `& 0xFF` and `(unsigned char)`
   casts do not produce it; reading `wet` before `active` 351 -> 345).

## esc440: per-arm sums, values built before a call, twin text builders (2026-11-05)

1. **A value the game builds BEFORE a call and adds from its slot after it is an exposed local.**
   FxBurst182CB0 0x182CB0: the game computes `vec = q + dq * r` and stores it to [esp+0x90] before the first
   RandPointInRange call, then `addps xmm0,[esp+0x90]` on the returned point. Ours kept `dq * r` in XMM2 across
   the call and added q afterwards. `CVec4 vec = Vec4Add(q, dq * r); CONV_EXPOSE(vec);` (esc438's
   0x186E70 form) took it from 322 to 306, and the same for the spark arm's vec2 to 297. xmmclobber shows no
   clobber difference for RandPointInRange, so this is not a stand-in effect.
2. **A shared sum after an if whose arms the game ends with different load orders = the sum written in each
   arm.** 0x182CB0's `count = rate; if (big) count = rate * 7; total = count + acc;` hoisted the rate load above
   the branch. The game has `rate * 7 + acc` in the big arm and `acc + rate` (acc loaded first) in the other:
   `if (big) total = rate * 7.0f + g_fxSparkAcc; else total = g_fxSparkAcc + rate;`, plus `p.v = pos->v` for
   the game's movaps copy (357 -> 322).
3. **Twins first.** BuildFeTextRects 0xF6B40 is FeTextRectsB 0x1C4FA0 (render2d/sprites) with an inlined glyph
   search and a kern term. lookalike.py lists 0x1C4FA0 at 0.80. Rewriting the draft (scalar floats) in the twin's
   CVec2-temporary form (a `ts` copy, `scale = size * ts`, a `pos` copy, off/tl/ext temporaries, `*corner++`)
   took it from 352 to 234. g_font is written at each use: the game reloads it between texSize.x and texSize.y.
   Not it: `size * CVec2(g_font->texSize.x, g_font->texSize.y)` (238).
4. **Grid measure 0x1C4A60 (353 -> 267).** The game tests `FE_GRID(spr)->cells[i].measure` and then re-reads
   the cells for the call: the test goes through the path, and the cell pointer is taken inside the if (353 -> 269).
   The row and column totals live in a stack pair and go to spr->size with two int moves, so they are one
   `CVec2 total` (x = width, y = height), and `spr->pos = spr->invSize - off` uses operator- (267).
5. Not it / leads: block-scoping 0x182CB0's a..d range constants (373, worse); 0x12A210's three Func_129640
   result temps (game slots 0x50 / 0xa0 / 0xe0): named CMatrix locals or `const CMatrix &` bindings fold away
   (frame stays 0xa4, 465). FxBurst1834E0 0x1834E0's conv verdict is DIFF: the game takes `end` in EAX and ours
   keeps all nine params on the stack, so fix that before anything else there. (esc442: not reproduced; the
   verdict is SAME at HEAD.)

## esc442: range locals reused as loop temporaries, R11 reaches stand-in helpers (2026-11-05)

1. A range-building local the game reuses inside the loop. FxBurst1834E0 0x1834E0 builds three SFxRandRange
   from two scratch CVec4s `lo`/`hi`; the last `hi` is (0.8, 0.66874, 0, 0.75). In the loop the game stores the
   particle colour's x/y/z into hi's own slot ([esp+0x34..0x3c] before the pushes) and passes `&hi`, so w is still
   0.75: there is no separate colour local. Writing `hi.x = r.z; hi.y = r.z; hi.z = r.w * r.z; AddParticle(hi, ..)`
   with rE built before the s/diff copies (the game's order) took 375 -> 346; rE-first alone was 377. Read the
   game's slot for a loop store before declaring a fresh local: when it equals a pre-loop local's slot, reuse that
   variable. Not every reuse holds: the game's RandVec4InRange result also sits in lo's slot, but `lo = ..` there
   scored 355 (the scheduling around the copy changes).
2. R11 applies to helpers called from a stand-in. To force CShapeParticlePool::AddParticle 0x3C0D0's stand-in to
   the game's pos=EAX/this=ECX/vel=EDX, the three were passed straight to a noinline sink `(a, b, c)` whose body
   dereferences each. The sink took only a=EAX, b=EDX and c on the stack: the stand-in's caller holds CVec4
   locals, so every function below it gets at most two scratch-register parameters (R11). 0x3C0D0 is one of
   esc19's exception functions, so vel=EDX can't be reached from the harness. Score 375 -> 379, reverted.
3. Leads recorded in the notes:
   - 0x11AEF0 clears only the surface TYPE byte (`and byte ptr [esp+0x15c],0`, read back as a word). A bit-field
     view `struct { unsigned short type : 8, flags : 8; }` with `->type = 0` produces the instruction (392 -> 393,
     its neighbour load moves).
   - 0x10FCE0's game shares ONE operator- result slot for every CVec2 difference (frame 0x3c vs 0x34). Assigning
     d1/d2 after their declarations and block-scoping w both give identical bytes.
   - 0xF5D50: declaring a local earlier does not move its slot (esc434 again).

## esc441: COMDAT callees seen from the caller, escaped globals, inlined matched bodies (2026-11-05)

1. **Constants re-loaded after a leaf call = COMDAT callee.** Func_105340 0x105340: the game re-loads -1.0
   (`movss [0x3B16C0]`), 1.0 and re-zeroes after `call 0xFF0E0` (ClampedDotR, a leaf that writes only
   xmm0-2/edx); ours hoisted 0/1/-1 to the entry and kept xmm3-5 live across the call. Other game callers
   (0x10C44F, 0x149EEA, 0xFF1FF) also re-load after it. xmmclobber reports the pair SAME (it compares write
   sets, not COMDAT status). The stand-in (harness/vehicle/aicarphysics.p349.cpp) now calls g_clob349() after
   reading both params: 350 -> 290 (with the call first the params went to the stack: 308). The R8/esc174
   `inline __declspec(noinline)` form was unresolved here (no use in the stand-in unit emits it). Then the
   arm order `if (drv->m_23F8 != 2)` (game `je` to the mode-2 arm) and `!(0.0f > x)` / `!(a > b + c)` /
   `!(0.5f > m)` compare forms: -> 122. esc439's untested lead (main body as a forceinline helper) gives
   identical code. Tool idea: flag callee pairs whose sets are SAME but where our live-across set contains
   registers the game re-loads after the call.
2. **Escaped globals.** CLetterboxWidget::Rebuild 0x50A70: the game re-reads g_feTexture464658 after the leaf
   SetImage (0x1C19A0, writes only through `this`), so the global's address is taken somewhere in the game;
   `void *volatile g_escFeTexture464658 = &g_feTexture464658;` in the driver plus per-call `{ CVec4 white;
   CVec2 pivot; }` blocks (the game re-stores both before the second call) and x..w stores one by one:
   422 -> 348; UpdateTransition 0x50F60 251 -> 231 from the escape alone.
3. **Inlined copies take the matched body's link form.** hud/scorelist's driver inlines CFeTexDict::Alloc into
   Init 0x58AD0; render2d/batch2d's FeMoveBlock form (`used` read once, `b->next = used` in both arms) gives the
   game's duplicated `mov [eax],ecx`: 429 -> 373, but 0x58F80 (which calls Alloc out of line) 1259 -> 1291.
4. **Stack param back from EAX.** BuildEffectDome 0x32020 takes `pass` on the stack (two game sites, push 1 /
   push ebx). Two driver sites alone kept EAX; CONV_STACK(pass) made the conv SAME (419 -> 417). The body
   still differs: the game strength-reduces the ring loop into six field-pointer IVs and a down-counter.
5. Open: 0x14DDF0's t arrives in XMM1 (the `3.0f > t` constant takes XMM0 first; game XMM0), shifting every
   XMM number; CFeBarSprite::Setup is conv DIFF inside C_vt_003AB374's harness (frac in XMM0, ret 0x10)
   though it MATCHes in widgets/gradientbar.

## esc443: per-range hi/lo pairs, inlined Normalise, right-to-left Vec4Add args (2026-11-05)

Evidence: corona 0x18AB50 (SFxFireSys flame streak) 439 -> 310, 0x17FB10 486 -> 467; surfaces 0x112E70 400 -> 391.
No MATCH lost (corona 22/54, surfaces 19/37 before and after; 0x17F770 and 0x184AD0 stay MATCH).

1. **One hi/lo pair per random range.** The game's four range setups in 0x18AB50 use the slot pairs
   (hi, lo) = (0x10, 0x40), (0x10, 0x40), (0x50, 0x10), (0x10, 0x30), and writes no w lane for the first three.
   One shared `CVec4 hi, lo` with `hi.w = lo.w = 0.0f` gave a xorps, w stores and a different store order. Separate
   `hiA/loA .. hiD/loD`, with w only where the game stores it (the time range): 439 -> 347. The range whose base
   is read inside the loop keeps the base in lo's own slot (0x40); the copy into the SFxRandRange is propagated.
2. **Inlined CVec4::Normalise.** `movaps [t],len; sqrtss xmm0,xmm0; movss [t],xmm0; movaps xmm0,[t];
   mov reg,0x3832AC; movss xmm0,[reg]; shufps 0; divss` is exactly 0x11640's body (include/core/vec4.h Normalise:
   `_mm_sqrt_ss` + `_mm_div_ss(_mm_load1_ps(&kVec4One), len)`). Write `q.Normalise()` and multiply after, not
   `Sqrt(FxDot3(q,q))` and `1.0f / len`.
3. **Product order = argument order.** The game computes `vel*w.y`, then `up*w.x`, then `d*out`, then adds
   `u + d*out + up*w.x + vel*w.y` left to right. Nested `Vec4Add(Vec4Add(Vec4Add(u, d*out), *up*w.x), *vel*w.y)`
   evaluates each call's arguments right to left and gives that order (340 -> 334); the intrinsic chain computes
   the products left to right.
4. **Loop-carried re-reads.** The game picks the streak list (`t.second ? &lists[1] : &lists[0]`) inside the loop
   (`mov al,[0x41A5B4]; lea ecx,[edi+0x1C]; jne; mov ecx,edi` every pass); hoisted out of the loop it cost 24
   (334 -> 310).
5. **Open (0x18AB50): XMM values across calls.** Ours keeps rangeC's base/scale and segWidth in XMM5-7 across
   RandVec4InRange/RandPointInRange; the game reloads them from slots 0x40/0x120 (frame 0x124 vs 0xF4). The game's
   callees write only XMM0/1 (so it is not the clobber set; esc346 says the game tracks it). Tried: CONV_EXPOSE of
   loC+scaleC as plain vectors 325, CONV_EXPOSE(rangeC) 336, lo/scale through a by-reference inline helper 310 (no
   change). Burst 0x186E70 has the same symptom (esc438 note), so a fix there likely carries over.
6. **`bool b = A() && T[i][j];`** for the game's `mov byte [b],1; jne; mov byte [b],0` (both failures branch to
   the 0 store), where `b = false; if (A() && T) b = true;` gives a set-after-test shape (0x112E70 400 -> 391).
7. **Read fields once before a CMatrix copy.** 0x17FB10's game reads car->m_215 and car->def once (registers) before
   copying def->m; `m = car->def->m` with later `car->m_215` tests makes ours reload both after the copy. Locals
   `state`/`def` read first: 486 -> 480; the kind the game reloads from [esp+0x1C] per call = CONV_EXPOSE(kind) 469.

## esc444: out-of-line static helpers the game inlines, early-read register params, product temps (2026-11-05)

1. **A plain `static` helper called from several functions stays OUT OF LINE in ours; the game inlined it.**
   score.cpp's MvpInlineBoost, MvpScorePoints and MvpScoreStreakMessage were `static void` (no `inline`), so /Ob1
   never expanded them. convverdict then names the wrong callee: the harness pairs our call to the helper with the
   game's next real call (0x194EE0: "MvpScorePoints DIFF" was the game's Max 0x11510 call inside the inlined
   streak message), and the target's own register param moves (0x194EE0 progress EAX in ours, ESI in the game).
   `static __forceinline` on all three: 0x195490 353 -> 76, 0x194EE0 502 -> 379 (conv SAME), side effect 0x194A80
   -> 369. Check: a `call` in ours to a same-TU static that the game has no call for = add `__forceinline`.
2. **Max/Min the game calls out of line inside an inlined helper**: the esc438 wrapper form,
   `#pragma inline_depth(0) static __forceinline int MvpMaxOutOfLine(int a, int b) { return Max(a, b); }
   #pragma inline_depth()` (0x194EE0 -> 191, as C_vt_003AB5B8's MaxOutOfLine).
3. **The esc441 CVec4::Length lead confirmed** (0x195490, call at 0x19560E): `inline __declspec(noinline)
   CrashLengthOf` 434 -> 353; per-pass re-read of the near-list count `k < g_prox[0x60 + slot]` and the matrix re-read
   after the DetectCrashNearMiss call (-> 299); one `int i` shared by the racer loop and the final loop puts the
   counter in the game's slot (-> 41); a separate `add` local in the inlined boost (boost keeps its own slot, the
   product gets another) -> 39.
4. **Which params LTCG registerises follows the order of first use in the body** (0x4E960 LayoutSlantedText): with
   `bottom = spr->size.y + spr->pos.y` first, spr took EAX and offset EDX (scale/text on the stack); computing
   `size = *scale * texSize * 25` first gave the game's scale=EAX / offset=ECX (convverdict SAME). esc224 had tried
   every declaration order without effect; the driver's argument shapes changed nothing either.
5. **A by-value product the game builds in one temp and copies with 4 movaps** (0x10AC20, `[ebp-0x130]` reused for
   both CMatrix products): `{ CMatrix t = a * b; relA = t; }` per product, 487 -> 473; a plain `relA = a * b`
   gives the copy but a second temp (488).
6. **An inlined search with early exits** (0x194EE0's 8-slot table): the game's layout (first loop `je found`, second
   loop straight after it, separate store tails joining at `armed = 1`) is the goto form, `if (match) { t = now;
   goto next; }` / `if (empty) { id; t; goto arm; }` (363 -> 295).

## esc445: intrinsic stores as scheduling barriers, fall-through failure paths, argument checks (2026-11-05)

1. **`_mm_store_ps` is a scheduling barrier.** CVehicle::Func_11F890 (0x11F890, playercarphysics.cpp) zeroes six
   member vectors (m_d0..m_120), a zero local, then copies m_matrix->row[2] to m_c0, and only then loads m_217
   (`movsx; imul 0x1CC`) and re-loads m_matrix for WorldSectionAt. Written as `c->m_d0.v = _mm_setzero_ps()`
   ours hoisted the m_217 index and the m_matrix load to the top and kept one m_matrix register. With
   `_mm_store_ps(&c->m_d0.x, _mm_setzero_ps())` (and the same for m_c0) the loads stay below the stores and
   the first m_matrix load (EDX) feeds row[2] exactly as in the game: 190 -> 145. The same form for the
   m_f0..m_130 stores of both tails (the game loads g_frameTime after them) and the seg[] copies: -> 133.
   ai/aiplanner's 0x178E10 note found the same ("only the store form reproduces the reload"), so this is general:
   VC7.1 treats an SSE store intrinsic as a store to unknown memory.
   - Scalars: `_mm_store_ss(&c->m_141C, _mm_setzero_ps())` for the nine float zeros keeps the int copies
     (0x1430/0x1440) in their source place (130), but the vector zero xorps is then CSE'd with the scalar one
     (the game has two) and m_1440 gets EAX instead of the game's ECX copy; not kept (plain floats: 133).
   - On a LOCAL the address-taken form builds the local through `lea ecx,[esp+k]; movaps [ecx]` (seg[0]/[1]);
     use it on members or escaped storage.
2. **Fall-through failure path.** The game's `test al,al; jne success` after QueryB with the failure block
   (SetVelocityRatios(zero) .. Func_123FD0; `xor al,al`, its own epilogue) falling through and the success
   block after the epilogue = `if (!Query(..)) { ..; return false; } else { ..; return true; }`. The source
   had the success arm first with the failure code after it: 417 -> 197.
3. **CONV_EXPOSE on a zero local.** A zero CVec4 the game stores to its slot in source order (after the member
   zeros) and re-reads for each copy: CONV_EXPOSE(zero) right after its init (197 -> 190).
4. **Check arguments, not just callees (behaviour fix).** UpdatePlayerControls 0x118410: the callee list
   (0x328F0 Cross, 0x13C60 Dot x2, 0xFEFD0 ACosDeg) agreed, but the game's Cross takes ECX = up ([esp+0xA0])
   and the pushed want, and both Dot calls take ECX = car+0xC0 (the velocity direction, CDragView::m_C0):
   turn = dir.Dot(Cross(up, want)), cosA = dir.Dot(want). The source had side = Cross(fwd, want),
   cosA = fwd.Dot(want), turn = side.Dot(up), i.e. a different steering angle. Fixed: 447 -> 399. Writing the
   side vector into fwd's slot (the game reuses it) scored 424; not kept.
5. Not reproduced (0x1C1CB0 FeTextRectsA, 409): the twin FeTextRectsB's `CVec2 ts = font->texSize` copy
   scores 422 here; named off/ext products 409; a named invWidth*size.x 417.

## esc446: per-entry init helpers, spilled base pointers, member-typed struct copies (2026-11-05)

1. Store order in long init sequences (0x22F60, C_vt_003AAE48::V00, the lock table). The game stores most
   entries in order (busy, owner, size, ptr) while our raw member stores came out bunched by shared constant
   (all the `edi` zero stores, then the `ebx` -1 stores). Writing the entries as calls to an inline helper
   `InitLockEntry(CLock &l, int owner, int size, unsigned char *p)` keeps each call's stores together: with
   the helper on entries 1-5 and 1E-20 only, the listing matched from the entry to +0x171 (440 -> 411); raw
   runs of one entry between helper calls also kept their written order (L[0], L[6], 1D). The helper on
   EVERY entry scored 445: the game interleaves entries 7..14, 16..21, 24..33 and 66..71 around a constant
   it holds in a register (0x4800 in EAX, 0x9D800 in EBX), and helper calls never do that. Mixed (helper
   where the game is per entry, raw where it interleaves) 382. A value-first helper 412; a helper copying a
   `CLock t = {..}` temporary 1745 (block copy). Not solved: the interleaved runs, frame 8 vs 0x14.
2. Spilled base pointer (0x1A8640 CB3TrafficVehicle::UpdateTrailerPosition). The game computes
   `m = &m_matrix` after the five lead-field copies (`lea eax,[edi+0x70]; mov esi,eax; mov [esp+0x14],esi`)
   and derives `at = &m->row[2]` as `add esi,0x20`, re-reading m from the slot later. Ours folded at into
   [esi+0x20]. `CMatrix *m = &m_matrix; CONV_EXPOSE(m);` placed after the copies: 522 -> 219. The cost is a
   reload of m per use where the game reuses one load (three extra rows left).
3. Implicit struct copies move members by type. The game's `ax[1] = lead's axle` copies +0x20/+0x24 as
   dwords, ours as four word moves (`unsigned short m_quad[4]` in world/trafficaxle.h). A file-local view
   with `unsigned int quad[2]` for the copy: 184 -> 137. Re-reading `m_10c` for the copy source (the game's
   `mov eax,[edi+0x10c]`) 188 -> 184.
4. BEHAVIOUR FIX (0x1A8640): the near-traffic and AI-candidate appends are capped in the game
   (`mov dl,[eax+0x649B3C]; cmp dl,8; jae` at 0x1A8B3D, `cmp dl,0x19` at 0x1A8B63), matching the array sizes
   m_362AE[6][8] and m_36218[6][0x19]; the source wrote past them. 217 -> 188. Update 0x1A6B40 already had the
   caps; InitaliseTrailerPosition 0x1A8220 has none in the game either (checked).
5. Unsolved idiom: `xor edx,edx; mov dl,[car+0x190]; ...; and edx,0xff` for a byte table index (0x186030,
   also 0x1807C0's kind). `*(signed char *)p & 0xFF` gives movzx like the unsigned form (486, unchanged).

## esc447: inline-vs-call sweep, our own helpers the game expands (2026-11-05)

Tree-wide follow-up of esc444. `python tools/inlcmp.py --local` (new) lists, per NONMATCHING function, the
calls in our last harness build to a function whose body is OUR source (a TU static / member, or a header
inline) that the game's copy of that caller does not call -> build/reports/inlcmp_local.tsv (tu, va, callee,
tu/hdr, callee va, inline keywords, game call sites of the callee, the caller's `#pragma inline_depth`).
Unlike the default mode it ignores call totals (esc444's 0x194EE0 had the same count: our MvpScorePoints
call sat where the game calls Max). Filters, each from a false lead met in this round: the game calls a
callee of that name (symbols.csv); the callee is named after an address the game calls (`Func_6A130`);
`noinline` definitions (esc327 COMDATs, LerpCall); the class must agree (CSoundPlayer::Play is not
CVehicleSoundBank::Play); our call aligns (difflib over both call lists) with a game call to an UNNAMED address
(0x655A0's CB3HeadingComponent::SetText = the game's 0xC9240). It also fixed the shared game-side scan:
Ghidra's sizes are short for some functions (0x33130: 320 of 0x610 bytes), so the scan now runs to the next
vetted start (config/function_starts_vtable_agent.csv), as harness.py does. That removed ~40 false rows.

Results (scores from build/agent_esc447/tuscore.py = tryfn over every annotated va of the TU; no MATCH lost,
no other function of any TU changed except 0xD0860 24 -> 23):
1. Plain `static` helper -> `static __forceinline` (the esc444 rule): 0xEFF90 1745 -> 1578 (C4C8PlaceValue),
   0xBE250 1667 -> 1353 (FeCarUnlockedFlag, FeInVehicleList, FeCarThumb), 0xF1410 1894 -> 1598
   (C558SlideItems/Out), 0x367C0 2978 -> 2900 (TrailPointAt/ToCamera), 0x168380 1045 -> 900, 0x15F5E0
   1021 -> 957 (ShotLanePoint), 0x5B670 1842 -> 1779, 0x303D0 1850 -> 1779 (Mvp_DrawParts), 0x18F060 -1.
2. `static inline` is NOT enough under /Ob1 + LTCG: these stayed calls until `__forceinline`: SidePlane
   0x1AF280 1128 -> 584, FeFaderBegin 0x871D0 137 -> 57, FeClamp04 0xE8BC0 1241 -> 1212, CallModeSlot
   0x165F0 496 -> 481. One counter-case: MvpPartPos 0x12E4D0 654 -> 724 (reverted): the game has an
   out-of-line CVec4::operator= at that spot, i.e. a plain `q = row[3]` copy, not a helper.
3. A MATCHING out-of-line member the game expands at ONE caller only: give that caller a `static
   __forceinline` copy of the body and leave the member's own body written out. Func_D0890 with
   MsgBoxItemLabel/MsgBoxSelBar copies of Func_D1830/Func_D1930: 882 -> 731. Making the members call the
   helpers instead cost both MATCHes (0xD1830 0 -> 18, 0xD1930 0 -> 27). Same for CFeFlashSprite::Init in
   Func_DA0B0 (936 -> 862) and CRandom::Float (0x48760, 37 game call sites) in CB3HUDBoostBar::Animate
   0x4C390: 2187 -> 1223.
4. A function-wide `#pragma inline_depth(0)` (esc436) is the other cause. With the in-body per-statement
   pragma (esc392) only the statements the game really calls out of line keep depth 0:
   StepBarWidget 0x57040 (only Post x2 and Max are calls): 1911 -> 1582; PlayEffect 0x12AD60: `inline_depth(1)`
   around the two PlayPart (__forceinline) calls 888 -> 549, plus `CVec4 half = sum * 0.5f;` under depth(1)
   and `m_140 = half` back under depth(0) (the game's lone operator= call) -> 530. Its call list now equals
   the game's.

Left in the list (not fixed): GetQuatOf rows (a second definition of 0x11B10, which the game calls as
CMatrix::GetQuat: a name alias, not a lead), entitymgr (low priority), the esc446 files (entitytable.cpp
CarLengthParam/CarContactTell/SlotNegate, playercarrumble 0x118410 GetQuatOf).

## esc448: union copies, per-statement pointer re-reads, argument slots, rep movsd and `this` (2026-11-05)

- **Anonymous unions are copied member by member.** CTrafficAxle (include/world/trafficaxle.h) has a user-written
  CVec4 copy, so its implicit copy is memberwise. With `union { unsigned short m_quad[4]; unsigned int pair[2]; }`
  anonymous, VC7.1 emitted BOTH members' copies (four word moves, then two dword moves) in 0x1A8640 (192, worse
  than the file-local view's 137). A NAMED union type (`union STrafficQuad { unsigned short v[4]; unsigned int
  pair[2]; }`) is copied as one trivially-copyable object: two dword moves, as the game does at 0x1A8A59, and the
  plain `ax[1] = *(CTrafficAxle *)((char *)m_10c + 0x30)` copy then also gets the game's `add eax,0x30` source
  pointer (0x1A8640 137 -> 103; world_010 0x19DFD0 133 -> 67 as a side effect).
- **No reference-returning operator[] on such a view.** `unsigned short &operator[](int)` on the union kept the
  old `m_quad[i]` spelling but LOST three matches (0x1A7210, 0x1A1E10, 0x19DC60): a store through a returned
  reference is a store through an unknown pointer, so members read later (m_point) are reloaded. Use `.v[i]`.
- **Pointer members re-read per statement.** 0x11BE50 reloads `this->+0xCC0` (the model) and `this->+0x13F4` (the
  racer) before every `model[0x58] |= ..` statement and keeps each `or` separate. A byte store through a `char *`
  aliases `this`, so the source read the member each time; a cached local (`char *obj = ..; obj[0x58] = 0; ..
  obj[0x58] |= 0x10;`) loses the reloads AND lets VC fold the first `|=` into the zero store (`mov byte [esi+0x58],
  0x10`): 465 -> 363 by writing `CarAt<char *>(this, 0xCC0)[0x58] |= ..` per statement.
- **Arguments modified in place.** A float passed as int bits that the game reads, halves and doubles in its
  argument slot (`addss xmm0,[ebp+8]`, `mov esi,[ebp+8]`) is `float &dt = *(float *)&arg;`, not a `float dt` copy
  (which gets its own stack slot): 0x11BE50 328 -> 266.
- **A `rep movsd` copy moves `this`.** 0x126D40 copy-constructed two CMatrix locals (`CMatrix Mw = M;`, `rep movsd`,
  esc401); the copies need ESI/EDI, so LTCG gave `this` EBX where the game has ESI. Declared and then ASSIGNED
  (`CMatrix Mw, Minv; Mw = M; Minv = M;`, CMatrix::operator=: 4 movaps loads and 8 stores, the game's shape) the
  convention verdict reads SAME (523 -> 455). When a convention verdict blames the TARGET's own register, look for
  a rep movs/stos in ours that the game doesn't have.
- **Driver pins.** 0x11BE50 and its callee 0x123000 (a vtable slot) keep plain thiscall/fastcall (this=ECX) at
  every game call site; ours had moved them to EBX/EDI: PIN_METHOD / a pointer pin fix both conventions. Name a
  pin so it does not contain the TARGET's map-symbol substring: `PIN_FUNC(Mvp_CrashParts_123000)` made the
  harness report 0x123000 "symbol ambiguous".
- **BEHAVIOUR FIX (0x11BE50).** The finish tail passes a crash record `{kind 1, surface 0x26, 0, 0}` as 0x10DD20's
  zeroA (`lea eax,[esp+0x14]` at 0x11C3F0) and picks the slot after `mode->V40()` and a three-mode test
  (g_teamRules2 0x4D4CF4, g_crashRules2P 0x4D4DA4, g_modeA); the draft passed 0.
- entitytable.cpp (esc447's lead): CarLengthParam and CarContactTell as `static __forceinline` took 0x1121F0
  1815 -> 1566; SlotNegate as `__forceinline` made 0x111CD0 worse (498 -> 637), so it stays plain inline there.

## esc449: inline-vs-call sweep, continued: operator style, function-wide depth 0, expanded members (2026-11-05)

Continuation of esc447 on its leftover `inlcmp.py --local` / default rows. Scores from
build/agent_esc449/tuscore.py (tryfn over every annotated va of the TU) before and after; no MATCH lost, no
other score changed except 0x198E60 27 -> 22 (the caller of 0x1994D0).

1. **Operator style in a budget-exhausted caller** (0x12E4D0 CPartDyn::Func_12E4D0, 654 -> 248). esc447 read the
   game's lone `call 0x116A0` at +0x15E as the MvpPartPos copy; it is `p = PartAnchor(wide, 1)`. The game's hinge
   block calls operator= five times, operator+= (0x13BD0, `mid += perp`), unary operator- (0x11570, `d = -d`)
   and Normalise, but expands Vec4Add/Vec4Sub and operator*(float) (the `lea reg,[t]; movss; shufps` splat). So
   the source is operator style with `#pragma inline_depth(0)` around only the statements with the out-of-line
   ops (esc392 per-statement form):
   `CVec4 d = Vec4Sub(P(s), Vec4Add(P(ka), P(pair)) * 0.5f); d.x = 0.0f;` ... `perp = Vec4Add(d * x, perp * h);`
   then `mid += perp;` under depth 0. Vec4Sub/Vec4Add's arguments evaluate right to left, which gives the
   game's load order. Also: `CMatrix rot; rot = CMatrix::Rotation(..);` (the game copies the call's temp with 4
   movaps; `CMatrix rot = ..` constructs in place: frame 0xD4 -> 0x114, game 0x124), the struct pointers re-read
   at each use (`fx->damage->..`; the game reloads [edi+0x14] after each call), and `!(0.0f >= len)` for
   `comiss 0,len; jae` (`len > 0.0f` and `0.0f < len` both give `comiss len,0; jbe`). Left: the game's frame is
   0x10 bigger (kb spilled at esp+0x7C in a 16-byte hole).
2. **Function-wide inline_depth(0) and templates** (0x1994D0 CAwardTracker::Credit, 912 -> 479). The draft used
   `RawAt<T>(p, off)` and the header inline RacerNoAwards under a function-wide depth 0: each is an out-of-line
   call (47 calls vs the game's 16). The `RAWF(T, base, off)` macro that score.cpp's 0x196BE0 region already
   uses removes them; the call list then equals the game's.
3. **Expanded out-of-line members** (esc447 rule 3, more cases). CFeSprite::SetImage 0x1C19A0 (MATCH,
   render2d/sprites, 72 game callers) is expanded in CB3ScrollVSelectComponent::Setup 0xE2D80: a TU-local
   `static __forceinline SetupSetImage` copy WITHOUT the CONV_STACK pins, plus a Draw2DImage stand-in in the
   harness (only its address is stored): 368 -> 296, call list = game's. CFeTexDict::FreeInline (header member,
   called out of line in our hud/scorelist 0x58F80): ScoreListFree copy, 1291 -> 1282. CFeTexDict::Free in
   C_vt_003AB548::Release 0xEE490 (game: 7 expanded copies; ours 2 calls + 5 expanded): the copy alone scored
   WORSE (348 -> 403) because our `for (i < 2)` pair loop was then unrolled; with `int upper = layer + 1;` named
   and the loop as a pointer walk with a count-down (`CFeBlockPair *pr = m_pairs; for (int n = 2; n != 0;
   n--, pr++)`, the game keeps 2 in [esp+0x18]) it is 52.

Not inline leads (false rows of inlcmp --local, symbols.csv names differ from ours): flow/awards 0x655A0/0x65BF0
CCarUnlockScreen::Show = the game's 0x71000 (symbols.csv FeShowCarUnlock_71000), flow/twoplayer 0x6BC40
C_vt_003AC06C::Show = 0x86F70 (not in symbols.csv), gamemodes/onlinemode 0x2A720 CFeFade::Reset = 0x63670 (named
CFrontEnd::Reset), loadscreen 0x61FC0 (switch layout, not inlining), app/mathcopies 0x13D10 (the function itself),
C_vt_003AB4D0 0xDC3E0 (the Min calls are present, only moved).

## esc450: functions under inline_depth(0), call counts game vs ours (2026-11-05)

Survey with the new `python tools/inlcmp.py --counts [--depth0]` (build/reports/inlcmp_counts.tsv: per
NONMATCHING function the game's direct call count vs our last harness build's, the inline_depth in force at and
inside the body, our callees the game calls fewer of, and `rep` block copies game/ours). Scores: tryfn over every
annotated va of the TU before and after (build/agent_esc450/tuscore.py); no MATCH lost, no other score changed.

1. **The function-wide depth-0 failure is mostly gone.** 31 NONMATCHING functions outside lowprio TUs have depth
   0 somewhere in their body (83 annotated in all, 52 MATCH). 27 already make exactly the game's calls (by
   sequence too: the remaining name differences are game addresses symbols.csv does not name, 0x13C10 Length,
   0x13CA0 TransformPoint, 0x13C60 Dot). Only four called more: 0x57040 (PField<char> template inside the
   per-statement depth 0 around CScoreCombo::Post, x2: `(char *)prog + 0x124` removes the calls but scores
   1582 -> 1587, structure dominates; not kept), 0x11ECF0 (below), 0x12FA40 (below), 0xC24E0 (false: the scan
   ran into the jump table). Tool bug on the way: `source_defs` dropped every definition right after a `#pragma`
   line (the pragma's `(` looked like an expression), so --local's caller_inline_depth column was empty for all
   pragma-preceded functions (21 -> 83 depth-0 functions found after the fix).
2. **CRT/maths one-liners under depth 0** (0x11ECF0 CPlayerCar::Func_11ECF0, 940 -> 810). `fabsf()` is a C++
   inline in math.h: under depth 0 it is a call. The game expands maths.h Abs (movss to a stack copy, fld /
   fabs / fstp, movss back): write the three `__asm` lines on a named local (`float side = dotR; __asm fld side
   ...`). flyaroundcamera.cpp's ABS_INTO and vehicle/networkcarphysics's ABS_IN_PLACE are the same idea as macros.
3. **Operator style, continued (0x12FA40 SpawnDebrisPiece, 305 -> 138, esc449's suspicion confirmed).** Under the
   function's depth 0: `d = *dir` called CVec4::operator= where the game copies with movaps: `d.v = dir->v`
   (esc425); `CMatrix mat = fx->def->m` was `rep movsd` where the game has 4 movaps row copies: `CMatrix mat;
   const CMatrix *src = &..; mat.row[i].v = src->row[i].v` x4 (without the src pointer ours re-loaded fx->def
   per row: 191 vs 156); a switch the game lowers as `test; je; dec; je; dec; je` (case 0, 1, 2 + default) needs
   case 1 as its OWN arm with the same body as default (`case 1: default:` still gives `sub eax,2`); the game's
   `je; push A; jmp; push B; call` for `*v *= flag ? B : A` is an if/else with the call in each arm (the
   ternary loads the address into EAX first; 156 -> 138); `if (0.0f >= dist) return;` and `if (1.0f >= x)` for
   the game's `comiss k, x; jae/jb` (esc449 rule). Left: the convention (c in ECX -> EDI).
4. **Aggregate CMatrix copy -> rows** also outside depth 0: `rep` game/ours in --counts found 5 functions with a
   block copy the game does not have; corona 0x1871E0 `CMatrix M = *(const CMatrix *)(car + 0x10)` -> row copies
   through a src pointer: 696 -> 687 (other rows: 0x1839E0, radialblur 0x303D0, render/streaks 0x34130,
   trafficmodels 0x1A4710: leads).

Leads not done (inlcmp_counts.tsv, diff < 0 = the game calls more than ours): render/streaks 0x34130 (game calls
CVec4::operator*=(const CVec4&) 0x328B0 x2, unary - and operator= the draft expands; its tail rows past 0x35727
are the next function), trafficmodels 0x1A4710 (ours calls CMatrix::operator* x3 the game expands, `rep` 1/3).
Rows with our_calls 0 are not-compiled drafts or name lookup failures, not leads.

## esc451: CVec2 operator form, unnamed float arguments, do-while pointer loops (2026-11-05)

Seven near-miss targets; inlcmp --local reported 0 rows for all seven TUs, so the lever this round was the
source SHAPE, not inlining. No MATCH lost (render2d/batch2d 26/35, hud/aftertouchicon, ai/aiavoidance, hud/stylisedtext2d re-scored; 0x5E6C0 MATCH kept).

1. **CVec2 operator form (0x1C59A0 DrawFeCameraSprite 525 -> 253, 0x5C380 StrikeSpriteDraw, 0x4FCA0).** CVec2's
   operators build the result in a named local and VC7.1 copies it out through two integer registers. The game's
   2D/HUD code shows that as `movss [esp+t],xmm; mov reg,[esp+t]; mov [esp+dst],reg` per component. Where the
   draft wrote scalar components (`rect.x = pos.x - px`) the copies are missing (23 `!<` rows in 0x1C59A0). Write the
   operators: `off = pivot * size; rect[0] = pos - off; rect[1] = size + pos + off; ratio = size / invSize;`,
   `o0 = e2 + pos; o1 = pos + s1; o3 = pos - s1` (0x5C380), `verts[i] = size * vert` (0x4FCA0). A temp copied from
   member reads (0x1C59A0's invSize before the MinF pair: movss into [t], int copy into [esp+0x38]) is an ASSIGNED
   temporary, `CVec2 a; a = CVec2(v.x, v.y);` (copy-init is elided). CVec2 is align(8), so a by-value CVec2
   parameter is C2719: use a const ref plus that assignment.
2. **Named float argument -> x87 (0x5C380).** `float tint = (float)byte * (1/255.f); LerpCall(a, b, tint)` came out
   as `fild [tmp]; fmul; fstp [tmp2]; mov ecx,[tmp2]; push ecx`; the game's `push ecx; cvtsi2ss; mulss; movss [esp],xmm0`
   is the expression written straight in the argument list.
3. **`.v =` vs CVec4 copy-init (0x5C380).** `CVec4 s = halfBlack;` copies with four integer moves; the game's
   `movaps [esp+k],xmm` copy is `CVec4 s; s.v = halfBlack.v;` (483 -> 430).
4. **do-while pointer loops (0x4FCA0 HudDrawBoostIcon 562 -> 276).** The game's polygon loops have no `n == 0`
   test and the mirror loop is not unrolled: `CVec2 *p = pos[k]; int j = n; do { ..; p++; } while (--j);` (ours
   unrolled `for (j = 0; j < n; j++)` 4x). Also `static __m128` for SSE constants the game multiplies straight from
   memory (`_mm_load_ps(floatarray)` loads the address into a register first).
5. **Loop statement order (0x16F000 AIFindBestChannel 563 -> 226).** Moving the five-byte sum to the top of the loop
   body and `w = sum * 0.2f` before b (the game's order) put best/pick back in their stack slots and fixed 100 rows;
   our scheduler still hoists b's divss above the sum adds. Moving the `a` clamp up instead scored 479.
6. **Stand-ins (0x4FCA0).** hud_standins.h's Set2DMode came out mode=EAX (game ESI) and its Flush2D was a leaf (game
   calls D3D/RW), so Set2DTexture's texture stayed in EAX across it (game ESI). aftertouchicon.standins.cpp now defines
   both (opaque call, mode used after it) behind `HUD_STANDINS_OWN_SET2DMODE`; the other 38 includers see the old
   definitions unchanged. A tree-wide switch to the faithful pair is a merge item (re-score every hud_standins.h user).

## esc452: rep block copies, game vs ours, in both directions (2026-11-05)

Survey: `python tools/inlcmp.py --counts` over the tree (906 NONMATCHING rows). Only 3 functions had more `rep`
instructions than the game (trafficmodels 0x1A4710 1/3, radialblur 0x303D0 0/2, render/streaks 0x34130 0/2); 6 had
fewer (physics/partdamage 0x12B390 2/0, C_vt_003B1188 0x122270 1/0 and 0x126520 1/0, fe3d 0xF31E0 1/0, vehicle/cartags
0x18F060 2/1, C_vt_003AB368 0x4B4D0 1/0). esc448-450 had already fixed most matrix copies; the column is now a
short list, read it both ways. Report: build/reports/esc452.txt.

1. **A copy loop that became `rep movsd` (0x1A4710 1897 -> 1709).** `for (k = 0; k < nv; k++) list[n + k] = vip[k];`
   over plain local arrays compiles to one `rep movsd` of nv*12 bytes. The game's loop copies three dwords per
   element and re-reads both counts from the stack each iteration: its counts live right after their arrays
   (frame: list +0x180 / count +0x480, VIPs +0x484 / +0x544, flow +0x548 / +0x948). Writing each list as
   `template <class T, int N> struct SDrawList { T e[N]; int n; };` gives the loop shape and the frame layout.
   Read the frame: a count's slot exactly at `array + N * sizeof(T)` means a struct, not two locals.
2. **memcpy of a matrix (0x1A4710 -> 1684).** `memcpy(dst, src, 0x40)` is `rep movsd`; the game's 4 movaps in a
   pointer walk is `TF(CMatrix, dst, ..) = TF(CMatrix, src, ..)` (CMatrix assignment).
3. **Switch arms sharing one tail (0x1A4710 1552 -> 1424).** Game: `sub eax,0; je; dec eax; je` (a switch on j),
   the four arms push their own operands and `jmp` into a shared `call operator*; mov ecx,eax; call operator*` /
   `call operator*` and ONE result store with the store address computed from j (`lea eax,[edi+0xd8f]; shl 6`), even
   in the case 0/1 arms. Arms that each store `dst[j] = ..` fold j to a constant per arm and keep 5 call sites.
   A `static __forceinline CMatrix WheelMatrix(int j, ..)` with `return` in each arm, called as
   `dst[j] = WheelMatrix(j, ..)`, joins the arms before the store: 2 call sites like the game.
4. **Copy-construct where the game copies with movaps (0x34130 1754 -> 1636; 0x303D0 1779 -> 1765).**
   `CMatrix proj = g.m;` -> `CMatrix proj; proj = g.m;` (esc401). In 0x303D0 the entry copy `CMatrix M = *placement`
   is also 4 movaps in the game, but both the assignment and the row form score worse there for now (1784/1797;
   the frame is 0xB0 bigger than the game's): left as a comment until the function is compared line by line.
5. **The game copy-constructs where ours assigns (0x12B390 1309 -> 1296, 0x126520 1070 -> 1050).** After
   MakeBasisCall/LookBasisCall (result built in place), `m.row[3] = pos`, the game copies the whole matrix with
   `rep movsd` into a second local, then 4 movaps into the destination: `CMatrix r = Basis(..); r.row[3] = p;
   CMatrix rc = r; *dst = rc;` (camera 0x15F0A0 and C_vt_003A93BC use the same idiom; esc401). In 0x126520 the game
   tail-merges the two arms' copies into one; a by-value helper with the if inside gave one copy but scored worse
   (1065, 1079 with the kind == 0 test first): kept the two copies.
6. **A product into its own operand (0x122270 597 -> 577).** The game's `rep movsd` (0xC dwords) copies RT into an
   argument temp, then `Mat3Mul(out = &RT, a, b = the copy)`, and the second product goes into the same slot:
   `CMat3 rtb = RT; Mat3Mul(&RT, m_local, rtb); m_world = RT; Mat3Mul(&RT, R, m_world); m_world = RT;`.
7. **Not copy forms.** fe3d 0xF31E0's game `rep movsd` (8 dwords 0x4A1AE0 -> 0x3609D8) sits in the inlined
   Flush2D at its tail (ours calls Flush2D): an inline-vs-call lead. vehicle/cartags 0x18F060's second game rep copies
   g_graphicsManager+0x580 to a local, but the game then transforms a 3-float copy of *pos through it with an
   asm-style block (pointer locals spilled, `movups` result) and calls TransformPoint(view, pos) with pos in EDX
   (ours: pos on the stack, ret 0x28 vs 0x24): copying the matrix alone scored 1879 -> 1899, reverted.

## esc453: where the CVec2 operator form helps, and where it does not (2026-11-05)

A sweep of src/hud, src/cg1/render2d and src/frontend/render for NONMATCHING bodies with per-component 2D maths
(build/agent_esc453/scan.py lists FUNCTION blocks with three or more `.x`/`.y` assignments that do arithmetic).
No MATCH lost: C_vt_003AB32C 4/7 (5 incl. SetPopupBar), render_004 0/6, render/flarevertices 2/4 kept.

1. **Most of hud/render2d is already in operator form.** esc178/181/216/412/414/421/422/428/440/451 converted
   them; what is left is register homes, IVs and slots (0x1C1CB0, 0x4E960, 0x1C5500, 0x1C3750, 0x55C90). Two
   bodies keep scalar components on purpose: 0x54700 (the game holds pos.x/pos.y in XMM2/XMM1 from the
   GetAlignPos copy to the divide) and 0x1C35B0 (esc234: pos.x updated in place). Check the game first: the
   operator form helps exactly where the game shows `movss [t],xmm; mov r,[t]; mov [dst],r` per component.
2. **HudDrawPopupBar 0x4E450 738 -> 187 (draft never tuned).** The game: `scale = spr->size * kPopScale` (a .data
   CVec2 at 0x3FCD30 with an XCU initialiser: `static CVec2 kPopScale(0.0015625f, 0.04f);`; its operator* result
   is copied out to scale), `CVec2 zero(0, 0)`, `offs[0] = scale * 1.2f`, `offs[1] = CVec2(0,0) - offs[0]`,
   `offs[2]` from offs[0].x / offs[1].y member stores, `offs[3] = CVec2(0,0) - offs[2]`, `col = Lerp(bar, white,
   grow) * spr->colour` (header Lerp's spilled pointer pair 0x54FA30/0x54FA00 is in the game), `shadow.v =
   _mm_setzero_ps(); shadow.w = ..`, the clamps as ClampF (maxss/minss through [esp] slots), and the corner
   rescale as `*p = *p * f + c` in a do-while (the `for` unrolled 4x: 708 -> 335). Other levers on the way:
   `static float s_half = g_k3B1684;` gives the guard-bit dynamic init (`test byte [guard],1` + `movss
   [0x754BF8]`) the game has; `f = LerpF(1.5f, 1.0f, grow)` reproduces `grow * -0.5 + 1.5` (a literal
   `grow * -0.5f + 1.5f` came out `1.5 - grow * 0.5`, sharing the 0.5 constant); `ctx->owner` re-read at each use
   (the game reloads [ebp+0xc] then [+4] after every call) 323 -> 187; an opaque Flush2D stand-in (as esc451's
   hud/aftertouchicon: Set2DTexture's texture then stays in ESI as in the game). Left: slots (the inlined Lerp's result has
   its own 16-byte slot in ours, col's in the game), the game's `test n` before the do-while (an `if (j > 0)`
   around it is removed by the compiler), FormatScoreLine's `add esp,8` deferred.
3. **MVP strip builders: write them in the twin's form.** 0xF7710 BuildFeTextStrip (843 -> 474) and 0xF86A0
   BuildTextSpriteStrip (814 -> 415) are the italic strip twins of BuildFeTextRects 0xF6B40 (esc440): `CVec2 ts =
   font->texSize; CVec2 scale = spr->size * ts;` (the result lands back in ts's slot), `CVec2 pos = spr->pos;`
   updated in place (`pos.x -= g->offset.x * w`, `pos.x = g->advance * w + pos.x + kern`), per glyph `off =
   g->offset * CVec2(w, scale.y); tl = off + CVec2(pos.x, pos.y); ext = ..; br = ext + tl;`, then the two shears,
   the mixed corners as named CVec2s built BEFORE `tl.x += sTop; br.x += sBot;`, `uv1 = uv0 + g->uvSize` and the
   mixed uvs as named CVec2s; every store into the strip is then an integer pair copy as in the game. The count is
   compared unsigned against 0x1F7 (`ja`) but signed in the join test (`jle`): `int count` with
   `(unsigned)count > 0x1F7`. `tl = off + CVec2(pos.x, pos.y)` beat `off + pos` (488 -> 474). 0xF86A0 also needed
   CONV_STACK(tail)/CONV_STACK(font) (convprobe: regs[eax] stack[+4,+8]; ours had font in EDX): 492 -> 415.
4. **Operand order of commutative maths is not a lever.** `size.x + pos.x` vs `pos.x + size.x`, and
   `w * scale.x * 25 * slide` vs `w * scale.x * slide * 25`, compiled identically (0x4E450); `uScale / size.y *
   size.x` and `size.x / size.y * uScale` too (0xF86A0, VC7.1 reassociates). Do not spend builds on it.

## esc454: register-argument order, dead tests from merged arms, dynamic-init statics (2026-11-05)

Escalation round on gameplay near-misses. No MATCH lost (world/trafficjunction 5/7, ai/aiplanner 61/61 kept).

1. **Register-argument SET-UP ORDER gives the parameter order.** Arguments are evaluated right to left, so the
   register the caller loads first belongs to the LAST parameter. JunctionAllClear 0x19C4A0 (lane=EAX, j=ECX): every
   game call site writes `mov eax,-1` / `xor eax,eax` BEFORE `mov ecx,edi`; ours, declared `(int lane, CTrafficJunction
   *j)`, wrote ECX first (and `or eax,-1` instead of `mov eax,0xffffffff`, since the constant was then set last with
   flags dead). Declared `(CTrafficJunction *j, int lane)`: the register assignment stays (conv SAME, the callee
   stays MATCH) and CTrafficJunction::Update 0x19B890 went 80 -> 29. Check the order of the register loads before
   each call whenever a register-argument callee has two or more register params; `mov r,-1` vs `or r,-1` is a
   symptom of it.
2. **A dead `test` of a flag right before a real test = an if/else on that flag with IDENTICAL arms.** 0x19B890 state
   2: `mov cl,[esp+0x10]; test cl,cl; mov cl,[eax+0x4c]; test cl,cl; jne` (the first test's flags never read). The
   compiler tail-merges the two arms but keeps the first test: `if (flag) { if (c->m_4C == 0) {..} else ..; } else {
   same }` (80 from 113 with `flag ? a : a`, which emitted a sete; an empty `if (flag) {}` is removed entirely).
   Keep it with a `// matching:` comment. The reverse also holds: ai/aiplanner 0x171E30 has two identical gain arms the
   game keeps apart and ours merges (left open).
3. **A lane/range helper written as the matching out-of-line function's own body is the inline the game used.**
   0x19B890 expands LaneClear 0x19C1F0 and JunctionAllClear's loop; our forceinline helpers used a different statement
   order (car read before maxParam, `g_trafficCars[c].x` instead of GetTrafficCar(c)->x). Copying the matching bodies
   (maxP first, GetTrafficCar, pathIndex/base/limit locals) took 620 -> 312, and passing the caller's `l` local
   instead of re-reading j->m_lanes -> 267. A `bool b = false; if (..) b = A && B;` pre-set that the game does not
   have (ours keeps b in a callee-saved register across the FirstCar call, `xor bl,bl` before it) = one `&&` chain
   after the call (267 -> 159).
4. **A function static the game initialises on first call (guard word, `test al,1; or eax,1; mov [guard],eax;
   movss [s],xmm`) = a static initialised from a `static const float`**: a const float is not a C++ constant
   expression, so `static float s_up = kAISteerRateUp;` gets a guard bit and a first-call store, and the optimiser
   still loads the literal from .rdata (0x171E30: guard 0x754B2C bits 1/2 for 0x754B28/0x754B24). `.data` globals the
   game reads at every use are plain non-const `float` definitions. With the sign test as ai/aibehaviour's bit-masked
   +-1.0 (`(u & 0xbf800000) | 0x3f800000` through one MATCH_VOLATILE slot, `ucomiss; lahf; test ah,0x44`), h
   struct-copied and fwd via `.v`, and the speed re-read through d->m_racer per arm: 528 -> 333.

## esc455: harness drift from a neighbour's NEED change; CVec4 operator form in the front-end draw callbacks (2026-11-05)

1. **A rewrite of one function can drift another through the driver's alignment provider.** MeasureFeText 0xF67B0
   went 15 -> 52 with no edit to its own lines. Bisect (render_004.cpp from git into build/, harness.py on the copy
   with the current driver): 9eb08a64~1 = 15, 9eb08a64 (esc440's BuildFeTextRects rewrite) = 52; with that function
   removed the current file still scored 52 (esc453's BuildFeTextStrip does the same). Both rewrites made the
   driver's noinline CallRects/CallStrip NEED, so HarnessEntry turned into an `and esp,-8` provider (align.h: >= 4 W
   among itself and its direct callees), and its direct calls to SetText and MeasureFeText gave MeasureFeText an
   aligned entry: an EBP frame with the CVec2 at [ebp-8] and no `and esp`. In the game MeasureFeText realigns
   itself (`and esp,-8; sub esp,0xc`) although both its callers (0x58F80, SetText 0xF68E0) are realign16 and
   alignscan calls both sites aligned: realign16 callers are not 8-byte providers. Fix: call SetText and
   MeasureFeText from driver helpers reached only through data-initialised function pointers (no aligned edge);
   only one of the two was not enough (52 both ways). 52 -> 15; no other render_004 score moved. Signature: a
   NONMATCHING function whose only new difference is a missing `and esp,-8` (`!<` on row 3, `[ebp-k]` slots where
   the game has `[esp+k]`): dump HarnessEntry (`harness.py ... --dump HarnessEntry`) and check whether it gained an
   `and esp` since the note was written.
2. **The front-end MVP draw callbacks are CVec4 operator code too** (esc451/453 for CVec2). A colour product
   `movaps xmm,[g]; mulps xmm,[obj+0x10]` = `g * spr->colour`; `movss [t],k; lea eax,[t]; movss xmm,[eax]; shufps`
   = operator*(float) (`spr->colour * (1.0f / 255.0f)`, `Vec4Add(hi, lo) * 0.5f`); `mov esi,[slot]; mov edi,[slot];
   movaps [edi]; subps [esi]; ... addps [esi]` = vec4.h's inline Lerp asm (pa/pb spilled once per expansion), and
   its result copied with four integer moves = an array initialiser `CVec4 cols[4] = { Lerp(..), .. }` or a named
   local `CVec4 left = Lerp(..)`. Byte colours `cvtsi2ss` into a CVec4 then one mulps = build c0 from the bytes and
   `c0 = c0 * k`, not per-lane `byte * k.x`. 0xF9CE0 1186 -> 538, 0xF7C20 1001 -> 688, 0xF6DC0 1269 -> 1081.
   The glow step (`[scale] = size * scale` written back into scale's slot, `* 0.06`, `.x *= invWidth`) is the
   operator sequence on the existing `scale` local; offsets `g_feGlowOffsets[i] * scale` (CVec2 * CVec2).
3. hud_standins.h: the esc451 faithful Set2DMode (mode across an opaque call) / Flush2D (calls out) are now the
   shared definitions. Of the 15 includer TUs only hud/aftertouchicon and C_vt_003AB32C reach either function (tus.py-style
   closure scan); all 15 re-scored with progress.py: no change (whole tree 3333).

## esc456: an EBX-homed param is never a register param on an aligned call edge (2026-11-05)

CastWheelRay 0x123790 (playercarrumble): game `this` in ESI, four pushed pointers, ret 0x10; ours put every param on
the stack (ret 0x14), and esc409/esc454 had ruled out the driver and the caller's CONV_STACK_THIS. Mini cases
(build/agent_esc456/mini*.cpp: the function body, the TU's IntersectSegmentTriangle stand-in, one caller; ~10 s per
build against the TU's 60-240 s) separated the causes:

| mini caller | callee stand-in | ours |
|---|---|---|
| no vector locals | leaf | this in EBX, ret 0x10 |
| no vector locals | TU stand-in (opaque call) | this in EBX, ret 0x10 |
| CVec4 top[6]/bot[6] locals (like Func_1239C0) | TU stand-in | all stack, ret 0x14, score 164 = the TU's |

So the body homes `this` in EBX in every context, and LTCG passes an EBX-homed callee-saved param in the register
only on a non-aligned call edge (the mirror of R7d, where an EBX param direct in the game means its caller has no
aligned locals). The game's caller is aligned, so the game's body must home `this` in ESI or EDI. Dropping the
`CContactList *cl` copy local (every access `CarAt<CContactList *>(car, 0x200)->..`, as the game's loop re-reads it)
changed the homes to this=EDI, i=EBX (the game's i), id=ESI: `this` is a register param, ret 0x10, 164 -> 113, and the
caller 0x1239C0 594 -> 588. Still differing: this EDI/id ESI (game ESI/EDI), `ok` spilled (game CL), and the game
re-reads car+0x200 for the triangle pointer after the Dot (ours CSEs it with the loop's load; t/u/v at function scope
did not change it).

Side finding: with the Dot called out of line (another module), the mini produced the game's
`xor edx,edx; mov dl,[ecx+i*2]; and edx,0xff; mov edi,edx` surface-id load, which esc446 listed as an unsolved source
idiom: it is register-allocation output (the id homed in EDI, loaded through EDX), not a type or cast.

0x194A80 DetectNonSlamTakedowns (score) 369 -> 152: the loop body as if/else arms (flag up: partner chains, then
`if (partnerA == racer && ..) *timer = 0; else if (rammed) *timer = 0; else {..}`; flag down: `else if (..)`) instead
of `continue`; the partner window is `MaxF(1.0f, 1.0f)` (core/maths.h asm: the game stores 1.0 to two slots and
`maxss`es them); `p = 0; else if (..) p = 0; else p = ..` chains; the grade search as `float *t = tab + n; .. t--;
if (g >= *t)` (the game's `lea ecx,[ecx+eax*4]; sub ecx,4; comiss [ecx]`). A HitWithinSecond(x, off) helper for the
rammed tests cost 79 (it CSEs the game's second `[racer+0x1198]` load). Left: the game strength-reduces the racer
read onto the timer pointer (`edi` = timer, racer = `[edi + (0x73A1A8 - 0x528 - p)]`).

0x19FFA0 CTrafficCar::GetFrame (trafficmodels) 602 -> 362: the body keeps `#pragma inline_depth(0)` (GetX/GetZ stay
out-of-line calls as in the game), and the hand-asm helpers it expands are called inside `#pragma inline_depth(1)`
islands: `int idx = Min(Max(0, i + k - 1), last);` (core/maths.h MMX asm) and a pointer-param asm Lerp
(`mov esi,a; mov edi,b`, as vec4.h's Lerp) for ahead/behind/pt0..pt3, instead of the earlier __m128 intrinsic
MMX/SSE spell-outs (376). The array they fill stays `__m128 edv[8]` read through a `const CVec4 *`: a `CVec4 ed[8]`
under inline_depth(0) calls the `eh vector constructor iterator` (`push ctor; push 0x10; mov eax,8; call`), 376 -> 362.
Left: frame 0x1a4 vs 0x1b4, the opening schedule and slot choices.

## esc458: else-if arm layout, call-first by-value operands, forced asm inlines in depth islands (2026-11-05)

- **A goto block parked at the function end.** Func_10E690 (vehicle/crashdirector, 0x10E690) picks the dynamic car
  from two "static" flags. The game lays out: aStatic arm (`test b; jne ret; mov ebx,edi; mov edi,edx; jmp L`),
  then the both-dynamic block (slot tests, two energy terms, `jmp tail`), then the bStatic arm (`mov ebx,edx`).
  Ours had `if (aStatic) { dyn=..; oth=..; if (bStatic) return; } else { dyn=..; oth=..; if (!bStatic) { ..;
  goto tail; } }` and placed the whole both-dynamic block after the function's last return. Written as
  `if (aStatic) { if (bStatic) return; dyn=carB; oth=carA; } else if (!bStatic) { oth=carB; ..; goto tail; } else
  { dyn=carA; oth=carB; }` the blocks come out in the game's order: 508 -> 194 in one step (variant `vec_branch`
  against `vec_only`, build/agent_esc458/cpv2.log).
- **Call first, then the other operand.** In the same function the game calls TransformPoint (0x13CA0), then
  sums the spilled hi/lo copies, scales by 0.5 and does `movaps xmm0,[eax]; subps xmm0,xmm1`. Our
  `Vec4Sub(TransformPoint(..), Vec4Add(hi, lo) * 0.5f)` evaluated the second argument first (addps before the
  call, hi/lo kept in registers). `CVec4 tp = TransformPoint(..); CVec4 rel = Vec4Sub(tp, ..)` gives the game's
  order (194 -> 163); `const CVec4 &tp = ..` scores the same. Also here: `CVec4 hi = dyn->m_hi` is the four-dword
  copy-construct (esc401), `hi.v = dyn->m_hi.v` the game's movaps (with it: 194; without: 254); the clamps
  `f < 1 ? f : 1` were the in-memory `MinF(f, 1.0f)` (`movss [t]; movss xmm0,[a]; minss xmm0,[t]`), and the speed
  divide `_mm_load1_ps(&spd)` (the game stores spd and reloads it through `lea eax,[esp+..]`).
  Left (163): our both-dynamic `1 << carB->m_slot` temp takes EDX (the game EBX), so carA is spilled and the frame
  is 0x68 vs 0x58; the tail folds `fval * 0.5f + local58 * 0.5f` into `(fval + local58) * 0.5f` (the game keeps
  two fmuls; two named halves were worse, 203).
- **Plain-inline asm helpers in a depth island.** GetFrame 0x19FFA0 (world/trafficsystem) runs at
  `#pragma inline_depth(0)` with a depth-1 island around `int idx = Min(Max(0, i + k - 1), last);`. The harness
  map of that build has `?Min@@YAHHH@Z` / `?Max@@YAHHH@Z` at 0x10001000/0x10001030 and GetFrame calls them: the
  maths.h MMX helpers (plain `inline`, `__asm` bodies) were never expanded, while the game expands the
  pcmpgtd select in the loop. TU-local `static __forceinline` copies (MinForced/MaxForced, same asm) expand in the
  island: 362 -> 244. The same copies without the island pragmas stay calls (363), so the island is needed too.
  vec4.h's Lerp in place of the TU's LerpVecAsm was worse (392, measured before the Min/Max change).
- Smaller: C_vt_003A94FC::Update 0x15F270 `m_50 += m_58 * (m_5c * dt)` gives the game's `m_5c; mulss dt; mulss
  m_58` (147 -> 145; the left-to-right `m_5c * dt * m_58` and two other orders compiled to m_5c * m_58 * dt).

## esc459: values live across a call steal the callee-saved param home; asm helpers pin locals in memory (2026-11-05)

- **A callee-saved register param pushed to the stack because one of OUR locals is live across a call.**
  CGearbox::Step 0x121560 (game this=ESI, boost=EDI; ours boost on the stack, `push ebp; mov ebp,[esp+0xc]`):
  our body kept `gear` in EDI across `float r = rng.Float(); if (gear == 0) ...`. The game tests gear first and
  calls rng.Float() in each arm (`test ecx,ecx; lea eax,[esi+0x68]; jne; call 0x48760; fmul [m_38]; ...` twice),
  and the x87 result is used straight from ST0 (fmul/fsubr/fstp) because the call is inside the expression.
  Writing the call in each arm freed EDI: boost arrives in EDI, convention SAME, 726 -> 653. Look for which of our
  values occupies the callee-saved register the game uses for the param (`mov edi,` writes in our dump).
- **A global the game reloads after each member store escapes.** The same function reloads g_frameTime (0x60EA1C)
  after `m_8C -= g_frameTime` (a float member store can alias it); our harness defined it unescaped, so LTCG loaded
  it once. Adding `&g_frameTime` to the driver's escape array (it is written by the main loop, R6c allows it) plus
  the game's branch arm order: 653 -> 611. Commutative float operand order in `a * b * c` did not move (611 both).
- **A CMatrix local stored row by row at entry (four movaps to the stack) where ours keeps rows in XMM registers =
  an inline-asm helper names it later.** C_vt_003A9C28::V04 0x15E550 copies the car matrix to `a` and later inlines
  matrix.h's asm TransformPoint(a, mount->row[1]) (the `[esp+k]` pointer spill/reload `mov esi,[esp+0x1c]; mov
  edi,[esp+0x18]` before `movss xmm0,[edi]; shufps; mulps [esi]; addps [esi+0x30]` is the asm's `mov esi, m; mov edi,
  p`). The intrinsic expansion we had let `a` live in registers: 583 -> 302 with the helper. Also there: the speed
  re-read at the end (no `speed` local, 638 -> 583 together with the behaviour fix below).
- **A loop over a pointer param: walk a copy.** LightVolumeDrawInstancesLit 0x3AAD0 (game AL count, ECX m, ret 8;
  the walking pointer spilled to [ebp-0xc]): `for (...; m += 16)` on the param itself made m a stack param (ret 0xc,
  the IV lived in the incoming slot). `const float *inst = m;` and walking inst gives the game's convention (score
  unchanged at 686 since the body differs elsewhere).
- Did not help: `0.0f < slide` for the game's `comiss 0, slide; jae` (0x2DF00, same code as `slide > 0.0f`);
  `float blend[2]` for two scalars the game keeps in memory through an unrolled loop (0x15E550: the loop matched,
  the frame lost 0x10 and slots moved, 302 -> 465).
- Behaviour fix: 0x15E550 read the car-to-camera distance from car+0x208 (a placeholder `m_live`); the game reads
  [car+0x204]+0x30 (row 3 of the car matrix / the live record's pos).

## esc460: unrolled MVP drafts, per-comparison sign slots, reference params and CONV_STACK (2026-11-05)

- Fx17B0A0 0x17B0A0 (fx/crashrecorder, 746 -> 64) was an MVP draft written as loops over arrays. Rewritten from the
  disassembly, every step moved the score a lot (each is an existing rule, applied together):
  - The game has three separate flag blocks (`[esi+0x150/154/158]` constant offsets, w.x/y/z held in XMM1-3), so
    the source is three statements, not `for (i < 3)` over a `float wv[3]` copy (VC 7.1 does not unroll it).
  - Both signs of each comparison go through ONE slot in program order (`movss [esp+8],x; ...; movss xmm0,[esp+8];
    movss [esp+8],prev; ...; ucomiss xmm0,xmm5`), and the slot moves per comparison ([esp+8] for the first, which
    flag[0] then reuses, [esp+0xc] for the rest): an inline helper `FxSignsDiffer(a, b)` holding one
    `MATCH_VOLATILE union` (esc180's form, one union per comparison so the compiler can pack the slots). 577 -> 432.
  - `mov eax,3; L: mov cl,[esp+eax+7]; dec eax; ...; test eax,eax; jne L` is `int i = 3; while (i--)` (match_m39);
    `for (i = 2; i >= 0; i--)` gives `dec; jns`. A `sub eax,0; je; dec; je; dec; jne` dispatch on the counter is a
    `switch (i)`. 432 -> 181 together with the rest of this list.
  - `fld [t]; fabs; fstp [t]; movss xmm6,[t]` then an SSE compare = core/maths.h `Abs()` (the asm helper); `fabsf`
    (also through a named float local) put the whole compare into x87 (`fld; fsub [static]; fcompi`). The guarded
    function-local static (0x754B64, guard 0x754B68, kept in XMM1 across the loop and stored back at the exits) is
    `static float quarter = kPi * 0.25f;` with `kPi` a local `const float` (dynamic initialiser, as esc454). -> 120.
  - A record whose 6/7 type is selected AFTER the NewRecord call while the compared field was loaded BEFORE it =
    `float prev = f; int c = cnt[0]; r = NewRecord(); r->d..; r->b = prev > 0 ? 6 : 7;` (an inline helper taking b
    as an argument selects into EBX before the call and steals the loop counter's home). 120 -> 74.
  - A 16-byte copy `CVec4 av = *(CVec4 *)(car + 0xD0)` passed by address to an out-of-line call whose result goes
    into `w`: the game packs w into av's slot (frame 0x28, ours 0x38): put av (and the car pointer) in a `{ }`
    block that ends after the call. 74 -> 68. `FXF(int, 0x164 + i * 4)++` instead of `cnt[i]++` through an
    `int *cnt` local: 68 -> 64.
  - Left (64): the game splits `cnt[i]++; tot[i]++` into load/load/inc/inc/store/store (ECX/EBX), ours `inc [mem]`
    twice; `FXF(+0x180) += g_frameTime` operand order (the game loads the global first in the first two, the field
    first in the third; ours the reverse in all three under both source orders: compiler's choice, esc453).
- CONV_STACK(x) on a REFERENCE parameter pins nothing: `&x` is the referent's address, so the parameter keeps its
  register (BuildFrustumPlanes 0x1AF280 had it on `offset` since the draft). CONV_STACK_ASM(x) names the parameter
  in asm, but (a) `offset` is a MASM keyword (C2400: rename the parameter), (b) in 0x1AF280 it sent BOTH vector
  references to the stack (ours regs[ecx] stack 5, 584 -> 592). 0x1AF280's register set agrees with the game
  (ECX, EDX) but the roles are swapped: ours EDX = the 4th parameter (R3c: tied params, last-declared wins), the
  game EDX = the 3rd; the callers (0x3FC28, 0x400CC, 0x166311 and our race/crashcamera/water drafts) agree with the game,
  so the declaration is right and the body must give the 3rd parameter more weight. Unsolved; 554.
- Behaviour fix found from a conv-verdict pairing: BlurSetup 0x459C0's verdict paired game 0x458C0 (DivideInPlace)
  with our CVec4::Length, i.e. the game calls a helper ours inlines. At 0x45CD4 the game calls
  `DivideInPlace(q, dt)` and keeps using the divided q (the draft divided a copy); 437 -> 419. Read a
  "conventions differ" verdict whose two names differ as a missing/extra call, not a convention.
- UpdateCurrentSegment 0x176290 is `__stdcall` (game `ret 4`, its caller 0x175B10 has no `add esp` after the
  call): 1169 -> 1145, UpdateTarget 836 -> 832 (ai/aiplanner 61/61 MATCH kept).

## esc461: scalar drafts of vector code; unresolved callees; EBX params under an aligned caller (2026-11-05)

- BoxContactTriangles 0x107950 (traffic/carbody) 863 -> 571. The MVP draft did everything per component;
  the game's code is all vector forms: the clip bounds are .data CVec4s at 0x40A5E0/0x40A5F0 loaded with movaps
  (now `extern CVec4 g_boxClipMin/Max`, defined in harness/traffic/carbody.clip.cpp), `*push` and the two
  sums are movaps zero stores, `sumN += tri[3]` and `c += clip[k]` are operator+=, the bounds are
  collisionhull.h Vec4Min/Vec4Max (the `mov esi,pa; mov edi,pb; minps; movaps r` + four int moves pattern),
  `c = c * (1/n)` is operator*(float) (lea/movss/shufps), and inside the loop the matrix.h asm
  TransformDirection(inv, tri[3]) (result never read) and `c = TransformPoint(*m, c)` are expanded; after the
  loop LengthSq, Normalise, operator*(float) and the out-of-line TransformDirection/TransformPoint calls. The
  draft's extra `if (list->m_0 < 1) return false` is not in the game (the loop guard only).
- The game inlines ClipTriangleAabb 0x1B0C00 into 0x107950 (three `call 0x1B09C0` with the slab bounds in
  XMM6/XMM7). The harness had neither ClipTriangleAabb nor ClipPolyAxis (conv verdict `0x1b09c0 (unresolved):
  UNRES-REGS`); the new clip.cpp links their real math/intersection bodies (both MATCH there), which resolves the call but
  ours still calls ClipTriangleAabb: a `__forceinline` definition in another file is not expanded across modules
  (it became unresolved again), and tsweep -inlT80..400 loses 0x107950/0x125E20/0x126520/0x126D40. Hand-
  expanding the three ClipPolyAxis calls in the source was 862 -> 859 on the old body (not kept: source shape).
- Func18A170 0x18A170 (world/vehiclefire): ours took `vecs` (the second stack param) in EAX; the game reads it from
  [ebp+0xC]: CONV_STACK(vecs), conv SAME, 875 -> 858. Its two guarded statics (0x754B70/6C, guard bits of
  0x754B74, the inits store folded pi/10 and 2pi/5) are not reproduced by `static float s = PI / 10.0f` (folded
  to static data, no guard); a const float variable initializer is untried.
- 0x12E4D0 (physics/partdamage): the game passes `fx` to Func_12D640 and `this` to CSkinData::Skin in EBX from its
  aligned (`and esp,-16`) frame; both callees realign themselves. Ours: the real 12D640 body homes fx in EBX
  and is re-homed on the stack (`push ebx; mov ebx,[ebp+8]`); removing the driver's second caller (CallHinge)
  changed nothing. Skin stand-in forms tried (build/agent_esc461/v2-v5): two locals live across calls -> this in
  ESI; + CONV_ALIGN16_OBJ (deleted, still ESI); locals used more than this -> this on the stack in EBP; + a
  CVec4 spilled across the call (real `and esp` frame) -> this homed in EBX but stack-passed. So an EBX-homed
  param is stack-passed on an aligned edge whether or not the callee realigns (esc456 extended); how the game
  passes EBX here is open. Mini (build/agent_esc461/mini_ebx.cpp): an ESI-homed param is register-passed in all
  four caller/callee alignment combinations.
- FeViewPassB 0x41EC0 (water): constset shows ours folds `0.0f - x * 0.05f` to `x * -0.05f` (game: xorps;
  subss). The esc435 split (`float t = ..; dx = 0.0f - t;`) gave the game's ops but scored 877 -> 890: reverted.

## esc462: drift leads from a mixed-age scores table (2026-11-05)

- **Result.** The 33 driftnotes rows of build/drift_esc462.txt (24 TUs) were re-scored with build/scoreall.py
  `--tus-file` into a separate partial: every one scored exactly at its note (0x4E450 187, 0x10E690 163, 0x4FCA0 207,
  0x15E550 302, 0x5C380 430, 0x303D0 1765, 0x1121F0 1566, ...) or better (corona 0x181780 54 and 0x180EE0 77: the
  notes already say `int bit` 54 / "all 77"; driftnotes read an earlier number of the same clause). 33 false alarms,
  0 stale notes, 0 real drift, no source edit.
- **Cause.** scores.tsv is written from every TU in build/scoreall_partial.json. esc457's sweep re-scored 93 TUs on top
  of a partial from 2026-11-03, so the table's 11-05 18:34 mtime covered 240 TUs whose rows were two days old;
  driftnotes' staleness test (TU files newer than the scores FILE) then passed TUs edited by esc451-esc460 before
  18:34. The escalation notes were fine; the scores were old.
- **Fix.** build/scoreall.py records a per-TU scoring time in `<partial>.times.json` (kept across `--resume`) and
  writes `<table>.times.json` beside scores.tsv; tools/driftnotes.py judges each TU against its own time when that
  sidecar exists and counts a TU missing from it as STALE. After merging esc462's 24 fresh TUs (with times) into the
  main partial and table, `driftnotes.py` lists 0 live rows (19 STALE without a time). The first full scoreall after
  this gives every TU a time.
- **Re-scoring a list without clobbering the table:** `python build/scoreall.py --tus-file tus.txt --partial
  build/agent_X/partial.json --timeout 600` scores only those TUs but rewrites scores.tsv with them alone, so copy
  the table first and merge the partial back (build/agent_esc462/merge.py: partial + times into
  scoreall_partial.json, table regenerated). 24 TUs at --jobs 8 took ~12 minutes.

## esc464: table-indexed inline helpers, `.v` vector copies, pinning a vtable slot after a draft

- **An inline helper that the game expands with `[base + (k*2 + j)*8]` takes the table and an index, not a
  pre-added pointer.** UpdateLayerGroup 0x13DE10 looks up four one-segment curves per layer
  (Sound/Skids.cfg: slip volume, slip frequency, spin volume, spin frequency; 16 bytes each). The draft passed
  `CurveAt(p + 4 + row*4, level)`; LTCG folded that into one pointer register (`lea ecx,[ebx+edx*8-0x28]`), while
  the game keeps the table base in EBP and indexes it by curve and point everywhere (`movsx ecx,al; shl edx,4;
  [edx+ebp+0x10]`, loop `[ebp+ecx*8+0x20]`). `CurveAt(const SLayerCurve *c, int k, float level)` reading
  `c[k].pt[j].x` gives the game's addressing. The same helper also showed: an `unsigned` counter for a `cmp; jb`
  loop, the `d != 0` interpolation arm written first (`jnp` over it), the y0 point read once into a local
  (`movss xmm2,[..+4]` used by both subss and addss). With the `level >= 0` arm first (`comiss; jb else`), `v *
  scale * sign` as one expression, the pos copy per float component (movss, not integer moves) and the stop arm
  (`if (k >= Abs(vol))`) first: 848 -> 587. What is left is register homes (game EBX = layers from entry, EBP = the
  curve table, EDI = voices; ours EBX = table, EBP = voices, EDI = pos). A volatile pos freed EDI but layers still
  stayed on the stack (590).
- **CVec4 copies: `a.v = src.v` is movaps, `a = src` is four integer moves.** The default CVec4 copy constructor
  copies dwords. Where the game moves a vector with `movaps xmm0,[eax]; movaps [esp+k],xmm0`, write the `.v`
  assignment, including results taken from a by-value call: `pa.v = TransformPoint(m, a).v` gives the game's copy
  out of the return slot (`call; movaps xmm0,[eax]; movaps [pa],xmm0`), while `CVec4 pa = TransformPoint(..)`
  builds straight into pa. Where the game uses integer moves (`lea ecx,[esi+0xc0]; mov edx,[ecx] ..`, the
  velocity copy in the same function) keep the plain copy. PoolCarUpdate 0x120F30: 425 -> 307 from these alone.
- **`if (a) { if (b) X; } else if (c) Y;` versus two full conditions.** The game's entry of 0x120F30 re-tests
  `+0x242C` on the path where the first condition's second half fails (`test al,al; jne skip` at 0x120F82): the
  source is `if (f && s == -1) X; else if (!f && s != -1) Y;`. The nested form reads `s` once into AL; the full
  form compares memory each time, as the game does (307 -> 275).
- **A function that is a vtable slot in the game keeps its declared convention: PIN_FUNC it in the driver.** With
  the tow block drafted, PoolCarUpdate got an aligned frame and the harness's only direct call let LTCG move `this`
  from ECX (declared __fastcall) to EAX. `PIN_FUNC(PoolCarUpdate)` restores ECX; the game's copy is reached through
  C_vt_003B11EC's table, so its address is taken there too. The same works for a stand-in whose game convention
  is the declared one (Mvp_CrashParts_123000: an unpinned stand-in took car in EAX).
- **Unsolved:** a __stdcall stand-in for Func_10F8D0 (game a=ECX, b=EAX, six stack) gets ECX+EDX, or EDX only,
  in this caller: a busy-EDX `__asm xor edx,edx` at entry and a body shaped like the real one (aligned, stack
  params read through EDX first) both failed. Linking the real body (entitytable.cpp) is the next thing to try.

## esc463: asm helpers decide register homes; unrolled counted loops; real callee bodies

- **Asm helpers push values into EBX.** PlayEffect 0x12AD60 (physics/partdamage): the game passes `this` in EBX
  (convprobe: regs[eax ebx]); our draft took it in EAX and copied it to EDI. The inlined PlayPart helper built its
  two clamp bounds with `_mm_min_ps`/`_mm_max_ps`; the game has collisionhull.h's asm Vec4Min/Vec4Max (operand
  addresses spilled to [esp+8]/[esp+0xc] and reloaded into ESI/EDI). Because the asm claims ESI and EDI, the
  allocator homes `this` in EBX, and LTCG then passes it in EBX. With the asm helpers (`bounds[0] = b;
  bounds[1] = q; mn = Vec4Min(bounds[1], bounds[0]); mx = Vec4Max(bounds[1], bounds[0]); bounds[1] = mn;
  bounds[0] = mx;`) the convention flipped to EBX and the score fell from 530 to 335. A `CVec4 top = v;` copy
  (the game copies v with four integer moves and reads top.z) took it to 310. Still left: car arrives in ECX
  (game EAX), plus slot layout.
- **Link real bodies for DIFF callees.** In 0x10B500 BuildContactManifold (vehicle/hullcollision), the conv verdict's only
  DIFF was the ClipPolyToPlanes 0x1B2A90 stand-in (ours src=ECX + n on the stack, game dst=EAX, src=EDX + 3
  stack). Copying the MATCHing body and its callee ClipPolyPlane 0x1B0C80 from intersection.cpp into
  harness/vehicle/hullcollision.clip.cpp gave "conventions agree". With the rewrite below, 874 -> 643.
- **0x10B500 rewrite (643 -> 456).** CVec4/CMatrix copies with operator= (`boundsMin = g_x;` gives one movaps,
  `CVec4 b = g_x;` gives four integer moves, `CMatrix xf = m;` gives rep movsd, `xf = m;` gives 4 movaps through a
  pointer). Arrays declared inside the loop (frame 0x3b8 -> 0x3c8 of the game's 0x3e8). The fixed-axis direction
  transform is a count-1 asm loop (rows in XMM4-6, `mov ecx, 1`): TransformDirectionsInline, local to the TU.
  `!(LengthSq(n) < kVec4ZeroLenSq)` gives the game's `comiss K, x; ja`. `unsigned n ... if (n > 0)` gives
  `test; jbe`. `CVec4 d2; d2 = TransformDirection(..)` copies out of the return slot. used == 0 is the
  fall-through to the shared `fixedAxis = false` tail. Left: frame 0x20 smaller; ours hoists
  `list.planes = planesA` out of the loop; the last `sumPush *= len * 0.5f` is inlined in ours but a call to
  0x115C0 in the game (tsweep: T56 is best, and T40/48/64/80 are all worse).
- **Counted loops: do-while plus a walk pointer.** CarGatherContacts 0x122D00 (playercarrumble): `for (i = 0;
  i < 4; i++)` and `i < 6` copy loops were unrolled in ours (4x, and 6 as 2x3). The game keeps
  `mov edi, N; ... dec edi; jne`. `const char *src = ..; int i = N; do { ..; src += 0x40; } while (--i);` keeps
  the loop (641 -> 198). The game's walk pointer is biased 0x20 into each 0x40 triangle (`lea ecx,[esi+0x11F0]`,
  rows at [ecx-0x20]..[ecx+0x10]); starting src there and copying from `src - 0x20` reproduces it (198 -> 187).
  The game also re-reads the list head (+0x200) for every statement (RUMBLE_HEAD/RUMBLE_TAIL macros), 867 -> 641.

## esc466: constant stand-ins for .data flags, open-coded MATCH callees, asm truncation (2026-11-05)

- **A `.data` flag must stay a variable.** Func_109EA0 0x109EA0 (vehicle/playercarphysics) declared the byte at
  0x4A52B2 as `static const char g_4A52B2 = 0;` (its image value). The game tests it at run time
  (`mov cl,[0x4A52B2]; test cl,cl; je`) before a 10-argument call to BoxContactTriangles 0x107950; with the
  constant the compiler deleted the call, its 0x28 bytes of pushes and the join re-read of +0x212. As a plain
  `char g_4A52B2 = 0;` the block is back. Grep for `static const` stand-ins of .data addresses before chasing a
  diff that is missing a whole block (it is also a behaviour difference if anything writes the flag).
- **Open-coded MATCH callee.** The same draft inlined SetupPairFromBody 0x10AAD0 (MATCH in hullcollision.cpp) by
  hand; the game calls it (pair=EAX, body=ECX) and stores its AL at +0x212. It returns BuildContactManifold's
  flag, so the declaration in vehicle/collisionhull.h is now `bool` (vehicle/hullcollision still matches, the code is the
  same). The real body is linked through harness/vehicle/playercarphysics.setuppair.cpp. The pair buffer is 0x140
  bytes (the game's frame is 0x174; 0x240 made ours 0x274).
- **Friction part as vector code** (esc461 again): `Vec4Add(v, g_gravity4)` (a movaps-loaded .data CVec4),
  `Vec4Sub(t, n * d) * mass * -0.6f`, LengthSq 0x38BC0 called in each arm, `CVec4 s = vel * k; vel.x = s.x; ..`
  for the xyz-only stores, `vel.w *= k` separately, and the spin scaled by `w *= k` (0.99 inline, 0.5/0.9 out of
  line at 0x115C0 as in the game) or `w.v = (w * k).v` where the game inlines and ours called. +0x215 is re-read at
  each test in the game, so no `st` local. 888 -> 187.
- **Out-of-line Dot argument order.** The game's `mov eax,[esi+0x204]; add eax,0x10; mov ecx,ebx; call 0x13C60`
  is `n.Dot(m->row[1])` with `n` the object (ECX) and the matrix re-read per row, not `m->row[1].Dot(n)` with a
  cached `m`; the x87 `fld [slot]; fabs; fstp [slot]` before `comiss` is maths.h Abs, not fabsf.
- **Left in 0x109EA0** (permuter material): the game re-reads `v` from its slot and spills `j` to [esp+0xc]
  across Func_106720/ApplyForce where ours keeps them in XMM6/XMM4 (xmmclobber shows no clobber-set difference:
  ApplyForce uses XMM0-3 in both), the driven arm placed after the impulse code, imp/push slot order.
- **TruncSS in RenderBloom 0x3E520.** The scissor rectangle is `fild [dw]; (fadd 2^32); fmul [s]; fstp [slot];
  cvttss2si eax,[slot]`. A TU-local copy of audio/dspfilter.h's asm TruncSS (esc83) gives exactly that, with the
  int slot reused for the next `fiadd`; casts and SSE intrinsics give `_ftol2`. The rest of the function then
  re-homes (gm in EBX all through, the game re-reads [ebp+8] at 4 points), so the score went 868 -> 933 with
  the conversions exact. Kept, as the game's form.
- **DrawOverlay 0x131F60** (physics/partdebugdraw): the target's convention had drifted to dbg in EAX (ret 4; the note said
  stack params matched). `CONV_STACK(dbg); CONV_STACK(matrix);` restores this=ECX + 2 pushed (913 -> 911). The
  PartAnchor 0x128C30 stand-in takes its hidden return slot in ESI (game: pushed, ret 8); the real body linked
  instead gives EBX (976) and an extra aligned caller changes nothing. Open.

## esc465: depth-0 bodies inside a normal TU; harness-built single callers; draft halves rewritten per arm (2026-11-05)

- **A game body that calls even the tiniest vec4.h inlines out of line is under `#pragma inline_depth(0)`**, while
  its TU neighbours inline them. PoolCarUpdate 0x120F30 (traffic/trafficwreck) calls operator*= 0x115C0 (`diff *= 0.5f`),
  Dot 0x13C60 (twice), LengthSq 0x38BC0 and operator- 0x11570, but expands operator+= (`movaps; addps`) and maths.h
  Abs (`fld; fabs; fstp`). Our build inlined the first three: frame 0xB4 vs 0x94 and 50 extra rows. Fix:
  `#pragma inline_depth(0)` before the function and `#pragma inline_depth()` after it, the expanded helpers written
  out (`f.v = _mm_add_ps(f.v, d.v)` for `+=`; Abs as `float ad = d; __asm fld ad / fabs / fstp ad` on a named copy,
  which reproduces the game's `movss xmm0,[d]; movss [d],xmm0` self-copy): 286 -> 117, frame equal. The signal is
  the inline-vs-call list in `harness.py --show` (game `call 0x115c0` against our `shufps`) for several different
  helpers at once, not one: one helper alone is the inline budget (R6e), all of them is depth 0.
- **Two negative-constant terms**: `va.y / dt * -1000.0f + (d - 0.3f) * -80000.0f` compiles as
  `(d-0.3)*-80000 - va.y/dt*1000`-style `subss xmm0,xmm1` (the front end folds the sign); the game's `addss xmm1,xmm0`
  with both negative constants in the pool = two named locals added (`float damp = ..; float spring = ..;
  imp.y = damp + spring;`), 117 -> 93.
- **Real callee bodies for conventions**: the Func_10F8D0 stand-in (shaped like the body) came out EDX + 7 stack;
  a verbatim copy of the real entitytable.cpp body in the caller's harness file (trafficwreck.tow.cpp, with its
  CImpactBody view and helpers) gives the game's ECX+EAX + 6 stack, ret 0x18. Same lesson as esc461/esc463: copy the
  real body before shaping a stand-in.
- **A harness-built only caller makes the driver's direct call a second site**: PartIntegrate 0x122270 has one
  game caller, Func_126520, which the harness now builds; the driver's own `HarnessEntryPart` call kept it
  caller-pop (game ret 4). Removing that entry and declaring it `__stdcall` (LTCG still moves dt into XMM) gives
  the game's callee-pop (esc154's single-site rule, from the driver side).
- **PIN_FUNC renames the target lookup**: after `PIN_FUNC(Func_126520)` the harness reports
  `symbol ambiguous: ['?Func_126520@@..', '?harness_pin_Func_126520@@..']`; write the annotation name as the
  mangled prefix (`// FUNCTION: 0x00126520 ?Func_126520@@`), as PoolCarUpdate's `?PoolCarUpdate@@`.
- **Draft halves the game writes per arm**: Func_126520's hinge limit was one shared `if (test) { clamp }` after a
  three-way measure; the game has three SignedAngleAbout call sites (axes passed by ADDRESS from .data:
  `g_40ADE0/F0/AE00`, not copied locals) and a Rotation 0x11900 + operator* 0x116E0 pair per limit and kind (tail
  merges fold some). Rewriting the half per arm and adding the missing callees (SignedAngleAbout, LookBasis were
  undefined: unresaudit MISSING) took 1050 -> 592; `.v` copies of the call results, `old`/`pv` and the mass
  re-read 592 -> 518.
- **variants.py's `differs N` is not the harness score**: for 0x126520 the `old.v = pv.v` variant printed the same
  count as the base (42) but moved the score 584 -> 528 when applied. Re-measure promising variants with
  `harness.py --show` before discarding them.

## esc467: a register-stealing body behind a B3_MVP guard, CVec2 temporaries, guarded statics (2026-11-05)

- **AddBox 0x16E5E0 (ai/aiavoidance), 1040 (stub) -> 96.** The draft sat under `#if defined(B3_MVP)` because enabling it
  gave it `this` in EDI (game: ESI) and so cost CheckTraffic 0x16EA40 (loop counter register) and AddTrafficCars
  0x16EB60 their MATCHes. The cause was three of our values competing for callee-saved registers the game does
  not give them: (1) `CAIFlowCar *car = m_racer->m_car` cached in EBX: the game re-reads it at each use; (2) the
  `racecar` param, an `int` cached in BL from entry: the game loads it as a BYTE (`mov cl,[ebp+0x14]; test cl,cl`)
  right before each test, so it is a `bool` (header aiavoidance.h changed) and `CONV_EXPOSE(racecar)` (dead `lea`)
  stops the register cache (-30); (3) `&m->row[3]`: the game keeps m in EBX and the row pointer in EDI
  (`lea edi,[ebx+0x30]`); ours folded the two into one register, which left `this` the odd one out. A named
  `const CVec4 *pos = &m->row[3];` used for every row-3 access put `this` back in ESI (conv verdict agrees) and
  CheckTraffic back to MATCH (128 -> 96). The rest of the gain: maths.h MaxF for the clamps (the game's
  `movss [a]; movss xmm0,[a]; maxss xmm0,[b]; movss [r]`, 338 -> 188), `dir(diff.v)` and `start(pos->v)` vector
  copies, `v * t` through CVec4::operator*(float) (load1 of a stack copy, 188 -> 158). Left: frame 0x48 vs 0x58
  (the game keeps `start` in its own slot above end/toBox) and the crashing block's schedule; moving
  start/end before the carPos copy was worse (156: `v` then took EBX).
- **DetectNormalNearMiss 0x195DD0 (score), 1165 -> 707.** The game's body is 450 instructions against our
  scalar draft's 297: every box half extent, centre, half axis, corner sum and edge projection is a CVec2 value
  built by an operator (`r` stored with movss, reloaded through EDX/EAX, stored to the destination pair), and the
  height test is a CVec4 subtraction read back from the stack (`movaps [esp+0x40]; movss xmm0,[esp+0x44]`).
  Rewritten with core/vec2.h operators (`(max - min) * 0.5f`, `half + min`, `((D + C) - (B + A)) + d`,
  `v - D * e`), axis flips as `A.x *= -1.0f` (the game multiplies by the -1.0 literal 0x3B16C0), the margin
  global re-read for the final test. Instruction count now 451 vs 450; left: the game copies `centre` into its
  own slot pair and reads it from memory in the transforms.
- **MeasurePromptText 0x5DFD0 (hud/stylisedtext2d): guarded statics.** The game builds its two size tables at run time:
  `test cl,1` / `test cl,2` on the dword 0x75481C, then four `movss` stores each into 0x7547B4 (0.5, 0.625, 0.8,
  1.0) and 0x7547A4 (-0.175, -0.175, 0, 0). That is two dynamic-initialised function statics (a type with a
  constructor), not constant `static float[4]`. A file-scope 4-float struct with a ctor reproduced the guards
  but the function then took a different convention and SetPromptText 0x5AA60 lost its MATCH (18), for
  1166 -> 1149; reverted, recorded in the annotation. A local struct type also makes `--only`/TARGET symbol
  lookup ambiguous (its ctor/operator mangle with the function's name).
- **CPlayerCar::Func_11ECF0 0x11ECF0, 810 -> 786**: esc427's re-read applied (racer->+0x1198 per use) and esc427's
  shared-tail form (`nearA = true` after the arms, `goto` past it from the failing arm). Remaining is the
  this-in-EBX allocation.

## esc468: one out-of-line call through a depth-0 helper; scalar stores that let a loop unroll; per-arm slots (2026-11-05)

- **The game calls a header inline out of line at ONE site of a body that expands every other inline = a
  `static __forceinline` helper defined under `#pragma inline_depth(0)` that makes that call.** esc465's
  function-level `inline_depth(0)` turns off every expansion in the body, so all the inline asm helpers
  (TransformPointsInline, Vec4Min/Max, operator- asm) would have to be spelled out. The pragma is recorded per
  function *definition*: the helper itself still inlines into the caller (compiled at the normal depth), but the
  call inside it was compiled at depth 0 and stays a call. BuildContactManifold 0x10B500 (vehicle/hullcollision): the last
  `sumPush *= len * 0.5f` is `call 0x115C0` (eax = return slot, ecx = &sumPush) in the game; with
  `ScaleOutOfLine(sumPush, len * 0.5f)` ours makes the same call with the same convention (conv line SAME),
  456 -> 439, nothing else in the body moved. Use it for one or two calls; for a body that calls several tiny
  helpers out of line, esc465's function-level pragma is the right form.
- **A constant-trip loop that ours unrolls by 2 (`add eax, 2*stride`, `add ecx, 2`) where the game has one copy
  = look for scalar stores the game makes as one vector store.** UpdateLoad 0x1A13F0 (trafficmodels): the car
  loop clears the frame's fifth row with `movaps [eax+0x20], xmm4` (a zero register hoisted before the loop);
  the draft wrote `z[0] = z[1] = z[2] = z[3] = 0.0f`. Written as `frame[4].v = _mm_setzero_ps()` the unroll
  went away: 966 -> 781 (738 -> 691 instructions). The game also keeps a dead store there (`mov [eax-0x4f37],bl`
  then `mov [eax-0x4f37],cl`: m_49 = 0xFF, then m_49 = i); a plain store, an earlier one, or the overwrite
  written through `tw->m_cars[i][0x49]` were all deleted by our build (a volatile store keeps it, not kept).
- **Store order inside a copy: a game that stores the first word before loading the second = read the second
  in the store expression.** UpdateLoad's six id lists: `lo = e[0]; n = count; dst[n].lo = lo;
  dst[n].hi = e[1]` (the game's `mov ebx,[eax+edx]; movsx edi,[n]; mov [..],ebx; mov edx,[eax+edx+4]`) 781 ->
  739; through an `int *e` local it took the right order but worse registers (831). A list walked with an index
  where the game adds 8 to a register = walk it by pointer (`*ids; ids++`): 739 -> 716.
- **Switch arms that each copy a .data CVec4 with movaps into their OWN stack slot and then share one call =
  `CVec4 v; v.v = g.v;` in every arm** (CarMgrCall 0x115130, surfaces: 944 -> 710; the plain `CVec4 v = g` is
  four integer moves into one shared slot). In the same function: a distance the game never stores (traffic
  loop, `subps` then the Length expansion) computed into the function's address-taken `d` (passed to
  Func_125100 later) got a store per iteration in ours: a loop-local `CVec4 dt` drops it (653 with the next
  item); the game's ApplyForce point is a separate sum (`at` at 0x60, `at + rv` at 0xC0), not `at += rv`; a row
  read the game copies with four integer moves before `subps` = `CVec4 pos = c->m_matrix->row[3]` (610).
  Tried: the helper's `d` shared with the caller by reference (748). Left: frame 0x134 vs 0x114 and Func_111750's
  convention (game racer EBX, mgr ESI).

## esc469: auditing B3_MVP-guarded game bodies (2026-11-05)

Audit of every `#if/#ifdef/#ifndef ... B3_MVP` block in gameplay src/ (report build/reports/esc469.txt, filed under
docs/research/). 23 files with `#if(def)` guards plus 6 with `#ifndef B3_MVP` (blob-hull globals: g_game,
g_screenMgr, g_widgetMgr, g_menuFlow, g_vehicleAudioMgr, g_tagsHidden; all MVP glue).

- **One-build re-test of a guarded body.** `B3_FINAL_DRAFTS` guards nothing in gameplay src/ but the
  `B3_MVP || B3_FINAL_DRAFTS` draft blocks (and sparkpool.drv.cpp). Wrap the driver's stand-in for the body in
  `#ifndef B3_FINAL_DRAFTS ... #endif` and build the TU with `--flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL
  /DB3_FINAL_DRAFTS"`: every draft in the TU is compiled for real and its stand-in drops out, src untouched.
  Normal builds are unchanged by the wrapper. Wrapped now: audio/dspfilter (removed since), cameratuning, corona,
  score, crashprops, sparks, C_vt_003AB4C8, C_vt_003AB538, eventrecords, water, race/crashcamera.standins.
  Script: build/agent_esc469/t.py (per-function status vs a progress.json snapshot).
- **The recorded harm goes stale.** SDspFilterSlot::Create 0x152800 had been held back since esc65 ("moves
  `effects` from EBX to the stack and changes CEngineDsp::Init 0x1526A0"). Re-tested, Init and the other 4 MATCHes
  stay MATCH and the convention is SAME as the game's (eax ecx ebx edi + stack), so the body is now built
  everywhere (score 67, 48 of it stack-slot rows: the DSP parameter record sits at esp+0x14 where the game has
  esp+4). The others still cost a MATCH (scores with /DB3_FINAL_DRAFTS): PlaceAt 0x162A90 -> Place 0x162A30
  (21; PlaceAt's pos goes on the stack, game ECX), 0x187E40 (1284) -> HitSound 0x186BB0 (9), SlamImpl 0x1989A0
  (398) -> 0x197680 (25) + 0x197BE0 (2), SetItem 0xEF600 (767, this/item on the stack vs the game's xmm5 + 3 stack)
  -> 0xF0CB0 (30) + 0xF0CF0 (38), Func_D2020 (1464, ours this=EDI + pos on the stack, game ECX/EAX caller-pop)
  -> Func_D1660 (93), PickEventCar 0x5EC40 -> SetupMultiRace 0x5F4A0 (2, the esc28 lo/hi select effect),
  FeViewPassA 0x41480 (940, rec in ESI vs the game's EBX) -> FeViewDrawPasses 0x42AD0 (22), Func_1659A0 0x1659A0
  (234, this EBX vs the game's ESI) -> Update 0x165940 (29), Func_18C940 -> IsRacerIdFree 0x18E2A0 (28, the
  segment pointer moves to the stack: FindFreeRoadNode's EBX holds the track pointer where the game keeps the
  segment entry there).
- **Stand-ins scored in the place of hidden bodies.** With the body guarded, the harness scores the driver's
  stand-in against the game function (FeViewPassA 0x41480 "differs" before esc469 was the stand-in). Such scores
  mean nothing; scores.tsv rows for 0x41480, 0x187E40, 0x1989A0, 0xEF600, 0xD2020, 0x10DD20, 0x1659A0, 0x1662A0,
  0x118E60 are stand-in scores.
- **`#if defined(B3_MVP)` alone drops the code from the final link too.** viewrender.cpp LoadWaterTextures 0x40820's
  XGBytesPerPixelFromFormat/malloc/memcpy/XGSwizzleRect/free block was B3_MVP-only, so a B3_FINAL_DRAFTS link
  would have left the bump maps unswizzled. Now `B3_MVP || B3_FINAL_DRAFTS`; it can't go into the harness:
  referencing the XG calls pulls xgraphicsltcg.lib's CIL objects into the link (unresolved _finite, _CIacos, SEH
  helpers, D3DDevice_SetScissors) even with the stand-ins in viewrender.load.cpp.
- **Unscored annotations.** `// FUNCTION: 0x00152800 (NONMATCHING ... (sub esp,0x30 ...` gave the target
  `?too@@`; 0x40820 likewise: "symbol not found", never scored. Both now carry the map symbol. (0x40820 stays
  unscored: no driver calls it, and its d3d8ltcg inlines need the real lib.)
- **Stand-in fix.** crashcamera.timer.cpp's CFlowTimer::Progress 0x15D730 stand-in took this in EAX (game ECX);
  the real body (switch on mode, owner clock inline) gives the game's convention (SAME). race/crashcamera stays 30/41.

## esc471: hidden draft bodies that cost a neighbour: a callee stand-in's register, and which param holds EAX (2026-11-05)

Work on the esc469 list (report build/reports/esc471.txt). Every test: the TU built with `/DB3_FINAL_DRAFTS`
(build/agent_esc471/t.py, esc469's script with a `--tag`).

- **A draft's `this` in the wrong callee-saved register can be a CALLEE stand-in's fault.** Func_1659A0 0x1659A0
  (race/crashcamera) took `this` in EBX (game ESI), so Update 0x165940 (which keeps `this` where 0x1659A0 wants it) lost
  its MATCH (29). The harness conv lines showed one more DIFF: the CShotTree::Cast 0x1AFC90 stand-in
  (crashcamera.timer.cpp) took its own `this` in ESI where the game's takes EDI. 0x1659A0 loads `s->m_tree`
  straight into Cast's register, so a Cast that wants ESI pushed 0x1659A0's `this` out of ESI. Rewriting the
  stand-in in cameratuning.drv.cpp's form (a second value `k` read before and used after the opaque calls, so
  two callee-saved registers are live and `this` lands in EDI) made Cast SAME, 0x1659A0 SAME (ESI), Update
  MATCH; 0x1659A0 234 -> 163 and 0x1662A0 (91) both built everywhere, stand-ins removed, race/crashcamera 30/41.
  Rule: when a hidden body costs a neighbour through its own register homes, read the `conv callee` lines of
  the body's callees before touching the body: a DIFF(regs) callee whose register param is loaded from a value
  the body also homes is the first suspect.
- **`conv ... SAME` counts registers, not which parameter is in them.** SlamImpl 0x1989A0 (score) and
  SFxHitCar::Func_187E40 0x187E40 (corona) both show `SAME regs[eax] stack[+4,+8(,+c)]`, yet the callers lose
  their MATCH: the game passes `mine` / `this` in EAX, ours passes `other` / the table pointer `fxArg` in EAX
  and pushes the game's register param. The caller diff shows it (RegisterNetworkSlam 0x197680: ours loads the
  `other` car into EAX last; HitSound 0x186BB0: `mov eax, 0x60DFD0` instead of `mov eax, edi`). Check the
  caller's call set-up, not only the conv line. Neither was fixed here (both bodies need the param the game
  passes in EAX to win over the other: p574's notes already list the pins that go all-stack).
- **PlaceAt 0x162A90: pos goes to the stack because it is live across the ToMatrix call.** Replacing
  `m = p->m_pose.ToMatrix()` by a plain copy (diagnostic only) gave pos a register (ours `regs[ecx edx]`); with
  the call, ours keeps pos on the stack and loads it into EDI after the call, where the game receives it in ECX
  and copies it to EDI before the call. What makes the game's body keep it is still open (esc127's open
  "aligned body re-homes one register param" case).
- **FindFreeRoadNode 0x18E2F0 changes when 0x18C940's two calls to it exist.** Bisect in the drafts build:
  with both calls replaced by byte reads, IsRacerIdFree 0x18E2A0 stays MATCH and FindFreeRoadNode is back to 27;
  with them it is 93 (it spills `s` and keeps nextNode in BX; the game keeps `s` in EBX and passes it as
  IsRacerIdFree's EBX id, nextNode in a stack slot) and IsRacerIdFree's id goes to the stack. Ruled out: the
  driver's direct IsRacerIdFree call, out pointers into `self` (static locals instead), the driver's extra
  FindFreeCalls sites (3 -> 1 harness sites), `int` vs `(unsigned short)` node. So the extra CALLERS change the
  callee's own body (an R7 exception worth a lab); open.
- **0x187E40 vector copies**: `CVec4 A; A.v = ((const CVec4 *)(car + 0x160))->v;` for the five member copies
  gives the game's movaps: 1284 -> 1144 (drafts build), conv unchanged.

## esc470: HUD text draw callbacks in CVec2 operator form, inline CosV, render_007 vector-ctor pin

Three large MVP drafts of HUD text callbacks were scalar code where the game is CVec2/CVec4 operator code
(the esc451/esc467 form). Rewriting each from the disassembly cut it by a third; no MATCH changed (3333).

- **PromptDrawA 0x5AC20 (hud/stylisedtext2d) 1461 -> 937.** `far2 = CVec2(ex, ey) * 2.777778f`; the type-1 rotation
  as one expression per point, `CVec2(c, b) * v.x + CVec2(a, c) * v.y`, for the glyph corners (the game's
  loop is 4x unrolled: ours became so once the body was the operator expression), the centre
  (`pos = h + spr->pos - rot(h)`, `h = spr->size * 0.5f`), dir/span and both shadow offsets. The game
  computes the `(a, c) * v.y` product FIRST: a member `operator+` evaluates its argument before its object,
  so the first-computed term is written on the RIGHT (`(a,c)*y + (c,b)*x` scored 956, swapped 937). black =
  `_mm_setzero_ps()` + `.w`, `halfBlack = black * 0.5f` (the `movss [t]; lea; shufps; mulps` of
  operator*(float)). Game `comiss K, x; jae skip` after maths.h Abs = `!(Abs(x) <= K)` (ours had
  `Abs(x) > K`: `comiss x, K; jbe`). Per-arm `(float)m_12 * (1/255)` in each call's argument list.
- **PromptDrawB 0x5B670 (hud/stylisedtext2d) 1779 -> 892.** Same prologue; the four wobble cosines are a CVec4 of
  angles through carmeshdraw.h's CosV (0x45910) expanded: per lane `movss [arg],xmm; fld [arg]; fcos;
  fstp [r]` = maths.h's asm `Cos()`. With `cosf()` (the /Oi intrinsic) the compiler fed the angle sums
  straight into x87 (`fld; fmul; faddp` for half the lanes); with the asm Cos all angle maths stays SSE as
  in the game (structure then aligns row for row; the score is stack slots). Also: minss/maxss through
  slots = maths.h MinF/MaxF, the time value re-read from the view at every use, `CVec2 d = *p - c` with
  the normalised components as scalars (the game keeps them in XMM2/XMM4, no round trip) but
  `CVec2 s = wh * g; *p = CVec2(s.x * nx + c.x, ..)` for the bulge, `do { } while (--j)` over 4 vertices
  with `p += 2` per quad, and the style tests with the `!= 0` arm first (the game places the style-0
  strip after the fade arm).
- **DrawBoostGlow 0x4B4D0 (render/hudboostbar) 1333 -> 973.** `scale = size * CVec2(g3F8, g3FC)`,
  `off/sprd = *(const CVec2 *)&style[4] * scale`; the eight shadow copies are two `int k = 2; do { .. }
  while (--k);` loops that flip `sprd.x = 0.0f - sprd.x` in place (game `xorps; subss [slot]`, not a
  unary minus: that is `xorps` with a sign mask), the black pass drawing at `&sprd` itself and at
  `zero - sprd`; the glyph loop walks corner/uv pointers (`pts[0] = *c++; pts[3] = *c++;`) and colours
  with vec4.h's asm Lerp copied into cols[0] (int moves) and cols[2] (`.v`, movaps).
- **render/streaks CStreak::DrawList 0x34130**: the conv verdict's only DIFF was `??_H` (vector constructor
  iterator) with count/ptr in EAX/ECX: the RULES.md line-343 fix (a `.vctor.nogl.cpp` native caller,
  harness/render/streaks.vctor.nogl.cpp) gives stdcall and the verdict agrees (1636 -> 1645, two more
  pushes, the right form). Tried and reverted: per-case q/v/look locals (1712), case 5's x87 `k` written
  in the argument (1655, stays SSE).

## esc473: member-indexed row arrays, register-forwarded member stores, a re-read on one path

Offline front-end set-up functions (0 MATCH change, tree stays 3333).

- **C_vt_003AB540 CB3ChatDisplayComponent::Func_C1BD0 0xC1BD0 (284 -> 38).** The row loop writes two
  0x50-byte text cells per row (+0x1B0 and +0x4D0), a 12-byte callback record per cell (+0xC0, 0x18 per
  row) and reads the short/long text buffers (+0x7F0 and +0x818). The draft took local base pointers
  (`SLogCell *cellsA = this+0x1B0`, `shortBufs`, `longBufs`, `callbacks`) and indexed them: ours indexed
  with `[edi+esi*4+0x7f0]` or kept a runtime difference `[edx+esi]` of two base locals. Written as
  this-relative MEMBER arrays (`cells[2][10]`, `cbs[10][2]`, `bufs[2][10]`, macros over `this`), the
  compiler derives the game's three walked pointers (`edx` = &bufs[1][i], short buffer at `[edx-0x28]`;
  `eax` = &cells[0][i].height; `ecx` = callbacks), spills the countdown at `[esp+0xC]` and keeps the
  constant 0 in EBX for the whole function (143 -> 60). The inner `for (k < 2)` with `if (k == 0) {..}
  else if (k == 1) {..}` arms that index the callback record with a CONSTANT column is the game's (a
  switch gives switch code, 121; arms that set only `cell` with common stores, 126). Before that: the
  inlined AddChild's null arm (`cmp eax,ebx; jne; xor eax,eax; jmp`) is an early-return block pop (as
  C_vt_003AB4C0's FeTakeBlock, esc291/338), the node set-up advances the block first and stores the
  parent first, and the game's two identical 8-float rect resets with the m_root store between them are
  AddChild's own plus a forceinline `Reset(m_root)` (m_root read once into the parameter; resets through
  a local merge into one block, through `m_root->` re-read m_root per store) (284 -> 243); reading the
  texture id before the flag stores gave 60 -> 40. Left: the IV base of the callback pointer (game
  edi+0xD0, ours edi+0xC4) and the +0x24/+0x28/+0x20 lea/store schedule.
- **C_vt_003AB588 CB3ScrollVSelectComponent::Setup 0xE2D80 (296 -> 262).** The game multiplies the up
  arrow's y by XMM5, the 0.0 it stored to +0x4C at entry, across four Alloc and seven Func_E3140 calls;
  ours re-read `[esi+0x4C]`. Writing the member from a local (`float slide = 0.0f; m_4C = slide;` and
  `* slide`) forwards it like the game. BEHAVIOUR FIX found on the way: the down arrow's y is
  `(count - 1) * pitch + m_40 + g_fe_57190C` with no +0x4C factor (game 0xE2F9C); the draft put the
  down arrow over the top row.
- **screens/scoreboard LayoutResultCells 0x759F0 (361 -> 178).** Game: `score = f8(); if (score >=
  session18) { if (!used) goto main_after_reread; alt; } else { score = f8(); main; }` with the alt arm
  last. `if (score < x) score = reread(); else if (used) goto withName; {main} if (0) { withName: alt }`
  reproduces the layout and the jump into the main arm; a `showScore` bool or a `?:` condition keeps a
  `sete` bool (355/359). `m_30 = 1.0f; m_34 = 0.5f` stored through `movss [t]; mov r,[t]` copy-outs =
  `*(CVec2 *)&m_30 = CVec2(1.0f, 0.5f)` (esc451).

## esc472: dword-typed record copies in loops, offline front-end leftovers (2026-11-05)

- **Which fields a loop hoists tells their copy type.** BoardShow 0x8BD20 copies a 0x50-byte
  CFeTextRecord template into each board row. The game reloads +0x10..+0x1C, +0x30/+0x34 and
  +0x44..+0x4C every iteration through EBX and hoists only +0x38/+0x3C (ESI/EDI), +0x40 (XMM1) and
  the two vectors (XMM2/XMM3 movaps). With CFeTextRecord's float fields our build hoisted every float
  into XMM4-7. A local view struct (`SBoardRecordBits`: int fields, float +0x40, CVec4 vectors)
  copied in the game's emission order gives the game's split; CVec4 `operator=` (returns by value)
  keeps the `and esp,-16` frame, `.v = .v` loses it. 241 -> 223 (view) -> 166 (operator=) -> 153
  (order) -> 139 (`g_feBoardCells[0][row].a` direct stores: absolute base per store, not a pointer local)
  -> 91 (the corner points as four float locals feeding CVec2 temporaries: the game loads the four
  globals once into XMM1-4 and builds both the screen copies and Func_ECB60's points from them) -> 86.
  The row's +0x30 pair: a `CVec2 zeroPair(0,0)` declared inside the loop body lands after the loop
  guard like the game's (declared before the loop it is stored before the `jle`).
- **CExtrasSlide::Show 0x82350 (202 -> 143).** Behaviour fix: the game clears this+8 before the goal
  group loop (`mov [ebx+8],esi` at 0x82607); the goal scan is a pointer loop with `break`. Left: the
  game passes `this` in EAX and copies it to EBX after the constant stores, ours gets it EBX-direct
  (conv verdict DIFF). Calling Show from a noinline driver helper with an escaping CVec4 put `this` on
  the stack instead (esc456), and a float-struct colour array (not 16-aligned) dropped the `and
  esp,-16` to -8: the game's colours are 16-aligned (A-0x40 after three late pushes).
- **0xCF2E0 key press (behaviour fix, 243 -> 286).** The game has `push k; call CFA90; <shift test>`
  once per key arm (the 0x20 arm cross-jumps into the default arm's call): the key is typed first,
  then a one-shot shift is dropped. The draft dropped the shift first (key typed unshifted). The
  wrong single-call form scored better. A bool `CFeIdPair::Is` (its only caller tests AL) costs
  0xCD7D0's MATCH (6); an `int zero` local for the game's EBX zero folds away.

## esc474: VC folds float constants across one expression, block-scoped CVec2 locals, layout of `<=` arms

- **Constant folding across a product.** Without `/Op`, VC 7.1 reassociates a float product that
  holds two literals: `invGrid * 38.0f * invW * 30.0f` compiled to `(invGrid * invW) * 1140`
  (BuildRow 0xC4690; `constset.py` listed 570/1140 as ours-only and 19/38/0 as game-only). The game
  multiplies by 38, invW and 30 in turn, so its source kept the steps apart: separate statements
  (`sx = invGrid * 38; sx *= invW; invSize.x = sx * barSize.y`) restore the constants (184 -> 169).
  One expression with `barSize.y` in place of the 30 still folded (182). Same for `gx * -0.5f`
  added to a position (R8d): the game's `mulss [-0.5]; addss` is the CVec2 operator form
  `pos + g * -0.5f` (HelpBar Slot0 0xCA8F0, the -0.5 was game-only). Run constset before reading
  the schedule: a folded constant shows there as a value pair, not as a field difference.
- **Frame too big with equal slot offsets = function-scope locals.** VC shares stack slots only
  between sibling block scopes. CVec2 locals declared at function scope after a loop (0x89330's
  zero2/anchor/size for Func_ECB60) or once per sprite (BuildRow's anchor/pivot, bar, icon, prompt)
  each got their own slot. Wrapping each group in `{ }` gave the game's frame (0x89330 0x34 -> 0x24
  with the dead CONV_ALIGN16_OBJ kept, 401 -> 382; BuildRow 0x34 -> 0x24). Declaration order inside
  the block sets the store order at the call: the game stores the pivot first = pivot declared first
  (BuildRow 169 -> 157).
- **`.data` CVec2 constants.** A `movss xmm0,[0x407010]; divss [esi+8]` pair per lane followed by an
  int copy-out is `textScale = g_fe_407010 / size` with a .data CVec2 (1.2, 1.2), not a literal.
- **Not a wrong field.** fieldcheck's FIELD rows inside a loop whose every displacement differs by
  the same delta (0x89330 +0x4b1: `[eax+8]` vs `[eax+0xc]`) mean the walked pointer has another
  base (row+0x18 vs row+0x14), not a wrong member; check one store's absolute meaning before fixing.
- **Provider rule needs a non-aligned entry.** ALIGN_NEED in all three W callee stand-ins of 0x89330
  changed nothing: its callers align for it (alignscan at-call=A), so it is AE and the provider
  count does not apply; its `and esp,-16` comes from a 16-class object.
- **`if (a <= 4) {A} else {B}` with A laid out last.** The game's `cmp; jle far; ...B...` = the
  source tested the other way (`if (phase > 4) {B} else {A}`): 0xCA8F0 745 -> 642 together with a
  CVec2 pos copy per sprite (`CVec2 p = s->pos; p.y = ..; s->pos = p;`, the game's int round trip).
- **Behaviour fix found by reading xmm lifetimes:** BuildRow's prompt pivot is (1.0, 0.5): the
  pushed pivot's x is XMM6, loaded as 1.0 for the bar's reciprocals and never rewritten.

## esc475: constructor-return CVec2 subtraction, aligned stack constants, unrolled blur taps (2026-11-05)

render/zoomblur's two speed-blur passes (DrawScreenBlur 0x461C0, DrawScreenBlur2 0x474D0) were rolled
plain-float loops; the game unrolls the four taps and builds each texel corner as
`c - (c - corner) * s` in CVec2 code.
- **Where the copy-out happens tells you which operator form.** In the game, the inner `c - corner`
  and the `* s` results are stored to a slot and copied on through EAX/ECX (the shared
  `CVec2::operator-` / `operator*(CVec2,CVec2)` with a named `r`, include/core/vec2.h), but the
  OUTER subtraction is stored directly into the corner local (`subss xmm2,[t]; movss [0x50],xmm2`,
  no integer move after). That is a `return CVec2(a.x - b.x, a.y - b.y);` form, built in place by
  RVO. A file-local `BlurSub` for the outer op only: 0x474D0 1117 -> 527. Using it for the inner op
  as well got worse (1103), so the game used both forms. The corner results are CVec2 locals copied
  into the vertices (`*(CVec2 *)v[k].t[i] = a`) after all four are computed. Storing the expression
  straight into the vertex got 1050.
- **`and esp,-16` with no CVec4 anywhere:** the pixel-shader constants are stack arrays (movss
  stores into `[esp+0x10..0x2c]`, aligned, then `lea; push; call 0x34E9A0`). Made into
  `__declspec(align(16)) float c0[4] = {..}`, which brought back the 16-alignment (1256 -> 1153).
  The `static const` tables of the draft were wrong in kind; their values are right (0.25/0.5/0.75 at
  .rdata 0x3B1730/0x3B1684/0x3A55F8).
- `hw`/`hh` are separate float scalars (slots 0x58 and 0x48, not adjacent), not a CVec2. The safe
  rectangle in 0x461C0 is four scalars in the game's order (right, left, top, bottom, with the y
  margin fild kept on the x87 stack). The half sizes are computed as ints first, and the centre
  re-reads the widths with cvtsi2ss from memory.
- Animate 0x4C390 (1223 -> 1107): `1.0f / ref->max` is hoisted to the top (game divss at entry). A
  `bool` the game zeroes before the first branch (`mov byte [esp+0xf],0`) is declared at the top.
  A member pointer the game reloads at every use (`mov ecx,[esi+0x68C]` 5 times) must not be cached
  in a local. Two branches fed by one `cmp` (`!=` then signed `<`) need the value in one local
  loaded before the intervening stores.
- Still open: the 0x4C390 20-particle burst loop. The game unrolls it 2x and software-pipelines it,
  with the counter in ECX starting at 2 and t/vx spilled.

## esc476: 64-bit loop counters unroll, member views for big set-up functions (2026-11-06)

Offline front-end (0 MATCH change).

- **CB3PromptsComponent::Slot0 0xD5180 (1090 -> 67).** The game is 0x934 bytes, our draft 0x6ad. The two
  slide loops (11 hint slots, 5 label slots) count with a 64-bit index: `add eax,8; adc edi,0; jne; cmp
  eax,4; jb` (0xD5778) and `add eax,1; adc edi,0; jne; cmp eax,0xb; jb` (0xD5806), unsigned compares on
  the high dword (`test edi,edi; ja; jb`, 0xD5791). With `for (unsigned __int64 i = 0; i < 11; i++)` VC 7.1
  produces the same shape: the 11-loop unrolled x8 with a remainder loop, the 5-loop fully unrolled, and
  the size equal (0x934): 1090 -> 110. Index the arrays with `(int)i`. The per-sprite move is a CVec2 copy
  (`CVec2 p = spr->pos; p.y = ..; spr->pos = p;`, the game's `mov ebx,[ecx+4]; mov edx,[ecx]; mov
  [ecx],edx` then the y copy-out through a slot), as esc474's HelpDropY. `cmp bl,1; jne` on the `lit`
  flag (0xD52A2) = `if (lit == true)` (ours `test bl,bl` plus an extra test): 110 -> 67 with `t = 1.0f`
  before the `timer = 0.4f` store. Still open: the game places the +0xAC slide-out arm right after the
  test (`je` to slide-in, 0xD53AE); `if (AC) { case 3: case 4: .. } else {..}` and a `goto` into the
  case 3/4 arm both build exactly like the fall-through form. Scan the tree for `adc r,0` loop steps:
  other drafts with `int` counters will be missing the same unroll.
- **C_vt_003ABED4_Layout 0x837F0 (955 -> 880).** The game addresses every field of the screen as
  `[esi+off]` and takes `lea` only where an address is stored (`t.cols`, `&cols[3]`, cell objects). A
  member view struct (`SSongView`: labels, text buffers, rows, style, bars, columns, cells at their
  offsets; `SSongView *v = (SSongView *)this`) removes the draft's `cols`/`cells` base registers. The game's
  CVec2 temporaries use slots 0x8..0x3c once per group and reuse them in the next group (one slot pair
  per CVec2, never shared inside a group): the three groups are one `__forceinline` helper called three
  times (a `for` over the groups stays a loop: 1261). g_feFade.colour is loaded into XMM5 once per group
  and stored three times across the member stores; passing `CVec4(g_feFade.colour.v)` (an `__m128`
  temporary) gives that, a `const CVec4 &` to the global re-reads it, a `CVec4 c = col;` copy goes through
  four dwords. 0x557990 (g_feWhite) is read with movaps into a stack local (`CVec4 sel(g_feWhite.v)`); the
  draft's `char g_feCameraTarget[]` cast copied it as four dwords. The bar tints (0x5577E0/0x5577F0) ARE
  four dword copies in the game: a non-SSE `SSongTint {float r,g,b,a;}` field. Block-top named CVec2
  locals in the helper give the game's frame (0x58) and instruction count (454) but construct every slot
  up front (score 987); CVec2 temporaries keep the score lower (880) with a 0x28 frame. Open: how to get
  per-group distinct slots with the stores at the use.
- **CB3HelpBarComponent::Slot0 0xCA8F0 (642 -> 415).** esc473's rule confirmed: written over member arrays
  (`SHelpBarView`: sprites[4] +0x14, baseSize[2] +0x28, basePos[2] +0x38, pulseStart[2] +0x54, pulsing[2]
  +0x6F), the phase-5 loop walks the game's esi = &pulsing[i], edx = &sprites[1+i] (pulseStart read as
  `[edx+0x3c]`) and eax = &baseSize[i] with the countdown in a stack slot (600). `comiss t,0.8; jbe` =
  `if (t > 0.8f) {expire} else {pulse}` with `sprites[1+i]` re-read per store (559). The 0x6C slide block
  copies each arrow's pos through a CVec2 (both lanes copied out, 0xCAA7E) with the clamp arm first
  (`comiss x,[+0x64]; jb` = `if (x >= m64) {clamp} else {move}`) (433), and the mode byte is read at its
  test with the box's drop through HelpDropY (415).

## esc477: two copies of one Lerp result, both R11 holders, store order in an unrolled loop (2026-11-06)

- **DrawGradientQuads 0x5CA10 (2155 -> 898), rewritten from the disassembly.** The draft was a loop over the
  two cut points; the game is a tree of six cases on (t0, t1) against 0.48/0.51 with n = 4/6/8 points and one
  shared end-pair tail (0x5DC55: `pts[n-2..n-1] = c[2..3]`, `[esp+eax*8+0x410]`). Same control flow and frame
  (0x454) now. Findings:
  - A colour pair the game writes as **four dword moves into cols[k] and a movaps into cols[k+1], both from
    the asm Lerp's result slot** (0x5CD4A..0x5CD93) = `cols[k] = Lerp(..); cols[k+1] = cols[k];`. A named
    `CVec4 a = Lerp(..); cols[k] = a; cols[k+1] = a;` gives two movaps (1072 -> 901 for this alone, with the
    dot-product order `axis.y * c.y + c.x * axis.x` read off `movaps xmm0,xmm3; mulss xmm0,[ecx]`).
  - The asm Lerp's two pointer spills come out in declaration order of the pointer locals: the game spills a to
    [esp+0x10] and b to [esp+0x14] here; vec4.h's Lerp (pb declared first) gives the reverse. A file-local
    `LerpAB` with pa first (901 -> 898). The palette fade (constant b = g_colourWhite as `mov edi,imm`, a spilled)
    is C_vt_003AB500's LerpSpillA form.
  - GAME BUG reproduced: for 0.48 <= t0 < 0.51 <= t1 the game sets n = 6 but never writes cols[4]/cols[5]
    (0x5D7B2..0x5DB2B; no store to [esp+0x3a0]/[esp+0x3b0] on that path), so the end pair draws with stale
    stack colours. The draft computed them (a silent behaviour difference); the rewrite keeps the game's form
    with a comment.
  - Convention (game dir=EAX span=ECX uvs=EDX; ours dir on the stack): R11 from **two** holders. Removing only
    the driver's CVec4 in CallGradient changed nothing; removing only PromptDrawA's call changed nothing;
    removing both (scratch build/agent_esc477/g010_exp.cpp + drv_exp.cpp) gave SAME and 885. PromptDrawA passes
    `&dir`/`&span` (CVec2 locals) to it: the esc19 open question (callers passing forced-alignment vectors by
    address keep three registers in the game). Left as is: worth only 13 points here.
  - Not solved: the stack layout. The game puts cols/tex/pts (one contiguous block, cols lowest) at the TOP
    of the frame (0x360/0x3E0/0x420) and the hot scalars low; ours puts the arrays at 0x80..0x180. Neither
    function scope nor loop-block scope moves them (function scope: 935).
- **DrawScreenBlur 0x461C0: p in EAX copied to EDI.** The game body writes EDI nowhere but the copy
  (`push edi; mov edi,eax` at 0x461EA; p read at +0x10..+0x20 only), the caller 0x1AE340 is an `and esp,-8`
  frame that keeps p in EDI for the next call (DrawScreenBlur2, EDI direct). Calling both from a driver helper
  with an escaping `__declspec(align(8))` local (R7d's aligned-caller recipe) did not change ours (EDI direct,
  no push edi). Open: none of R3's EDI-write causes is visible in the game body.
- **CB3HUDBoostBar::Animate 0x4C390 (1107 -> 1050).** esc475's "the game unrolls the burst loop 2x, ours
  doesn't" was stale: ours has `mov ecx,2` too. The difference was the store order inside an iteration: the
  game stores `time` first, then pos[0..3] (0x4C536..0x4C54A), and spills t before vx ([esp+0x10]/[esp+0x14]):
  write the particle fields in that order and declare t first. Read the loop's stores before blaming the unroll.

## esc478: switch arm order beats everything, the second dword copy picks a loop pointer base (2026-11-06)

Five offline front-end functions, 0 MATCH, every one reduced. Scan first: `build/agent_esc478/adcscan.py` (game code
of every non-MATCH function, `adc|sbb r,0`; `--any` for every adc/sbb) found no `unsigned __int64` counter left
besides 0xD5180 (esc476) and 0xD5AD0 (already u64). The other 38 hits are `sbb r,r` bool idioms, 64-bit timer
arithmetic (0x1B58E0, 0x1C99D0) and the `add edx,0x7fffffff; sbb eax,0` float->int64 rounding idiom
(0x15E550, 0x1A0B70), none a loop counter.

- **Read the jump table before anything else in a switch function.** Two of the five lost most of their score to
  the arm layout alone (RULES "Switch case bodies are laid out in source order"):
  - C_vt_003AC120::OnMessage 0x6BC40 (651 -> 119): the outer table 0x6C0E4 puts the arms at 0, 3, 5, then the
    shared `g_eventRequest.Start()` block (0x6BFBF), then 2. Ours had case 2 second and Start() after the switch
    (`break`). Writing case 3 and case 5 with their own `Start(); return;` puts the merged call right after
    case 5, its last user (esc420). The two language switches (tables 0x6C0FC, 0x6C124) are laid out
    10, 11, 5, 3, 4, 6, 2, default: the cases written in that order. `if (b == 0 || b == 2)` with game
    `sub eax,0; je; sub eax,2; jne` = `switch (b) { case 0: case 2: .. }` (esc413; 119 -> 113).
  - CB3ScrollVSelectComponent::Slot0 0xE33B0 (784 -> 372): the table 0xE3968 orders the arms 2, 5, 3/4. The
    draft had `case 5: break;` and the phase-5 body after the switch, which VC lays out last. Moved into the
    switch as its own arm. The arrow ternaries `pos == 0 ? hl : fade` were `pos != 0 ? fade : hl` in the game
    (the fade value is loaded first, 0xE34D8): 372 -> 364.
- **An unrolled copy loop's walked pointer is based at the SECOND dword field copied.** BoardRowText 0x8B440 copies
  a 0x50-byte record template per row in a loop VC unrolls x4. The pointer it walks sits at rec+0x18 in the game
  (`[eax-8]` = m10). Measured in our build: copy order (v00, m10, m14, ..) -> base rec+0x14; (v00, m14, m10) ->
  +0x10; (v00, m18, m10) -> +0x10; (v00, m10, m18, m14) -> +0x18 = the game. The movaps copy of v00 does not count;
  moving all dword copies before v00 changes the schedule (607). Every store displacement in the loop (29
  fieldcheck FIELD rows, delta 4) and the two `add reg, abs` bases follow from it: 586 -> 479. A fieldcheck run
  where every FIELD row of one loop has the same delta = a pointer-base problem, not wrong fields (esc474).
- **Many `g_arr[n + k]` accesses = one walked pointer per distinct k.** FeHelpLayoutLine 0xC9B00 walks ten
  pointers (g_2dCorners+n-1..+3, g_2dUVs+n-1..+3, six of them in EBP slots, `add dword ptr [ebp-x], 0x28` per
  glyph). The draft's `CVec2 *p = c + n` locals gave one base. Indexing the global arrays directly plus CVec2
  operator products (`*pos + g->offset * size`) gave 715 -> 604. Left: the game copies font->texSize to a stack
  slot through two integer registers and multiplies from the slot (a by-value operand); a named local copy is
  propagated away (611 -> 604 only).
- Not reduced: FeTitleBackDraw 0xC7FF0 (447). `CVec2 ext(s.x * g, s.y * 46)` instead of `s * CVec2(g, 46)`
  scored 578. The game reads g_fe_570750 as a memory operand of `mulss`, but the constructor form must stay.

## esc479: which param gets the one EAX slot of an aligned draft (2026-11-06)

Hidden `B3_MVP || B3_FINAL_DRAFTS` bodies that cost a neighbour MATCH (esc469/esc471 list). Result: SlamImpl
0x1989A0 built everywhere (398 -> 274), its neighbours RegisterNetworkSlam 0x197680 and Func_197BE0 0x197BE0
stay MATCH; 0x187E40 improved 1144 -> 1006 in the drafts build but still costs HitSound 0x186BB0.

- In an aligned (`and esp`) draft with one register param, that param is the one the allocator homes in a
  callee-saved register (arrives in EAX, `mov ebx|edi, eax`); the others are read from [ebp+N]. So "the wrong
  param in EAX" (esc471 rule 2) is a priority question: the game's register param is the one with MORE uses in
  the source. SlamImpl: the game reads `mine->racer` (+0x13F4) afresh at every use (loads off EBX at 0x198A42,
  0x198ABF, 0x198B28, 0x198C93, 0x198D61) and keeps only the attacker's racer (EDI) and the victim's progress
  (ESI) in locals. The draft cached `rM`, so `other` had more uses and took EAX; re-reading through
  `SlotRacer(mine)` per use gave mine=EAX->EBX, other=[ebp+8], conv SAME with the right parameter, and both
  callers MATCH. Check: list which register the game's EAX param is copied to, then count source uses.
- Same function, two behaviour bugs read off the disassembly: Func_197F90 is called with b=EAX=mine,
  a=ECX=other (0x198B1E..0x198B23; the draft passed (other, mine)), and SlamImpl returns bool (`mov al, 1`
  at 0x198E4E, like its sibling TradingPaintImpl; header changed, no caller reads it).
- A two-register member stand-in with the game's pos=EAX, car=EDX (ECX unused): feed BOTH params to a shift
  (`g_x = (int)&pos << g_sh; g_x = (int)car << g_sh;`). A shift by itself first (`g <<= g_sh`) took EAX for
  its own load and left pos on the stack; a plain `g_sink = (int)car` store kept car on the stack (R2);
  `&pos + car` gave pos=ECX car=EAX (score.drv.cpp CSfxPlayer::Func_140480/140610, now SAME).
- 0x187E40 (open): the draft's EAX param is the speed TABLE (copied to EDI, read tbl[0..3]), `this` goes to
  [ebp+8] -> EBX (game: this EAX -> EDI, fx [ebp+8] -> EBX, table read once into EAX at 0x187F11). With fx
  replaced by a global `this` still stays on the stack; with the body cut after the rate, this=ECX
  (VelocityAt's this, R3 first use). So something in the face/transform half pushes `this` out; not found.
  The scalar dot products were CVec4::Length/Dot (mulps + shufps 0x39 at 0x187EBC, 0x188009.., 0x1882F1):
  1144 -> 1006.

## esc480: harness context first (aligned entry, unresolved callees), FindState tails, int-returning level reads (2026-11-06)

Offline front-end NONMATCHING functions; scratch in build/agent_esc480/, report build/reports/esc480.txt.

1. **0xC5B20 CB3GlobeComponent::Func_C5B20 (1150 -> 591).** The note blamed `this`=EBX on the stack for years
   (ret 8, every register shifted). alignconv.py listed it as `cand=no ... entry=yes direct=no self=yes`; one
   driver build with the noinline caller moved from the FE_ALIGNED_FRAME HarnessEntry into its own plain export
   (`HarnessEntry2`) gave conv SAME (regs[ebx] stack[+4] ret 4) at once (1150 -> 1134). So esc423's "nearly
   exhausted" lever still applies when the target ITSELF is aligned (self=yes) and the aligned ancestor is two
   levels up; alignconv's cand=no did not flag it. Body fixes after that:
   - counts as `if (i == region) { m7c++; if (lvl == 3) { m70++; m88++; } } else if (lvl == 3) m88++;` (the game
     tests the profile level in both arms, 0xC5CD0 / 0xC5CF0) instead of a `bool match` reused twice (sete);
   - `j == -1 || tbl[j] == 3` compiled as `movsx eax,byte [..]; cmp eax,3` (0xC5CDD) = an int-returning inline
     `idx == -1 ? 3 : tbl[idx]`; the plain expression gives `cmp byte ptr [..],3` (1107 -> 1082);
   - a per-arm `if (name[6] == 'U') in = true;` threads the bool; `in = name[6] == 'U'` leaves `sete; test`
     (599 -> 591);
   - parent read once at the top (the game keeps it in [esp+0xc] from 0xC5B3D), m_layer re-read for each Alloc,
     the uv switch before the Alloc of block 1 (902);
   - the anchors/sizes are the CVec2 statics the game reads (0xC5F81 `kIcon1Sz.x * 0.5`, `push 0x407148` =
     &kLabel1Pos): `spr->pos = anchor - size * 0.5f; spr->size = size;` instead of scalar statics and
     `half * sz` temporaries (902 -> 599).
   Left: frame 0x58 vs 0x48 (all name buffers 8 higher), the vehicle-region case blocks in line (the game puts
   case 1/0 and the match block out of line after the uv switch), slots in the sprite blocks.
2. **0x66C40 C_vt_003AC13C::OnMessage (1232 -> 53).** The driver linked with /FORCE:UNRESOLVED and no
   stand-ins: FindState (EBX), FindEvent (ESI), SelectedId (EAX), SetName (EAX/ECX), Func_74940 (all stack,
   ret 0x10), SetState (EDI), CgsIDToString/FromString were opaque cdecl calls. New
   harness/frontend/flow/crasheventtitle.callees.cpp (real FindState/FindEvent/SetState/CgsID bodies, leaves for the
   rest) plus the source restructure:
   - arms in jump-table order (esc478; table 0x67254: case 2, 0, 3, 0x49; NOTIFY body first, ENTER last), the
     online flag re-read at each use, `int i, k, j;` without initialisers (the game reads i's slot for k/j when
     the list is empty, 0x66D56), the group pointer computed inside the k loop (no hoisted `sec`), and
     g_eventRequest+0x118 re-read in the track loop (the store-forwarded first read, then `mov ebp,[0x463c08]`);
     EventKindOf a `switch` on the CgsID (the binary compare tree at 0x66E38) as a forceinline;
     `char buf[20]` (frame 0x24): 1232 -> 377;
   - **FindState tails**: the game calls FindState in the id1==0 and id2==0 arms (0x66E22, 0x66F05), has the
     search inline in the online arm (0x67087) and ONE shared OnLeave/OnEnter tail after it (0x670C2), while the
     both-ids arm has its own copy of the tail (0x67026, `mov ecx,ebx` for the first vcall). Source:
     `CState *next;` with `next = g_menuFlow.FindState(K)` in arms 1/2, `next = FindStateInline(..)` online,
     `EnterState(&g_menuFlow, next, 0)` after the if, and the both-ids arm doing a full `ChangeState(..); return;`.
     One ChangeState per arm merged even the FindState calls (377); a single tail for all four lost the
     duplicate (232); the split above: 53.
   Left (53): ENTER homes profile/sel in EDI/EBX vs the game's EBX/EDI (the Func_1E5C0 stand-in takes record in
   EBX; the game's arrives in EAX and is copied to EBX, R3f, because 0x1E3D0 takes record in EBX: a stand-in
   for 0x1E3D0 with record=EBX is the next step), ER_(0x3C)=2 reuses the register of `+8 = 2`, CgsIDToString
   argument registers.
3. Not attempted (budget): 0xD4C80, 0xBE250, 0x73CE0, 0xF1410.

## esc481: the scratch-register slot goes to the param used first in evaluation order (2026-11-06)

**Rule.** When a function can give only some of its params a scratch register (R11: callers with an aligned
frame leave two), the competing params are ranked by their first use in the source's evaluation order, not by
declaration order. Arguments of a stdcall/cdecl call are evaluated right to left, so in `f(&g[stream], pos)` pos
is used before stream; a separate statement `ws = &g[stream];` in front of the call makes stream the first user.

Evidence: PlaceAt 0x162A90 (src/camera/cameratuning.cpp). The game takes p=EAX, pos=ECX (copied to EDI), lens and
stream on the stack. Our draft had `CWorldStream *ws = &g_worldStreams[stream]; int slot = WorldSectionAt(ws, pos);`:
pos went to the stack (CONV_STACK on lens/stream) or stream took ECX (without the pins, conv shape "SAME" but the
wrong param in ECX, the esc471 trap), and Place 0x162A30 lost its MATCH. With `int slot =
WorldSectionAt(&g_worldStreams[stream], pos); CWorldStream *ws = &g_worldStreams[stream];` the convention is
SAME with the right params and Place stays MATCH, with or without the pins (pins kept: 201, without: 208; then the
lens fields as locals loaded after the call, as the game does at 0x162B0B: 188). The body is now built everywhere.
esc471's "pos goes to the stack because it is live across ToMatrix" was a symptom: pos is still live across
the call, and with the call order fixed it arrives in ECX.

Also found:
- C_vt_003A9C28::V04 0x15E550 passed PlaceAt's path and lens swapped (behaviour bug in a function built everywhere):
  the game passes `out` (pose at +0x20) in EAX and pushes out->m_40 (0x15EEC7, 0x15EEDA, 0x15EEE5). Fixed.
- FeViewPassA 0x41480 (still guarded): the game's one-quad and two-quad vertex builds are if/else arms (je at
  0x415DD, shared tail 0x41D2D); _ftol2 comes after the float set-up; w2/h2 stay ints in ESI/EDI and are converted
  again in each arm, so the record gets EBX. Our build CSEs the first (float)w2 into a stack slot even with
  per-use conversions and the if/else (917-920), so rec stays in ESI and FeViewDrawPasses 0x42AD0 loses its MATCH (22).
- 0x18C940 (still guarded): keeping `found` in a stack byte like the game, or removing the driver's three
  FindFreeRoadNode call sites, does not stop IsRacerIdFree's id moving from EBX to the stack.
- PickEventCar 0x5EC40 (still guarded): SetupMultiRace 0x5F4A0 differs only in the order of the two data->track
  loads (+0x272). Moving PickEventCar to the end of the file does not help; lo/hi locals cost 65.

## esc483: compare call lists first; callees expanded several levels deep; arm order (2026-11-06)

Four offline front-end NONMATCHINGs, 0 MATCH, all four cut (report build/reports/esc483.txt).

- **Compare call lists before anything else.** C_vt_003ABEBC::Start 0x73CE0 had ours at 148 instructions
  against the game's 466, plus a conv DIFF on the target itself (flag on the stack, ret 0x10, where the game
  takes it in AL with ret 0xC). The game's call list (`xbedis 0x73CE0 470 | grep call`) has no
  Setup 0xE2D80, no Alloc 0x1C1580 and no SetupBar 0xFB810. It has only Func_E3140 per row, then Open,
  Func_D4700 and Refresh. So Setup is expanded in full in Start, and so are its own Alloc x4,
  CFeSprite::SetImage x2, MoveBar(0) and SetupBar (`mov [eax+0x3c], 0xFB900`). The out-of-line Setup
  calls Alloc and SetupBar itself, so the inlining depth depends on the caller. Fix: a TU-local
  `__forceinline StartScrollSetup` (a copy of scrollvselect.cpp's Setup, SetupSetImage and SlideBar, plus
  a SetupBar copy and the PickAlloc/PickTakeBlock free-list take). The driver's Setup stand-in became a
  Func_E3140 stand-in (this=EAX, row on the stack). Result: 1476 -> 672, and Start's conv became SAME
  with no driver change (the extra plain exports with the game's constant flags changed nothing on their
  own). The convention followed the body's shape. Then 603: one SetText per title arm with g_textBank in
  a local (the game hoists the bank load and tail-merges the three `push; jmp` arms into one call),
  IsLocked() for the locked byte, `index` as the one counter from the start (the game keeps it in
  [esp+0x14] from the flag arm on), and the id compared as two dwords (`(int)(id >> 32)` builds an
  __allshr call).
- **Read the inlined copy's globals from the caller.** Start's copy of Setup reads 0x56A8CC for the
  width (0x73EC2) where the out-of-line Setup reads 0x571890 (0xE2D86). Don't assume a copy is
  identical.
- **Out of line in one arm, expanded in the others.** Func_BE250 0xBE250 calls CgsIDToTrimmedString 0x1AED30
  only in the single-car arm (0xBE9xx). The three list loops expand it (CgsIDToString 0x1AECC0 + the trim
  loop, 0xBE54D..0xBE57C). In the same function, CIdList::IsEnabled 0x1575A0 is expanded in both mode-9
  loops and called in the class loop. Write a `...Inline` copy for the expanding arms. First the harness
  context: both CgsID functions were /FORCE:UNRESOLVED in this TU. The new
  harness/frontend/widgets/carousel.cgsid.cpp includes cgsid.cpp (1353 -> 1321, no MATCH
  lost). The remaining conv DIFF on 0x1AECC0 (regs edx ebx edi) is esc424's false positive.
- **Arm order.** `if (c) A; else B;` emits A first. 0xBE250 has `if (kind == 4) { cars } else { fixed icons }`,
  with the fixed-icon loop placed after the car list's `ret 4` (0xBEA10). An early `if (kind != 4) {..;
  return;}` put it first: 772 -> 594. 0xF1410 has `if (m_D2) slide-out` first (0xF14A1 `je` to the
  slide-in): 1397 -> 1184. Its `comiss 0.5, t; jbe` = `if (t < 0.5f)` first: 1184 -> 1155. Its jump
  table 0xF1D9C (2 -> 0xF1812, 5 -> 0xF198C, 3/4 -> 0xF1B99) set the case order 2, 5, 3/4, with case 3/4
  getting its own MoveBar + return (esc478): 1598 -> 1397.
- Small ones from 0xBE250: a 10-trip byte copy whose stores each re-read the global (`f6 = g[i]; f7 = g[i];`)
  is fully unrolled by VC. With a local (`f = prof[i]; f6 = f; f7 = f;`) even the 20-trip loop unrolled
  x5 (worse: keep the chained `f6 = f7 = prof[i]` there). The zero loop over both halves is four stores
  `a[i].f6 = 0; a[i].f7 = 0; a[i+20].f6 = 0; a[i+20].f7 = 0;` (`xor bl,bl` per iteration, one base
  pointer).

## esc482: one callees file for every unresolved register callee; case labels inside an arm; aliased globals (2026-11-06)

src/game/gameobj.cpp, report build/reports/esc482.txt. Lead: `tools/unresaudit.py --live` listed ~25 live
unresolved CODE callees with register conventions used by CB3Game::LoadStep 0x15F10 and CB3Game::Update 0x165F0.

1. **Stand-ins (new harness/game/gameobj.callees.cpp).** One stand-in per callee, shaped by RULES "Stand-in recipes":
   EAX = the param used first, before any call (CGameOptions::Apply, CAITuning::Init, CSoundMgr::Start/Reset views,
   EntityMgr_Release, CNetSession::Func_FC5D0 + CONV_STACK); ESI = used twice after an opaque call
   (CFeObject::Func_63590, CMenuFlow::EnterFromGame, CB3EATraxDisplay::Render, CFrameTimer::Update + CONV_STACK);
   EDI = a local with more uses takes ESI (CCarSlots::Func_62BD0, CSoundMgr::Init, CInput::OutputRumble/Poll,
   CLoadQueue::Update); EBX = recipe 5 (CSoundMgr::ApplyOptions options=EBX, CValueDB::Load this=EBX with dev as a
   shift count = ECX and path used first = EAX); CSpriteView::Render this=ECX by shift count, first=EAX;
   CGraphicsManager::RenderWater this=ESI, pass=EDI (giving `this` more uses than pass; a local made this EDI);
   real leaf bodies for CLock::TryAcquire (ECX/EDX), CSaveDevice::Reset (ESI), CPad::AnyButton (EAX),
   ApplyPauseRequests (EAX), LoadTextBank (EAX/ECX, the opaque stand-in had them swapped); CONV_STACK for the RW cdecl
   stubs (else LTCG gave them registers) and CLoadQueue::Load (all stack, ret 0x14). One build: 0x15F10 420 -> 293,
   0x165F0 481 -> 337, all 49 MATCHes held; `--show` conv lines then named the two left (CLoadQueue::Update EDI, the
   RW stubs): 291 / 319. esc333 had tried all of them opaque (GM_BODY, every one EAX) and got worse; the conventions
   are the lever, not "defined vs undefined".
2. **0x165F0 -> MATCH.** In order of gain: game layout order of the arms (1, 6, 10, 11, 8, 7/9, 12, 4) with
   **`case 5:` written inside the mode-4 else arm** where the jump table points (0x16A72; the draft's `goto frame`
   from a separate arm); members (loading, saverOn, stepNormal, frameSteps, fe2E1E0) instead of RaceField; the step
   loop as `for (i = 0; i < frameSteps; i++) { if (fe2E1E0 != -1) { lastFrames = i; break; } ... if (state != 5)
   break; }` (the game's `jl top` / exit store at 0x16C06); thiscall vcalls `mode->V28()` / `ResetForRace()` (the
   draft's __fastcall cast set EDX=0); the timer arms as `if (saverOn) Update(2,8) else Update(1,4)` (319 -> 88);
   the unresolved DATA defined in gameobj.data.nogl.cpp, idLo/idHi members as `idLo = ...; idHi += idLo;`
   (88 -> 54); g_fe_5A3749 escaped (loaded after the fe stores, 0x16789): 22; CPlayerFlow::m_c46 for +0x295C6 /
   +0x2A216 and the CFrameTimer reset through its members (m_accum, m_lastCount.QuadPart as 64-bit stores): 2,
   "instructions agree but addresses map inconsistently: orig 0x60ea00 -> two". g_raceClock is the clock at the
   start of g_world (both 0x60EA00); the driver defined both. `/ALTERNATENAME:?g_raceClock@@3VCRaceClock@@A=
   ?g_worldStorage@@3PADA` instead of `CRaceClock g_raceClock;`: MATCH, the other 49 unchanged.
   Check2d0 0x172D0 writes EAX (`xor eax,eax` / `mov eax,1`) but 0x16AA3 tests AL: `!(char)g_game.Check2d0()`;
   a bool return made the caller right and lost 0x172D0's MATCH (xor al,al).
3. **0x15F10 (420 -> 139).** CRaceClock::Init (0x1B5A80) and CInput::StopRumble (0x18250) are expanded in LoadStep
   (field stores through `lea ecx,[ebp+0x7040]`; `lea edi,[ebp+0x706c]` + `mov word [edi+0xb7d],0x101`) but called
   elsewhere: TU-local `__forceinline` copies (186; /Ob1 did not inline the out-of-line definitions); g_textBank and
   g_audioTime escaped (the game re-reads both after RaceField stores); g_pal50Hz as an if/else with the
   g_frameCountNext store in both arms; the device read into a local above the flag stores (0x164F7; 157 -> 139).
   Members helped the tail (201 -> 195) but cost the switch (175 -> 195): its RaceField char* stores keep the
   game's order, so the switch keeps RaceField. Left: the game keeps the constant 7 in EDI from the dispatch (state 7
   store, `cmp [ecx+4],edi; jl; mov eax,ecx; dec [eax+4]` at 0x1618C), so `queue` lives in ESI; frame `sub esp,8`
   with the first slot unused; the m_running test after the inlined Init that the game does not fold (0x163F4,
   `mov al,bl; cmp al,bl`: a separate forceinline did not keep it).
4. Behaviour fixes: 0x16B21 / 0x16B40 `AnyButton` on the CPad POINTERS in +0x28930/+0x28954 (draft: the fields'
   addresses); 0x16BA1 UpdateCurrent only when `feLocalPlayer == -1 && g_app.paused` (draft: `!= -1 ||`);
   0x16CA4 g_feView4D6B30 is a byte.

## esc484: call-set scan, both directions (2026-11-06)

Report build/reports/esc484.txt; scan script build/agent_esc484/callset.py (output build/agent_esc484/callset.tsv).

**The scan.** For every NONMATCHING function with a harness DLL (progress.json + callsiteaudit.Dll), the direct
E8/E9 targets inside our function (bounded by the next DLL symbol: `disasm_func` alone runs into the next function
when there is no int3 padding) are resolved to game VAs: decorated name -> `// FUNCTION` annotation, else the
undecorated `Class::Name` -> annotation names / symbols.csv; every name of an ICF-folded address is tried. The game
side is a linear disassembly from the VA up to an int3 past every forward branch, never past `size` (scores.tsv)
into a known function start. Column `extra` (C) = ours calls a game function the game's copy never calls (expanded
in the game: esc483's lever); `ours_expands` (R) = the game calls a function whose symbol exists in our DLL but our
copy does not call it (ours expanded it). The first version used calls.csv and the scores.tsv size alone and
gave ~90 hits, mostly false: Ghidra splits functions (0x1A3AE0's FlushLink call at 0x1A3D9D), sizes are short
(0x2F650: 911 bytes, but calls at 0x2FB6B/0x2FCA4), symbols.csv has false starts inside functions (0x182AB0) and
both `func` and `function` kinds. After the fixes: 10 C rows and 55 R rows, most of which need checking by hand.

**Findings.**
- CastSegmentFloatMesh 0x1B1780: 459 -> MATCH. The game has no call to TriangleNormal 0x1B0FE0 or Normalise
  0x11640: the cross product and Normalise are expanded in both arms (0x1B19B2..0x1B1A22, 0x1B1C6A..). A TU-local
  `__forceinline TriangleNormalInline` (TriangleNormal's body, outside its `inline_depth(0)` region so
  `n.Normalise()` expands) gave score 2 at once. esc379's "frame 0x194 vs 0x184 / slot layout" note was the missing
  inline code, not the slots. The last 2 rows: stride at [esp+0x20] and verts at [esp+0x1c] were swapped; declaring
  `p, verts, stride` in that order (instead of `stride, p, verts`) matched. TriangleNormal 0x1B0FE0 stays out of
  line and MATCH (game callers 0x1B1086, 0x1B1728, 0x1B269B call it).
- CMusicPlayerImpl::Func_154A70: 205 -> 192. All three game calls of HandleActive 0x154350 come from this function
  (0x154DF9, 0x154F73, 0x154FE1); the draft's case 7 had `m_handle && m_handle->IsActive()` written out. esc424's
  note had already seen the conv pairing (IsActive vs 0x154350) without acting on it. When a conv line pairs a
  callee with a different game function, check whether the source wrote that function out inline.
- Lever A (esc480) on ShowBarEntry 0x57FA0 (alignconv cand=yes entry=yes self=yes): moving the driver call from
  the ALIGN_PROVIDER HarnessEntry to a plain HarnessEntry2 changed nothing (274, conv ours EAX/ESI vs the game's
  EAX/EBX). Reverted. The lever does not apply when the src caller (StepBarWidget 0x57040) is the real caller.
- False R rows to expect: symbols.csv name collisions (0x13C10 is named `ToMatrix` but is CVec4::Length;
  0x11B10 GetQuat is our GetQuatPlain), and function-pointer targets (Draw2DSprite 0x1C1930 has no direct callers).

## esc485: per-arm int->float conversions (float CSE before int CSE); callees lever in two more TUs (2026-11-06)

Report build/reports/esc485.txt; scratch build/agent_esc485/ (t.py: TU build + per-function score deltas).

1. **The game converts an int again in each arm; ours CSEs the conversion.** FeViewPassA 0x41480 computes
   `(float)h2 / (float)w2` at the top (cvtsi2ss from EDI/ESI at 0x414CC/0x414D0), keeps the ints in ESI/EDI across
   _ftol2 (0x415CA) and converts them again in the one-quad arm (0x416F7 edi, 0x41800 esi) and the two-quad arm
   (0x419AF edi, 0x41AAA esi). Rec arrives in EBX. With named int locals `int w2 = gm->w / 2` used everywhere, our
   build CSEs the first (float)w2/(float)h2 into stack slots ([esp+0xc], [esp+0x24]), the ints die, and the record
   takes ESI/EDI (esc481: 917-940; rec in ESI; FeViewDrawPasses 0x42AD0 lost its MATCH). Steps (scores with the body
   built, plain flags):
   - body rewritten unrolled from the disassembly as if/else arms (draft had a loop form and the two-quad build on
     both paths): 828, rec EDI;
   - int-taking forceinline position helpers called with w2/h2: no change (832): inlining alone does not hide the
     value from CSE;
   - the helpers called with the int EXPRESSION again (`BlurOneQuadPos(one, BlurGmInt(0x4F8) / 2, ...)`): 815, the
     ints now stay in callee-saved registers and the one-quad arm converts again; the two-quad helper still read
     the top's spill because it had `float hw = (float)w, hh = (float)h` locals;
   - a conversion at each use in the two-quad helper too (`(float)w`, `(float)h * 0.5f` per vertex): 785, rec EBX,
     conv SAME; the top as `(float)(BlurGmInt(0x4FC) / 2) / (float)(BlurGmInt(0x4F8) / 2)` (h first, like the game's
     load order).
   Reading: VC's float CSE runs on expression trees before the int loads/divides are merged, so int expressions
   written separately give separate conversions; the later int CSE (the loads stay valid across _ftol2 and the
   stack-only vertex stores) merges them into one register. A named int local is one value from the start, and
   then its conversion is CSE'd and spilled across the call.
   FeViewDrawPasses then differed only by its `push ecx` alignment pad and the push ebx placement (score 17):
   the old stand-in had ALIGN_NEED(). `CONV_ALIGN_NEED()` in FeViewPassA restored the MATCH (R7b: the callee is
   NEED), and the guard and the driver stand-in were removed. Left at 785: the tap set-up's SSE schedule and
   the slot assignment of the top locals (game [esp+0x10] ymid .. [esp+0x3c] the second tapX*9 copy).
2. **Callee stand-ins (esc482's lever) in two more TUs: small gains.** C_vt_003AB368: CSfxPlayer::PlayBoostGain
   0x140DF0 / PlayBoostLoss 0x140EF0 (this=EAX) in a new callees file. The first version read `this` again after the
   opaque call and LTCG gave it ESI (conv DIFF, Animate 1050 -> 1146, Update 0x4D800 lost its MATCH); with `this`
   read only before the call: SAME, Animate 1050 -> 1039. playercarrumble: Func_125CF0 (real leaf, ESI),
   Func_104A90 (PIN_METHOD thiscall), BoxContactTriangles (10 stack args pinned, pointers escape), g_trackAudio
   defined and escaped: 0x123000 850 -> 839, every other function unchanged (its callers already called these
   with the standard shapes the opaque cdecl calls happen to share). The lever pays when the game callee takes
   register args the opaque call cannot give (esc482's 25 callees); with standard-convention callees expect ~1%.
3. **`movzx eax, byte; dec eax; je A; dec eax; jne end` = a switch.** Animate 0x4C390 at 0x4CC43: the boost-cue
   arms were `if (flags[2] == 1) .. else if (flags[2] == 2 && ..)`; `switch (flags[2]) { case 2: ..; case 1: .. }`
   with case 2 first (the game's fall-through body; case 1 is the forward `je` target): 1039 -> 987.

## esc486: call-set hit list, gameplay rows; the inline budget (2026-11-06)

Report build/reports/esc486.txt. Worked down esc484's hit list (gameplay first) with the scan fixed.

**Scan fixes (build/agent_esc484/callset.py).** (1) Our side came from callsiteaudit's `func_ins`, which reads at
most FUNC_MAX = 0x1000 bytes: in CVehicleAudioSet::Init 0x137F50 (~0x2A00 bytes) every call past 4 KB was missing,
so RegisterFloat showed up as an R row. Now re-read with a 0x10000 window when the cut is hit. (2) The game extent
stopped only at an instruction that starts exactly on a known function start. Linear disassembly through the jump
table at 0x169BB0 decoded `lcall` at 0x169BCD over the start of PickTarget 0x169BD0 and ran on into it, so
CAIBehaviour::Update got PickTarget's LapDistance calls as an R row. An instruction that spans the next known start
now ends the extent too. 65 rows -> 41. Also false: 0x112E70 / 0x1135E0 GenerateContacts (ours calls it through the
`/alternatename` alias GenerateContactsFor; the scan doesn't read alias pragmas). Not visible to the scan: a header
inline wrapper that our build calls out of line (hud/scorelist's CHudView::AllocSprite has no game VA; 0x58F80 now calls
CFeTexDict::Alloc directly, as the game does, 1282 -> 1280).

**The inline budget (Func_1084E0 0x1084E0, 1746 -> 557).** The game's box-vs-box SAT test has 15 call sites of
Func_107FD0 (one per axis, unrolled), its head expands CVec4 operator* (the `movss [esp+0x18]; lea edx; movss; shufps`
splat) and the first five `axes[k] = ...` copies, but from the sixth axis on it calls CVec4::operator= 0x116A0,
Vec4Cross 0x328F0, and in the tail Dot 0x13C60, `*=` 0x115C0, unary `-` 0x11570, NormaliseLength 0x2C0D0 and
IsNearZero 0x3B060. That is not an `inline_depth(0)` region (`#pragma inline_depth(0)` over the body gave 1572: the
CSatBox default constructor and the CVec4(__m128) constructor became calls the game doesn't have, and the
target lost its third register parameter, so 0x108EF0 stopped matching). It is VC's per-function inline budget.
Once our draft was written the way the game's code reads, it ran out at the same call (axes[5] = boxC.axis[1]):
- the loop written out as 15 statements (`SAT_TEST(k)` / `SAT_CROSS(k, i, j)` macros): 1746 -> 990 under the trial
  pragma; the head in operator form (`Vec4Add(bb[1], bb[0]) * 0.5f`, `a->row[0] * mid.x`), no pragma: 834;
- `CVec4 n; n = axes[bi];` (assignment = operator= call, not a copy constructor), `Func_108080(.., &(const CVec4 &)-n)`
  (the operator- temporary passed straight on), `q`/`m` assigned, `p += axis * t`, and the result stores plus
  `return true` repeated in each arm (the game has three epilogues, 0x108C69, 0x108CFF, 0x108EEF): 618;
- box C's axes copied from three .data vectors 0x40A5B0/C0/D0 (1,0,0,0)/(0,1,0,0)/(0,0,1,0) (`movaps xmm,[0x40a5b0]`),
  defined `extern "C"` in harness/vehicle/rigidbody.sataxes.nogl.cpp: 557. Conv SAME, 0x108EF0 still MATCH.
Signature: a NONMATCHING body much shorter than the game's (388 vs 609 instructions), where the game's call list has
many tiny CVec4 members that other game code inlines, called only after some point in the function.

**CRandom::Float in some arms only (FxCarEffects185360 0x185360, 2032 -> 1514).** The game calls Float 0x48760
five times in the player arm (0x18566E..0x185712) and five times in the dust arm (0x185A17..0x185ABF), but the
smoke arm between them (0x185813..0x185954) and the first random value (0x1854DE) expand the generator step
(`sar edx,0x10; shl eax,0x10 ... fild [esi]`). The draft used the inline FxRand everywhere: `rnd->Float()` in
the two calling arms.

**Lead not done: DrawLightTrails 0x367C0 (C row __ftol2).** The first loop's colour is
`Vec4Min(c * s, (255,255,255,255))` (minps through two pinned pointers at 0x36C4A) and then four FloatToInt (core/ftoi.h)
conversions, alpha included (FloatToInt(255.0f), 0x36C84), packed as `D3DCOLOR_ARGB`-style shifts
(0x36CD8..0x36CF6, the alpha's `& 0xff` folds away under `<< 24`). Ours has three `(int)` casts (__ftol2) and a constant
0xFF000000. Same alpha value, so no behaviour change. The second loop also calls __ftol2 four times in ours.

## esc487: hidden drafts that cost a neighbour (SetItem, PickEventCar, Func_D2020); g_gravity4 (2026-11-06)

Report build/reports/esc487.txt; scratch build/agent_esc487/ (t.py: TU build with or without /DB3_FINAL_DRAFTS,
per-function scores). None of the three bodies could be un-guarded; two moved closer.

1. **Opaque callees push an XMM float param to the stack.** SetItem 0xEF600 (C_vt_003AB4C8; game: this, item,
   value on the stack, x in XMM5, ret 0xC). In the drafts build ours had this/item in EAX/EBX and x on the stack.
   x is live across CFeSpriteDef::SetupText 0xF9C00, WStrCopy, IntToWStr and CTexDict::Find, which were
   unresolved in the harness: an opaque cdecl call clobbers every XMM, so x had no register to live in. With the
   real bodies (new harness/frontend/widgets/voptionsselect.callees.cpp, includes render/boxsprite, string/wstring,
   track/texdict) and CONV_STACK_THIS/CONV_STACK_ASM(item/value) in the body: conv this/item/value on the stack,
   ret 0xC, x in XMM6; SetItem 767 -> 552; SetItemOn 0xF0CB0 30 -> 1, SetSeparatorOn 0xF0CF0 38 -> 1 (only
   `movss xmm5` vs `xmm6` at the call). Without the real callees the macros alone gave all-stack, ret 0x10.
   What is left: ours cross-jumps the two SetupText calls into one call (the game keeps both: arm 6 ends
   `call; jmp`, the else arm `call; movss xmm4, [0.5]`, 0xEF6E6), and ours hoists the 0.5 into XMM5 before the
   branch, so x gets XMM6. Arm declaration order changed nothing (the slots already swap per arm, as in the game);
   computing xr after the arms sent x back to the stack (579).
2. **PickEventCar 0x5EC40 (still guarded).** The SetupMultiRace 0x5F4A0 difference (2) is the order of the two
   loads in the preheader of the inlined FindTrackIndexInList loop (0x5F712 lo, 0x5F718 hi; ours hi first). The
   registers are the same, only the order of the two loads differs. Tried from the PickEventCar side: CarIdAt as two dword
   reads (PickEventCar 285 -> 559, no change in 0x5F4A0), `base = car` after the cls arm (285 -> 264, kept),
   loop-local `i` (neutral, kept). From the SetupMultiRace side: a two-dword copy of the search (24 in both
   builds). The game's PickEventCar folds g_carIds[0] to immediates (0x5ECEC `mov esi, 0x95eb4000`) as ours does.
   esc28 bisected the trigger to the CarIdAt select in a loop. With an identical register assignment, this
   looks like a tie-break in the scheduler or in the loop-invariant code motion, set by state the whole program
   shares, not by the source of either function.
3. **Func_D2020 (still guarded, not worked).** The drafts build shows 6 unresolved register-convention callees
   (0x1BE60 EAX, 0x1B5BC0/0x1B5CE0 ESI, 0xED6C0 stack) and the SetupFontText 0x1C0F50 stand-in with the wrong
   shape (ours EAX/ESI + XMM2 + 5 stack, ret 0x14). Same lever as 1 and esc482: a callees file first.
4. **g_gravity4 0x40A8A0** is now defined in src/vehicle/rigidbody.cpp (0x109560/0x109EA0 lie in that TU's
   range, tu_split row 371). `CVec4 g = _mm_setr_ps(0, -20, 0, 0)` compiles to a .CRT$XCU dynamic initialiser
   (checked with `link /dump /headers` on a test obj). The original's 0x40A8A0 is plain .data, outside the XCU
   hull. `static const __m128 kGravity4Init = {0, -20, 0, 0}; CVec4 g_gravity4 = kGravity4Init;` is static .data
   (raw bytes 00 00 00 00 00 00 A0 C1 ..). The driver's own definition was removed. C_vt_003B1108 stays 25/31.
   traffic/carbody.cpp still has a private `kPartGravity[4]` for the same address (merge item).

## esc488: packed-SSE drafts; per-TU out-of-line d3d8ltcg calls; call-set scan starts (2026-11-06)

Report build/reports/esc488.txt; scratch build/agent_esc488/ (t.py: TU build + per-function scores).

1. **DrawLightTrails 0x367C0, 2900 -> 776.** esc486's C row (__ftol2) was the visible tip of a draft written
   in scalar floats where the game uses CVec4 SSE code throughout. In order of gain:
   - the colour: `c = colour / 128` (divps by a splat, 0x36BD1), `c = c * (c.w * 128)` (0x36BFB),
     `Vec4Min(c, (255,255,255,255))` (minps through two pinned pointers, 0x36C4D), then four FloatToInt (alpha
     first: FloatToInt(255.0f) at 0x36C8D, the big pool's FloatToInt(c.w) at 0x3771D) packed ARGB: 2900 -> 2754;
   - the point maths packed: `Vec4Add(Vec4Add(pos, vel * age), g * age * age)` with y = MaxF(y, w)
     (0x36D5B..0x36DB6), `p = TransformPoint((const CMatrix &)hist[k], p)` (the core/matrix.h asm, 0x36F4A),
     `Vec4Cross(p0, Vec4Sub(p1, p0))`, normalised through a CVec4 local for the sqrt (0x36FFD), `* width`: 1778;
   - the camera history re-indexed from s_trailView per point and per interval (`g_trailCamHist[s_trailView][k]`,
     the game's `lea eax,[eax+eax*8]` chain at 0x36F2B), `x >= life` tests (comiss/jae), the group count re-read
     in the loop test (0x3756F): 1171; the def's width re-read per point (0x370BB) and one colour local for both
     pools ([esp+0x20]): 1102;
   - the uvs as `CVec2 uv0; uv0 = CVec2(ua, 1.0f);` (the game stores the floats to a temporary and copies them
     as dwords, 0x37148..0x371F0): 776. Left: stack slots (frame 0x224 vs 0x204).
   Not reproduced: the big pool divides its colour vector by 128 again per point (0x37C8D, stored to [esp+0x20],
   never read: a dead store in the original). Written as `*fade = c / 128` through a pointer parameter it cost
   776 -> 1496: the history search at the top (unrolled x8 in the game and in ours) stopped being unrolled.
2. **d3d8ltcg calls the game does not inline.** The game calls D3DDevice_End 0x350320 from exactly four sites,
   RenderBloom 0x3E520 (x3) and CompositeView 0x3DA90 (0x3E3FA); every other game function inlines it (SetFence
   0x351490 visible, e.g. DrawLightTrails). harness/render/d3d.standins.cpp force-inlines End for every render
   TU; a `D3D_END_OUTOFLINE` switch (noinline WINAPI body, set in harness/render/viewrender.d3d.cpp only): RenderBloom
   933 -> 623, CompositeView 1466 -> 1383, no other water score moved. CompositeView's SetVertexData2f mix (inline at
   0x3DD70, called at 0x3DDD8, ...) did not follow from a plain `inline` stand-in (no change); left open.
3. **Call-set scan false positives.** (a) 0x119C00: the game extent ran through `ret` at 0x119C8F into
   CVehicle::Func_119C90, decompiled in playercarphysics.cpp but missing from symbols.csv (no int3 padding between
   them). callset.py now takes every annotated function (progress.json results) as a start: 42 -> 29 rows; the
   frontend rows 0xC9F50 (ret 0xCA08F, then SetHelp 0xCA090), 0x8AB50, 0x717B0, 0x778D0, 0x96FE0, 0xCA8F0, 0xD2020
   dropped out the same way. (b) 0x3FA20's SetScreenSpaceOffset row: ours calls it through the
   SetScreenSpaceOffsetCall alias (as esc486's GenerateContacts). (c) CollideHulls 0x10AC20's __chkstk is its
   known frame-size difference (0x1018 vs 0xFF8), not an inline.

## esc489: Func_D2020 un-guarded (register entry from the body's register budget), g_gravity4 shared, full-link census (2026-11-06)

Report build/reports/esc489.txt; scratch build/agent_esc489/ (t.py: TU build with or without /DB3_FINAL_DRAFTS and
a per-function compare; classify.py/classify2.py: the full-link unresolved-symbol census).

1. **Func_D2020 0xD2020 (frontend/widgets/profilemessagebox) compiled everywhere, 2350 -> 1321, conv SAME.** Its
   drafts build had this=EDI direct, pos on the stack ([ebp+8]), ret 4 (game: this=ECX copied to EDI at 0xD2038,
   pos=EAX copied to ESI at 0xD202E, caller-pop), and Func_D1660 0xD1660 lost its MATCH at the call. Steps, each
   measured: (a) the esc487 callees file (FromSeconds/ToLocalTime real, ApplyProfile/ED6C0 stand-ins, the data):
   no conv change. (b) The game computes the record pointer (`mov ebx,esi; imul ebx,0xea00`, 0xD206A) and the
   box centre after the ED140 call; ours had them above it and read pos once: moved, still stack. (c) The
   register budget: ours held a hoisted `params = &Raw(0x70)` in ESI, a zero byte in EBX (the line `for (i < 5)`
   loops were fully unrolled: `mov [edi+0x120],bl` ..) and spilled rec, so pos had no callee-saved register and
   stayed in its slot. Re-taking `&Raw(0x70)` at each use, `selected.v = g_feColourSelected.v` (the
   copy-construct gave four dword moves, esc401) and count-down do-while line loops with a walking pointer (the
   game's `add eax,0xc; dec ecx; jne`) gave pos=EAX -> ESI, caller-pop; `this` was still EDI direct. (d) `this`
   arrives in ECX in the game because the game's D2020 writes EDI later (0xD2734 `mov edi,[0x557a34]`) inside
   its EXPANDED copy of CB3TableComponent::Func_ED090 (with CFeTexDict::Alloc and SetupPanelEx expanded in it,
   0xD274C..0xD29AC). With the real ED090 body in the harness (copy of widgets/recordlist's, MATCH there), even though
   our build still calls it out of line, D2020's conv is SAME (this=ECX -> EDI) and D1660 MATCHes in both the
   plain and the drafts build; a SetupAnchoredRect 0x1C32C0 stand-in was not needed (bisected). The guard is
   gone; in ltcgfull D1660 stays MATCH with D2020 compiled. Left (the 1321): ED090 expanded in the game, ours
   calls it; the five cell records are a rolled pointer loop in the game (`dec esi; jne 0xD2630`); a do-while
   with walking pointers scored worse (1437) while ED090 is out of line (retry after it inlines).
2. **traffic 0x126520's private `kPartGravity[4]`** (address 0x40A8A0) is now `extern CVec4 g_gravity4` (the
   esc487 definition in vehicle/rigidbody.cpp); the traffic harness defines g_gravity4 in its clip.cpp
   (static .data form, escaped). Score unchanged (518), traffic 19/28 unchanged.
3. **DrawShapePool's int/float split** (esc432 merge item 2) was already closed by esc434 (float everywhere).
4. **Full-link census** (ltcgfull 2850/4250; build/ltcgfull/link.log, the final relink): 2816 distinct
   unresolved symbols, no duplicate definitions (/FORCE:MULTIPLE is on but no LNK4006 was printed). Three are
   real declaration/definition mismatches between src TUs (same class and name, other parameter types):
   Draw2DSprite (hud/letterbox.cpp:17 declares it on CHudSprite*; render2d/sprites defines the CFeSprite* one),
   CVehicle::Func_109560(int) (rigidbody.cpp:63; the definition takes float: the esc53 merge item) and
   CB3VOptionsSelectComponent::SetItem(int,int,float) (C_vt_003ABE54's calls; 0xEF600's definition is still a
   guarded draft). Two globals are declared with two types: g_feBoardCells (SFeStep026 / SFeStep) and
   D3D_DestroyResource (D3DResource* / void*). The rest are undecompiled functions (vtable slots of
   undecompiled classes, Slot0/Slot1/Vfn/V0x), guarded drafts (PickEventCar, SetItem) and data owned by
   undecompiled TUs (2073 data symbols, mostly in .cpp-local `extern`s the data stand-in pass doesn't cover).
5. **RejoinResult (esc420) in the full link:** RejoinResult is 0x60 bytes, JoinResult 0x90 (game.map
   0x7CAC0 / 0x7D6A0): the two copies do not compile to the same code in the whole program, so even an /OPT:ICF
   link (ltcgfull links /OPT:NOREF without ICF) would not fold them into 0x6E060. Needed: the same inlining
   decisions for both (JoinResult has more callers), and /OPT:ICF in the final link.

## esc490: callset.py; CONV_STACK_THIS pins `this` in memory (forceinline body wrapper) (2026-11-06)

Report build/reports/esc490.txt; scratch build/agent_esc490/ (t.py: TU build + per-function scores).

1. **tools/callset.py** (promoted from build/agent_esc484/callset.py with esc486's and esc488's fixes). For each
   NONMATCHING annotated src function with a harness DLL from progress.py: `extra` = direct call targets in our
   harness DLL that resolve to a game function the game's copy never calls (the game expanded it: esc483/484),
   `ours_expands` = game callees whose symbol is in our DLL but that our copy never calls (ours inlined what the
   game calls: esc486's inline budget), `game_unpaired` = every game callee without a counterpart. Game side:
   calls.csv plus a linear disassembly to the first int3 past every forward branch, cut at the next known start
   (symbols.csv func rows and every annotated src function) or at an instruction spanning it; our side re-read
   with a 0x10000 window for big functions. `python tools/callset.py [--tu S] [--va 0x..] [--out F]`, default
   build/reports/callset.tsv, ~6 s tree-wide, no compile. Run once on the tree it gave the same 28 rows as
   build/agent_esc488/callset.tsv. Known false rows: calls through an `/alternatename` alias
   (GenerateContactsFor, SetScreenSpaceOffsetCall), symbols.csv name collisions (0x13C10 named ToMatrix is
   CVec4::Length), function-pointer targets.
2. **CONV_STACK_THIS pins `this` in memory for the whole function.** CVehicle::Func_123FD0 0x123FD0 (rewritten
   from the disassembly, 2467 -> 1439 with the macro in the body): every use of `this` re-read `[ebp+8]`, while
   the game loads it once (`mov ebx,[ebp+8]` at 0x123FE8) and keeps it in EBX. The macro's dead
   `__asm mov eax, this` makes VC treat `this` as an asm-referenced variable: it is never enregistered. Without
   the macro the body takes `this` in EAX and both callers lose their MATCH (0x11FC10, 0x11C490). Fix: move the
   body into a `__forceinline` member (`SuspensionStep`, declared in include/vehicle/vehiclesim.h) and leave
   only `CONV_STACK_THIS(); SuspensionStep(dt);` in the annotated function. The inlined copy's `this` is a
   copy read once into a register: 1439 -> 1143, convention SAME, callers kept. (The same test with
   `CVehicle *const self = this;` and the body on `self` gave 1139.) Use it whenever a big CONV_STACK_THIS body
   shows `mov reg,[ebp+8]` / `[esp+N]` re-reads of `this` at most uses where the game has one load.
3. **Func_123FD0 details.** The game calls `*=` 0x115C0, Normalise 0x11640, Length 0x13C10, Dot 0x13C60,
   operator= 0x116A0, operator*=(CVec4) 0x328B0, IsNearZero 0x3B060, CMatrix::Rotation 0x11900 and operator*
   0x116E0 out of line throughout, but expands `v * s` (0x1241AA, 0x124739) and the Dot after the wheel loop
   (0x124B62). Written with the operators the game's code reads as (`v *= s` where it calls 0x115C0,
   `v = v * s` where it expands, `.v` copies where it uses movaps instead of the union's dword copy), our build
   makes the same call/inline split without any pragma. `CVec4 lp = row[3]` (copy constructor: four dword
   moves) vs `lp.v = row[3].v` (movaps, as the game). `CMatrix inv = *(CMatrix *)p` compiles to `rep movsd`;
   row-wise `.v` copies give the game's four movaps. A `mag <= 0` early-out (`comiss 0,mag; jae`) is
   `!(mag <= 0.0f)` in an && chain, not `mag > 0.0f`.

## esc491: one declaration per symbol; an opaque view can hide a convention (2026-11-06)

- A TU-local declaration with another type (CHudSprite* vs CFeSprite*, int vs float, SFeStep026/SCellCb vs SFeStep)
  mangles to another symbol: every harness still matches (the driver defines whatever the TU names), but the final
  link leaves it unresolved. Declare once in the header all users include; cast at the use when a TU has its own
  view of the type (`top->draw = (HudDrawFn)Draw2DSprite`, `g_feBoardCells[0][2].a = (int)DrawFeCellFitB`): no
  MATCH lost in the 7 TUs (progress.py per TU against the snapshot; 0x106D00 stays MATCH).
- The esc53 "calling the float Func_109560 costs 0x106D00" no longer holds in the harness (0x106D00 MATCH with the
  real float body), but holds in ltcgfull: the opaque unresolved int call kept the caller's thiscall set-up
  (`mov ecx, esi` at 0x106E63), the real callee gets a stack `this` (`push esi`) in our whole-program link, while
  the harness pins thiscall by escaping 0x109560's address. When a harness pins a convention with an address
  escape the game does not have (0x109560 is not address-taken in the XBE), check the callee's convention in
  ltcgfull too (build/agent_esc491/abtest.py is the A/B recipe: rebuild one TU's ltcgfull object, `--relink`).
- ltcgfull data stand-ins now cover `.cpp`-declared externs (final-link.md "esc491"); exporting them all as escaping
  lost 24 / gained 17 full-link matches, not exporting -2 / +1, so the default does not export them.

## esc492: per-site d3d8ltcg inlining from the link threshold; template flags and loop unrolling (2026-11-06)

Report build/reports/esc492.txt; scratch build/agent_esc492/ (t.py: TU build + per-function scores; slots.py: game->ours
`[esp+N]` pair tally from a `--full` diff; calls.py: direct call targets of one function in a harness DLL).

1. **The water harness did not compile at HEAD.** esc488's edit put `#include "render/d3d.standins.cpp"` on the end of a
   `//` comment line in harness/render/viewrender.d3d.cpp (`... call End 0x350320#include ...`), so the whole TU failed
   (100+ errors; progress.json still showed the cached 10/20). Split back onto its own line: 10/20 again.
2. **CompositeView 0x3DA90's SetVertexData2f mix is the inliner's per-site choice (1383 -> 999).** The game calls
   0x3502E0 from 15 sites and expands it at 20: every call of the non-split quad (the `!split` branch at 0x3E0D0,
   computed floats included) and, in the two split halves, exactly the calls whose two floats are constants
   ((9,0,0), (10,160,0), (9,640,480), ...; 0x3DD70, 0x3DDA3, 0x3DF84, ...). The shared stand-in is `__forceinline`, so
   ours expanded all 35, and a plain `inline` alone (esc488's test) still expanded all 35 at the water harness's default
   threshold. With a plain `inline` stand-in with the library body (viewrender.d3d.cpp shadows the shared one:
   `#define D3DDevice_SetVertexData2f D3DDevice_SetVertexData2fShared` around the include) the tsweep over -inlT gave
   T44 1288 (loses 0x40500), T46-50 1118, **T52-55 999**, T56 1226, T64/74/default 1383, with no other water score
   moving at T46-74. At T55 our copy has exactly 15 SetVertexData2f calls and 21 inline push-buffer reserves (20 + Begin),
   the game's counts. Kept: `// HARNESS-LINK: /d2:"-inlT55 -inlfcsw20"` in viewrender.d3d.cpp. Constant arguments make
   an inline expansion cheaper, so the inliner takes those sites first; when a library function the game both expands
   and calls shows up in a NONMATCHING function, try a plain `inline` stand-in plus a tsweep before anything else. What is
   left in 0x3DA90 is the RenderWare state-cache scheduling (431 moved rows).
3. **DrawLightTrails 0x367C0 (776 -> 559): only stack slots and loop-head padding are left.**
   - `ring.life` is copied to a local after the liveness test and before the colour maths (0x36BAF `mov ebx,eax;
     movss xmm0,[ebx]; movss [esp+0xd4],xmm0`), and the point loop compares with the copy (0x36D60): a `life` parameter
     computed in the caller: 776 -> 640.
   - `k255.x = k255.y = k255.z = k255.w = 255` stores w first; the game stores x first (separate statements).
   - TrailPointAt: the MaxF(y, w) comes before the x store (the game copies w, then y, does maxss, then stores x/y/z):
     `float y = MaxF(q.y, q.w); out.x = q.x; out.y = y;`: 603.
   - **The big pool's dead per-point `c / 128` (0x37C8D).** As a `bool big` parameter of the forceinline DrawTrailRing
     (constant false/true per call site) the history search at the top stops being unrolled x8: 1320 (esc488's
     pointer-param form: 1496). As `template <bool big>` it costs nothing and gives the game's per-point divide: 559.
     VC's loop-unroll decision looks at the function's size before the constant `if (big)` arms fold away, while
     a template argument folds them in the front end. Use a template flag whenever a forceinline helper differs
     per call site by a constant switch and the function is near the unroll limit.
   - Left: the frame is 0x234 vs 0x204. The game gives both pools' inlined DrawTrailRing copies the same slots (the
     game slot 0x30 is p0 in both pools; ours 0x90 in pool 1, 0x80 in pool 2), ours lays them out separately.
     Harness only: our SetVertexData4f(D3DVSDE_VERTEX) header is 0x101518 where the game has 0x101A00 (4 operand rows);
     the shared stand-in's formula gives 0x101A00 for reg 0, so where 0x1518 comes from is still unknown.
4. **0x123FD0 (1143 -> 1134).** (a) `(fabs(lat) + 1.0) * m * (int)n * -0.75` gave `fadd/fmul qword` and `fild; fmulp`;
   with `1.0f`/`-0.75f` (still double arithmetic: fabs returns double) VC emits the game's `fadd dword [1.0f]`,
   `fimul dword [n]`, `fmul dword [-0.75f]` (0x1249AB..0x1249C2). Exact values, so no behaviour change. (b) `default:
   case 1:` on one body dropped the `dec eax; je` test for 1 and compared against a CSE'd 2 (`sub eax,ecx`); separate
   `case 1:` and `default:` labels with the same body give the game's `sub eax,0; je; dec; je; dec; je` chain
   (0x1245B6..0x1245E2). (c) Not solved: the debris-scale argument of operator*=(CVec4) 0x328B0 is selected into a
   register in ours (if/else or ternary alike) where the game pushes per arm (0x124776/0x12477D). The harness
   convention of 0x328B0 differs: the game's copy realigns (`and esp,-16`) and takes `o` on the stack (ret 4); our
   COMDAT copy of the vec4.h inline takes it in EDX, caller-pop. Fix the convention first (every harness that calls
   the out-of-line operator*= gets the same wrong shape).

## esc493: a second caller fixes a one-TU COMDAT convention; SetVertexData4f register 0 (2026-11-06)

Report build/reports/esc493.txt; scratch build/agent_esc493/ (t.py: TU build + per-function scores; opscan.py: the
convention of every out-of-line CVec4 compound-operator copy in every harness build; exp1-3.cpp: scratch harnesses).

1. **CVec4::operator*=(const CVec4 &) 0x328B0 in playercarrumble.** The game's copy is `push ebp; mov ebp,esp;
   and esp,-16; sub esp,0xc`, this=ECX, return slot=EAX, operand pushed, ret 4 (convprobe: 7 sites in 0x34130 x4,
   0x459C0, 0x123FD0, 0x12FA40). opscan.py over every harness build: 563 out-of-line `*=`/`-=`/`+=`(CVec4) copies,
   562 with the game's shape (ret 4), 524 of those with one call site; only playercarrumble's (one site, in
   0x123FD0) took the operand in EDX, caller-pop, no realign. render_007, render/blursetup and physics/partdamage (the other game
   callers' TUs) already had the game's form. What did not reproduce the EDX form in a scratch harness: one call site,
   a select or if/else between two global operands, the result discarded, the call in a function with `__asm mov eax,
   this` (CONV_STACK_THIS's form), -inlT57 /FORCE:UNRESOLVED (the last test inlined the operator, inconclusive). The
   trigger inside playercarrumble is still unknown. **Fix:** a second caller in the harness, shaped like
   SpawnDebrisPiece's site (0x12FD6D, `push 0x40AF40`): `#pragma inline_depth(0)` + an exported noinline
   `HarnessDebrisScale(CVec4 *v) { *v *= g_debrisScaleA; }` in harness/vehicle/playercarphysics.callees.cpp. The copy
   flips to the game's form, and 0x123FD0's debris scale is the game's `je; push B; jmp; push A; call` per arm
   (0x124774..0x124782) from the existing if/else: 1134 -> 1119. Every other playercarrumble score is unchanged
   (A/B with the helper behind a define), 33/58 MATCH kept. Use: when conv says DIFF for a header-inline COMDAT in one
   TU and SAME in the others, add a driver caller shaped like another game site before touching the header.
2. **D3DDevice_SetVertexData4f(D3DVSDE_VERTEX) is header 0x101518 in d3d8ltcg.lib** (NV097_SET_VERTEX4F); the game's
   light trails (0x372B6, 0x3737E, 0x37446, 0x37532) and skid quads (0x3BE5C, 0x3BF1F) write 0x101A00, the
   SET_VERTEX_DATA4F_M slot 0 header: the source passes register 0 (D3DVSDE_POSITION). render/lensflare links the real
   library, so its four calls cost 4 operand rows (esc492's "unknown 0x1518"): 0x367C0 559 -> 551. skids uses
   harness/render/d3d.standins.cpp, whose SetVertexData4f maps VERTEX to 0 (not the library's behaviour; left as it is,
   with a comment, so no includer's code changes): same 221 either way. Both sources now say D3DVSDE_POSITION.
3. render/lensflare's `D3D_DestroyResource(void *)` is now `D3DResource *` like render2d/batch2d and radialblur (esc491's one
   declaration per symbol; cast at the call): no score change.

## esc494: a naked asm stand-in hides an XMM clobber; IsRacerIdFree re-homes under any aligned ancestor (2026-11-06)

Report build/reports/esc494.txt; scratch build/agent_esc494/ (t.py: TU build with/without /DB3_FINAL_DRAFTS and
repeatable `--def`; sc.py: per-function scores from a `--show` output; dlldis.py: disassemble a harness case.dll
function by map name).

1. **SetItem 0xEF600 un-guarded (built everywhere), 552 -> 455, SetItemOn 0xF0CB0 / SetSeparatorOn 0xF0CF0 MATCH.**
   The last convention difference (x in XMM6, game XMM5) came from the harness's naked `_stricmp`
   (voptionsselect.callees.cpp), which the real CTexDict::Find 0x2DDF0 calls. A naked asm body that writes no XMM
   register is XMM-preserving to LTCG, so Find counted as XMM-preserving and SetItem's allocator could keep its
   floats in other registers around the four Find calls (xmmclobber.py: Find game=ALL, ours eax/ecx/edx). The game's
   Find calls the non-LTCG CRT `_stricmp`, which clobbers every XMM. Adding `xorps xmm0..xmm7` to the naked
   stand-in: conv SAME (x XMM5), the cross-jumped SetupText tail and the hoisted 0.5 went with it. Rule: a naked
   asm stand-in for a non-LTCG library function (CRT, d3d8 non-ltcg) must clobber XMM0-7 (and ECX/EDX), or it
   makes every LTCG function that calls it look XMM-preserving; xmmclobber.py shows it as FEWER on the
   LTCG caller of the stand-in.
2. **0x18C940 / IsRacerIdFree 0x18E2A0 (still guarded): the trigger is the aligned ancestor, not 0x18C940.** In the
   plain build (0x18C940 a stand-in) one driver helper with an escaping CVec4 local (`and esp,-16`) that calls
   FindFreeRoadNode 0x18E2F0 reproduces the drafts failure exactly: IsRacerIdFree 28 (id re-homed, `push ebx;
   mov ebx,[esp+8]`, ret 8), FindFreeRoadNode 27 -> 93. The same through an intermediate stdcall helper with 4 or
   with 5 stack args (opposite entry parity) gives the same 28/93, so it is not push parity. In the game the chain
   Slot4 0x18C820 (realign16) -> 0x18C940 -> 0x18E2F0 -> 0x18E2A0 is aligned too and the id stays in EBX. So the
   0x18C940 body is innocent (its calls only put FindFreeRoadNode under Slot4's aligned frame); esc471/esc481's
   bisects on its body could not find anything. Also found: the real Func_18E3E0 0x18E3E0 body makes 0x18C940
   pad its frame (ours `push ecx` = 4 bytes of locals, with `found` as a stack byte `sub esp,0xc` with an unused
   bottom slot; the game `sub esp,8`; with the two 0x18E3E0 calls removed ours is `sub esp,8` as the game), so
   our 0x18E3E0 counts as an 8-aligned (NEED) callee where the game's is called misaligned (alignscan: 18e3e0:m).
   Fixing that alone does not bring IsRacerIdFree back. Next step: a mini case (esc456 style) with
   IsRacerIdFree + FindFreeRoadNode under a CVec4 caller, varying IsRacerIdFree's own frame/locals: the
   re-home is decided in IsRacerIdFree's compile, R7d's open "full condition".
3. **0x187E40 (still guarded, not bisected: budget).** The drafts build (1006, HitSound 0x186BB0 9) shows every
   0x187E40 callee convention SAME: VelocityAt (EAX/ECX), FxPlacePos (car=EDI, pos=ESI, ret slot on the stack:
   ours `mov edi,ebx` before the call where the game's car already lives in EDI), FxBurst182CB0, TransformPoint
   0x13CA0 (cdecl, asm). So the esc471 callee-register lever does not apply; ours homes this=EBX, f=ESI,
   tbl=EAX->EDI against the game's this=EAX->EDI, fx=[ebp+8]->EBX, surf=ESI.

## esc495: a late register write decides EAX-copied entries; flag-threaded else placement; folded literals (2026-11-06)

Report build/reports/esc495.txt; scratch build/agent_esc495/ (a20.sh / r23.sh / fe3d.sh: one harness build of
the TU with `--show --only <va>` into a numbered file).

1. **DrawScreenBlur 0x461C0: the entry convention came from a mis-identified d3d8ltcg helper (behaviour fix).**
   The game takes p in EAX and copies it (`push ebx; push esi; push edi; mov edi,eax`, 0x461EB); ours took p
   directly in EDI and never saved EDI. R3 says a callee-saved param arrives directly only if the body never
   writes that register, and the game's first 1300 instructions do not: the write is at the very end, the
   expanded AddRef of the source surface, `mov edi,[esi]; push 0; inc edi; push ..; mov [esi],edi` (0x47481).
   The read before it is `mov esi,[edx+0x1A14]` (0x47459) with no null test: D3DDevice_GetBackBuffer2(0)
   (viewrender.d3d.cpp's body), not GetRenderTarget2 (device +0x1A04, null-tested). With GetBackBuffer2(0) in the
   source (and the stand-in in harness/render/zoomblur.d3d.cpp) conv is SAME, the frame is the game's 0x184
   and the prologue matches; 1702 -> 1643. Moving `hw/hh` to the top gives the game's order up to +0x53 (1559);
   `CVec2 c(p[4], p[5]); c.x *= w; c.y *= h;` 1556 (`*(CVec2 *)&p[4] * CVec2(w, h)` with s as a CVec2 copy: 1691).
   Lesson: when the game copies a param into a callee-saved register and ours does not, list the game's writes
   to that register over the WHOLE extent (xbedis caps the count: disassemble the tail separately); a late
   write in an expanded library helper is a lead on what the helper is.
2. **Func_154A70 0x154A70 192 -> 74.** The game's two 64-bit id tests both `je` forward to the "stopped" block,
   which sits after the shutdown block's `ret 4` and falls into the switch; `if (!t || !IsQuiet(t)) {..} else
   {stopped}` (and the negation, and a goto: esc424) let VC fall into the stopped block from the last test.
   Threading through a flag puts it where the game has it: `bool quiet = false; if (t && IsQuiet(t)) quiet =
   true; if (!quiet) {..} else {..}` (103). Then: `if (stopped == true)` (`cmp al,1; jne`), a `CAudioStream *s =
   m_streamObj2` local for IsLoading + LoadBank (the game's `mov edi,[ebp+0x5E0]; mov eax,edi`) with the unsigned
   CountKind1 compare (`ja`), byte `& 0x80` tests for `test al,al; js/jns` (esc125's rule), except where a
   `m_flags618 |= 0x80` follows: there `& 0x80` CSEs the constant into EBX (`mov ebx,0x80; test bl,al`) and
   `MP_RAW(signed char, 0x618) & (signed char)0x80` (constant 0xFFFFFF80) gives `js` (69). The pick written
   into the store (`m_600 = m_608 + order % range; if (old == m_600)`) gives the game's `lea eax,[edx+esi]`;
   Func_1554A0 declared (path, b, a) gives the game's EDX-before-ECX set-up (R9; 0x1554A0 stays MATCH).
   Left: g_musicFlowTarget and the HUD-loop count are loaded into EAX where the game uses ECX (12 regalloc
   rows); `mov eax,[abs]` is one byte shorter than `mov ecx,[abs]`, so every later jump is one byte off (46
   operand rows, the score went 69 -> 76 with the lea fix only because the lea re-aligned them). No change from:
   a member `IsQuiet()` (this=ECX), a 64-bit id local, a pointer + count-down loop, `__asm mov ecx,this`.
3. **DrawGlobe 0xF31E0: a literal folded where the game multiplies twice.** constset listed 0.00042916,
   0.00274662 and 0.00549325 as ours-only and 180.0 / 28.125 as game-only: VC folds `x * 180.0f * 1.5259022e-05f`
   into `x * 0.0027466` (even with the literal in a float local: constant propagation folds it too); the game
   loads 1/65535 once into XMM1 (0xF32D4) and multiplies by 180/360 first. Reading it from the .rdata object
   (`extern const float g_k3B1EBC`, defined in the TU's .nogl consts file) keeps the multiplies: 2524 -> 2514.
4. **DrawGradientQuads 0x5CA10 not changed.** Its third register param is still forced to the stack by R11
   from PromptDrawA 0x5AC20's CVec2 locals (esc477); the game's PromptDrawA must build them in inline helpers
   (R11's source rule), which is a PromptDrawA rewrite (937) worth one batch of its own.

## esc496: an expanded inline-asm helper takes ESI/EDI from the whole function; naked CRT clobbers (2026-11-06)

Report build/reports/esc496.txt; scratch build/agent_esc496/ (mini187.cpp + body187.inc: a ~5-minute mini case
for 0x187E40 with `#define CUT n` truncation points; ms.py: multi-TU `--score all` before/after with --cmp).

1. **0x187E40 SFxHitCar::Func_187E40 (corona) built everywhere; HitSound 0x186BB0 stays MATCH; 1006 (drafts)
   -> 877.** Truncation bisect in the mini (body cut after the face search / after the switch / before
   FxPlacePos): with the body cut before `W1 = TransformPoint(*mat, S1); W2 = ...`, `this` arrives in ECX (it
   stays there across VelocityAt, which leaves ECX alone); with those two calls in, `this` is homed in EBX and
   goes to the stack, and the table param takes EAX (HitSound pushes `this`, `mov eax, table`). The game CALLS
   TransformPoint 0x13CA0 (x3, 0x188001/0x188429/0x188449) and TransformDirection 0x31330 (0x1882BC); ours
   expanded matrix.h's inline asm bodies (`mov esi, m; mov edi, p`), and an expanded `__asm` block that writes
   ESI/EDI means no value lives in ESI/EDI across it. `this` (used from entry to the end) was left with EBX,
   and an EBX-homed param is never a register param on an aligned call edge (esc456). Neither -inlT56 nor the
   default threshold out-lines them (they are not budget cut-offs: matrix.h's TransformPoint is plain inline but
   tiny). Fix: esc444's depth-0 forceinline wrappers
   (`#pragma inline_depth(0) static __forceinline CVec4 FxTransformPointCall(m, p) { return TransformPoint(m, p); }
   #pragma inline_depth()`) at the four sites: mini 1007 -> 878 and HitSound MATCH; in the TU 877, HitSound
   MATCH, 0x1868A0 unchanged (195), 22/54 before and after. Rule: when a param the game passes in a register
   is on the stack in ours and the game function CALLS an asm helper (TransformPoint 0x13CA0, TransformDirection
   0x31330, ...) that ours expands, call it out of line first: the expansion's ESI/EDI writes change every
   register home, so the convention follows.
   Ruled out on the way (mini, no change): `planes` as a macro of `f + 0x644D0` (1011), `f` as a macro of fxArg
   (1007), -inlT56 / default threshold (1007).
2. **Naked CRT stand-ins without XMM clobbers (esc494's rule applied tree-wide): mostly neutral.** Added
   `xorps xmm0..xmm7` to the naked `_stricmp` of audioengine.drv, loadscreen.wstring, render_007.real,
   carousel.drv, trackselector.drv, render/lensflare.texdict, skids.texdict (also built by eatrax/sparks),
   texdict.drv, pickups.prepare and hud/hud_standins.h (15 hud TUs): every score equal before and after
   (`--score all` per TU), no MATCH lost. Their Find callers keep no XMM value live across the call
   (xmmclobber.py `-/-`), which is esc416's condition. cameratuning.drv's naked `_CIpow` cleared only XMM0-3:
   with XMM4-7 too, C_vt_003A9C28::V04 0x15E550 297 -> 228 (it keeps a float in XMM4+ across pow), TU 29/43 both.
   Not done (leads): hud/hud_standins.h's naked `_ftol2` (no XMM clobber, 15 hud TUs, every float->int cast)
   and crtstr.h / cgsid.drv / assets/events.crt `_aulldvrm` / `_allmul` / `_aulldiv` (xmmclobber lists
   CgsIDToString/CgsIDFromString FEWER in ~15 TUs, all `-/-`).
3. **IsRacerIdFree 0x18E2A0 (task 3, not built): the game's id is a value already in EBX.** FindFreeRoadNode
   0x18E2F0 computes `s = &g_roadSegs[next]` with `lea ebx, [ebx*8 + 0x60EA2C]` (0x18E350) and re-reads
   `s->m_track` through EBX after the call (0x18E384): the id argument (`(int)s`) is live in EBX across the call
   anyway, so the register param costs the caller nothing. Ours, under an aligned ancestor, spills `s` (esc471
   note: "s spilled, nextNode in BX"). Next step: a mini where FindFreeRoadNode keeps `s` in EBX (nextNode in a
   slot, as the game) under the CVec4 caller, to see whether IsRacerIdFree's EBX id comes back.

## esc497: the esc44 wrapper answers the esc19 "by-address" question; an unread stand-in param moves homes (2026-11-06)

Batch on hud/stylisedtext2d (HUD prompt text draw callbacks). 0 MATCH change, three functions cut.

- **Callers passing forced-alignment vectors by address DO keep a callee's three scratch registers, through an
  esc44 wrapper.** The open question in ltcg-conventions.md (esc19: 0xB6D00 -> 0xB6ED0 Setup) said an inline
  helper can't help "because the helper makes the call (t9)". That is true for a helper that HOLDS the objects;
  a `static __forceinline` wrapper that only forwards pointers (no aligned object of its own) is a plain
  pre-inlining caller, and R11 is decided by the pre-inlining direct caller. PromptDrawA 0x5AC20 keeps its
  CVec2 dir/span/pos and CVec4 locals and passes `&dir, &span` through
  `PromptGradientQuads(...) { DrawGradientQuads(...); }`; with the driver's CallGradient also free of its CVec4,
  DrawGradientQuads 0x5CA10 gets dir=EAX span=ECX + a third register (conv SAME; 898 -> 885) and PromptDrawA
  improves too (937 -> 928). esc477's experiment had removed the call instead. Candidates for the same fix:
  0xB6ED0 (callers 0xB6D00/0xB8690/0xB8730), 0x3C0D0 (0x1834E0), 0xC7F10 (0xC8F10).
- **A stand-in that never reads a parameter loses it at the call site, and that moves the CALLER's homes.**
  The driver's SinCosVec 0x48680 stand-in was `{ ASM_OPAQUE(); g_sink = 2; return CVec4(); }`: LTCG dropped the
  unread float, so PromptDrawA's `mov eax,[edi+0xc]; push eax` (0x5AD4B) vanished, and spr/ctx came out in
  EDI/EBX instead of the game's EBX/EDI (the esc470 "homes swapped" note). Naming the angle in asm
  (`__asm { fld angle }`, as the game's `fld [ebp+8]`) restored the push and the homes: 928 -> 901. The conv
  line showed it as `DIFF(regs+stack?) game regs[eax] stack[+4] | ours regs[-] stack[-]`.
- **One-expression float chains are reassociated and CSE'd across statements.** PromptDrawA's
  `ex = scale * 0.036f * size.x` and `shear = ey / size.y * size.x * scale * -0.4f` compiled as
  `(scale*size.x)*0.036` and `scale/size.y*ey*size.x*-0.4` (the shared `scale*size.x`); one statement per
  product (`ex = scale * 0.036f; ex *= size.x; shear = ey / size.y; shear *= size.x; ...`) gives the game's
  left-to-right order (901 -> 886; PromptDrawB with its own operand order 892 -> 886 with the same split).
- **esc474's block rule on draw calls.** Five strip origins `CVec2 oN = pos +- off; Draw(&oN)` at function scope
  each got a slot; one `{ }` block per call shares them (the game reuses far2's and offA/offB's slots):
  PromptDrawA 886 -> 844 (frame 0xC4 -> 0x94, game 0x84), PromptDrawB 887 -> 801 with the split above.
- Corner rotation `v = (c,b)*x + (a,c)*y` written as `p1 = (a,c)*y; p2 = (c,b)*x; v = p1 + p2;` (the game stores
  each product and copies it into a second slot before the sum): 844 -> 837. The same for offA/offB cost (855).
- **Not solved, DrawGradientQuads' frame order.** Game, low to high: hot set (< 0x80), the 4-byte temps, the
  seven LerpAB result temps (0x2F0..0x35C), cols/tex/pts contiguous at the top (0x360/0x3E0/0x420). Ours puts
  the three arrays right above the hot set (0x80) whatever their scope (function, block, loop body), their
  declaration order (same score both ways), or their owner (a forceinline per-quad helper: same layout). A
  `struct { CVec4 cols[8]; CVec2 tex[8]; CVec2 pts[8]; }` moves the block behind the 4-byte temps but still
  under the Lerp temps (901; field order reversed 838, by chance). Pointer aliases (998), an index loop (983)
  and `float tt = t` in LerpAB (885/937) did not help. The register params also still differ (ours
  corners=ECX span=EDX, uvs on the stack; game span=ECX uvs=EDX, corners on the stack), and no placement of the
  c/uv/q locals changes that.
- **Tool: harness.py caches support.lib.** Each harness build compiled ~120 pool stubs (`g_k<addr>`) and CRT
  stubs with one cl.exe each; on a loaded machine that was ~3.5 of a build's ~4 minutes (a one-function mini case
  took 3m50s). build_support now keys the library on a SHA-1 of the stub bodies and copies it from
  build/harness_support/<key>/support.lib; hud/stylisedtext2d rebuilds in 3-5 s instead of 4m20s.

## esc498: IsRacerIdFree's EBX id: what does NOT decide it (2026-11-06)

Report build/reports/esc498.txt; scratch build/agent_esc498/ (m0.cpp + body.inc + mid.inc: a 3-second mini case
with IsRacerIdFree 0x18E2A0 and FindFreeRoadNode 0x18E2F0 as targets, the real 0x18C940 body optional, and `/D`
switches for each caller shape; runm.sh `name:DEF1,DEF2` builds one variant per argument, in sequence: the
harness output directory is per case file, so parallel builds of one case collide with LNK1104).

0x18C940 stays guarded. The mini reproduces the drafts build exactly (IsRacerIdFree 28 with `push ebx; mov
ebx,[esp+8]`, ret 8; FindFreeRoadNode 27 -> 93) and isolates the trigger further than esc494 did:

| variant (mini) | IsRacerIdFree / FindFreeRoadNode |
|---|---|
| plain callers only (also with the real 0x18C940 body called from HarnessEntry) | MATCH / 27 |
| caller with an escaping CVec4 local (`and esp,-16`) | 28 / 93 |
| same with an 8-aligned struct local (`and esp,-8`) | 28 / 93 |
| Slot4-like caller: only `m.v = _mm_setzero_ps()` member stores (no stack object, no `and esp`) | 28 / 93 |
| 1, 2 or 3 plain noinline functions between the aligned caller and FindFreeRoadNode | 28 / 93 |
| FindFreeRoadNode called at the game's parity (S = 4 mod 8, as 0x18C940 / 0x1709F0 call it) or at the other | 28 / 93 |
| aligned caller at one parity plus another at the other parity | 28 / 93 |
| no direct (unaligned) IsRacerIdFree / FindFreeRoadNode calls at all | 28 / 93 |
| FindFreeRoadNode body variants (outNode from n; no `s` local, recomputed from next) | 28 / 93 and 28 / 173 |
| IsRacerIdFree reading plain globals instead of g_raceState | id still on the stack |
| provider-style caller (calls four CVec4-local leaves, holds none itself, does not realign) | MATCH / 27 |

So: (1) esc496's lead does not hold. FindFreeRoadNode's body cannot keep `s` in EBX because IsRacerIdFree's
convention is fixed first: a FindFreeRoadNode that allocates very differently (173) still pushes the id. (2) Any
function that holds an __m128-class object anywhere above the chain triggers it, even a deleted
`_mm_setzero_ps()` temporary with no stack slot and no realignment (that is the shape of the game's own Slot4
0x18C820: `and esp,-16` and only `movaps [esi+0x19c0],xmm0` stores). A caller that only CALLS aligned functions
does not. (3) Only the callee-saved home moves: a stand-in IsRacerIdFree whose params land in EAX/ECX keeps them
in registers under the same caller, and a do-while body that homes the id in EDI (three pushes at entry) keeps it
there. (4) The parity of the actual call does not matter: with FindFreeRoadNode entered exactly as the game enters
it (0x18C940 calls it at esp = 4 mod 8, then its 5 pushes + 1 argument put IsRacerIdFree's call at 0 mod 8), ours
still re-homes the id, so the compiler does not take the parity from the actual call chain. The game's
IsRacerIdFree (2 pushes at entry, EDI pushed only on the loop path) under the same Slot4 ancestor keeps EBX; why
is still open (the same open case as esc461's Skin/Func_12D640 under 0x12E4D0 and esc456).

Also confirmed: our 0x18C940's `push ecx` is its `found` byte, not a pad (the frame is the same with plain
callers); the game has two slots (found [esp+0x13], start [esp+0x14]) where ours keeps start in the
pointToPoint argument slot. Behaviour checked against 0x18C940..0x18CA65: no bug.

Naked library stand-ins (esc496's leads `_ftol2`, `_aulldvrm`/`_allmul`/`_aulldiv`, timer `_allmul`/`_alldiv`,
RwCameraEndUpdate, XInitDevices): xmmclobber.py lists none of them with a live-across register (every LIB/FEWER
row is `-/-`), so by esc416 none was changed. The only `!` rows with the live register inside the missing set
are VelocityAt 0x1066A0 under 0x113960/0x1121F0 (surfaces), already tried by esc346/esc418 (mixed).

## esc499: esc497's wrapper on the particle/spark adders; inline setters for load-all-then-store copies (2026-11-06)

Report build/reports/esc499.txt; variant files and runners in build/agent_esc499/ (repl.py: function-text
replacements into a tools/variants.py file). 0 MATCH change, 0 MATCH lost.

- **The esc497 rule holds when the aligned caller is the harness driver.** render/addshape's driver EmitDebris
  (shaped like the 0x1834E0 emitter) holds `CVec4 dir` and `CVec4 col` and passes `col` by reference to
  CShapeParticlePool::AddParticle 0x3C0D0 (game: pos=EAX this=ECX vel=EDX spin=EDI height=XMM5, ret 0xC).
  Called directly, AddParticle had regs[ecx edx edi] and pos on the stack (ret 0x10); esc228/esc387 had tried
  every declaration order and body order. Through `static __forceinline SpawnShapeParticle(...)` (forwards only):
  regs SAME at once, 114 -> 82. render/addspark's driver (an `__m128` and an align(16) float[4] temp) did the same to
  CSparkPool::Add 0x43FC0: regs[-] -> regs[ebx] (game eax edi), and the body fixes below got the rest.
- **Load-all-then-store copies are inline setter arguments.** Both adders copy pos/vel into the particle so that
  every component is loaded before the first store: x through the one free integer register, y and z through
  XMM registers (0x3C0D0: `mov ebx,[esi]; movss xmm4,[esi+4]; ... movss xmm3,[esi+8]; mov [eax],ebx; movss
  [eax+4],xmm4; ...`). Member copies (`p->pos.x = pos.x; ...`) or a struct copy store each component right after
  its load. `static __forceinline void SetV3(RwV3d &d, float x, float y, float z)` gives the game's shape:
  0x3C0D0 82 -> 20 (height then lands in XMM5 as in the game, since y/z take XMM3/XMM4). In 0x43FC0 the float after
  the vector (landY / landVelY) is loaded in the same group (`movss xmm0,[esi+4]` once, stored to +0xC and +4), so
  the setter takes it as a fourth argument through one pointer: `SetV3W(float *d, x, y, z, w)` 140 -> 57; with a
  separate `float &dw` it was 92. Then `half = gravity * 0.5f; half *= t; half *= t;` (the one-expression
  `gravity * 0.5f * t * t` let `gravity*t` CSE with `gt`; the game reloads gravity) 57 -> 49. The same body with a
  `float py = pos.y` local (one load, as the game) swapped the callee-saved homes (109).
- **Final-link value.** FxBurst1834E0 (corona) calls AddParticle and FxBurst182CB0/FxGlassSpray183140 call
  CSparkPool::Add from aligned bodies, passing CVec4 locals by address; the corona harness only sees stand-ins,
  but the final link sees the real bodies. All three calls now go through wrappers (FxAddShapeParticle,
  FxAddSpark). The corona AddParticle stand-in, which esc355/esc442 had shaped by hand to fake the convention under
  R11, is now a copy of the real body: callee conv SAME and FxBurst1834E0 346 -> 329. The Add stand-in already gave
  SAME; 182CB0/183140 unchanged (297/244).
- **Stale candidates.** esc19's exception list (0xB6ED0, 0xC7F10) predates later fixes: 0xB6ED0 already has conv
  SAME (score 8, a store-scheduling tie; esc274/esc324 tried it), 0xC7F10 is a MATCH. Check `harness --show`'s
  conv line before applying the wrapper.
- **ai/aiplanner CAILaneView::After 0x178B80 (tried, reverted).** AILaneLerp 0x178AD0 (under `#pragma inline_depth(0)`,
  aligned by its CVec4s) calls After with its own `out` twice. An esc44 wrapper `LaneAfter` under depth 1 gives
  After three register params (conv SAME as a set, 135 -> 117), but the assignment follows the body's first use
  (KeyNodeFlags(node=ECX, this=EDX)): ours at=EAX node=ECX this=EDX, the game node=EAX this=ECX at=EDX (this keeps
  ECX, the rest in declaration order). AILaneLerp went 11 -> 33, so it was reverted. With `(d.*(&CVec4::Normalise))()`
  instead of a plain call at depth 1, ai/aiplanner lost 8 MATCHes (0x171A10, 0x173E40, 0x174AF0, 0x1754B0, 0x175860,
  0x1769E0, 0x1781C0, 0x1788A0; esc44 saw two of them); a plain `d.Normalise()` stayed out of line at depth 1
  and lost nothing. Open: a source form that keeps After's this in ECX against the first-use pull.

## esc500: the aligned context does not cross an inline candidate (2026-11-06)

Report build/reports/esc500.txt; scratch build/agent_esc500/ (m2.cpp + body2.inc: the esc498 mini with per-function
`inline` / `#pragma auto_inline` switches, run.sh `case.cpp name:DEF,..`; t.py: a TU build compared per function with
progress_before.json).

**The condition esc498 left open.** A callee-saved (EBX) register parameter is re-homed on the stack when an aligned
context reaches its callee (R7a/R7d/esc456/esc498). The context comes from a function holding an `__m128`-class or
align(8) object and travels down the call graph, but **only along call sites written in non-inline functions**:

1. a call written in the body of an inline candidate (`inline` keyword, a class-body definition, or any function under
   /Ob2) carries no inherited context, even when that function is never expanded and is emitted out of line;
2. a call that was expanded into the aligned function from an inline function's body carries the inline function's
   own context (none, unless that function itself holds an aligned object);
3. `inline __declspec(noinline)` is not an inline candidate (the context passes);
4. an inline candidate that itself holds the aligned object still starts a context (its own calls carry it);
5. one non-inline path from any aligned holder is enough to re-home the param for every caller.

Evidence (mini m2.cpp: IsRacerIdFree 0x18E2A0 under FindFreeRoadNode 0x18E2F0; game: id in EBX, ret 4):

| variant | IsRacerIdFree |
|---|---|
| CVec4-local caller `Aligned` -> FindFreeRoadNode -> IRF (esc498's a0) | 28 (id pushed, ret 8) |
| same, whole file /Ob2 | MATCH |
| /Ob2 with `#pragma auto_inline(off)` around FindFreeRoadNode only | 28 |
| /Ob2 with auto_inline(off) around IRF, Aligned, the plain caller or HarnessEntry | MATCH |
| /Ob1, `inline` on FindFreeRoadNode (never expanded: 3 sites, map flag `f i`) | MATCH, FindFreeRoadNode 27 (= the plain build) |
| same with an align(8) local (`and esp,-8`) or the Slot4 shape (`m.v = _mm_setzero_ps()` member stores only) | MATCH |
| `inline` on IRF itself | 28 |
| Aligned -> noinline Mid -> FindFreeRoadNode | 28 |
| Aligned -> noinline Mid -> `inline` FindFreeRoadNode | MATCH |
| Aligned -> `inline` Mid (expanded into Aligned) -> FindFreeRoadNode | MATCH |
| Aligned -> `__forceinline` Mid (expanded) -> FindFreeRoadNode | MATCH |
| `inline __declspec(noinline)` on Mid or on FindFreeRoadNode | 28 |
| Aligned calls IRF itself through an expanded `inline` wrapper | MATCH |
| same plus one direct IRF call written in Aligned | 28 |
| Aligned declared `inline` (holds the CVec4, not expanded) | 28 |
| an unrelated `inline` helper expanded in Aligned | 28 |
| flags /G7 /Oy- /GS /Gs /Zp4 /Zi /Op /GX /Gr /Gz instead | 28 (31/61 for /G7 /Oy-) |

Real TUs:
- vehiclemodel: `inline bool CRoadSeg::FindFreeRoadNode` (probably a class-body definition in the original road header;
  4 call sites in 0x1709F0 and 0x18C940, never expanded). With 0x18C940 compiled (guard removed, driver stand-in
  removed): IsRacerIdFree MATCH, FindFreeRoadNode 27 (93 before in the drafts build), 0x18C940 107, 27/34 unchanged.
  `inline` on 0x18C940 instead gave the same harness result, but in the game Slot4 0x18C820 also reaches
  FindFreeRoadNode through 0x1709F0, so only the callee-side keyword covers every path.
- surfaces: Func_111750 0x111750 (game racer=EBX, mgr=ESI direct, ret 8; ours mgr pushed, ret 0xc) is called from
  the aligned CarMgrCall 0x115130. The call moved into an `inline` helper BlastHitCar: 0x111750 93 -> 44 (register
  param again; only ESI/EDI swapped), 0x115130 610 -> 604, 19/37 unchanged.
- physics/partdamage (not kept): the 0x12E4D0 call of Func_12D640 through an inline wrapper moved 0x12D640's fx from the stack
  (`mov ebx,[ebp+8]`) to a register (`mov ebx,eax`; the game: EBX direct), 0x12E4D0 248 -> 242, 0x12D640 1393 -> 1395.
  Left EAX vs EBX in a self-realigning callee: a second question.
- hud/hudscore ShowBarEntry 0x57FA0: `inline` StepBarWidget plus a plain driver call: no change (274): its e=ESI is the
  body's allocation (esc423), not the context.

So the game's functions that take a direct EBX param under an aligned caller (esc1 counted 58 with an aligned direct
caller) are called from code that was an inline function in the source: look for an inline helper or a class-body
member on the path (the direct caller, or the function between the holder and the callee). Not a global /Ob2: the game
still re-homes under non-inline chains (R7d's 0x18E050, 0x1633F0) and pads two levels down (R7a). Before keeping an
`inline`, check the function made inline keeps its own score (an inline candidate also stops inheriting the context,
which may matter for its own pads; FindFreeRoadNode's did not move). esc497/esc499's `static __forceinline` driver
wrapper (a register-param callee called from an aligned driver body) is the same mechanism seen from the driver side
(case 2 above).

## esc501: esc497's wrapper on src callers: two convention DIFFs fixed; when the wrapper does nothing (2026-11-06)

Report build/reports/esc501.txt; scratch build/agent_esc501/ (h.sh: one TU's harness with progress.py's file list
and flags). 0 MATCH change, 0 MATCH lost (camera/flyaroundcamera 2/5 -> 2/5, fx/effectsmanager 22/54 -> 22/54).

- **R11 explained two long-standing conv DIFFs once the aligned src caller called through a forwarding
  `static __forceinline` wrapper.** C_vt_003A9514::Retarget 0x15BEF0 (camera/flyaroundcamera): its one caller V04 0x15C130
  is aligned (CMatrix locals) and passes `out`/`this`; game slot=EAX out=ECX cam=ESI, ours had out on the stack.
  `RetargetCall(...)` in V04: conv SAME (83 -> 80; V04 903 -> 891). FxSpawnGlass 0x1824C0 (corona): FxDoVehicleGlass
  0x181130 passes `&pos, &axis, &light` (aligned CVec4 locals); game tbl=EAX kind=ECX, ours had kind on the stack.
  esc428/esc430 had ruled out declaration order, CONV_STACK, -inlT and the driver and concluded "kind is
  register-ineligible in our body"; `FxSpawnGlassCall(...)` at both sites gives conv SAME (215 -> 194) and the caller
  285 -> 261. So before blaming the callee body for a lost scratch-register param, wrap its aligned callers.
- **When the wrapper does nothing.** The wrapper only helps if the register COUNT differs (R11 removes registers).
  FxGlassSpray183140 0x183140 has two register params in both builds, assigned differently (game tbl=EAX kind=ECX,
  ours kind=ECX tbl=EDX): wrapping all seven callers left every corona score unchanged. CTrail::AddPoint 0x365D0
  (one register in both, big=AL vs ECX) did not move with aligned driver helpers passing CVec4 locals by address
  either. CAILaneView::After 0x178B80: the count was the problem (esc499) but the wrapper makes the assignment
  follow first use (KeyNodeFlags' ECX/EDX). Hoisting the `nd` address computation in front of the KeyNodeFlags
  call to weaken that pull cost 117 -> 180; one shared `*out = r; After(..)` tail in AILaneLerp (the game
  tail-merges the store) cost 33 -> 79 and AISplineEval 9 -> 136. Reverted; ai/aiplanner is as before.
- **Copying a by-value result through the returned pointer.** Retarget's `CopyMatrix(m, qp->ToMatrix())` read the
  temporary's slot (`movaps xmm0,[esp+0x50]`); `const CMatrix *qm = &qp->ToMatrix(); CopyMatrix(m, *qm);` gives the
  game's `movaps xmm0,[eax]` reads (80 -> 46), as esc300 found for Setup's `d.v = TransformPoint(..).v`.
- Open: Retarget forwards `slot` (kept in EBX) into the `to` index where the game stores m_68 before ToMatrix and
  reloads it after; InitSpriteView 0x1C6660's totalSize is dropped by LTCG in ours (the game spills
  totalSize - poolBytes to a dead slot; esc374 tried the unused-callee-param idea); AddPoint's game body loads
  `this` straight into EBX for the pool (`add ebx,0x94|0x40`), ours into EAX (so big gets ECX), and a
  `char *base += off` form compiles the same as `&pools[i]`.

## esc502: esc500 applied tree-wide: the stand-in body first, then the inline path (2026-11-06)

Report build/reports/esc502.txt; scratch build/agent_esc502/ (t.py: one TU build compared with progress_before.json;
mr.cpp + run.sh: a one-function mini with the callee's dlldis.py prologue printed per variant; dlldis.py: disassemble a
harness case.dll function by map name). 0 MATCH change, 0 MATCH lost.

**Candidates.** alignconv.py --any, mixconv.py, standinaudit.py --conv (DIFF rows whose game convention has a
callee-saved register our build pushes) and the NONMATCHING notes give few live cases: most "EBX lost" notes
(0x53ED0, 0xC5B20, 0x57FA0, 0x111750, 0x18E2A0) are already solved or have another cause; 0x149730's EBX is only
forwarded; 0x156AB0 Skin keeps `this` in a register (EDI vs EBX: an allocation question, not the context);
0x1205E0 (esc356: the EDI form cost both callers); 0x12D640 is a 0xAB4-of-0xD40 draft (1393), not worth the
convention yet. The stand-in rows with an aligned game caller that calls an EBX-param callee directly are the
real list: 0x16FB50 (ai/aiarbitrator), 0x1C9E50 (audio/proximityaudio), 0x179D0 (0x787C0/0x871D0), 0xCA090 (0x82350), 0xBFCB0
(0x717B0), 0x1C58A0 (0xDAED0/0xDB4E0), 0x828F0 (0x674A0), 0xCB5F0 (0x778D0).

**Rule 1: a hand-made stand-in may never produce the register param, whatever the context.** ai/aiarbitrator's
CalcRiskOfPosition 0x16FB50 stand-in (game this=ESI, lane=EBX, seg=EDI, ret 0x10) took lane on the stack under
every caller of the mini (plain, CVec4-holding, CVec4-holding through an expanded inline wrapper; with and without
its own CVec4): its body homes lane in EBX but only after the first early-out (`push ebx; mov ebx,[ebp+0xc]`
past the `m_444 == 0` test). So check the callee in a plain-caller mini before blaming the context. The real body
(MATCH in ai/aiavoidance) copied into the driver, with ai/aiavoidance's AILanePoint/AILaneRight stand-ins:

| ai/aiarbitrator variant | 0x16FB50 conv (ours) | 0x16AAC0 |
|---|---|---|
| hand stand-in, direct calls (before) | esi edi + 5 stack, ret 0x14 | 439 |
| hand stand-in, calls through inline RiskAt | same | 439 |
| real body, direct calls from the aligned UpdateSteering | eax esi + 5 stack, ret 0x14 | 402 |
| real body, calls through inline RiskAt (kept) | eax ebx esi, ret 0x10 (lane EBX as the game) | 385 |

The last two rows are esc500's rule on a real TU. Left: seg arrives in EAX (game EDI); XmmBusy3 in the
AILaneLength stand-in changed nothing.

**Rule 2 (esc500 case 1 confirmed on a second TU): an emitted-out-of-line `inline` member between the aligned
holder and the callee.** CProximityAudio::Update 0x155FD0 (aligned) calls PlaySound 0x156300 twice; PlaySound calls
FindSound 0x1C9E50 (game id=EBX). The real FindSound body as the stand-in alone: no change (39; esc264 had seen the
same). `inline void CProximityAudio::PlaySound` (still a call at both sites, as in the game): FindSound conv SAME,
0x156300 39 -> 16, then the game's store order (volume, x, y, z, priority, maxDistance) 16 -> 2. 0x155FD0 unchanged
(170).

**A `static inline` helper the compiler declines to expand is worse than none.** C_vt_003ABEFC Slot0 0x787C0:
`MenuAccept(0) || ButtonAPressed(true, 0)` in a `static inline` helper was emitted out of line (map has it, called;
111 vs 93): ButtonAPressed is then called from an inline candidate (no context), but the helper's own convention
is new. As `__forceinline` the call is expanded, ButtonAPressed 0x179D0 gets the game's edge=EBX (conv SAME) and the
game's `mov [esp+0x18],ebx` this spill appears, yet 93 -> 103: an unrelated block (the case-1 fader byte stores)
then goes through a `xor dl,dl` zero register. Not kept; the same helper probably fits 0x871D0 (same expression,
aligned caller) and is untested.

Merge item (not done): FindFreeRoadNode's body as a header inline in ai/airoad.h collides with
harness/ai/b3aicar.drv.cpp's own FindFreeRoadNode stand-in (esc291/esc293 pin shape, MATCH there) and
needs IsRacerIdFree/CRacer in airoad.h; the `inline` definition in vehiclemodel.cpp links for C_vt_003B1204.cpp
as a COMDAT, so it stays.

## esc503: the score 41-45 near misses against the esc480-esc501 levers (2026-11-06)

Ten functions, re-checked in the order unresaudit -> callset -> conv verdict -> fieldcheck. None of the new
levers applies to any of them: every target's convention is SAME except 0x1C17F0, `unresaudit` lists no live
register or LEAF callee in the ten TUs, `callset.py --va` has no hit for any of the ten (the game and our
builds call the same functions), `xmmclobber`/`rocallee` show no live-across (`!`) row, and fieldcheck flags
nothing. What is left is scheduling, operand order and register naming. 0x121F80 (SetPartInertia) was already
a harness MATCH when the batch started.

- **0xBFCB0 CB3CarViewComponent::Func_BFCB0, 42 -> 40.** esc499's inline-setter form for the four orbit stores
  m_80..m_8C (`CarViewSetOrbit(&m_80, 1.0f, 9.0f, turn, 1.0f)`, which stores d[2], d[3], d[0], d[1] in the game's
  order). The game loads 9.0f into XMM1 at the if's join, before the m_88 store. Ours still loads it after
  the stores. Worse: the turn as a ternary argument (49); turn and dist assigned in both arms of an if/else (50,
  the branch flips to `jne`).
- **The order of `a + b` in the source does not choose the operand order of `addss`.** 0xBEC10 Open:
  `g_carCursorTextOffset + scale * pos[0]` and `scale * pos[0] + g_carCursorTextOffset` (CVec2 member
  operator+, named-`r` form) build the same instructions (45 both times, the same row
  diff). The game's x lane loads the global first (`movss xmm0,[0x406A60]; addss xmm0,[t.x]`) while its y lane
  loads t.y first, so the tie is decided inside the compiler, not by the source order. Treat esc337's
  "commutative tie" rows here as not reachable by swapping operands.
- **VC 7.1 moves a single-use value computed before a call down to its use after the call.** 0x1C17F0
  InitPoolView2D: the game computes `layers*0x60 + 0x10` in EDI before the CPool::Init call
  (`lea edi,[ecx+ecx*2]; shl edi,5; add edi,0x10` between the pushes) and adds poolMem after it. That frees
  ECX, so LTCG gives layers ECX (game regs eax/ecx/edx). These four spellings all compile to the same code
  (42), with the arithmetic after the call and layers in EDI: an `int bytes` local, a
  `static __forceinline int Bytes(int)` result, the byte count as an argument of a forceinline
  Init-and-return helper, and `char *poolEnd = poolMem + (..)` before the call. The same shape is open in
  the caller 0x1C6660 (nodeBytes in EDI across Init, esc293). The conv DIFF here follows from the body, not from
  the harness. Untried: a second use of the value before the call that the optimiser later deletes. The
  game's spill of a dead value in 0x1C6660 points that way.
- **0xE7A70 CB3PostEventComponent::Func_E7A70 (41).** The `short index_0` copy costs one byte
  (`movsx ebx,word` where the game has `mov ebx,dword`). An `unsigned int` copy, or the body moved into a
  `static __forceinline` helper with an int index, merges the copy with the param. `gained` then gets EBP
  instead of the param slot [esp+0x1c] the game spills it to, and the frame shrinks 0x14 -> 0x10 (118). The
  game holds one more long-lived value than our int-copy build.
- **0x1C0430 BuildUiStrip (44).** Indexed uvs (`uvs[i*2]`) bias the walked pointer by +8. The game's bias is +4,
  the same as segs. `corners[0]/corners[1]` + `corners += 2` derives a second pointer (`lea esi,[edx+8]`, 64).
  Both reverted.

## esc504: esc500 on the offline frontend: three wrappers, two stand-in homes, a dead constructor store (2026-11-06)

Report build/reports/esc504.txt; scratch build/agent_esc504/ (t.py: one TU build with per-function scores compared with
progress_before.json; sp.sh: the CSoundParams sample). 1 MATCH gained (0x156300), 0 lost.

- **esc500 case 2 from the src side, three more times.** A call written directly in a function holding a CVec2/CVec4
  local re-homes the callee's EBX param; the same call in a `static __forceinline` forwarder gives the game's register:
  - C_vt_003AC06C::Slot0 0x871D0 -> ButtonAPressed 0x179D0 (edge=EBX): `NoticeAccept()` = `MenuAccept(0) ||
    ButtonAPressed(true, 0)`, conv SAME, 57 -> 43 (0x787C0's helper had cost 93 -> 103; here it pays).
  - CExtrasSlide::Show 0x82350 -> SetHelp 0xCA090 (help=EBX): `ExtrasSetHelp(..)`; SetHelp conv SAME and Show's OWN
    conv DIFF(regs) (ours this=EBX direct, game this=EAX copied to EBX after the constant stores) became SAME too, with
    the game's 0xF4 frame: 143 -> 111. esc472's open question ("why is this EBX-direct here") was this: a callee that
    takes a callee-saved register lets the caller receive `this` directly in it; once SetHelp claims EBX, Show copies.
  - CB3SatNavComponent 0xDAED0 / 0xDB4E0 -> FeCameraSetupScaled 0x1C58A0 (pivot=EBX; the stand-in was already the real
    body): `SatNavSetupScaled(..)` at the three sites, 456 -> 444 and 1406 -> 1392.
- **"Ours ESI, game EBX" in a hand stand-in is the body's allocation, not the context.** The game's 0x828F0 pushes ESI/EDI
  for its own pointers and never writes EBX, so `this` arrives directly in EBX. The C_vt_003AC148 stand-in (one call,
  this used after it) took ESI. Two locals live across its calls take ESI/EDI and `this` lands in EBX: 0x674A0
  174 -> 145. The same on 0xD0150's eatos stand-in (one local used after three calls: this=EDI pos=EBX, conv SAME) cost
  0x8F580 640 -> 670 (+30 operand: jump displacements) and was reverted, as esc356/esc366's conv fixes in that draft.
  0xCB5F0's stand-in (caller 0x778D0) has the same shape but lives in a driver this batch could not edit.
- **Not the context.** 0xD0860/0xD0890: the game's only caller of 0xD0860 (0x7F1E0) is aligned yet passes this in EBX,
  so its call is written in an inline function; the driver's CallWidget call through a forceinline wrapper changed
  nothing (0xD0890's this is EAX in ours: the draft body's allocation, 0x3B2 of 0x4E7 bytes, inlined D1830/D1930
  copies missing). 0x674A0's missing `and esp,-8`: CONV_ALIGN_OBJ() in the body (with the SetState calls wrapped)
  does not realign either (172).
- **A constructor store in the "wrong" order = an explicit store after the constructor.** 0x156300 stored CSoundParams'
  m_46 ([esp+0x56]) before m_looped ([esp+0x55]); every other inline user stores m_looped first. Swapping the two
  stores in include/audio/soundparams.h made 0x156300 MATCH but lost 30 MATCHes in 10 of 12 sampled audio TUs
  (audio/trackaudio 41 -> 30, audio/trafficaudio 38 -> 33, C_vt_003AD188 44 -> 38, audio_005/006/007/009/011, vehicleaudioai; every
  loss is a score-2/4 byte-store swap): reverted. `params.m_looped = false;` written in PlaySound after the position
  (the constructor's store becomes dead, the explicit one is scheduled after m_46): MATCH. So when one user of a
  shared inline constructor stores two fields in the other order, look for a redundant explicit assignment in that
  user before touching the constructor.
- **Shared leftover.** 0x871D0 and 0x787C0 both expand SetMode(0) as `mov esi,eax; ... lea eax,[esi-1]` (old mode
  copied, switch index from the copy); the matched SetMode(0) users 0x14860/0x14D80/0x67880/0x6C280/0x8D790 use
  `dec eax`. The jump tables have five equal entries in all of them; the cause is still open (0x871D0's 43 is that
  4-byte difference plus the jump offsets after it).

## esc505: two loads of one field the game does not CSE; LICM of a bound behind a real body; stand-in register roles

Re-attack of eight 100-106 near-misses with this week's levers (0x1A6A30, 0x1A8640, 0x1645A0, 0x164AD0, 0x1C35B0,
0x2AF10, 0x13D10, 0x7B970). Three moved, no MATCH changed (trafficmodels 45, race/crashcamera 30, screens/filmmenu 0 before and
after).

- **The game reads one byte field twice (`cmp byte [esi+0x18],4` and `movzx edi,byte [esi+0x18]`) where ours loads
  it once into AL:** the two reads go through DIFFERENT ACCESS PATHS in the source. FlushLink 0x1A6A30:
  `CLinkEvent *ev = &sch->events[i]; int c0 = ev->type; int mask = ((sch->events[i].type != 4) - 1) & 0xB;`. VC's
  CSE works on the expression tree, so `sch->events[i].type` does not merge with `ev->type`, although both
  compile to the same `[esi+0x18]`. 101 -> 13. Forms that did not work: mask written inside the argument list (85),
  a `tm` local, a `for` loop, a ternary (all 99-143). This is the opposite of esc485/esc503, where the compiler CSEs
  across spellings of an int value. Here the spellings differ in the address expression, before value numbering.
- **A stand-in for a float-returning register leaf must clobber EAX when the game's body writes it.** CDistancePath::
  ParamAt 0x19E160 (this=EAX, result XMM0) counts down in EAX (`dec eax` at 0x19E1AA). Our stand-in wrote only
  XMM1/2, ECX and EDX, so FlushLink kept the path pointer in EAX across the call, where the game reloads it from its
  slot (`mov eax,[esp+0x24]` after the call). `__asm { xor eax, eax }` in the stand-in: 13 -> 7. leafclob.h has no
  CLOB_EAX because EAX is usually the return value; for a float return it is a plain caller-saved register.
  xmmclobber.py's `--gp` mode covers only ECX/EDX, so check the game body for EAX writes yourself. RunLink 0x1A6070
  (the other caller) stays at 246.
- **A loop bound the game loads once after the outer guard = the member itself in the inner condition**, not a
  local read before the loop. LTCG knows the real FlowSegDist body writes only its out params, so LICM hoists
  `m_numEntries` to the preheader of the pair loop (game: `mov ecx,[ebx+0x1030]; mov [esp+0x28],ecx` after `test
  edi,edi; jle`). Func_1645A0 0x1645A0 `j < m_numEntries`: 104 -> 90. The same hoist does not happen when the
  callee is an opaque stand-in: check that the callee is a real body before you try it.
- **Stand-in register roles from the caller's side (esc482 recipes, applied to a driver):**
  - **EDI.** Refresh 0xD3AF0 takes this in EDI in the game. A stand-in that keeps only `this` live across its
    clobber call gets ESI. Add a second value live across the call (`int keep = g_feSink[5]; ... g_feSink[7] =
    m_0c + keep;`): it takes ESI and `this` lands in EDI.
  - **EAX/ECX.** In SetText 0xC9240, storing `style` alone first gives it EAX and `this` ECX. `style + (int)this`
    gave the reverse. A shift count put style on the stack (41).
  - **Result.** OpenClassMenu7B970 0x7B970 went 101 -> 33 with no source change: the screen copy from EAX into
    ESI and the EDI-held constant 3 that the old note blamed on the body came from the Refresh stand-in.
  - **Lesson.** When conv lists DIFF(regs) on a callee, fix it before you read the body's register differences.
- **Ties recorded (no lever found):** FlowQueryCb 0x164AD0 (the game reads the kind byte in each guard; an inline
  `FlowIsRacer(car)` helper still hoists the one load: 129 vs 105). SyncSnapshotToSession 0x2AF10 (a/b int locals
  in the indexed form: 123-128 vs 108). ToMatrix 0x13D10 and FeDrawAnchoredRect 0x1C35B0: register allocation
  only, with the source order equal to the game's computation order. Store order of adjacent byte flags in 0x7B970
  does not follow source order.

## esc506: escaped globals reload after member stores; a shared pointer local lets VC cross-jump store tails

Re-attack of ten 106-114 near-misses (0x53ED0, 0x175390, 0x1C8510, 0x19AAC0, 0x393C0, 0x13F840, 0x4F220,
0x1C8F70, 0x21A50, 0x720B0). 0x21A50 already matched at the start (someone matched it before this round). Four
moved; no MATCH changed (hud/crashstyle 3/6, hud_010 5/7, world/markerboard 0/1, C_vt_003AC044 2/6, render2d/viewfrustum 0/1 before and
after; sibling NONMATCHING scores 0x542D0 23, 0x4F520 11, 0x4F020 115, 0x717B0 426 unchanged).

- **The game loads a global AFTER a run of stores through `this`, ours hoists the load above them = the global's
  address escapes in the game.** Under LTCG a global whose address is never taken cannot alias any pointer
  store, so VC is free to schedule its load early. In the game the global escapes somewhere, so the load stays
  behind the member stores. Fix it in the driver: `void *volatile g_escX = &g_x;`.
  - CB3HUDCrashStyle::Update 0x4F220: g_padTime (0x4AE200) after the `m_size = root->size; m_centre = root->pos`
    copies, 22 -> 14.
  - CB3HUDPos::Init 0x53ED0: g_textBank (0x4D532C) after the `m_totalText`/`m_posText` stores, 106 -> 98.
  - Escape only the global the game visibly orders after a store. Escaping g_hudGridRight/Left in 0x53ED0 as well
    cost 98 -> 131. This is the load-side companion of R8d (2), where an escaped global the game never writes
    changes XMM allocation.
- **One `T *p = m_ptr;` local shared by a tail that writes `p->a` then `p->b` let VC cross-jump an earlier
  arm's identical store into this tail.** 0x4F220's final `counter->size = ...; counter->pos = ...` became a
  jump target for the pulse arm's `root->pos` store and epilogue (game: that arm keeps its own stores and
  `ret 4`). The game writes `CVec2 size = m_size * scale; m_counter->size = size; m_counter->pos = m_centre -
  size * 0.5f;`. Two things show in the disassembly: m_counter is reloaded after the size store (`mov edx,
  [edi+0x24]` twice), and the size comes from a local, not from re-reading `counter->size`. With that source
  the tails differ and nothing merges: 113 -> 22. Signature to look for: ours has `jmp` to a shared store+epilogue
  where the game has the stores, the pops and the `ret` inline in both places.
- **A pointer the game re-reads after an inline-asm or pointer store = spell it out in the source at that use.**
  CModelLight::SetColour 0x19AAC0: `-up` (the asm sign-mask negation through `[esp+8]`/`[esi]`) is a store
  through a pointer, and the game reloads `*(SLightPose **)this` (`mov ecx,[ecx]`) right after the first one. A
  `pose` local stays in its register in ours, so corner[2] now re-reads the pointer as corner[3] already did:
  108 -> 99. A `CVec4 pos` copy for the first three corners was worse (128).
- **0x720B0: flip the source until the branch layout and cmp order match.** The game tests `flags == 0` first
  (`jne` to the `or`, fall-through to the `and`) and compares `cmp ebx(mask), esi(next)`. Writing `if (flags ==
  0) next &= ~0x100; else next |= 0x100;` and `mask == next`: 114 -> 106. What is left is register allocation:
  the game keeps flags in EBP (frame 0xc), ours spills it (frame 0x14). Declaration orders of flags/mask/old
  gave 105-106.
- **Not levers (recorded so nobody repeats them):**
  - 0x1C8F70's load-ahead scheduling (the game loads r, g, b into XMM0-2 before the first store into the colour
    temporary) is not aliasing. A union {SColour4; __m128} temporary with no address taken (111, the same) and a
    by-value 4-float forceinline setter (111) both left it unchanged.
  - 0x175390: address-taking pt/link in dead code changes nothing (VC drops it before the alias flag is set).
    Volatile pointers to them: 128.
  - 0x13F840: src indexed by g instead of the pointer walk: 115.
  - 0x53ED0's frame (0x58 vs 0x48) does not respond to removing the width/texScale/pool locals or reordering the
    declarations (98-198). Ours bins view, pool and Lerp's pb/t/pa into 8-byte slots shared with CVec2
    temporaries; the game packs them as consecutive dwords at 8/c/0x10.

## esc507: score 115-129 re-attack: slot-sharing blocks, a stand-in's shift count, memory-form reads (2026-11-06)

Ten functions; 0x1D4C0 was already a MATCH (stale score list). No MATCH change (per-function compare against
build/progress.json before the round). Five functions moved:

- **Frame too big by whole CVec2s = locals of two phases in one scope.** CB3HUDTakedowns::Init 0x59D20 (esc457:
  game frame 0x18, ours 0x28): the bar's `size`/texScale locals and SetText's pivot/pos each in their own `{ }`
  block share stack slots like the game (pivot at +0xC, pos at +0x14 in both): 115 -> 87, every `!s` row gone.
  Look for this whenever the game's `sub esp` is smaller by 8/16 and the locals have disjoint lifetimes.
- **A stand-in's register param decided by an opaque body: give it the real operation.** CFlowTimer::Start
  0x15D090 takes i170 in ECX because the real body (camera/blendcamera.cpp, MATCH) shifts by it
  (`1ui64 << i170`, R3 shift count = ECX); race/playerflow's stand-in had `g_fp64()` there and got EDX. With the shift
  (plus an opaque call after it) conv DIFF(regs) -> SAME, 0x167150 120 -> 119; then the body: the game's early
  `return false` blocks, the type test and the len subtraction re-indexed through `Keys()[index]` (separate
  access paths keep the byte load and the index re-read, esc505), and the last argument a byte-typed local
  (`(unsigned char)flags & 0xF0`, the game's `mov dl, byte`): 70.
- **Write the game's memory form when it re-reads a field after a store.** CTexAnimator::Update 0x19B1E0: the
  pingpong step written on `anim->current`/`anim->direction` directly (no `cur`/`dir` locals) gives the game's
  unthreaded else-if test (`jl` to the second test, not past it) and the `movsx edi,[esi+0x10]` reload at the
  join (124 -> 108). A shared `hold` local stored once (`hold = 1` before the delay store) gives the game's
  `mov al,1 ... mov [esi+0x12],al` (78, 73) and `g_texAnimTick = 0` before `g_texAnimPhase++` the store order
  (54). Left: ours cross-jumps the non-pingpong FrameHold tail into the pingpong one by swapping registers;
  the game keeps both copies. Neither a naked atol stand-in with XMM clobbers nor a swapped mulss operand
  changed it.
- **A global read into a local at the top is hoisted into an XMM register across calls.** 0xE68F0 read
  g_fe_571A14 into `centre` at entry; ours then kept it in XMM3 across three calls, the game loads it where the
  anchor is built (0xE6A33). Reading the global at the use: 120 -> 103.
- **Not levers (recorded):** 0x1C8870 (TexProjection: the game loads cam.row[2] twice): a `rows` pointer copy
  (121, the same) and CVec4 operator form for c0 (136). 0x14F690: reading `seed[0]` instead of `m_randA` after
  StepSeed (139, esc147's value). 0xF68E0 SetText: the game homes text in ESI and pivot in EDI with pos on the
  stack, ours pos in ESI and text on the stack (R3: pos has two uses after the call, text one): not tried
  further. 0x6D4C0/0x6DD70: the game keeps the constant 1 in EBX for `m_done = 1`, `|= 1` and the 0x13A8 store
  and does load/or/store on 0x1330 (seven `|= 1` sites in flow/gamelobby share that form); lead only.
- harness/common/leafclob.h has `CLOB_EAX()` now (esc505's `xor eax,eax` for float-returning leaves).

## esc508: default-then-override floats swap XMM homes; arm-local returns; call-free clobber stand-ins (2026-11-06)

Re-attack of nine 131-144 functions (gameplay first). 0x159060 MATCH, 0x1CC910 131 -> 34, 0x114910 131 -> 97.

- **`float r = K; if (c) r = expr;` vs `if (c) r = expr; else r = K;`.** PlaceEmitter 0x159060: the game
  compares `hi != 0.0f` against the hoisted 0.0 in XMM1 and loads 1.0 into XMM1 only AFTER the `ucomiss`
  (`ucomiss xmm2,xmm1; movss xmm1,[1.0]; lahf; ...; movaps xmm0,xmm1; jnp`). With the default-initialised
  form the 1.0 load was hoisted above the compare, occupied XMM1 and pushed the shared 0.0 into XMM2 for the
  WHOLE function (15 regalloc rows from the entry on, plus hi/lo one XMM register higher). Writing the
  default as the `else` arm gave MATCH (21 -> 0; the five other spellings tried, `0.0f != hi`, `ratio / hi`,
  a `const float one`, int/double literals for the zero stores, scored 21-28). Rule: when a function's
  hoisted 0.0 sits one XMM register higher than the game's from the start, look for a float local
  initialised to a constant and conditionally overwritten, and move the constant into an else arm.
  Not a universal lever: the same swap in StartVoice 0x1CC910 (and StartChannel 0x1CAE30's old note) has
  no such local; its `level <= 1000` and volume clamps as ternaries changed nothing (34).
- **Arm-local return in a switch.** The game's case 2 of 0x159060 is `test byte [edx+0x31],8; jne body;
  pop ebx; mov esp,ebp; pop ebp; ret 0xc` (its own epilogue copy after the flag test), while cases 0/1/3 go
  through `setne al; cmp al,bl; je exit` on the bool. Source: `case 2: if (flags & 8) active = true; else
  return; break;` (47 -> 21 with the next item; `if ((flags & 8) == 0) return; active = true;` stayed 72).
  The `bool active = false` + `if (active == false) return;` also gives the game's `xor ebx,ebx` shared zero
  (reused for the zero18/b44-46 stores) once case 2 is an if-statement instead of `active = (f & 8) != 0`
  (123 -> 72).
- **Copy a stored value right after its store.** `p.volL = a*s; p.volScale = p.volL; p.volR = b*t;` gives
  the game's `movss [volL],xmm0; movss [volScale],xmm0` before the volR product; `volScale = volL` written
  after volR made the compiler compute volR first (72 -> 46; with the switch fix 21).
- **Behaviour fix 0x159060:** the busy query is `RwSoundHandleBusy(voice->m_handle)` (0x159083
  `mov eax,[edx+0x14]; push eax; call 0x20BD20`); the draft passed the voice to an undeclared
  `IsVoiceActive` (which would also have stayed unresolved in the final link).
- **Call-free stand-ins with the game's clobber set keep a hoisted constant alive (xmmclobber MORE!).**
  0x114910: the game loads -1.0f into XMM2 before `if (old->m_114)` and uses it after CTrafficCar::Unlink
  0x1A06F0 and CTrafficRoute::Clear 0x1A0600 (stopDistance) and again for `m_11C = -1.0f`; our opaque
  `g_clob()` stand-ins clobbered every XMM so the constant was reloaded per use. Bodies that write memory
  through `this` and clobber only what the game's do (`CLOB_ECX(); CLOB_EDX();` for Unlink, plus
  `CLOB_XMM0()` for Clear; conventions unchanged, CONV_STACK_THIS for Unlink) took 120 -> 97 with every
  other surfaces score equal or better (0x111750 and 0x115130 lower than scores.tsv). esc416's real bodies
  had failed here because our Clear compiled with this=ESI; the clobber-shaped stand-in avoids that.
- **Use the matched copy of an expanded member.** entitytable.cpp's hand-ordered ResetRouteFields (the
  expanded CTrafficCar::Reset 0x1A0940) used `m_flags &= 0xE2` (RMW); the game reads the flags byte first
  (`mov dl,[eax+0x4b]` right after Clear) because Reset's matched body in trafficsystem.cpp keeps
  `unsigned char flags = m_flags & 0xE2;` and stores it mid-way; copying that body verbatim: 131 -> 120
  (store order then also equal).
- **StartVoice 0x1CC910 131 -> 34:** a `CSound *snd = params->m_sound` local (the game does not reload it
  after the `v->cue` store; 89), NextChannelSerial() (the game's `mov ecx,eax` serial copy; alone 121, it
  flips the groupVol XMM3 home and the pitch product's operand order) and the product as two statements
  (`level = g_streamBaseVolume * level; level = level * v->frequency;`): together 34. The three changes
  interact; scoring each alone misleads (variants.py's differing-line count disagreed with the score twice:
  read `score` in the .out files). Escaping g_channelSerial (esc506) was +1: the game's global store sits
  early because of the copy, not an escape.
- Not reached (budget): 0x111340 (BindMgrObj 0x1069C0 stand-in DIFF(regs): the game's aligned body copies
  part EAX->EBX and car ECX->EDI; an aligned local made the stand-in take ebx/esi/edi directly (249), an
  aligned Func_109270 stand-in with the game's stores gave esi/edi + ret 8 (156); its real body MATCHes in
  src/vehicle/rigidbody.cpp, so a shared real-body header is the next step), 0x10A490, 0x15A030,
  0x14FB0, 0xD3060, 0xCD5E0.

## esc509: induction bases, arm placement, and stand-in `this` homes (scores 145-173)

Nine functions re-attacked; five improved, none matched, no MATCH lost (per-TU progress.py comparison).

- **Reference locals hide index folding (0x116E30 DrawCollisionTris, 145 -> 119).** The game addresses the
  pending triangle as `lea ebx,[edx+edx*2+0xc]; shl ebx,2` = `(3t+4)*12`: `CDebugTriList::v` sits at +0x30 of
  CDebugDisplay::tris, i.e. 4 points, and VC folds it into the index. `CDebugTriList &list = tris[slot];
  &list.v[t*3+j]` gives `slot*0xd84 + this + 0x30` as a separate base. Write `&tris[slot].v[t*3+j]` directly.
- **Invariant stores after the loop guard (0x116E30, 119 -> 96).** The game stores colour.g/a = 1.0 after the
  `jbe` guard of the outer loop. A `for` loop with the stores before it gives them ahead of the guard, stores
  inside the loop stay inside (156), a `for` under `if (numTriCars != 0)` 160, `if (n != 0) { do..while }` 98
  (je instead of jbe), `if (i < n) { stores; do { .. } while (i < n); }` 96. Left: the game spills the
  first inner loop's k to [esp+0x2c] (all slots 4 higher); k declared once per car: no change.
- **A named field pointer becomes the induction base (0x155FD0 CProximityAudio::Update, 170 -> 102).**
  The game walks the racer pool on `edi = racer+0x40` (the WorldSectionAt argument) with the car at
  `[edi+0x2400]` and the active byte at `[edi+0x11ae]`. Ours based it on the car field (first access).
  `const CVec4 *pos = &rv->pos;` used for WorldSectionAt, both ray adds and both PlaySound copies moves
  the base to the position (conv unchanged). A racer pointer walked with `rv += stride`: 169; pos as the
  primary pointer with rv derived from it: 170.
- **A `||` arm placed after the return (0x1888F0 CEnvironment::LoadStep, 173 -> 86).** The game tests
  four track ids then `m_A4`, and its `jne` jumps to the SetFlareTextures arm placed after the function's
  `ret`. Splitting `|| m_A4 == 0` into `else if (m_A4 == 0) m_13C = false;` gives the same layout (89);
  path[0x100] scoped to the case-2 block 88 -> 86 in the full TU. Negating the whole condition (175) and a
  goto (175) had not done it.
- **Switch layout from a `sub/je/dec/jne` chain (0x69210 C_vt_003AC1F4::OnMessage, 145 -> 90).** `if
  (m_mode == 0) .. if (m_mode != 1) return;` gives `test/jne`; `switch (m_mode) { case 0: ..; case 1: ..;
  default: return; }` gives the game's `sub eax,ebx; je; dec eax; jne`. The game's OpenDetail arm (b == 0)
  sits after the b == 3 path: write `if (b != 0) { .. } OpenDetail(..)`. Left: the game's `and esp,-8;
  push ecx` frame with a `this` spill. The W4A stand-ins in harness/frontend/flow/w4a_align.h no longer
  bring it: their CVec2 frames are plain EBP frames with no `and esp`. Calling OnMessage through a
  `CState *volatile` and adding W4A_NEEDS_ALIGNED() to HarnessEntry changed nothing (both reverted).
- **Stand-in `this` home (0x2C140 DrawNearTrafficBounds, 155 -> 140).** conv verdict DIFF(regs): the
  CLine3D::Draw stand-in got `this` in ESI, the game's has EDI (the real 0x14090 uses ESI for a local of its
  own). The shared vehicle stand-in shape (`for (int k = g_count; k < 3; k++) g_fp();` before the
  a/b accesses) puts the counter in ESI and `this` in EDI: conv SAME. Left: red's frame slot. All 24 orders of
  the four outer declarations give 140, so VC's slot order here does not follow declaration order. red
  declared inside the loop: 176.
- **No-ops (compiler ties).** 0x1C0BD0: swapping the operands of the two sc products, sc as a ctor
  (249), `corners[j] * sc` all give exactly 146; the remaining difference is slot assignment of the
  product temps. 0x19D400: one expression, `+=` twice, three inline helper shapes, C-first order, u/v
  locals all give 168 or worse (the game numbers B=XMM1, C=XMM2, A=XMM3).

## esc510: real callee bodies from other TUs; per-case re-reads off the table row; XMM-clobbering string leaves (2026-11-06)

- **A matched callee from another TU as a harness file (CarMgrFind 0x111340, 144 -> 48 -> MATCH).** The
  driver's sink stand-in for BindMgrObj 0x1069C0 had conv DIFF(regs). harness/vehicle/entitytable.bind.cpp now
  holds the real body (copied verbatim from src/vehicle/rigidbody.cpp with its private structs; its own
  callees come from the existing stand-ins: Func_109270, the real CHull::MakeBox via entitytable.crashobj.cpp,
  CVehicle::Func_109BB0). Conv SAME, same size (0x339), and 0x111340 went 144 -> 48 with no source change.
  Including the whole rigidbody.cpp was not an option (its other definitions collide with surfaces
  stand-ins); a copied body is enough when its callees already have stand-ins. Other surfaces scores did not
  move (0x111750 44, 0x114910 97, 0x114730 159, 0x115130 604, 0x120BA0 24).
- **Per-case re-reads through the table row (0x111340 48 -> MATCH).** The game reads `kind` (movzx: the field
  is `unsigned char`) and `part` (movsx word, again in each case) off `m->objs[idx]` (`[eax+0xD363A]`,
  `[eax+0xD3638]` with eax = row base) while it reads `m_target` off `obj` (ESI). So the source spells
  `m->objs[idx].m_kind` / `m->objs[idx].m_part` per case, not a `short c0 = obj->m_part` local; the same
  object reached through two expression trees gives two address bases (the esc505 CSE rule again).
- **String leaves that clobber every XMM register (LayoutTexts 0xCD5E0, 143 -> 116).** The game's
  IntToWStr 0x1B2EF0 is a leaf with no XMM instruction, but its caller spills `x` to [ebp-0x10] around the
  call and loads 0.7/1.2/2.0 per iteration; our real-body stand-in let LTCG keep x in XMM4 and hoist three
  constants into XMM5-7. CLOB_XMM0..7 in the stand-in gives the game's spill. Same family as esc186's
  Utf8ToUnicode (a real body without XMM clobbers cost 0x5A640 6 -> 40): treat the cg1 string helpers as
  clobbering XMM0-7 whatever their body says (xmmclobber.py compares bodies and does not flag this).
- **esc501's forwarder for a scratch-register param (0xCD5E0).** IntToWStr took dst on the stack in ours
  (conv DIFF); `static __forceinline IntToWStrFwd(dst, value)` in the src file gave dst=EAX, value=ECX (conv
  SAME). On its own it scored 133 (worse than 116); with s_columns walked by a pointer (`const float *col`,
  the game's `[ebp+8]` slot compared with 0x397280: 85) and `yB` computed before the pivot CVec2s (79) it is
  kept. Left: the callee-saved homes swap (game this=EBX, pushed first).
- **Verbatim Reset body in traffic/trafficvehicle (Update 0x1A6B40 93 -> 76).** esc508's lead: traffic/trafficvehicle's
  ResetRouteFields was the hand-ordered `m_flags &= 0xE2` form; the matched ResetCarFields body (flags read into
  a local first, stored after m_0C) took Update 93 -> 76. It is Update's helper, not UpdateTrailerPosition's
  (0x1A8640 stays 103; dropping its CONV_EXPOSE(m) gives 458).
- **No-ops.** 0x15A030: a d2 copy, a block around the first Length, `dist = d2.Length(); dist = d2.Length();` all
  134; Sqrt(LengthSq) 209; a pointer 155. 0xD3060: the member arrays in place of the `spr` base, `&m_a[row] + 3`
  all 132 (ours keeps the m_f row as the induction base, the game m_b); label/value/bar as value locals 350-382.

## esc511: W4A "drift" was an inline forwarder hiding a W callee; first-copy tails need if/else chains (2026-11-06)

- **W4A_NEEDS_ALIGNED() did not drift.** harness/frontend/flow/w4a_align.h is unchanged since wave 4 (eeaa4bb3)
  and still gives the flow states their provider frames: of the 20 W4A-driver TUs, every function whose game
  prologue has `and esp,-8/-16` also has it in our last build (e.g. 0x6F900, 0x6EEE0, 0x692B0, 0x68D00 MATCH;
  0x64580, 0x6B920, 0x6C410, 0x6D100, 0x6D4C0 NONMATCHING but with the frame). Only 0x69210 had lost it.
- **Cause at 0x69210: esc54_names2 (2cafa9a3) made CChoiceView::Show an inline forwarder to ChoiceViewShow
  0x89950** (include/frontend/flowscreens.h). The provider decision counts aligned (W) callees before inlining
  (esc97), so the W stand-in behind the forwarder stopped counting: OnMessage lost `and esp,-8; push ecx`, and
  its W stand-ins (OpenDetail, ChoiceViewShow, W4aAlignedLeaf) realigned themselves instead (`push ebp; mov ebp,
  esp; and esp,-8`). esc54_names2 checked only that no MATCH was lost; 0x69210 was NONMATCHING, so the drift
  went unnoticed until esc509. Calling `ChoiceViewShow(&ChoiceScreen(), mode)` directly brought the frame back
  (90 -> 41). Here two direct W callees (OpenDetail + ChoiceViewShow) were enough; R7b's ">= 4" is not universal.
- **Tree-wide frame scan** (build/agent_esc511/framescan.py: every NONMATCHING target whose game prologue
  realigns and ours does not, or the reverse, from the last harness builds): 18 rows, all with notes that
  already say the frame differs (0x674A0, 0xA4CB0, 0x96520, 0x54700, 0x1AE340, 0x81140, ...). None of the six
  notes that claim "frame matches" (0x174740, 0x156F20, 0x1C5330, 0x88CF0, 0xC6720, 0x17D1F0) is in the list.
- **Rest of 0x69210 (41 -> MATCH).** (1) The OpenDetail stand-in needed game-shaped callees to get a=EAX b=EBX
  (a noinline callee taking a constant pointer, as the game's 0xD3AF0 with EDI = 0x5509AC, plus a (a, b) callee
  and a switch on a); esc363's call-free forms gave a=ESI b=EDI at best. (2) The shared `xor ebx,ebx` zero
  (`cmp eax,ebx`, `sub eax,ebx`, `push ebx`, `mov [edi+0x18],ebx`) comes from one `ChoiceViewShow(.., 0|1);
  m_mode = 0; return;` per arm (ENTER and case 1), which the compiler tail-merges. A `mode` variable with a single
  call after the switch gives `test eax,eax` / `sub eax,0` and no zero register (26).
- **0x64580 149 -> 85.** The ENTER arm's FlowPickNext() reached by `goto pickNext` (or written as its own
  `FlowPickNext(); return;`) was merged at the later copy; written as one `if / else if / else` chain with no
  return in the arms, it cross-jumps back into case 2's copy, where the game has it (esc108's rule applied
  across switch arms). The 0x31/0x32 tails did not follow: both dev tests as if/else chains (either polarity)
  stayed at 85.

## esc512: which string leaves count as XMM0-7 clobbers for their callers (2026-11-06)

Report build/reports/esc512.txt; scratch build/agent_esc512/ (fwdscan.py: for every game call to an LTCG callee
whose transitive write set leaves some of XMM1-7 alone, whether the caller keeps an XMM value live across it).

- **It is per function, not per module or body.** The fwdscan count of call sites where an XMM register is
  defined before the call and read after it without a write (the caller kept it), per callee: IntToWStr
  0x1B2EF0 0 of 29, Utf8ToUnicode 0x1B2C60 0 of 14, ValueDBMakeKey 0x1AEEB0 0 of 82. The same callers keep
  XMM values across other callees: 0xCD5E0, 0xD77A0, 0x5A010 and 0x4FA10 keep XMM4 (0x5A010 XMM4-6) across
  CHudSprite::SetFontText 0x1C1B20 (writes XMM0/1/3); CFeTexDict::Alloc 0x1C6850 is kept across at 74 of 213
  sites. Utf8ToUnicodeChecked 0x1B2CE0 is in the same source file as Utf8ToUnicode, is also a leaf with no XMM
  instruction, and IS kept across: 0xBC4F0 keeps XMM6/XMM7 over its three calls (0xBC796, 0xBC82B, 0xBC905;
  read at 0xBC7DC/0xBC7EB). Both helpers take register params (dst=EAX), so LTCG compiled them, and neither calls
  anything, so a non-LTCG CRT callee is not the reason. So "every cg1 string helper" (esc510) is too broad.
- **Likely cause: the helper was a header inline in the game (R6b/esc31).** The callees that are never kept
  across are the known out-of-line COMDAT copies of header inlines: CVec4::operator= 0x116A0 (0 of 90),
  CMatrix::operator* 0x116E0 (0/61), CVec4::Normalise 0x11640 (0/58), TransformPoint 0x13CA0 (0/50), Max 0x11510
  (0/32), CVec4::Dot 0x13C60 (0/30), Min 0x114E0 (0/15). esc31 showed that callers treat a COMDAT copy as
  clobbering every scratch register. This is a lead, not a proof: moving IntToWStr/Utf8ToUnicode into
  cg1/wstring.h / cg1/unicode.h as `inline` (src keeps HEADER_INLINE) would test it, but it risks expansions
  at call sites that the game calls, so it was not tried. The fwdscan pattern (0 of N with N >= 10) is a cheap
  game-side test for "this callee was a header inline" that needs no harness build.
- **Harness hook.** src/cg1/string/wstring.cpp and unicode.cpp now end IntToWStr / Utf8ToUnicode with
  `CG1_STR_CLOBBER();`, which is empty unless the harness file that includes the source defines it first:
  `#include "common/leafclob.h"` then `#define CG1_STR_CLOBBER() CLOB_XMM_ALL()` (new in leafclob.h: XMM0-7
  only). Per TU (`--score all`): C_vt_003AB4C8 0xEF600 455 -> 450 and C_vt_003AB500 0xE68F0 103 -> 90 (the
  stubs' leaf IntToWStr) were kept. Neutral, also kept: C_vt_003ABED4, C_vt_003ABEE4, C_vt_003AB538, widgets/crashtallysprites,
  and hud/hudscore's Utf8ToUnicode. Worse, so not defined there: C_vt_003AB480 0xC4AC0 196 -> 207, widgets/recordlist
  0xEAC60 437 -> 478, hud/hudscore's IntToWStr 0x585B0 185 -> 190. ValueDBMakeKey with the same clobber in
  vehicleaudio was neutral and was reverted. Most other IntToWStr/Utf8ToUnicode stand-ins already end in an
  opaque `g_*Clob()` call, which already clobbers everything.
- **0xE68F0 after the change:** storing invSize after its products as locals scored 104, and after the pos
  store 125: left at 90.

## esc513: esc54_names2 forwarder audit; two other ways to lose a provider frame (2026-11-06)

- **Forwarders esc54_names2 (2cafa9a3) added:** CChoiceView::Show -> ChoiceViewShow, CExtrasList::Close ->
  ExtrasListOpen (flowscreens.h), CFeObject::Reset -> CFeFade::Reset (onlinemodeglobals.h), CHudView::Reset -> CSpriteView::Reset
  (hudwidget.h), CTrafficRoute::GetFrame -> CTrafficCar::GetFrame (trafficcar.h), CVehicleAudioMgr::UpdateCommon /
  InitCommon -> CVehicleAudio (vehicleaudiomgr.h), CPlayerCar::Func_11F890 / Func_1204C0 -> CVehicle (playercar.h).
  Their callers in src/ are all MATCH except 0x135900 (vehicleaudioai, 40: calling
  `((CVehicleAudio *)this)->UpdateCommon` directly was neutral, the ECX/EDX swap is not the forwarder). None of the
  13 esc511 frame rows (0x1AE340, 0x674A0, 0xA4CB0, 0x96520, 0x54700, 0x76110, 0x769F0, 0xD0890, 0xFAE00, 0x44170,
  0x118E60, 0x123000, 0x18CBC0) calls one; the eight A16 rows are functions that hold their own CVec4 objects, which the
  provider count does not decide. So 0x69210 was the only casualty.
- **A dead-double W stand-in does not always count toward a provider.** 0x674A0 FlowOptionsResult (game `and esp,-8`;
  calls 0x828F0 and 0x82FC0, both realign16) had CONV_ALIGN_OBJ in a forceinline helper plus `ALIGN_NEED()` in both
  stand-ins and no frame. With `W4A_NEEDS_ALIGNED()` (a named CVec2 whose address escapes + a call to the shared
  W4aAlignedLeaf) in the 0x828F0 stand-in alone, the frame came back (145 -> 87; in both stand-ins also 87, so the
  0x82FC0 one keeps ALIGN_NEED). Without the self object it is gone again (145): self + one W4A callee, two W, as at
  0x69210. Then the case 76/77 arms placed before case 65 (the game's block order: 87 -> 17) and the
  `g_raceMusicId` store written once before the `mode == 5` test (low dword stored first: 15). Left: 0x82FC0's stand-in
  takes `this` in ESI where the game passes EAX and copies it to EDI; a call-first body, a CVec4 local (dead or
  escaping) and a local live across the calls all kept ESI.
  It did not carry over: 0xA4CB0 with W4A in its SelectRoom/ListBuddies stand-ins got the frame's prologue but went 198
  -> 302 (as esc97's CONV_ALIGN_NEED self did, 296), and Activate 0xA4900 lost its MATCH: reverted. Writing one
  FeSetPrompt there as FE_SET_PROMPT_DIRECT (esc97) was neutral (198).
- **A direct call from HarnessEntry makes the target aligned-entry.** 0x54700 CB3HUDPrimaryMessage::Refresh (game
  `push ebp; mov ebp,esp; and esp,-8`, CVec2 locals, callers: Update 0x54B20 only, reached through the vtable) came out
  `push ebp; mov ebp,esp; sub esp,0x30` with no `and` while the driver called `g_strike.Refresh()` and
  `g_strike.Update(dt)` from HarnessEntry. Dropping only the Refresh call changed nothing; calling Update through
  `CB3HUDPrimaryMessage *volatile g_strikeV` (a real virtual call, no direct edge) and not calling Refresh gave the
  frame (413 -> 354, every other function in strikeout unchanged, 13 MATCH kept). Keeping the direct Refresh call with
  the virtual Update call: 413 again. The same change did not help 0x1AE340 (BeginFrame/BeginReplayFrame moved into a
  plain noinline helper: 233, reverted): there the harness frame is an EBP frame too, so look for another aligned caller.

## esc514: `extern inline` in the owning module: a COMDAT callee at its own place in the module (2026-11-06)

Report build/reports/esc514.txt; labs build/agent_esc514/lab*.cpp (LabCaller keeps x*0.7 and x*1.2 across two
IntToWStr calls; T56 thresholds).

- **esc512's lead holds: a COMDAT copy is clobber-all for its callers.** Same IntToWStr body, three definitions:
  plain `__declspec(noinline)` (lab1): the caller keeps both products in XMM0/XMM1 across the calls; `inline`
  called out of line (lab2, also without the T56 line, lab5) or `inline __declspec(noinline)` (lab4): both
  products spilled to `[esp+8]`/`[esp+0xC]` and reloaded; `__forceinline` (lab3): expanded. IntToWStr itself
  MATCHes in every out-of-line form.
- **But IntToWStr was not a header inline in the game.** A header inline's copy goes to the first module in link
  order that calls it, ahead of that module's own functions ("Header inline functions" above). 0x1B2EF0 sits in
  the middle of string/wstring (after WStrNCat 0x1B2EA0, before 0x1B2F90), and its 65 call sites start at 0x1A28F, far
  earlier in link order; Utf8ToUnicode 0x1B2C60 likewise sits between 0x1B2B90 and 0x1B2CE0 with callers from
  0x1417F. Neither is called from its own module.
- **`extern inline`, defined only in the owning .cpp, gives both.** lab9a (`extern inline` in its own file, the
  caller's file sees a plain declaration): the copy is emitted although nothing in its file calls it, the
  caller treats it as clobber-all, and the function stays at its textual place in its module. A plain `inline`
  there (lab6a) or `inline __declspec(noinline)` (lab8a) is not emitted at all (LNK2001); `extern inline
  __declspec(noinline)` (lab7a) works like `extern inline`. So the game's wstring.cpp / unicode.cpp most likely
  defined these two `extern inline` (or inline with something forcing emission); no header move is needed.
  A header move would also have collided with every harness stand-in that defines IntToWStr itself
  (online_standins.h, widgets/crashtallysprites, hud/hudscore, inttowstr_leaf.h, ...).
- **Corrected by k2t (2026-12-24): Utf8ToUnicode 0x1B2C60 is a plain function.** 0x8BFF0 keeps XMM0 across its call
  (0x8C0F9) and 0xA1AC0 keeps XMM0-6 (0xA1F93), which esc512's "0 of 14 sites" had missed; as a plain function 0x8BFF0
  goes 86 -> 33 in the whole-program link and 0xA1AC0 matches there. IntToWStr stays `extern inline`. The text below is
  the state before that.
- **Applied.** src/cg1/string/wstring.cpp IntToWStr and unicode.cpp Utf8ToUnicode are `extern inline`; esc512's
  CG1_STR_CLOBBER() hook is gone. Harness stand-ins that carried esc512's CLOB_XMM_ALL() are `extern inline`
  (`extern inline __declspec(noinline)` for the small bodies, which would otherwise expand): widgets/crashtallysprites,
  C_vt_003AB500, C_vt_003ABED4, hud/hudscore's Utf8ToUnicode, and harness/cg1/string/utf8_real.h. Scores
  (`--score all`) are identical to esc512's hook/CLOB results in every TU: 0xEF600 450, 0xE68F0 90; and the three
  TUs where esc512's XMM-only hook was worse keep their old scores with the COMDAT (0xC4AC0 196, 0xEAC60 437,
  0x585B0 185). progress.py on all 62 TUs that include the sources or the changed stand-ins: 0 MATCH lost, 0 gained.
- **Not the R7d cause.** lab10p/lab10c: with an aligned-mode caller (`and esp,-16`) the IntToWStr copy moves dst
  off EAX in both the plain and the COMDAT form, so the inttowstr_leaf.h open question (esc127) stays open.
- **Test for this form:** fwdscan 0 of N (esc512) on a leaf, plus a function start in the middle of its own module
  with every caller elsewhere = `extern inline` in the owning .cpp. 0 of N with the copy at the start of the first
  calling module = a header inline (HEADER_INLINE).

## esc515: stand-in `this` copied from EAX; callees of COMDAT copies are memory-opaque (2026-11-06)

Report build/reports/esc515.txt; scratch build/agent_esc515/ (mkvar.py: builds a variants.py file from `@@ old` /
`@@ new` replacements of the current function body; cmp.py: per-function compare of build/progress.json against the
copy taken at the start). Seven near misses: 1 MATCH (0x674A0), 0x15BEF0 46 -> 6, 0x7B970 33 -> 32, 0 MATCH lost.

- **A stand-in whose game copy receives `this` in EAX and copies it to a callee-saved register.** R3: a callee-saved
  param arrives directly only if the function never writes that register. 0x82FC0 (C_vt_003AC0D0::Func_82FC0, game
  `mov edi,eax` at entry) ends with `mov edi,0x5509AC; call 0xD3AF0` (Refresh, this=EDI): EDI is written, so `this`
  can't arrive there. The C_vt_003AC148 stand-in (this used after one opaque call) took ESI directly; a call-first
  body, a CVec4 local and a local live across the calls had all kept ESI (esc513). Ending it with a call to a noinline
  callee whose param lands in EDI (`FoEdiCallee(&g_foThing)`: one extra local live across its clobber call takes ESI,
  the pointer EDI, as esc77's Refresh stand-in) gives conv SAME and FlowOptionsResult 0x674A0 15 -> MATCH. Same lever,
  R3f flavour: ApplyProfile 0x1BE60 (game `mov esi,eax`, later `mov edi,esi; call 0x1CE70`) as a stand-in in
  harness/frontend/widgets/profilemessagebox.callees.cpp took record in ESI; passing record to a noinline EDI callee gives
  regs[eax] (conv SAME; 0xD2020 1321 -> 1318, a draft). Read the game body's later writes of the register before
  giving the stand-in more locals.
- **Callers of a function that calls a COMDAT copy reload memory after the call.** Retarget 0x15BEF0 stores
  `cam->m_68 = slot` before `qp->ToMatrix()` (0x13E50) and the game reloads m_68 after the call; ours forwarded slot
  in EBX into the `to` index. flyaroundcamera.app001.cpp linked the real app/mathcopies ToMatrix, whose CQuat::ToMatrix is expanded
  or a visible COMDAT, so LTCG knew the call writes only its return slot. In the game 0x13E50 calls 0x13D10 (the
  out-of-line copy of the header inline CQuat::ToMatrix), and esc31/esc512's COMDAT opacity extends to memory: the
  callers can't forward stores across it. The harness copy now routes the product through
  `static __declspec(noinline) CMatrix QuatMatrixOpaque(const CQuat *)` with ASM_OPAQUE(): 46 -> 6 (Setup 0x15BD10 8
  and V04 0x15C130 unchanged or better). Signature: the game re-reads a field it stored just before a call to a
  function whose real body is in the harness; check whether that callee (transitively) calls a COMDAT copy
  (0x116A0, 0x116E0, 0x11640, 0x13CA0, 0x13C60, 0x13D10, 0x11B10 ...).
- **Real callee bodies for a register-param callee (0x7B970).** AnyComboHeld 0x17B70 (game this=EDX, forwarded to
  GetPads 0x17BB0) as a sink stand-in had EAX; including src/input/menuinput.cpp (all MATCH there) in the screens/filmmenu
  driver with a CPad::IsComboHeld leaf stand-in gives conv SAME (33 -> 32; esc359 had tried the same when the score
  was 104 and called it neutral). The rest of 0x7B970: the game stores each menu item's two flag bytes in source
  order (items 0/1 highlight first, 2-7 enabled first) as if the flag slots could alias the item stores, ours always
  stores `enabled` first; a forceinline `bool *` setter, a `bool en[8]` array (45) and `last` as an if/else (159) did
  not change it.
- **Ties recorded (nothing moved):** FlushLink 0x1A6A30 (7): `(link + node->m_110)[0]`, `link[node->m_110]`, an
  explicit byte-offset induction variable, a for loop and `i[sch->events]` all build the identical code (the
  base/index order of `[eax+ecx+0x110]` and the add order of events + off). CB3HUDCrashStyle::Update 0x4F220 (14): the
  game adds `grow.x + [m_size.x]` (memory form) but `m_size.y + grow.y` (register); pos temp first (30), size local,
  `*&m_size` (both 14 lines), off local (25), m_size + grow (10 lines), a base copy (33). AddParticle 0x3C0D0 (16): spin
  as a struct copy (23), size local, `time += 4` and a colour pointer local (16) all leave the spin.z store below the
  size/time stores. CSparkPool::Add 0x43FC0 (49): loading pos.y once (a forceinline Land(d, x, y, z, h, b, t, g)
  helper, or a `py` local as esc499 tried) gives the game's height=XMM5 but swaps the GP homes (pos EBX direct,
  vel EAX -> ESI; game pos EAX -> ESI, vel EDI): 109; ly/half statement orders 49-52.

## esc516: which plain functions are COMDATs: the spill-across test, not "0 of N kept" (2026-11-06)

Report build/reports/esc516.txt; scanners build/agent_esc516/clobscan.py (esc512's fwdscan + ECX/EDX, per-callee
kept/sites, callers keeping values across other callees, src form) and spillscan.py (below).

- **"No caller keeps a value across it" alone does not make a COMDAT.** clobscan's strongest plain candidates (0 kept,
  many callers keeping values across other callees) were all worse as `extern inline`: CFeSpriteSetup::SetupPanelEx
  0xFAD30 (0/28 sites): 0xA9590 MATCH lost, 0x977D0 93 -> 261, 0xCC080 242 -> 530; SetupBar 0xFB810: 0xDD630/0xDD850/
  0xD1930 MATCH lost; WStrCat 0x1B2E60 (noinline form): 0xF0CB0/0xF0CF0 MATCH lost (xmm5 -> xmm6), 0xEF600 450 -> 483.
  The COMDAT form also changes the caller's scheduling BEFORE the call (0xCDAD0: the game computes xorps xmm2 and
  stores the CVec2 args after the constant loads; ours spilled them). Their callers just had nothing live across.
- **The signature that holds: a spill across the call.** spillscan.py counts sites where the caller stores an XMM
  value to a stack slot before the call and reads it back after (straight line; slots whose address is lea-taken
  before the call skipped), against sites keeping a value in a register the callee leaves alone. Known header-inline
  copies: CVec4::Normalise 0x11640 28 spilled / 0 kept of 157, TransformPoint 0x13CA0 20/0 of 84, GetQuat 0x11B10
  13/0. The esc516 failures: SetupPanelEx 0/0 of 34, SetupBar 0/0, WStrCat 0/0, ValueDBMakeKey 0x1AEEB0 0/0 of 132.
- **Applied where it spilled (callee plain in src):** RandPointInRange 0x17E600 (10/0 of 23; corona callers 0x181A80
  640 -> 613, 0x1820D0 223 -> 157, 0x1824C0 194 -> 116, 0x182CB0 297 -> 228, 0x18AB50 310 -> 225 ..., TU sum 9249 ->
  8806; world/vehiclefire 0x189D50 281 -> 251, 0x18A170 858 -> 805); RandVec4InRange 0x17E6E0 (0x184BE0 649 -> 615, 0x189D50
  251 -> 269: kept, net better, same module and shape as RandPointInRange); CRandom::Float 0x48760 (7/0 of 36:
  traffic/trafficwreck 0x121560 611 -> 548, corona 0x183BD0 18 -> 12, 0x185360 1514 -> 1496, 0x1868A0 195 -> 180);
  CPlayerCar::VelocityAt 0x1066A0 (6 spilled, 1 kept of 28: 0x1073E0 149 -> 143, surfaces 0x1121F0 1566 -> 1558,
  0x113960 313 -> 311); SinCosVec2 0x486E0 (2/0 of 3): the COMDAT stand-in scores exactly what XmmBusy8() (strikeout
  0x56300 6) and LEAF_CLOBBER() (environment 0x189C40 13) gave, so both hacks are gone and the "Not resolved" note
  "SinCosVec2's stand-in needs its XMM clobber helper" above (the caller reloads XMM5-7 after a callee that writes
  only XMM0) is explained: 0x486E0 is a COMDAT. Neutral,
  kept for the spill evidence: FindListener 0x1CA270, CB3AIAvoidanceMap::FreeSpaceAt 0x16C370, TriangleNormal 0x1B0FE0,
  SignedAngleAbout 0x10C3B0. Neutral with no spill, reverted: ValueDBMakeKey (its own-module caller 0x1AEDB0 stayed
  MATCH as `extern inline`: not expanded), CPartFx::PartMatrix 0x128860 / Func_129640 (exactly 0 change).
- **Forms.** Small bodies (Float, SinCosVec2, FreeSpaceAt, TriangleNormal, SignedAngleAbout, every harness stand-in)
  need `extern inline __declspec(noinline)` or they expand; RandPointInRange/RandVec4InRange/VelocityAt/FindListener
  stay calls as plain `extern inline`. Own-module callers (RandPointInRange 15 of 18 in effectsmanager.cpp, FreeSpaceAt
  16 of 16 in ai/aiavoidance) still call it. Placement (module start vs mid-module) did not separate good from bad candidates:
  SetupPanelEx/SetupBar start their modules like Float/SinCosVec2 do.
- **Test before applying:** `python tools/spillscan.py VA` must show spilled >= 2 with kept 0 (or kept
  far below spilled); then score every caller TU (`build/agent_esc496/ms.py`) and keep only non-negative results.

## esc517: GetQuatOf for 0x11B10 call sites; the memory-opaque ToMatrix as a shared harness header (2026-11-06)

Report build/reports/esc517.txt; scratch build/agent_esc517/ (comdatscan.py: real src bodies included by harness
files whose game copy calls a COMDAT header-inline copy, with the NONMATCHING callers in the including TU;
symcalls.py: what a symbol calls in every existing harness build; memlab*.cpp: the store-forwarding lab below).

- **Retarget 0x15BEF0 MATCH (6 -> 0).** The last two rows were `lea eax,[m]` / `mov ecx,edi` before the call to
  CMatrix::GetQuat's COMDAT copy 0x11B10: the game sets up the matrix (EAX) first. The TU called a harness leaf
  stand-in `GetQuatPlain(const CMatrix *m, CVec4 *q)`; R9 sets args up right to left, so q (ECX) went first. 11 of the
  12 game call sites of 0x11B10 load EAX first (`convprobe.py xbe 0x11B10 --callers 40`), which is what core/matrix.h's
  `GetQuatOf(CVec4 &q, const CMatrix &mat)` (match_m35) already models. Calling `GetQuatOf(qp->rot, m)` under the
  file's `#pragma inline_depth(0)` emits the COMDAT copy and the call with the game's order; the GetQuatPlain stand-in
  is gone from harness/camera/flyaroundcamera.drv.cpp. Rule: a stand-in for an out-of-line header copy is a second
  declaration that can set its args up in the other order; call the header inline itself under inline_depth(0).
- **harness/common/quatpos_opaque.h** holds esc515's memory-opaque CQuatPos::ToMatrix (quat product through a
  noinline ASM_OPAQUE helper). Every harness that linked src/app/mathcopies.cpp for ToMatrix callers now includes it
  instead (mathcopies.cpp holds nothing else these TUs use: HEADER_INLINE markers and FillInvalidIds, called only by the
  CB3Game constructor). `harness.py --score all` per TU: assets/meshdebug 0x156F20 77 -> 64, physics/partdebugdraw 0x131F60 911 ->
  888, playercarrumble 0x118410 427 -> 399; neutral (all functions): assets/hulldebug (also feeds fx/crashcount through
  crashcount.fx1.cpp), cameratuning, C_vt_003AA118, render/trackmesh, render/glowsprites, render/blursetup, movieplayer, players.
  Not changed: traffic/carbody.wheels.cpp, traffic/trafficwreck.tow.cpp, fx/effectsmanager.fx17ff.cpp (another
  agent's files this round; their TUs have no NONMATCHING ToMatrix caller in comdatscan), ai/b3aicar.vec4.cpp and
  vehicle/hullcollision.vec4.cpp (no ToMatrix caller), world/trafficsystem (already an opaque stand-in).
- **Lab: what makes a callee memory-opaque in our compiler** (memlab.h; caller stores `o->slot = slot`, calls,
  then indexes a table with `o->slot`; T56 thresholds). Forwarded (no reload): (1) a plain noinline leaf writing only
  its return slot; (8) the same leaf `inline` called out of line under inline_depth(0) (a COMDAT, `f i` in the map);
  (6) a plain function calling that COMDAT copy; (4)/(7) a plain function calling the plain leaf. Reloaded: (3) a
  plain function with the inline leaf expanded in its body (the caller still keeps `o` in EDX across the call, so it
  is register-transparent but memory-opaque). (2)/(5) `inline` / `extern inline` leaves expanded, no call. So a
  COMDAT call is NOT what makes the game's ToMatrix callers reload, against esc515's reading; esc514's COMDAT
  clobber-all result is about registers only. The ASM_OPAQUE helper works as a harness device, but the cause in the
  game is open (the lab's case 3 suggests ToMatrix's own body shape: a callee whose summary includes inlined code).
- **Other real bodies that call COMDAT copies (comdatscan):** CarGapAhead 0x1717B0 (calls Normalise 0x11640; ai/aiplanner
  0x172FA0's diff is EBX/EDI homes, not a reload), CScoreCombo::PostAward 0x199EB0 (Max 0x11510; gamemodes/crashmode
  0x25CC0's diff is scheduling and a `cmp [esi],eax` memory form), FormatMoney/FormatDistance/AddTime (IntToWStr, now
  `extern inline`, esc514). `rocallee.py --all --callee` gives reload counts 0/0 for every such pair, so none showed
  the forwarded-store signature; left alone. CMatrix::Rotation 0x11900 and CRGBA::Set 0x11F10 rows are themselves
  COMDAT copies (src/core/vec4.cpp holds only HEADER_INLINE markers), not real bodies.

## esc522: stand-ins whose param must avoid ESI; memset loops are split out of one loop; goto-shaped arm joins (2026-11-06)

Report build/reports/esc522.txt; scratch build/agent_esc522/ (mkvar.py: variants from `<<<` old `>>>` new `@@@`
replacements; cmp.py: MATCH set before/after). 0xD6320 291 -> 147, 0x782F0 307 -> 181, 0x18EA50 276 -> 208, 0 MATCH lost.

- **Game callee this=EDI because its body hands another pointer to an ESI-param callee.** CB3FrontEnd::Func_154A0
  0x154A0 (game `lea esi,[edi+0x1D0]` then CXmvMovie::Update/Close with this=ESI) as a sink stand-in took `this` in
  ESI, and so did a stand-in with the real body's shape (movie pointer live across opaque calls). Passing the movie
  pointer to `static __declspec(noinline) void PlMovieCall(char *m) { g_ssClob(); ..m.. }` (the param is live
  across a clobber call, so LTCG gives it ESI) forces `this` into EDI: conv SAME. With the Setup 0xB8850 stand-in
  rewritten in the real body's store order (arg stored once: the old double store took arg in ESI, game EDX) and
  Refresh 0xD3AF0 keeping `layer + 1` live next to `this` (EDI), Play 0x782F0 went 307 -> 181 with no source change.
  esc515's EDI lever, mirrored: read which register the game body gives to the pointer it passes on.
- **Symmetric sinks let LTCG swap two register params.** GetFeIcon 0xF91D0 (id=EAX, kind=ECX) as
  `g_sink = id + kind` came out kind=EAX, id=ECX (conv still printed SAME: it compares register sets). Its real
  body (MATCH in render/iconsprite) fixed the set-up in 0xD6320. When a stand-in's params all land in scratch registers,
  check the caller's `mov eax/ecx` pairing, not only the conv line.
- **A `rep stosd` fill under the same `n > 0` guard as the next loop = one source loop.** DrawResultTags 0x18EA50:
  `for (i < n) { order[i] = -1; dist[i] = ...; }` is split by the compiler into the game's rep stosd plus the
  distance loop, both under one `test edx,edx; jle` (0x18EACC); two source loops tested n twice (276 -> 208; a
  shared `int i`, an outer `if (n > 0)` and a separate index all stayed 276-278).
- **Arm joins: a goto into the shared tail.** 0xD6320: mode 1 falls into `ext = size` (shared with the default) and
  mode 2 jumps past it to the halving with ext still in XMM0/1 (0xD6533 -> 0xD64A7). Written as `if (mode == 1)
  {..} else if (mode == 2) {..; goto half;} ext = size; half:` (190 -> 147); an if/else chain with `ext = size` in
  both arms (190), a switch with fall-through (186) and a second `if (mode == 2)` (192) did not lay it out.
- **Memberwise CVec2 stores avoid the copy-out (0xD6320 289 -> 195).** The game stores `pos`, `size *= k` straight
  from XMM (`movss [esp+0x10],xmm3`); `pos = CVec2(a, b)` / `size = size * k` went through a temporary and the
  two-register int copy. `pos.x = a; pos.y = b;` and `size.x *= k; size.y *= k;` match the game's form; the in-place
  `pos -= ext * 0.5f` (the game passes &pos as the anchor) keeps the one copy-out the game has.
- **Behaviour fix found by the stores:** 0xD6320 mode 2 stores size * 0.8 to the size slot (0xD654C) and adds
  (20, 70) only in registers: the margin moves the anchor, SetupIcon receives the scaled size. The draft passed the
  enlarged size.
- **No-ops.** 0x104E20: testing the slot byte directly (279), `if (!m_2412) return;` (280), `m_1414 = m_1400`
  (280): ours keeps the byte constant 1 in BL whatever the source does. 0xF59B0: nx computed at its first use (287),
  a mesh local (269).

## esc520: a callee-saved register taken by the wrong value is often a source-shape cause (2026-11-06)

Report build/reports/esc520.txt. Three NONMATCHING functions whose notes blamed "register allocation" moved once
the body's own shape was fixed; none needed a harness change.

- **A short inner loop the game strength-reduces into pointers + a countdown** (`lea esi,[edx+8]; mov edi,2; ...
  add edx,4; inc esi; dec edi; jne`) where ours indexes `[esi+ecx+8]` / `[esi+ecx*4]`: the index is a narrow type.
  CSkinData::Skin 0x156AB0's `for (int k = 0; k < 2; k++)` over `sw.weight[k]` / `sw.bone[k]` -> `unsigned char k`:
  the two walked pointers and the countdown take ESI/EDX/EDI, so the outer `unsigned char i` spills to a stack byte
  (the game's `[esp+0x17]`) and `this` gets EBX: conv DIFF(regs) EDI -> SAME, 326 -> 285. An aligned (`CVec4`)
  object in the driver did nothing here: the game's EBX is direct, not re-homed (R7d), so read the body first.
- **CVec2 positions the game copies into a slot and then updates there** (`mov eax,[g]; mov ecx,[g+4]; mov
  [esp+N],eax; movss xmm,[esp+N]; ...; movss [esp+N],xmm; mov eax,[esp+N]; mov [dst],eax`): `CVec2 p = s_pos;
  p += move;` / `p -= move;` (in place), not `CVec2 p = s_pos - move` or a named `top`/`topAt` pair.
  CLetterboxWidget::UpdateTransition 0x50F60 231 -> 132: the extra temporaries had also cost the callee-saved
  register, so fadeIn (EBX in the game) was re-read from its stack slot and the view pointer held EBX; with the
  in-place forms the game's EBX = fadeIn / spilled view returned with no change to those lines. `p = p - move`
  (operator- assigned back) was 165.
- **A countdown loop with `dec` at the top and `test r,r; jne` at the bottom** (entry value known non-zero, no
  pre-test) = `int i = N; while (i--) { .. a[i] .. }`, not `for (i = N - 1; i >= 0; i--)` (that gives `jge`):
  UpdateRaceTimeView 0x521F0 (with the flattened `if (state < busy || ..) {..} if (state == 4) state = 0;` and a
  64-bit CgsID read as one field `*(CgsID *)&g_raceState.f0c`, pushed hi/lo with no shift/or) 266 -> 191; the
  function's entry up to +0x101 now agrees.
- **Behaviour fix:** 0x521F0 stores the racer's marks POINTER into widget+0xD4 (`mov eax,[ecx+0x7c]; mov
  [ebx+0xd4],eax`); the draft stored `*marks`. CTimeWidget::Update 0x51FE0 compares +0xD4 with racer+0x7C, so the
  draft's value never matched and the widget re-drew every frame.
- Tried without effect: DrawGlobeQuads 0xF59B0's push as `(int)g_globeMesh + 0x19230` instead of
  `g_globeMesh->quad` (269 both: ours still CSEs `lea ebx,[mesh+0x19230]`); a local `bool show = fadeIn` copy in
  0x50F60 (231 both, as esc428 found).

## esc519: spillscan rows applied; where the COMDAT form helps and where it can't (2026-11-06)

Report build/reports/esc519.txt; scratch build/agent_esc519/ (spill2.tsv = `spillscan.py --min 2`, spill1.tsv =
`--min 1`); scores build/agent_esc496/e519_*.json (`ms.py`, `harness.py --score all` per TU).

- **The lever only reaches callers whose harness sees a real (or leaf) body.** A stand-in that already ends in an
  opaque call (`g_fp()`, `g_clob(n)`, `g_tFp()`) is clobber-all for its callers, so making the src owner `extern inline`
  changes nothing in TUs that use such a stand-in: ApplyImpulseCapped 0x1205E0 (2 spills, all in surfaces, stand-in
  opaque), DistanceToCarSegFwd 0x178250 (C_vt_003B1204 stand-in opaque), NormaliseLook in the opaque-stand-in TUs.
  Before acting on a row, list the spilling callers' TUs and look at what their harness defines for the callee.
- **Applied (kept; `extern inline` in the owner, `extern inline __declspec(noinline)` for small bodies / stand-ins):**
  VelocityAt stand-in in playercarrumble (esc516 merge item): 0x11FFA0 27 -> MATCH, 0x123FD0 1119 -> 1105.
  NormaliseLook 0x40AE0 (viewrender.cpp + harness/render/normaliselook_real.h): water 0x40CF0 216 -> 159, six includer TUs
  unchanged; race/crashcamera's NORMALISELOOK_XMM_CLOBBER asm clobbers are no longer needed (0 change without them).
  FindListener stand-in (audio/trafficaudio, LEAF_CLOBBER -> COMDAT): 0x1481A0 19 -> 6. TransformVec4 0x1622C0 (cameratuning
  + render2d/uilist's copy): 0x1C09E0 13 -> MATCH. ApplyForce 0x106500 (vehicle/applyforce): 0x109EA0 187 -> 176, 0x123FD0
  1105 -> 1088, 0x1073E0 143 -> 132. TorqueAt 0x106590 (same module, 1 spill): 0x1073E0 132 -> 124, 0x11D460 2577 ->
  2565; it needs `extern inline __declspec(noinline)`: as plain `extern inline` it was expanded into ApplyImpulse
  0x1064B0 (the HEADER_INLINE copy in the same file, which the game has calling 0x106590), MATCH -> 103. ACosDeg 0xFEFD0 (net/acosdeg): 0x12A210 385 -> 353. GetSpeed 0x59840 (hud/scorelist + ai/aiavoidance's stand-in, 1 spill of
  6 sites): 0x16C4B0 909 -> 836. SinCosVec 0x48680 (sibling of esc516's SinCosVec2; 1 spill of 2): 0x4C390 987 -> 973,
  hud/stylisedtext2d 0x5AC20 837 -> 813. Neutral, kept for the spill evidence: CRoadSeg::Distance 0x175930,
  DistanceToCarSegFwd, ApplyImpulseCapped.
- **One spill can be enough** (GetSpeed, SinCosVec, TorqueAt above), but four single-spill rows were exactly neutral and
  were reverted: CB3HUD::PivotPos 0x53C90, CarGapAhead 0x1717B0, CStreak::AddSegment's corona copy 0x35C00, LookAt
  0x11A720; and PartFx MovePartClamped 0x129340 / AxisAngleBetween 0x12D310 / Func_129FF0 (physics/partdamage, 0 change).
- **`extern inline` can change the function itself.** Orthonormalise 0xFF270 (1 spill; whole body under
  inline_depth(0), calls the Normalise COMDAT) lost its own MATCH as `extern inline` (0 -> 52): reverted. Score the
  owner's own row, not only the callers.
- **Don't replace an opaque memory-writing stand-in by the real body as a COMDAT.** surfaces' ApplyForce stand-in
  (ALIGN_NEED + g_clob) replaced by the vehicle/applyforce body as `extern inline __declspec(noinline)`: 0x113960 311 -> 389,
  0x115130 604 -> 687 (reverted). C_vt_003B1188.wheels' real TorqueAt copy as a COMDAT: 0x125E20 334 -> 336
  (reverted; the src change alone is the gain).
- **A COMDAT stand-in's own XMM writes can still matter.** Dropping VelocityAt's CLOB_XMM3/CLOB_XMM4 from the
  playercarrumble COMDAT stand-in cost 0x11AEF0 392 -> 400, although the caller should treat the call as clobber-all:
  kept the clobbers. Open: which part of the callee summary LTCG still uses for COMDAT callers.

## esc518: two access paths keep `base - base`; real callee bodies for a camera path; 3-byte buffers (2026-11-06)

- **`(base - base) + cur - n` in the game is two access paths to the same object.** CCarControls::Receive
  0x18FFB0 rewinds its stream with `mov ecx,edx; sub ecx,edx; lea eax,[ecx+edx-8]`, computed once before the
  `full` branch. Seek(s, Tell(s) - 8) with both helpers on `s` lets cl fold base - base (esc421 tried every
  arithmetic form). Seek through `(CMemStream *)&snap->f60` and Tell through the local `s` (the same object)
  gives the game's unfolded, hoisted form: 200 -> 123. Tell through the snapshot path and Seek through `s` was 134.
  Rule: an unfolded `x - x` in the game means the two reads were different expressions in the source (member
  path vs local pointer), not different arithmetic.
- **Return the bool before the final increment.** `bool ok = extra == 0; snap->f7c++; return ok;` gave the game's
  `mov edx,[f7c]; inc edx; mov [f7c],edx` with `sete al` (ours had `inc [mem]` and `xor edx,edx; sete dl`):
  123 -> 105.
- **A 3-byte buffer the game reads as one dword was declared 4 bytes.** The game loads `basic` (3 bytes read
  from the stream) with `mov eax,[esp+0x1c]` and splits it with al/ah; `unsigned char basic[3]` makes cl load
  a word and a byte. `basic[4]`: 105 -> 64.
- **Real bodies for a callee chain (esc510 again).** 0x159750 (C_vt_003A93BC::V02) 181 -> 110 from two harness
  files only: FlowProjectCars 0x165140 copied from crashcamera.cpp (the stand-in had been given path in EAX, the
  game's is the __fastcall EDX; conv DIFF -> SAME, 181 -> 180), and AddPoint 0x1637C0 copied from
  cameratuning.cpp (the stand-in wrote only sinks, so the caller re-read g_replayCameraBase from memory after each
  call where the game keeps it in EBX: -> 110). Source: `pos.v = PosAt(..).v`, a `len` local, the row-by-row
  CMatrix copy that GetQuat reads (the game copies basis with rep movsd, then again with four movaps), the
  Update-style `outQuat` / `outQuat[1]`, and a `path` local for the two zero stores (110 -> 73).
- **Bool arguments from flag bytes.** The game passes a byte flag to a bool parameter as `xor edx,edx; mov dl,[..]`
  (0x61FC0 -> SubmitRaceRecords); `c[0xD5] != 0` gives `test/setne`. Read the byte as `*(bool *)(c + 0xD5)`.
  The same function's `v == 0 ? 3 : v == 1 ? 2 : ...` was a switch (the game's `sub eax,0; je; dec eax; je ...`).
- **Stand-in parameters arrive in callee-saved registers when first used after a call.** SubmitRaceRecords
  (game flags in EBX) and SelectEventOrVehicle (game level=EBX, record=ESI) stand-ins that read the parameters
  only after a `g_lpOp()` call moved the conv verdict for 0x61FC0 to "agree".

## esc521: an unused local array survives as its vector-constructor call; block scopes for by-address temps (2026-11-06)

- **A `vector constructor iterator` call the game has and ours lacks = an unused local array.** FlushFlareA
  0x33130 (render/lensflare) has two `call 0x11000` (`??_H`): 0x33300 builds `CVec4 dir[4]` (ctor 0x1A9C40, count 4,
  size 0x10) and 0x33316 builds 4 elements of size 8 at frame 0xC0, which nothing else reads. CVec2 has an
  empty user constructor (`CVec2() {}`), so an array of it is built through `??_H` with the folded empty
  constructor 0x1A9C40 even when unused; the call and the 0x20-byte slot are all that remain. Declaring
  `CVec2 unusedUV[4];` after `dir` gave the game's frame (0xB8 -> 0xD8) and 217 -> 134. Signature: the aligned
  diff shows `!<` rows `push 0x1a9c40 / push count / push size / lea eax,[esp+X] / push eax / call 0x11000` and a
  frame smaller by count*size. The other game callers of 0x11000 (0x135FA, 0x3480C, 0x4AF4E/0x4AF60, 0xFC40A,
  0x18FBAE) already have their calls in our builds (build/agent_esc521/vctor.py maps sites to functions).
- **esc507 again, for by-address call arguments.** CB3HUDScore::Refresh 0x585B0: the game's frame 0x2C overlaps
  the first SetText's pivot/pos (frame 0x18/0x20) with the bar's Place temporaries and size (0x10-0x24) and with
  the colour CVec4s (0x20). `{ }` around each SetText's pivot/pos pair and around each colour local:
  0x4C -> 0x3C -> 0x2C, 185 -> 167. Wrapping only the function-scope tail locals moved the frame but not the
  score; the block inside the `if` (sibling of the bar's locals) was the one that counted.
- **esc506 again.** g_textBank escaped in harness/hud/hudscore.drv.cpp (`void *volatile g_escTextBank =
  &g_textBank;`): the game loads it after the SetText constant pushes; 0x585B0 165 -> 157 and 0x57040 1582 -> 1568.
- **Negative results.** The real CVoice::IsPlaying 0x1CCDD0 as `extern inline __declspec(noinline)` in the
  vehicleaudio driver (esc519's spillscan lead for 0x13DE10) changed no vehicleaudio score: the opaque
  soundcore.standins.h stand-in (ends in g_coreFp()) is already clobber-all (esc519 point 1). HudDrawPopupBar
  0x4E450: moving `CVec2 offs[4]`'s declaration above `col` left all 81 stack-slot rows unchanged
  (slot order there does not follow declaration order). 0x13DCA0: the scale globals used directly in the
  products score as the pointer-local form (204).

## esc523: tail-merged calls, unrolled member-array stores, char locals that hold a callee-saved register (2026-11-06)

Re-attack of old 360-470 drafts; three bodies moved a lot with source shapes, no harness change.

- **Common call prefix above a branch = one whole call per arm.** Prepare 0x18B250 loads `e->file`, its vtable
  and `push 0` BEFORE testing b58B (0x18B542, 0x18B596), then each arm pushes its own size/offset: VC hoisted the
  identical prefix of two complete calls (`if (b) f->Seek(A, 0); else f->Seek(B, 0);`). Our `int off; if .. else ..;
  Seek(off, 0)` and the conditional-expression argument both evaluate the choice first (331 -> 328 -> 304).
- **A member-array fill that re-reads the source field per store is an unrolled loop.** `for (k = 0; k < 6; k++)
  e->ptrs[k] = e->data + k * 0x50;` gives the game's `mov ecx,[edi+0x56C]; add ecx,0x50; mov [edi+0x374],ecx` per
  element (VC does not disambiguate the unrolled indexed stores from the field); six explicit statements keep
  e->data in one register (366 -> 331).
- **`xor eax,eax; test ecx,ecx; je` before a conditional load = `int n = 0; if (p) n = ..;`** (the preset is
  scheduled before the test); `n = p ? x : 0` puts the zero after a `jmp` (0x18B250 304 -> 254, three loops). The
  inverse of esc508 (constant written as the else arm loads after the compare).
- **A 64-bit id search:** `mov ebp,[ecx]; cmp ebp,ebx; jne; mov ebp,[ecx+4]; cmp ebp,eax` with lo/hi hoisted is an
  `__int64 ==` compare (0x18B250's case 5; it also moved `offset`'s 0 into the game's stack slot).
- **Colour per arm, product into a separate object.** DrawRaceMessages 0x1A1E0: each arm builds (255,230,125,a)
  in a slot and loads it into XMM3 (0x1A2CC/0x1A392/0x1A3DC); the tail stores (1,1,1,1) and 255, `divps` by the
  splat and `mulps xmm3` into the slot passed to SetPromptText. Source: `colour.v = Helper(alpha)` per arm
  (a forceinline returning `r.v`, so `colour` is a register; returning the CVec4 copies through integer registers),
  `CVec4 tint = colour * unit;` and `&tint` passed (passing `&colour` pins colour in memory). A `float now` read
  before the second virtual call where the game loads g_worldTime after it = read the global in the condition.
  361 -> 180.
- **A char local the game keeps in BL** (`mov bl,[padOfPlayer+edx]; movsx ecx,bl` .. later `mov al,bl`) is a named
  `char padIndex` reused by a later `m_b3b[p] ? padIndex : -1` (char result: `or al,0xff; movsx eax,al`). Without it
  VC hoists a constant (0, then 1) into EBX instead (0x83270 389 -> 321).
- Negative: escaping g_pickupState in the pickups driver did not make the road-seg loop re-read g_pickupState[1]
  (0x18B811); moving the unit/scale helpers did not shrink 0x1A1E0's frame (0xD8 vs 0xB8).

## esc524: a header inline the game calls out of line decides a pointer param's register (2026-11-06)

Case: DrawTagSprite 0x18F060 (src/vehicle/cartags.cpp; game pos=EDX, nine stack args, ret 0x24), rewritten
from the disassembly (1879 -> 1203), and its callers DrawTag 0x18EF10 (20 -> 6) and DrawResultTags 0x18EA50
(208 -> 203).

- The game uses `pos` twice: a 3-dword copy at the top (0x18F0FF) and `push edx` into TransformPoint 0x13CA0 after
  the `b` early-outs (0x18F1C4). With `TransformPoint(viewM, *pos)` written plainly, LTCG inlined the header
  TransformPoint, the second use became memory reads of `pos` after branches, and pos went to the STACK (R2 "used
  late / on one branch"). Calling it as the game does (out of line) through a `static __forceinline` wrapper defined
  under `#pragma inline_depth(0)` (esc254/esc517 recipe) gave pos=EDX, conv SAME, the conv verdict cleared for both
  callers, and DrawTag then scored 6 with its height store first (it had been stuck at 19-20 with pos in EAX).
  Rule: when a register param of the game goes to the stack (or the wrong register) in ours and the function passes
  it to a header inline the game calls out of line, make that call out of line first.
- R8 (e41: live inline asm sends a function's params to the stack) does NOT extend to asm expanded from an inlined
  `static __forceinline` helper whose asm names only the helper's own params: the game's point transform at
  0x18F161 (pointers stored to stack homes and read back: `lea eax,[esp+0x10c]; mov [esp+0x14],eax; ...;
  mov eax,[esp+0x14]`, an unaligned `movups` result) is such a helper (TagTransformPoint), and with it pos stays in
  EDX. While TransformPoint was still inlined, pos was on the stack with the asm helper AND with an intrinsics
  version, so the asm was not the cause.
- Guarded function statics: `static float s = kConst;` (file-scope `static const float`) gives the game's guard
  bit + rdata load (0x18FAAE); a CVec4 static the game fills member by member after the guard (0x18FADD..) is a
  local `struct : CVec4` with a 4-float ctor storing x, y, z, w (TagV4(_mm_set_ps) loads a 16-byte constant; a
  forceinline returning a CVec4 builds a temporary and copies it).
- The game's four sprites use one CFeSpriteDef slot (0xC0) and one SFeIconRect slot (0x90): one function-scope
  sprite object reused by every Setup*/draw (a second `rect` object in the money block cost a separate 0x40 slot).
- UpdateLights 0x18BF70 tidy (permuter output, MATCH kept): the nested `lastLap` tests collapse to one `&&`
  chain, the duplicated `p.numLaps > 0` goes; the `CB3GameMode *` block local is load-bearing (inlining it into
  the call: 10 regalloc, EDX/EAX swap at 0x18BFA5), and the redundant `lastLap = false` in the replay arm is too
  (removing it: 60).

## esc525: per-loop constant splats, stores before an opaque call, the iterator needs the inline budget (2026-11-06)

- **A splat block the game repeats before a second loop = each loop has its own constant locals.** CBootTask::Render
  0x134D0 builds 0.2/0.3 splats (`movss [esp+k],c; lea r,[esp+k]; movss x,[r]; shufps x,x,0`) before the first arrow
  loop and again at 0x137D3 before the second; one shared set of four `CVec4 k = BtSplat(..)` declared above both
  loops kept them live in XMM3-6 / stack across the whole block. Two `{ CVec4 k02a = ..; ..; for (..) }` blocks:
  338 -> 281.
- **Global stores scheduled before an opaque call that takes a value read from them = source order stores first.**
  The game's `push [cam]; mov [g_currentView],X; mov [g_currentView2],Y; call RwCameraBeginUpdate` (0x13556..0x13571)
  is `g_currentView = &g_viewCamera; g_currentView2 = ..; RwCameraBeginUpdate(g_currentView->m_camera);` (the
  argument is constant-folded to [g_viewCamera+0x58] and hoisted above the stores; the call is opaque, so stores
  can never move across it). 405 -> 368 with the next item.
- **ICF fold of two stand-ins with identical bodies** (RwCameraBeginUpdate/EndUpdate in harness/app/carviewer.render.cpp
  both `g_brSink = cam; g_brOp(); return cam;`): both calls went to one address. Give each a distinct body (`+ 1`).
- **The `vector constructor iterator` (??_H) stays a call only under the game's inline budget.** match_m13 found
  that LTCG expands ??_H for an empty ctor unless the caller is past the budget; boottask's driver had no
  `HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"`, so no element type (out-of-line noinline ctor 0xC0 arrow, or a 0x20
  vertex with `SBtVertex() {}`) produced the 0x135FA call. With the driver flag it appears (size 0x20, count 0x78:
  the array is 120 vertices, cast to CDebugArrow* for Set). The budget then stopped inlining SetDebugUntextured
  (game inlines it): `__forceinline` in include/physics/physicsdebug.h (also 0x131F60 913 -> 888).
  Before chasing a missing ??_H call, check the driver has the inlT56 line.
- **A store per if/else arm, not a shared value local, when the game re-reads the member after a call.**
  0x170B30: `dir = cond ? TransformPoint(..) : m_21b0; m_19c0 = dir;` kept dir in a stack slot and reused it after
  Normalise; the game stores in each arm (tail-merged `movaps [ebx+0x19c0],xmm0`, 0x170C9F) and re-reads m_19c0
  at 0x170CCA. `__m128 dir` changed nothing; `v->m_19c0.v = ..` in each arm: 396 -> 389.
- **Real callee body over a stand-in whose `this` register differs** (conv verdict DIFF on SideFlags 0x173E40:
  game EAX, the esc362 stand-in ECX): the matching ai/aiplanner body (with AILaneRight2/3 and its inline_depth(0) block)
  copied into harness/ai/b3aicar.road.cpp gives conv SAME (397 -> 396; small, but the verdict now says "work
  on the code").
- `x / y * z` as one float expression was emitted as `z / y * x` order (0xF86A0's shear); compound statements
  `s = u; s /= y; s *= x;` keep the game's operand order (415 -> 410).
- Negative: 0x459C0 `float ten = 10.0f; _mm_load1_ps(&ten)` reproduces the game's memory splat of 10.0 but costs
  419 -> 423 (frame 0x98 -> 0xA8; the game's is 0xC8); 0x170B30 `CVec4 &prev = v->m_19d0` 389 -> 426.

## esc526

Re-attack of eleven older near-misses (scores 287-913) with the esc470-525 levers; three moved.

- **A conv `DIFF` on a callee can be a call-pairing artefact of the arm order.** convverdict pairs callees by
  order of the calls, so a switch whose arms are laid out in another order pairs the wrong functions: 0x169540
  showed "AIBehaviour_End 0x169E80 DIFF (game ESI, ours EAX)", but 0x169E80 is AIBehaviour_Steer; the game's jump
  table (0x169BB0) lays the arms out 0,1,2,3,4,6,7,5, i.e. case 5 is written last. Moving it: 616 -> 566 and the
  DIFF line went away with no stand-in change. Read the jump table (`xbedata.py <table> N --as ptr`, plus the
  byte index map for a two-level `movzx eax, byte [eax+map]` switch) before touching a stand-in a DIFF names.
- **Two-level switches and the outer arm that falls into the epilogue.** OnMessage 0x168380 (900 -> 436): the
  NOTIFY arm's inner switch (byte map 0x168A20 -> table 0x1689EC) lays out 0x14, 0x15, 7, 8, 9, 0xA, 0xB, 0, 0xF,
  0x12, 0x16, 0xE; notifies 9 and 0xB are two full copies (a `case 9: case 0xB:` with `a == 9 ? 2 : 1` merged
  them: write a forceinline helper with the constant per case); the outer LEAVE arm (msg 2) has no epilogue of its
  own and sits last, falling into the shared `pop; ret` = LEAVE is the last case of the outer switch, and the inner
  switch is nested inside case NOTIFY rather than written after the outer switch. Then: pointer locals computed at
  the top (`blend = flow+0x500`, `chase = flow+0x2F0`) were hoisted to the entry (`lea edi,[ebp+0x2F0]` before the
  jump table); the game recomputes them per arm: write them as inline accessors at each use (541 -> 436).
- **Stand-in conventions from the real callee's register use** (no real body copied): CStateMachine::SetState
  0x146E0 only READS EDI (pushes it as OnLeave/OnEnter's argument), so a stand-in whose later local has more uses
  (`int next = g_sink[k]` used three times) leaves arg in EDI; StartTakeLoop 0x13F2C0 this=EDI likewise (a local
  read after the first clobber call with three uses). CChaseState::Setup's `g_sink <<= mode` had pinned mode to ECX;
  recipe 5's loop gave this=EBX, but mode stays ECX (game EDX) with a plain store, and a separate shift-count use
  sent it to the stack.
- **esc501 confirmed for a COMDAT `extern inline` callee**: Func_7C210 0x7C210 (`and esp,-16`) called IntToWStr
  0x1B2EF0 (dst=EAX, value=ECX in the game) from a macro; ours put dst on the stack (conv DIFF). A `static
  __forceinline` forwarder used by the macro: conv SAME, 535 -> 524.
- Negative (0x169540): giving case 2 its own cool-down copy (the game's 0x1697BF, whose tail case 4's copy
  cross-jumps into) cost 566 -> 588, and moving the steerOut label inside case 1's `if (m_40) { }` (the game's
  0x169687) cost 576: in both ours then lays the if-true block out of line. Not explained; recorded.

## esc527: interior globals in the harness, argument push order through a wrapper (2026-11-06)

Slot0 0x71AF0 (frontend/screens/carselect) 46 -> MATCH from five separate causes, each found in the diff:
- **Stand-in with the wrong convention for a matched callee (esc510 again).** The driver's
  FeVehicleIndexInClass 0xBCA70 stand-in took `onlyEnabled` in AL (`xor al,al` before the call, `add esp,8`); the
  game pushes three dwords (`push 0 .. add esp,0xc`). The real body (MATCH in widgets/carousel.cpp) plus
  its callees' stand-ins in harness/frontend/screens/carselect.feidx.cpp: conv SAME (0x95 bytes, exact), 46 -> 44;
  Func_720B0 0x720B0 114 -> 106, OpenCarShow 0x717B0 426 -> 431.
- **A constant argument pushed before a call that computes another argument** (`push 0; mov ecx,..; call SlotCar;
  push edx; push eax`) = the inner call is written inside the same call expression (right-to-left: the constant
  first). Passing the id through `CarShowIndexInClass(CgsID id)` evaluates the id before the wrapper's push. Keep
  the forceinline wrapper (esc66: it is there for the final link) but move the inner call into it:
  `CarShowSlotIndexInClass(int slot) { return FeVehicleIndexInClass(g_feLobby.SlotCar(slot), false); }`.
- **`xor ebx,ebx` / `or ebx,-1` where ours had `xor bl,bl` / `or bl,0xff`**: the pad index is an `int` passed as
  `(char)player`, not a `char` local (44 -> 42).
- **Store order of globals** the game writes in a different order from ours: write them in the game's order
  (A68, flag, timer, phase, then A6C) — the store scheduler does not reorder these.
- **A `jle` to the epilogue where ours jumps to the next block** = an early `return` (behaviour fix, below).
- **"instructions agree but addresses map inconsistently"** (score 2): orig 0x5560F0 mapped to two of our
  symbols. g_feLobby 0x5560F0 IS g_widgetMgr 0x54FF30 + 0x61C0 (m_w61C0) in the game; the harness defined two
  objects. Fix in the driver: `#define SS_OWN_WIDGETMGR_STORAGE` (new opt-in guard in screen_standins.h) and lay
  the storage out in grouped sections `.fel$a` (g_widgetMgrStorage[0x61C0]) / `.fel$b` (g_feLobby) / `.fel$c`
  (tail): the linker concatenates them in suffix order, g_feLobby lands at storage + 0x61C0, score 0 -> MATCH.
  Use this for any harness where two game names share an address (interior globals, mvp-link.md "Interior
  globals"). The final link needs the same identity (g_feLobby as a view of g_widgetMgr.m_w61C0).

Behaviour fix: Slot0 returns when the list is empty (`if (s->count <= 0) return;`, the game's `jle` at 0x71C20
goes to the epilogue at 0x71EFB); ours had fallen through to the d-pad/page/variant input with no entries.

Negatives (no change, recorded so nobody repeats them):
- QueueCars 0x19E860 (47): the byte the game spends on `mov esi,[g_laneCars]` (ours `mov eax,[abs]`, 5 bytes)
  shifts every jump; laneCars as a block local (49, the add folds the global into memory), `g_laneCars` at use (49),
  `(laneCars + base)[approach]`, `numLanes > i` (49), no (int) cast, `int i` declared first: all 47 or worse.
- C_vt_003AD188::Update 0x13FB30 (46): FLOW_QUAT/FLOW_POS through m_flow instead of the `flow` local: 100.
- AddPoint 0x450E0 (49): src in a block, side declared first: slot order unchanged (49); now read after the flag
  store: 56.
- AmbientLoopStart 0x142990 (50): pos computed before `CSoundParams params` 53, an owner local first 80.
- Func_BDD90 0xBDD90 (46): ternary step/slide 46; `mode != 0` arm first 71; ternary x 88; a `t` local 109.
- Slot0 0xC24E0 (47): `if (st != 1) continue;` still folds st == 1 (47).
- Func_E1CA0 0xE1CA0 (50): the dropped `m_28c += dt` store: `t = (x += dt)`, a second access path, a pointer
  split, explicit `x = dt + x`: 63-94.
- `-inlT56 -inlfcsw20` (esc525) on world/trafficcars, sparks, audio/trafficaudio, AB4E0, AC044, AB500: no change; AB5B8 0xC24E0
  47 -> 201 (not applied).

## esc528: where a parameter's last use sits decides slots; float params read before the value they join (2026-11-06)

Ten near-misses (46-52), three moved, none matched. Each lever was one statement moved; the levers in step 1 of the
batch brief (stand-ins, conventions) had nothing to give: every target's conv verdict was "conventions agree".

- **A register param's last use moves the frame.** SetupButton 0xF2140 (this=EAX, id=ECX): `m_28 = id;` as the
  first statement keeps id's last use at the top, ECX is free at once and the glyph copy (`CVec2 glyph =
  g_feButtonSizes[id]`) and the 1/size temporaries take other slots than the game's. Writing the store after
  `invSize = ..` gives the game's frame (glyph at [esp+8], temps at +0x10/+0x14): 46 -> 16. The scheduler still puts
  our store between the two invSize stores where the game has it right after the glyph loads; with the store between
  the glyph read and invSize the slots go wrong again (51). So when the slots of a small setter's copy temps are the
  difference, move the stores of register params down before touching declarations.
- **A float read through a param's address joins as a memory operand only if it is read first.** Slot0 0xEA220:
  `nt = t; nt += *(float *)&arg;` built `movss xmm0,[arg]; addss xmm0,xmm2`; with `float dt = *(float *)&arg;`
  declared before `t`, ours builds the game's `movaps xmm0,xmm4; addss xmm0,[ebp+8]` (52 -> 35). Two global
  limits read into block locals where the game first loads them (`float lo = g_571B78; if (!(lo > nt)) { float hi
  = g_571B7C; ..`) gave XMM2 for lo as in the game (35 -> 32); hi/t are still swapped (XMM3/XMM4).
- Draw2DFlatRects 0x1C75C0: the second corner's colour store after its pos store (the game's order), 52 -> 44.

Negatives (no change; scores from tryfn, line counts from variants.py are only a guide, variant blocks that
all print the same count were the same code):
- StepSectionLoad 0x1A3AE0 (50): section/stage byte locals before rec (72), switch on m_stage with `m_stage++` in
  case 1 (52), section+1 stores, no cast in case 7, data local in case 7, stage store order (same counts).
- CFlowRay::Reach 0x164DB0 (51): d1 -= / LengthSq(d3) / d3 copy then -= / dir*t local / dir->Dot(d1): all one code.
- ClipPolyPlane 0x1B0C80 (51): i/out/s declaration orders, out or s set in the for-init, `*(src + i)`: same or worse.
- Activate 0x7BE00 (52): `&m_list` / `m_items` as locals anywhere, list written through the local: all one code.
- Slot0 0xEA220 outro angle: `g * nt`, split product, a re-read of +0x100 (CSE'd), `nt < g_571ADC`: same.
- SetupButton 0xF2140: invSize per component (27 lines), a CVec2 inv temp, CVec2(1,1)/glyph (same code).
- 0x3A840, 0x1F450, 0x79590: not attempted (notes record tens of tries on regalloc ties).

## esc529: imm16 word compares, the element pointer's lea base, read order of a register-word field (2026-11-06)

CB3AICar::Func_1712E0 0x1712E0 went 55 -> MATCH from four source facts, each moving a part of the
diff that earlier notes had filed under "register allocation":

1. **imm16 vs imm8 word compares.** The game's `cmp word [esi+0x1bd8], 0xffff` is encoded
   `66 81 BE .. ff ff` (imm16), ours `66 83 .. ff` (imm8 -1). VC7.1 picks the imm8 form when the constant
   it sees is -1 (a `short` field against `-1`, and also `(unsigned short)x != 0xFFFF` on a `short`
   field: the cast is folded away), the imm16 form when the field itself is `unsigned short` compared with
   `0xFFFF` (65535 does not fit a signed byte). Declare the field `unsigned short`. Expect the score to
   RISE when you fix this while another difference makes the function 1 byte longer (all later jumps then
   differ by 1): here the other one was node in CX, whose `cmp cx, 0xffff` has no AX short form
   (`66 3d ffff`). Check the function sizes on the `conv target` line before throwing such a fix away.
2. **Which of two loads gets EAX.** The game reads seg into ECX and node into AX; ours had them the other way
   round. Reading `unsigned n = v->m_node;` BEFORE the `pts = v->m_seg->m_track->m_points` chain, not
   after it, gave the game's registers (55 -> 50 with fact 1). This was "seg or node read into a local
   before the test" in the old note (58-67); the lever is the order of the two locals AFTER the test.
3. **One `lea` base for an array element = a pointer local.** The game's `movzx ebx,[edx+eax*4+4]` then
   `lea eax,[edx+eax*4]` with `[eax]`, `[eax+2]`, `[eax+6]` is `const T *p = &pts[n]` read as `p[0].a`,
   `p[1].a`, `p[0].b`, `p[1].b`; `pts[n].a` / `pts[n + 1].a` folds the scaled index into every movzx (no
   lea), and `p[1]`-only forms (`p0/p1` references) did not give it either. The load order of the four
   follows the declaration order (a, c, b, d here; c is the one read through the folded index): 50 -> 17
   -> 13.
4. **Named lerp bases in the game's XMM order.** `float ya = T[a].y; float yb = T[b].y;` both named before
   the first lerp, rather than each just before its own lerp: 13 -> MATCH (6 with the ab order of fact 3).

Tried without a gain (kept for the next agent):
- CVehicleSoundBank::Stop 0x149B30 (52): the game's dead per-entry counter `inc dword [esp+0x18]` (no load)
  comes exactly from `struct { int dspCount; CSoundParams params; } s;` (the counter escapes with
  `&s.params`), but that form also puts a zero constant in EBX (`push ebx` for every 0 argument, byte
  stores from bl): 166, also as a derived `struct P : Counted, CSoundParams` (166) or with the counter
  after params (172). `int dspCount[1]` and `int *pc = &dspCount` are deleted as dead (104 = no counter).
  The volatile counter (52) stays.
- AssignAmbientSlot 0x147800 (53): zero in EBX (ours) vs EDI (game) and a 4-byte larger frame; not moved.
- HudDrawFontText 0x1C5330 (53): the game computes nx, stores it, pushes g_2dUVs, and only then computes ny
  (`0 - origin.y`); `ny = ..` inside the call argument (53), a CVec2 neg local (109), `CVec2(nx, ny)` (115).
- DetectAndScoreTailgating 0x1959A0 (53): the masked diff shows `g_score3F75C0 * g_frameTime` loading the
  other global first; swapping the source operands gives the same code (commutative order is VC's).
- SetBlurGeometry 0x315C0 (54): CVec4 locals with `*=` (223: operator*= returns a CVec4 by value),
  `CMatrix t = *p` + row `*=` (98), `m.row[i] = r * scale` (213), one reused `s` temp (57).
- DoVehicleFire 0x181780 (54): game bit in BL as a byte; `unsigned char bit` in several declaration orders
  (68-88) keeps pts in EBX instead; `int bit` stays (54).
- CTrailPool::Init 0x36250 (56): escaping g_trailMemoryUsed (esc506) makes VC keep the source store order
  but costs elsewhere (68; with reordered stores 86-94); store-order variants without the escape 74-82.
- Func_BCBA0 0xBCBA0 (52): only an ESI/EDI swap for idx / the lock pointer; conventions SAME.

## esc530: statement placement steers the list scheduler (copy right after its producer, split x87 chains) (2026-11-06)

Near misses 55-63 (10 assigned; 0x6A130 skipped as net code, 0x776D0 not retried: its EBX-1 problem is
documented). One MATCH, one improvement; the rest only record what was tried in their notes.

- **CastSegmentMesh 0x1B26F0, 55 -> MATCH.** Three source moves, each about where a value is produced:
  1. The `memcpy(&h.point, &point, 16)` of the inline-asm Lerp's result moved up to directly after the
     Lerp, before `Vec4Cross(...)` (55 -> 17). The game's four dword loads of the point
     (`mov ecx,[esp+0x24]; mov eax,[esp+0x20]; ... mov edx,[esp+0x28]`) are interleaved with the cross
     product's `subps`, and its stores come after the normalise's `sqrtss`. With the copy after the
     normalise, VC issued the loads late and in another order. The scheduler doesn't move a block copy up
     past the SSE arithmetic, but it does move one down, so write it where it first becomes possible.
  2. The cross product's edges as two named locals, `CVec4 e1 = Vec4Sub(h.b, h.a); CVec4 e2 = Vec4Sub(h.c,
     h.a);`. The nested `Vec4Cross(Vec4Sub(..), Vec4Sub(..))` loaded c (`[esp+0x70]`) before b; the game
     loads b first.
  3. `int hit = 0;` declared above `p`/`stride`/`end` (`second` stays after them). The game zeroes ECX
     (`xor ecx,ecx`) before the end pointer's `add` and stores hit, stride, end, second in that order.
     Ours stored stride first. Declaring both hit and second first scored worse (12 lines vs 0).
- **StreamDebugCallbackTris 0x116A10, 57 -> 43.** The colour line `c = (float)NEXT_RANDOM(r) * scale *
  0.41666f;` written as two statements, `f = (float)NEXT_RANDOM(r) * scale; c = f * 0.41666f;`. The
  game's second `fmul [0x3B1E88]` comes after the next random's `add eax,esi; add eax,ecx`. In one
  expression VC kept the x87 chain together. An unsigned temp for the random changed nothing.
- **Tool caution.** variants.py prints `differs N`, a count of differing lines, not the tryfn score. For
  0x15B750, seven wave locals all scaled in place went from 36 to 34 differing lines, but the score went
  from 57 to 83 (stack-slot rows dominate) and the change was reverted. Confirm any variant you keep with
  `tools/tryfn.py`.
- Still open: 0x15B750 (the game scales all six wave locals in place and spills the zero pitch product
  above them; we have no source form for that slot yet), 0x1634A0 (the backward loop's m_dist hoist),
  0x19CF20 (the store/compare of the owner global folds), 0x166C90 (the XMM numbering of the inlined lerp),
  0x615D0 (fmt in EBX where the game uses EBP), 0xCA3A0 (the heap bump's `mov ecx,eax; add eax,0x20`).

## esc531: second access path after a call, row locals, pivot first, `mov al,1` = bool (2026-11-06)

Near misses 56-64, ten functions. Four moved; no MATCH. Scores are tryfn scores.

- **AmbientSlotStartHorn 0x148080, 57 -> 48.** The game stores FindSound's result straight to
  `r->sound` ([ebp+0xD4]) and reloads that field after the out-of-line CgsSoundParams ctor 0x1CD180
  (`mov eax,[ebp+0xd4]` at +0x9C). Ours kept the result in EDX across the ctor. esc343 had tried
  `params.m_sound = r->sound`: VC forwards the stored value through the identical expression tree, so
  nothing changed. Reading it through a second access path,
  `params.m_sound = *(CSound **)((char *)slot + 0xD4)`, gives the reload (esc505's rule applied to a store
  then load). Left: the game pushes ESI before the jump table and EDI after FindSound. Ours pushes both at
  the switch merge.
- **CVehicleSoundBank::Set 0x149730, 62 -> 38.** The group loop had `float *g = out[i];` used in three
  switch arms. Writing `out[i]` at each use fixed the i*0x10 / out-row spill slots ([esp+0x18] /
  [esp+0x1C] swapped) and the `gain * b * d` operand order, which no reordering of the product had fixed
  (bgd/gdb/bdg/dgb: 62-63). The real PlaceEmitter 0x159060 (MATCH in audio/engineemitter) now stands in through
  harness/audio/trafficaudio.placeemitter.cpp (esc510). It was neutral here. Left: the steer load's place
  (before or after rise/fall, or first: all 38) and the UpdateEngineDsp ECX/EAX set-up order.
- **CB3CarouselComponent::Func_BD180 0xBD180, 63 -> 38.** The game stores the pivot (0,0) before the
  anchor in both the caption block (SetupText) and the bar block (SetupBar). Declaring
  `CVec2 pivot(0.0f, 0.0f);` above `CVec2 anchor(..)` fixed the slots and the store order: bar only 41,
  both 38, caption only 60.
- **C_vt_003AC0D0::Func_82FC0 0x82FC0, 64 -> 24.** The game's epilogue has `mov al,1` (0x83258), so the
  function returns `bool` (true). Both callers (0x675BE, 0x695B7) ignore it. With the void return, ours
  copied the `mov edi; call Refresh; pop; ret` tail into the in-game arm. With `return true` the game's
  shared tail and its `jmp` come back. Changed: include/frontend/screenmgr.h, plus the stand-ins in
  harness/frontend/flow/inevent.drv.cpp and options.drv.cpp. Left: the four-player loop's
  strength-reduced pointer is `&body[i].style` in the game (`lea eax,[edi+0x14]`) but `&body[i].items` in
  ours.
- **No movement:** InitBlurEffects 0x2EF90 (56: the 0x49 store's placement 58, slot loads at the store
  lines 56), FxTrailSparks 0x186C20 (59: dt and uv still never share a slot, whether the operator* call or
  uv sits in its own block or the two are sibling blocks; the frame stays 0x5C against the game's 0x4C),
  DrawShadow 0x19A7C0 (64: the wheel index as a local or an array index 64, b.from.z first 67),
  CB3HeadingComponent::Slot0 0xC9460 (63: `k = g; slide = k` in case 2 changed the block layout, 223),
  CDspFilter::Commit 0x152CC0 and Open 0xB9620 (not re-tried: their notes already list the remaining
  forms).

## esc532: R11 in the driver for a "this=EAX" convention note, __m128 copies, int locals for ushort fields (2026-11-06)

Near misses 64-69, ten functions; one MATCH, one improved, the rest documented below.

- **A convention note that blames "LTCG's choice from a caller set we do not reproduce" is often R11.**
  CStreak::AddSegment 0x35C00 (game regs[eax edx] + 9 stack dwords, ret 0x24; ours regs[eax ecx edx], ret
  0x20) had been NONMATCHING since its draft. All three game callers (0x182072, 0x18249B, 0x182909) build
  `pos` in an aligned CVec4 local right before the call (`addps; movaps [esp+..]`), so the callee gets only
  two register params (this=EAX, pos=EDX) and `colour` goes to the stack. The driver called it from
  HarnessEntry with globals. Calling it from a `static __declspec(noinline)` helper that writes a CVec4
  local (`p.v = _mm_add_ps(..)`) gave conv SAME at once (69 -> 61). Check: `convprobe.py xbe 0x<va>
  --callers 3`; if the call sites show `movaps [esp+..]` of the argument, write the driver helper first.
- **`CVec4 c = colour;` copies as four dword moves through a GP register; `c.v = colour.v` is one
  movaps.** AddSegment 61 -> 26 (the instruction counts became equal: 83 -> 77). Then the copy goes where the
  game's load is: before the pos stores, which are written in x, y, z order (26 -> MATCH; the draft's
  y, x, z order had been kept for the old convention).
- **A `(float)field` argument of an unsigned short field that the game loads late with `movzx eax,word`
  + `cvtsi2ss xmm0,eax` is an `int` local read just before the call.** CalculateSplineVectors 0x178E10,
  mode-2 arm: `RoadSpanBetween(seg, (float)car->m_n2, b)` has the m_n2 load hoisted above the fild of
  `n` (65); an `unsigned short n2` local moves it down but loads it as `mov ax,[..]; movzx edx,ax` (60);
  `int n2 = car->m_n2;` gives the game's `movzx eax,[..]` (44). The mode-1 arm of the same function keeps
  the inline cast (the game hoists that load), so the two arms were written differently.
- **A vector the game loads before a global in a cross product (`movaps xmm1,[esi]` then `movaps
  xmm0,[g_vecUp]`), where the other cross in the same function loads the global first:** read the vector
  into a named register copy (`CVec4 c; c.v = c0->v; Vec4Cross(g_vecUp, c)`): 0x178E10 60 -> 55.

Not solved (notes for the next agent):
- SubjectEye 0x162D70 (64): the game re-reads `tbl->m_idx` per key pair and keeps `idx*4` in a register.
  Calling the real BlendKeys 0x163440 (which the game inlines here through LTCG; it has 5 other call
  sites) is not inlined in the harness (143); BlendKeysInl a-then-b (79), ProjectOnKeyLine (79) and a
  byte-offset pointer re-read per pair (74) are all worse than the current b-first form (64). Suspect:
  LTCG-level inlining of BlendKeys (no CSE of the m_idx load across the two inlined copies); look at
  the link's inline threshold for that one site.
- CTrackAudio::Func_150670 0x150670 (66, all stack slots): the game's frame is 0x50 with ONE CSoundParams
  slot for both paths and the loop counter `i` spilled to the `this` argument slot ([esp+0x64]); ours
  0x9C with two slots and `i` in the frame. Sibling `{}` blocks, a block around the second, `i` in the
  for-init, `level_0` moved inside and a local-struct forceinline helper for the SetParams path all left
  the frame at 0x9C (66). The slot sharing is the open question.
- CTrafficAxle::Follow 0x19DFD0 (67): the game shares one slot between `rel` (Dot argument) and the tgt
  copy and loads *target after the Dot call; ours loads it before. A block scope around `rel`, a
  reference or direct `*target` uses all stay at 67 (Dot 0x13C60 is read-only on both sides: rocallee
  SAME-RO).
- DrawFeCellFitB/A 0x1C3750 / 0x1C3A80 (67): the chain is the off/at CVec2 copies. The game holds off.y in
  ECX across the `pos` load (`mov ecx,[esp+0x14]` .. `mov [esp+0x1c],ecx`), so pivot (`lea [esi+0x30]`)
  takes EDX and `text` EBX; ours copies off.y at once, pivot takes ECX and text EDX. Using `buf` as the
  text variable removes the game's `[esp+0x10]` text spill (181); `at` as one expression or declared then
  assigned is not better (67/83).
- BoostFlameSide1 0x49AD0 (66): the game computes `x` and its `x > xmin` compare after `origin.x`'s
  multiply; moving the `x` statement after rate/origin is worse (69-91).

