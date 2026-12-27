# Matching notes: src/frontend/widgets/scrollvselect.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Front-end widget CB3ScrollVSelectComponent (config/tu_split.csv tu 321, 0xE2D30-0xE3AF0, .CRT$XCU segment 303:
headers H1 H2 H3 H5 H4 H6). A list of menu entries (up to m_count rows); Init heads the TU
(called with this=EAX from 0x60779 on g_widgetMgr+0xC8C).

q6x: the header constants stand here in the file's own order (python tools/hdrconsts.py include), because three of the
file's constants stand between them. The names of the derived constants decide their places in .bss: change one only with
python tools/ownconsts.py fit (docs/research/header-constants.md "q6x").

q25x: this file's krMenuTotalWidth (0x005718C8) is external under a name of its own, because crashselect.cpp, friendslist.cpp and
nameentry.cpp read it (code of this file that the game expands there) and have a krMenuTotalWidth themselves. The name keeps the .bss order.

`#include "frontend/fesprite.h"`
Draw2DImage (esc449: SetupSetImage)

`static const unsigned short kSpaceText[] = { ' ', 0 };`
at 0x00398258 (q24x: a constant of the file, not a literal, which is one object for the program)

## 0x000E2D30 CB3ScrollVSelectComponent::Init

esc449: CFeSprite::SetImage 0x1C19A0 (sprites.cpp, 72 out-of-line game callers) is expanded in
Setup (the game stores the Draw2DImage callback 0x1C1A60 itself, no call): a copy of its body without
the CONV_STACK pins, used only there.

`CVec2 *uv = (CVec2 *)&raw[8];`
h10w: both corners through one pointer (Setup 16 -> MATCH)

## 0x000E2D80 CB3ScrollVSelectComponent::Setup

FUNCTION: 0x000e2d80 ?Setup@CB3ScrollVSelectComponent@@QAE_NPAUCFeListPos@@PAUCMenuItem@@@Z (MATCH since h10w: SlideBar reads +0x44 / +0x4C through one pointer to +0x40 (39 -> 16), SetupSetImage copies both UV corners through one CVec2 pointer (16 -> 0). Older notes: w52g 261 -> 257: returns bool true as the game (`mov al,1` at 0xE312A; decorated name now _N); esc449 368 -> 296: SetImage expanded through the TU-local SetupSetImage copy (call list now the game's: Alloc x4, Func_E3140, 0xFB810), conv SAME; earlier: first transcription, 393 diff lines: ours takes items on the stack (game list=ECX, items=EDX, tex kept in EBX across the Alloc calls), frame 0x48 vs 0x28 (the game inlines CFeSprite::SetImage and MoveBar(0) with the colour CVec4 spilled; ours calls out-of-line SetImage in the harness); tried: one transcription only, 4 harness fixes)
esc473 296 -> 262: BEHAVIOUR FIX (down arrow y has no +0x4C factor, see at2), the up arrow's y computed
into a local before the colour test (the game: cvtsi2ss..subss before `jne`), and +0x4C written from a
`slide` local so its 0.0 stays in XMM5 across the Alloc/Func_E3140 calls (the game multiplies by the
register, ours re-read [esi+0x4C]). Left: the game keeps each arrow colour in a stack CVec4 ([esp+0x20],
movaps store in both arms, reload for the sprite store) where ours keeps it in XMM3, which shifts the
frame (the loop's spilled sprite pointer/layer at [esp+8]/[esp+0x10] vs ours [esp+0x10]/[esp+0x1C]).
w50c: 262 -> 261 (g_feFade.m_progress escaped in the driver); the game's Setup ends `mov al, 1` (0xE2D80 +0x3AA: it returns
true; w52g: now bool in the header, here and in the two harness stand-ins, 261 -> 257); `static inline` instead of __forceinline for SetupSetImage and one `colour` local
for both arrows: no change (261/262). The 10-instruction gap = the up arrow's colour kept in a stack CVec4
([esp+0x20], movaps store before and in the branch) because the game holds 8 XMM values there (pitch, slide, 8.5,
4.5, 17, 9 hoisted) where ours holds fewer.
w57d 257 -> 52: (1) SetupSetImage takes pos / pivot / size as `const CVec2 &` and the calls pass CVec2(..) expression
temporaries (w50): the 17 x 9 and 0.5 constants now stay in XMM registers as the game (no named size / pivot / at
locals); (2) the pitch local is gone (it made a movaps copy of krRowPitch, the game uses one register); (3) the
down arrow's y2 is computed after colour2 is loaded and before its test, like the up arrow; (4) the driver escapes
g_feArrowTexture (the game re-reads it per arrow, ours kept one load: 160 -> 67); (5) y before colour for the up
arrow, `y2 = n * pitch + top; y2 += krVSelectScrollArrowOffset` (the add order of the +0x40 / 0x57190C operands). Left: the 17.0 / 9.0
loads sit two instructions later than the game's, and the inlined SlideBar tail (the MoveBar 22 SetupBar-argument
scheduling, see MoveBar).
Opens the vertical menu: one label sprite per row (7), the up/down arrows at the ends and the
highlight bar under the selected row.

esc473 behaviour fix: the down arrow sits below the LAST row, (count - 1) * pitch with no +0x4C factor
(game 0xE2F9C: cvtsi2ss; mulss pitch; addss [+0x40]; addss [0x57190C]); the draft multiplied by +0x4C
(0.0 here) as for the up arrow, which put the down arrow over the top row.

`SlideBar(this, 0.0f);`
esc298: the game inlines MoveBar(0) here (547 -> 428)

`return true;`
w52g: `mov al, 1` at 0xE312A

## 0x000E3140 CB3ScrollVSelectComponent::Func_E3140

FUNCTION: 0x000e3140 ?Func_E3140@CB3ScrollVSelectComponent@@QAEXH@Z
Redraws the label of row `row`: the colour fades with the distance from the selected row, the
selected one is bigger, and the text shrinks to fit the width at +0x50. The distance is maths.h's
asm AbsInt (esc392: delta and |delta| go through stack slots, and the asm block makes the compiler
re-read +0x5A/+0xC after the switch); y is computed before delta.

## 0x000E32F0 CB3ScrollVSelectComponent::MoveBar

FUNCTION: 0x000e32f0 (h7w 22 -> MATCH: SetupBar 0xFB810 takes (anchor, pivot, width, a, b, colour). Older notes, w20d: twin 0xEFED0 (CB3VOptionsSelectComponent::MoveBar) differs only in `push 68.0f` where this one computes the width into a stack arg: the diff is 22 = the `diff + 640` XMM1 argument scheduled before the pushes (ours: after the colour push) and the m_4C product in XMM0 instead of XMM1; w20d tried (all 22 or worse): width `a` computed before top/base, width as an argument expression with `rowTop * m_4C`, `float width = diff + 640` local, reading row->size.x twice (49); stmtsweep: no valid moves; esc627: 22; `640.0f + diff`, a `w = diff; w += 640` copy, anchor/pivot field stores, t through a new local all 22; the game's other SetupBar caller 0x95E49 computes width before the `this` push, so the declaration order is not the cause (esc620 does not apply); older: only instruction scheduling of the SetupBar arguments: the game pushes colour and t before computing the 4th float and the width last; tried: row/bar/arg locals, width local before/after a, a inline in the call, operand order, inline bar cast; suspect: the included NONMATCHING SetupBar 0xFB810 body or callee-side XMM use changes the scheduler, source order has no effect; best score 22; esc298: SetupBar now matches and is the real callee, still 22 (game: width diff+640 computed after the pushes, ours before them, and the m_4C product in XMM1 vs XMM0); tried: `a` inline in the call with rowTop*m_4C (22), removing the driver's extra CallMoveBar site (22: the game has one site, in Slot0); Setup 0xE2D80 still calls MoveBar(0) out of line where the game inlines it (a second site): SlideBar(this, 0.0f) there leaves MoveBar at 22 (kept: Setup 547 -> 428))
Slides the highlight bar t of the way to the selected row (same shape as CB3VOptionsSelectComponent::MoveBar).

h10w: the placement floats (+0x40 top, +0x44 x, +0x4C align) read through one pointer (Setup 39 -> 16)

m1x: the volatile read keeps the fade's load behind the test, a register of its own (0xE3528, 0xE37F9, 0xE3841)

The same in the slide-in phase, where the game loads the up arrow's fade in front of the test (0xE34BD) and multiplies
into its register: one product per arm. m1x: both arms of `up ? x : x` are the same read; it leaves no instruction and
only turns the product's operands.

esc683: the move cue through an inline candidate. Slot0 is an aligned frame; its direct call took FindSound
0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.

k2t: the arrow colours through this helper: the whole-program link calls CVec4's operator= 0x116A0 at the four plain
copies in Slot0, the game has them in line (link 105 -> 38, the harness score).

## 0x000E33B0 CB3ScrollVSelectComponent::Slot0

w50c 364 -> 332: (1) the arrows re-read g_feFade.m_progress (no t parameter) AND the driver now escapes g_feFade.m_progress
(harness/.../scrollvselect.drv.cpp g_escape588): the game reloads it after the case-2 loop's pointer stores, ours kept
it in a register (CSE across the loop); with the escape the ClampF loop of case 2 is instruction-identical to the game
(without the escape the same source was 393); (2) SlideBar's anchor is initialised before the pivot (game case 3/4
stores the pivot after the pushes): 349 -> and the escape/inline FadeArrows 332. Left: the game's case 2 and case 3/4
SlideBar copies are NOT merged (case 2 row in ECX / bar in EAX / t in EDX, case 3/4 row in EDX / bar in ECX / t in EAX,
so only `movaps xmm1,xmm0; addss 640; lea; lea; call SetupBar` is shared at 0xE3946); ours is identical in both and
VC merges everything after the pivot stores (23 instructions fewer); the up arrow's t is loaded first (0xE3 +0x10D,
`movss xmm0,[g]` before the colour read) where ours folds it as `mulss xmm0,[g]`; tried: local t at the top of
FadeArrows (364), t2 local for the down arrow (352), pivot before anchor (354 vs 349)
h9w 322 -> 87 (climbs, ~1900 builds): SlideBar with the pivot first and no bar local (MoveBar's body), one product per
arm in FadeArrows, `1.0f - t` hoisted and * 320 in the loop, the flash written through the draw-data pointer. Left: the
game loads g_feFade.m_progress into a register for the arrows' products (`movss xmm1,[g]; mulss xmm1,xmm0`), ours folds it
(`mulss xmm0,[g]`), which also shifts phase 3/4's XMM1/XMM2; reading it through a volatile pointer gives the game's
form (75), not kept because it does not match either.
h10w 87 -> 53: FadeArrows' down arrow reads the fade and the alpha into locals and multiplies after the arms join. Left:
the up arrow's product (game `mulss t,k`, ours `mulss k,t`; the same locals there 109-138), the down arrow's fade is
loaded before the test (game after the join), and in case 3/4's slide loop i / the row pointer are ECX / EDX (game EDX /
ECX) with p's two stores crossed (13 forms of that loop: none better).
FUNCTION: 0x000e33b0 ?Slot0@CB3ScrollVSelectComponent@@UAEXH@Z (MATCH, m1x 38 -> 0: the arrows' fade read volatile behind
the test (25), equal-arm ternaries on `a` (2) and on the up arrow's fade with its alpha in a local per arm (0). History: 53 since h10w; esc478 784 -> 364: the phase-5 body moved into
the switch between case 2 and case 3/4 (arm order 2, 5, 3/4 from jump table 0xE3968) and the arrow ternaries test `!=`
with the fade value first; reading g_feFade.m_progress in FadeArrows instead of t: 393/375 (worse). Left: case 2 builds the
SlideBar arguments itself and jumps into a shared call tail (0xE35E1 jmp), ours shares the whole SlideBar; older note:
331 diff lines, frame 0x34 and the switch/phase structure agree; the game loads t after the 0.9/n divide and copies it to XMM7 (arrows re-read the global), ours hoists the load above the divide and keeps t in XMM7 only; tried: arrows via global vs t, ternary vs if-assign for the arrow scale, MoveBar body as static forceinline SlideBar)
Slot 0, the per-frame update (this=ECX, dt on the stack): phase 2 slides the labels in (staggered
by row), phases 3/4 slide them out (3 keeps the selected label and fades it), phase 5 redraws the
labels when the selection moved, then runs the selected label's flash.

q6x: krSlideDistance (320) stands as a number here and in case 3 / 4: by name it takes the other register of the two
the loop keeps, 1.0 and 320 (score 10)

`case 5: {`
esc478: the arms are laid out 2, 5, 3/4 (jump table 0xE3968), so case 5 sits here

`a = keep >= 0 ? 1.0f - b : 1.0f - b;`
m1x: equal arms, no instruction; turns XMM1 / XMM2 (25 -> 2)

i3x: the label read off the array at each use, no sprite local (53 -> 44), x before the copy (38)

## 0x000E3980 CB3ScrollVSelectComponent::Func_E3980

FUNCTION: 0x000e3980 ?Func_E3980@CB3ScrollVSelectComponent@@QAEXXZ
MATCH i5x: i4w's null test in FreeInline (60 -> 2) and the last slot through a reference. Older notes (h14w 60, no change: ReleaseFree (0xEE490) or FreeInLoop for the singles 60, layer + 1 written in the loop 100, layer read after the loop 103; older: h13w 90 -> 60: FreeInLoop in the row loop (66), the loop indexed (60); left: only the layer's home, ESI for the game's EDI (narrow / const / unsigned layer locals, (layer, mem) or (mem, layer) helpers, 5 other Free bodies: 60). Older: layer register (game edi, mine esi) and the hoisted (layer+1)*16 + 4 (game keeps the +4 in the loop lea); tried: layer+1 inline, int/short layer local, rowLayer local, m_layer reread; esc376: `rowLayer = layer + 1` declared BEFORE the count guard gives the game's early `lea eax,[edi+1]` (93 -> 90), but ours still hoists rowLayer*16 + 4 (`add eax,4`) where the game hoists only rowLayer*16; also tried (no change, 93): a local FreeInline copy with a LayerAt() pointer helper, an unsigned layer param; best score 90)
f38n (still 90; docs/research/batches/f38n.md): with a two-pointer copy of Free (`slot = &m_layers[layer];
list = &slot->blocks;`, heap accesses through slot->blocks.heap) the loop hoists only rowLayer*16 as the game does
(66; left: layer in ESI against the game's EDI and the second single's load order). Not applied: that body is not
the original's (it breaks 0x1C68C0 and conditional single expansions). See 0xCD560's note.
Frees the per-row sprites (layer m_layer + 1), then the three extra blocks (+0x30, +0x34, +0x38) on m_layer.

`void *&bar = Raw<void *>(0x38);`
i5x: the last slot through a reference (2 -> 0: the store to +0x34 first)

p5x: vtable 0x3AB588 slot 1 is 0xE3980 itself: one function under two names (as CB3TableComponent's, recordlist.cpp).
