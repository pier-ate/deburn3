# Matching notes: src/cg1/render2d/spriteview.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

render2d/spriteview: the game's source file of row 566 of config/xcu/header_profiles.csv. Part of batch2d.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x001C61A0 DrawFeTwoToneRectB

FUNCTION: 0x001c61a0
The same two-tone rectangle with the colours interleaved (left, right, left, right per corner order).
esc205: cols[2]/[3] are copies of cols[0]/[1] (sv34_03's form) and the corners are 0x1C6020's
(q[1] = (q0.x, q3.y), q[2] = (q3.x, q0.y)); the old corner order cost 19 of the 98.

## 0x001C6320 Apply2DPoolFlags

Component-wise min/max of two points (esc205: both components into float locals first, x before y, then one
CVec2 temporary that the caller assigns: the game's `x; y; temp; copy` store sequence at 0x1C63F4-0x1C643D).

## 0x001C63A0 Step2DPool

FUNCTION: 0x001c63a0
Applies the layer's clip rectangle (rec->m_0C) as the scissor when it differs from the previous
layer's (acc); returns the layer's clip. esc205: the source re-reads rec->m_0C at every use (the game's
`mov eax,ecx` copy for the end sum and the `add eax,0x20` hi reload are those re-reads; a clip local gave
acc=ECX), compares `rec->m_0C != acc` (cmp ecx,eax) and builds lo/hi with the ClipMin/ClipMax helpers.

## 0x001C6500 Draw2DPool

FUNCTION: 0x001c6500
f2d 2 -> MATCH: `parent` read through its own `(CFeSpriteDef *)(node + 1)` cast, declared before `s` (reading it as
`s->m_38` made scaled.x load savedSize.x first); node typed CFeBlock * (neutral).
(formerly NONMATCHING frame, slots and flow match; only load order of operands differs: game pos.y loads parent first, pos.x add loads scaled first, size.x loads node first, colour movaps parent then node; ours the reverse at each; tried: tint named/inline, colour operand order (node-first is worse: extra movaps hoist), size operand order, CFeSpriteDef vs 0x20-byte SFeRect local; suspect: per-component explicit float statements instead of CVec2 operators; esc205: the node as a CFeSpriteDef at block+8 (pos/size/colour/invSize = draw data/m_38 parent/draw) instead of byte offsets: 22 -> 20 (the size.y/pos.y loads now agree); swapping the tint, size or pos operands, or `pos * size + savedPos` in one expression: 20-27, the commutative load order does not follow the source; esc237: size before pos 54, a `CVec2 psize = parent->savedSize` copy 84, `s->colour * parent->savedColour` 20; esc597 20 -> 2 (permuter, cleaned by hand): an `if (node) do { .. } while (node)` loop with `CVec4 tint` declared above the do and assigned `s->colour * parent->savedColour`, `spr` declared before `parent`. Left: only scaled.x's operand order (game pos.x then size.x, but size.y then pos.y); not moved by: operand order / declared-then-assigned scaled (32-variant grid), a const-ref alias, a pos copy, a repeated statement, ctor-form / reversed / member-form multiply helpers (probe), tint inside the loop, a named Vec4Min result; 2 permuter runs (556 + 300 variants) from 2; esc659: scaled as a copy of pos (or of savedSize) multiplied in place 89, per-component statements in the game's operand order / through a `const CVec2 &psize` / through float locals 84 (a declared-then-filled CVec2 costs a slot), `const CVec2 *p = &s->pos` 12, spr.size computed before scaled 45; best score 2)
Draws every sprite node of a pool record: the node's rectangle and colour are resolved against its
parent's saved rectangle (pos * size + origin, colour * colour clamped to white) into a local
sprite and handed to the node's draw callback together with the node's own draw data (+0x28).
Node layout: block link (8 bytes), pos +0x08, size +0x10, colour +0x18, draw data +0x28,
parent +0x40, callback +0x44.

The parent is read through its own cast of the block, before `s` exists (f2d: with `s->m_38`
the first multiply loads parent->savedSize.x before s->pos.x).

## 0x001C6660 InitSpriteView

FUNCTION: 0x001c6660
g21: MATCH without the volatile. CPool::Init 0x1BEF30 has a 6th parameter its body never reads (the bytes
available at `memory`: an assert-only argument, dropped by LTCG); passing `rest` there keeps the game's
never-read store of totalSize - poolBytes (0x1C66A7) and totalSize in ECX, and `rest - nodeBytes` to
InitPoolView2D (unread too) keeps nodeBytes above the Init call. CONV_STACK_ASM(mem) is still needed (28
without). Whole program (relink g21_b): score 0, with CPool::Init's EBX restored (loadscreen 0x63050's
MulColour helper + hud/timewidget's InitHudSpriteView wrapper). The g20 notes below describe the superseded
MATCH_VOLATILE form (`MATCH_VOLATILE int restHome = rest;` + the 5-argument Init).
g20 (90 -> MATCH): four things together, each needed (variants in build/agent_g20/v18.txt: without the 4th
argument 95, without the volatile 50, without the stack `mem` 28, sizes not computed first 25-49, loop
without the `list` pointer +12):
1. `rest - nodeBytes` is passed to InitPoolView2D as a 4th argument its body never reads. LTCG drops the
   argument, but only after the expression gave nodeBytes a second use, which keeps its computation above the
   CPool::Init call (EDI) and nodeCount in a scratch register (EDX).
2. MATCH_VOLATILE restHome: the game stores totalSize - poolBytes into a stack slot (the dead `view` home,
   0x1C66A7) before the CPool::Init call and never reads it. No plain form keeps that store (tried g20: by
   reference / by pointer cursor helpers, a cursor struct, a dead loop counter, address-taken or asm-named
   locals, an unread `int *` argument, an argument with dead arithmetic in the callee or forwarded to a
   callee that drops it, a call to an empty function, an unused return value; all delete the store and with
   it the totalSize parameter). The volatile local packs into the `view` home by itself and keeps totalSize
   in ECX.
3. CONV_STACK_ASM(mem): the game takes mem on the stack and spills poolEnd into its home (0x1C6692);
   without it mem arrives in EAX.
4. Both sizes computed before the first store, and the block list written through a pointer local.
Whole program (relink g20_a on build/ltcgfull_g20): the entry is the game's (ECX, EDX, ret 0x10) and the
callers load both (0x63050 46 -> 8, 0x15A60 23 -> 7), but this body scores 86 there: CPool::Init 0x1BEF30
takes its size on the stack (`push 0x40`, game EBX) and InitPoolView2D 0x1C17F0's draft takes layers=EDI,
view=ECX. ebxhunt sublinks with this body: math/spheretree + render2d/sprites/006 keep EBX, + gameobj keeps it,
+ loadscreen or + hud/timewidget (each alone) loses it; a forceinline wrapper around the Init call here and one
around hud/timewidget's call (relinks g20_e1, g20_e2) change nothing. Open.
History (esc293: declared __stdcall (nodeCount, totalSize, ...), unpinned, score 94 -> 90: all three game callers set ECX (totalSize) before EDX (nodeCount), so nodeCount is declared first and the convention is LTCG's (0x63050, 0x15A60 MATCH with it). Our body still loses totalSize under LTCG (the game keeps it for the dead `sub ecx,eax` spill); the old explicit __fastcall form lost it too in the MVP link (build/mvp_1101: mem=EAX, no ECX/EDX params): only its harness PIN kept ECX/EDX; esc205: scored for the first time (the bare `NONMATCHING` hint was read as the symbol name): 94. The game spills totalSize - poolBytes (`sub ecx,eax`) into the dead `view` argument slot ([esp+0x20] at 0x1C66A7) and never reads it, so that value is live across the CPool::Init call in the original source (a use LTCG later dropped?); ours deletes it; tried: `mem`/`totalSize` reassigned as running cursors, a char *p cursor, nodeBytes computed first (94-97); esc374: a 4th `int bytesLeft` param of InitPoolView2D carrying `rest`, unused by the callee (the dead-argument residue hypothesis): 107, LTCG drops the param AND totalSize again and re-conventions the whole function (mem moved to ECX); reverted; see the notes below)
The game passes InitPoolView2D the pointer poolEnd + nodeBytes: it stores poolEnd (EBX) into the `mem` arg slot
and reloads EAX from there (0x1C6692/0x1C66B0); totalSize - poolBytes only goes to the dead `view` slot
(0x1C66A7). p479 passed `rest + nodeBytes` (an integer) instead and the MVP build faulted writing the root node
(InitPoolView2D cr2=0x2620, 2026-10-13 smoke). It computes the node-pool byte count early in EDI, mine keeps
nodeCount live and recomputes after Init; tried: expression order x4, early/late locals, pinned vs free
__fastcall, per-iteration pools reload
g11 (read only, no build): the game's entry is exactly a DECLARED __fastcall (ECX = 1st, EDX = 2nd, four on the
stack, ret 0x10). g11 measured in effectsmanager.cpp that a customised function's scratch register parameters start
at EAX whatever their declaration position, so ECX/EDX with EAX free reads as R1 (declared convention kept: the
original took the function's address somewhere the linker removed), i.e. `__fastcall (totalSize, nodeCount, ..)`
plus a link-only pin (effectsmanager.cpp LinkOnly_FxMemberPins) rather than a body that "keeps totalSize alive". Against
it: the callers load ECX before EDX (esc287), which the (nodeCount, totalSize) order explains. Not tested:
it needs include/cg1/twod.h and the three callers.
g16: tested in a whole-program relink (scratch copies of this TU and the three callers, `__fastcall
(totalSize, nodeCount, ..)` + a link-only address-taking pin) and REFUTED: the pin keeps ECX / EDX and the
callers load both (0x63050 46 -> 10, 0x15A60 23 -> 13), but a declared __fastcall call loads EDX before ECX
(`mov edx,0x64; mov ecx,0x3000`) and the game loads ECX first at all three sites. So the convention is LTCG's
own, as the (nodeCount, totalSize) __stdcall declaration gives once totalSize is live in the body; the root
is still the body (the `sub ecx,eax` value stored into the dead `view` slot).
Sets up a sprite view: `numPools` 16-byte pool records at `mem`, then the node pool behind
them (nodeCount 0x50-byte nodes, 16-byte aligned), then the root node.

## 0x001C67D0 CSpriteView::Render

FUNCTION: 0x001c67d0
esc205: matched once Step2DPool 0x1C63A0's own body put acc in EAX (the last diff was that callee's convention).
Draws `count` pool records of the view, starting at `firstPool`.
