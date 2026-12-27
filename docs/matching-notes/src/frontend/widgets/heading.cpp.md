# Matching notes: src/frontend/widgets/heading.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(q28x) The compiler loads the second term of a sum first in a start-up function (0x2A7860, 0x2A7890).

esc44 wrapper (esc72): Func_C8A60 and FeTitleSetStyle hold CVec2 objects; their direct calls into
FeTitleApplyStyle -> WStrFormat took EBX (WStrFormat's arg4) away in the whole program.

esc44 wrapper: FeTitleSetStyle's CVec2 locals would move SetupTextSprite's spr/pos/pivot (ESI/EBX/EDI) to the stack.

esc44 wrapper: FeTitleSetStyle's CVec2 locals otherwise push SetupFull's `this` to the stack (R11).

## 0x000C7C60 CFeTitleSprite::SetupArrow

The strip's origin is an expression temporary in the game (w50i: by-reference parameter, then the address).

## 0x000C7CF0 FeArrowDraw

FUNCTION: 0x000c7cf0
h7w 113 -> MATCH: the rotation comes from a helper returning a CMatrix2D by value, its y row set field by field before
x and t (that is the temporary at [ebp-0x28] the game copies into m), and the two negated half sizes are locals.
History: (w50i 114 -> 113: the strip origin as an expression temporary (ArrowStrip, const CVec2 &); frame 0x4C vs 0x40, the ctor temporaries still not shared; w27b 114 unchanged (read only, twin of 0xF9410): game temporaries: ctor CVec2 temps at [ebp-0x28..-0x14] in order (co,-s), (s,co), (0,0), copied into m = [ebp-0x40..-0x28], then m.t written over the zero copy; ours gives the (0,0) temp its own slot [0x40]/[0x3c] and keeps a cos copy in EBX. esc545 151 -> 114:TransformPoints 0x48090 made an `extern inline` COMDAT in
matrix2d.cpp, so the zero is no longer kept in XMM4 across it (game: xorps xmm0 again at 0xC7ED7); left: frame
0x54+EBX vs 0x40 (ours keeps a cos copy in EBX and gives the CVec2 ctor temps their own slots; the game builds the
temporary matrix at [ebp-0x28] in place); tried esc545: six-float ctor (115), direct init m(..) (118), three-CVec2
ctor (115), m declared first (114), m.t.x/y written separately (135). Earlier: same maths and calls as DrawFeIconSprite 0xF9410; ours hoists the zero into XMM4 (game re-xors xmm0), frame 0x38 vs 0x40 (game keeps the half temp and an extra cos slot), uv stores scheduled after the corner/matrix stores; tried: texture read late, m.t zero-then-fields, half assignment forms, no named neg, uvs as CVec2 stores)
Draw callback of the arrow sprite: the textured quad (ctx = the sprite's invSize slot: texture, angle in
degrees), rotated about its centre.

## 0x000C7F10 CFeTitleSprite::SetupFull

FUNCTION: 0x000c7f10
(this=EAX, pivot=ECX, anchor=EDX, caller-pop via the esc44 FeTitleSetupFullW wrapper in FeTitleSetStyle, R11;
matched in the ddc project.)

`void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);`
0x1C7C90 (game order, esc100)

`for (int i = 0; i < 4; i++)`
i3w: a loop over the uvs just set, which VC unrolls (113 -> 15)

## 0x000C7FF0 FeTitleBackDraw

FUNCTION: 0x000c7ff0 ?FeTitleBackDraw@@ (MATCH i3w 113 -> 0: the arc's four points as a loop over the uvs just
stored (113 -> 15, every stack slot), q[1] of the second strip and the line centres through CVec2::Set (15 -> 0); i1w: the
banner with its two lines and the arc as inline helpers; h11w: the tint in two steps, off / ext assigned;
spr/ctx cdecl, EBP frame with `and esp, -16`)
The title backdrop: the dark banner strip at the top, two horizontal lines (1 px half-thickness, fading from the
panel colour B at the ends to A at the screen centre) along its top and bottom edges, then the blue arc texture
drawn as a 4-point strip and its mirrored 3-point continuation. All in the 2D scratch g_2dCorners
(colours at +0, line corners at [12], uvs at [18], banner at [22]).

## 0x000C8A60 Func_C8A60

esc683: the medal cue through an inline candidate. SetArrow / FeTitleSetStyle are reached from realigned
frames in other objects (C_vt_003AC06C Show 0x86F70 -> SetText 0xC9240); their direct PlayMedal calls took
FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 3: no aligned function in this
object). esc568's rule, below the holder.

## 0x000C8BF0 CB3HeadingComponent::SetArrow

`CVec2 *sz = &n->size;`
esc612: keeps the pos zeros ahead of the size stores

## 0x000C8F10 FeTitleSetStyle

FUNCTION: 0x000c8f10 ?FeTitleSetStyle@@YG_NPAVCB3HeadingComponent@@H@Z
m33x: 21 -> 0 with the plain code, after c1x had linked the real SetupTextSprite 0xF8590. All forms below were tuned against
the wrong stand-in and are not needed. (History: m21w 2 unchanged, 11 builds: `x ? x : x` on img, icon or &at 2 with the img local, 42-62 without it. m16w 2 unchanged, 48 builds: the texture would take EDX if one more single-use value took ECX between Alloc and the
texture load (seen in a wrong form that sign-extends the icon there, 18); index / address / 64-bit / struct spellings, equal arms and changes in the other cases do not supply it (2-66). m12w 2 unchanged, 52 forms: icon kept alive past the load (an equal-arm store on `icon > (int)spr`) moves the texture from EDI to ECX (5-11), nothing gives EDX. m10w 2 unchanged, 8 forms: the texture by memcpy, volatile, equal arms 2-9. m9w 2 unchanged, 13 forms. f38s 17 -> 2: case 6-9 stores m_14 first and reads the icon texture through a `CTexture **icons = &g_feArrowTexture` local, `img = icons[icon]`; the m_14 store, the texture load, the &at lea and every push now sit as in the game. Left: the texture lands in EDI, the dead icon index's register, game EDX: `mov edx,[edi*4+0x464654]; push edx`. Still 2: icons / img / icon declared at function scope or on top of the case, icons shared with case 4, `*(icons + icon)`, `icons += icon`, unsigned icon, a uv or colour pointer local beside it, m_14 read back for spr; worse: img inline in the call 42, a `where = &at` pointer 42, `at` before the texture read 42, a slot pointer taken before Alloc 11, signed char icon 38; without the icons local the same order gives 21, with a real array declaration too. History: f6b 17 -> 17: with the m_14 store before the texture read the store and the read sit as in the game, but the texture takes ECX (game EDX) and that pushes &at's lea from before the colour push (game, ECX) to after it (EDX): 21 for img read inline in the call, img local after m_14 with size/pv after it, img local read after `at` with a named `const CVec2 *where = &at`; the sprite re-read as `w->m_14` for the call 52. The game has one more scratch temp between Alloc's this (ECX) and the texture; not found. esc627: 17; case 6-9's m_14 store sinks below the size/at stores (game: right after the uv1 push, img loaded after it into EDX); m_14 before the img read places the store but img takes ECX and the &at lea/colour push move (21), img inline in the call 21, img/at/m_14 order 17, m_14 through a `CFeSpriteDef **` slot 17 (does not pin it); older: XMM numbering and store schedule: game keeps zero in XMM4 and extra in XMM5 (ours XMM3/XMM4, SetupFull here is itself NONMATCHING and clobbers fewer XMMs), pushes esi/edi after the field stores, stores the pivot (0,0) pair at [ebp-8] before the (0,y) pair; the case bodies follow the disassembly and the byte-index table/dword table are reproduced; tried: FeTitleEventTextId stand-in as a clobber (spilled extra) vs a leaf, anchor/pivot declaration order. esc331: by 2026-11-02 only the case 6-9 tail differed (21): the game loads the icon texture into EDX after the m_14 store and computes &at (lea ecx) before pushing the colour; the `img` local loaded before the m_14 store gets the lea order right (17: the texture lands in EDI and the m_14 store sinks); img after the m_14 store or inline in the call 21. Class: register/schedule tie)
f38t (2, unchanged). Game argument order at 0xC9198: push 0, push uv1, m_14 store, texture load into EDX,
push, then &at into ECX before the colour push: the texture is an expression temporary there, with &at numbered
before it. Tried: the position as an inline `&CVec2(x, y)` temporary with the texture inline (27: own slot, frame
0x24), texture inline + `where = &at` after the constructor (21: texture ECX, &at EDX after the colour push),
texture inline + `CVec2 at; at.Set(x, y)` (21, same code), `style = g_feTitleIconIdx[style]` as the index (2).
Activates the title widget in state `type` and builds the sprites for it: the backdrop always,
then (types 0-2) an arrow with its sound, (4) the banner icon, (6-9) an icon from the icon table,
(10-12) the caption of a style, (14) the caption text of the current event.

m33x: the texture as a plain argument, like case 4 (21 -> 0; no icons / img locals)

## 0x000C9240 CB3HeadingComponent::SetText

FUNCTION: 0x000c9240
esc612 MATCH (31 -> 0): FeAddChildParentFirst writes size through `CVec2 *sz` and colour through `CVec4 *col`,
FeResetRect size through `CVec2 *sz` (C_vt_003AB4E0 0xBD180's form); the pos zeros no longer sink. History: (NONMATCHING store order inside the two rect-reset groups (original pos stores first, parent store first; mine puts the xmm1 zero stores last) and the game returns bool (mov al,1; decl is void); tried: int-typed m_18 store, m_18-> per-field stores, forceinline helpers per group, parent-first order, reversed source order, AddChild's pos-before-parent order 37, `pos = CVec2(0,0)` 44; suspect: the scheduler sinks the xorps-zero stores, so the original likely reset the rects through another shape, e.g. a const CVec2/CVec4 copy or a CGt2dFrame reset helper; best score 31)
Sets the title text: style, then a root node under the front end's root with the text layer.

## 0x000C9370 FeTitleLayoutText

Steps the timer and hands the flag back: the game reads the flag byte before the step (m12w; as a parameter of an
inlined helper it is read first without a local of Slot0's own, which turned the operands of the slide-out sums).

## 0x000C9460 CB3HeadingComponent::Slot0

FUNCTION: 0x000c9460 ?Slot0@CB3HeadingComponent@@UAEXH@Z (MATCH in the harness since m12w, 19 -> 0: StepTitleTimer, and the slide-out product's first factor read through volatile (4 -> 0, the factor order). Older: m9w 19 unchanged, 23 forms: the timer's step written in both arms of the +0x28 test puts the byte test in the game's place (34, only a `movaps xmm1,xmm0` missing). 19, h18w 34 -> 19: the timer stepped through a reference and tested through it, the slide product read from the member; left: the +0x28 byte is loaded and tested after the step (the game: before it), ~690 forms. h10w 63 -> 34: the UV pair through one named pointer (63 -> 38), the timer step written on the member, and `k = g * timer`. Left: the game copies the new time (`movaps xmm1,xmm0`) before adding dt, so its XMM0/XMM1 are swapped in that arm; nine forms of the step and a re-read of v, none better. Before h10w, h6w: 15 more forms, none better (members instead of the t / v locals 74-76, other orders of case 2 156-260, CONV_EXPOSE(slide) 110-133). f10d: the XMM numbering follows two things: (a) the game multiplies with g_fe_57070C as the MEMORY operand (movaps xmm0,xmm1; mulss xmm0,[g] and movss xmm2,[this+0x1c]; mulss xmm2,[g]) where ours loads the global first and multiplies by the other operand, for either source order, `x = t; x *= g` (63) and a symbol+offset spelling (130); (b) in case 2 the game loads g_fe_557A60 straight into k's register and stores slide from it, ours loads XMM0 and copies; `k = g; if (..) slide = k / = g` moves the whole layout (223 / 227). Older:block layout and logic match the game (cases 2-5 first, slide-out block last, shared colour store), but XMM numbering differs: game keeps k=XMM2, zero=XMM3, 0.4=XMM4, -1=XMM5 and re-reads g_fe_57070C from memory, ours hoists g_fe_57070C into XMM2 (k lands in XMM3, zero XMM4, -1 XMM6); tried: goto-structured switch with 0/1 first and last (last gives the game layout), literal 0.0f vs a zero local, k/slide declaration order, operand order of the g_fe_57070C product)

`float &timer = Raw < float > (0x1c);`
h18w: stepped through a reference (34 -> 19)

`float f = *(MATCH_VOLATILE float *) &g_feFade.m_progress * krBarTitleSlidePixels;`
m12w: the game loads g_feFade.m_progress first

## 0x000C97F0 CB3HeadingComponent::Release

==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
address order; .bss in predicted name-hash order (docs/research/bss-order.md).
==== end datadefs ====

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

(q35x: the four titles 6-9 that have an icon. Until now ten entries from 0x3EBC52 on, whose first six were the end of g_c518Table.)
