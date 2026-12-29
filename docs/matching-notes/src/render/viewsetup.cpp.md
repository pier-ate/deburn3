# Matching notes: src/render/viewsetup.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

render/viewsetup. Part of carmeshdraw.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`#include "core/assign.h"`
AssignRef (esc631)

## 0x0002EBE0 InitBlurView

FUNCTION: 0x0002ebe0
esc631 6 -> MATCH: f1c stored through AssignRef (core/assign.h; the dead reference result moves `push esi` below the store).
History (NONMATCHING esc565: chained zero stores 9, a `float *z` view 6, the Tail helper 16, the textures load first 22, a bool b30 6, a float zero local 6; driver un-escape of g_hudTextures loses 0x2F260, of g_audioTime 6; 600 s permuter 6; the decompdecomp project counts this form as a match, our harness still says differs; see the note history in git for what was tried; esc271: the only diff is `push esi` one row early (before the f1c store); the textures local removed, declared first or initialised at the load, a shared float zero for f1c/f20 and b30 = false all keep it; esc322: removing the driver's extra direct call (the game's two call sites are both in InitGlassOverlay, which the driver calls) changes nothing; class: prologue push placement among stores (same class as 0xF2010), best score 6; esc611: a 500 s permuter run reached 0 (dp) with an alias chain, reduced by hand to `SBlurView *b = view; SBlurView *a = b;` at the top, `a->f00 = 0.5f;` and `b->f1c = 0.0f;` (everything else through view): MATCH, but rejected as junk (copies of copies, no behaviour); not enough: one copy for f00 and f1c, one copy for either, two independent copies (`a = view; b = view;`), Head/Zero inline helpers alone, both or nested (all 6). So the push placement is a scheduler tie that a copy-of-a-copy breaks; the clean source keeps score 6)
Resets a blur view to its defaults and looks up its mask texture.

`AssignRef(view->f1c, 0.0f);`
esc631: the dead reference result keeps `push esi` below this store (a plain store puts it one row early)

esc695: CreateEffectTargets' three Create calls go through this inline helper. LTCG decides who aligns the stack on the call
graph as written, before inlining: a function holding an 8-aligned object (Create's deleted CVec2) that is
called from two or more places is aligned by its callers, all the way up to main; called from ONE place it
realigns itself (`and esp,-8`), which is what the game's Create does. With three direct calls ours lost the
`and esp,-8` as soon as main was referenced in the whole-program link (docs/research/batches/esc695.md).

## 0x0002EE70 CGraphicsManager::Func_2EE70

`SBlurTune() {}`
(q34x) puts the object into LTCG's block of start-up objects

`v->t68[3] = g_k3A7950;`
the game reads the .rdata object, not a pool literal (esc370)

`static __forceinline void LoadBlurFont(CFont **slot, CTexDict *dict, const char *name)`
m29r: name by value

## 0x0002EF90 InitBlurEffects

(q36x) The fonts are three plain struct objects whose address nobody takes (render/bitmapfonts.h); as a table, or with a reference to one of
them anywhere in the program, the four early font loads of 0x2EF90 stay where they are written (39). i9b's nine variables gave the same in the harness.
FUNCTION: 0x0002ef90 (m36x 16 -> 0, 15 builds, computed with tools/schedorder.py: which pointer each store goes through decides its aliases and so its
priority; plain C++. m29r 22 -> 16, plain C++: name by value, fonts through their own pointer, tune values group by group. Older history: 22; m8r unchanged, ~33 forms: a dead CVec2 aligns the frame (112), a dead plain struct 22, borders 30; m4b unchanged, 19 forms: 22-43;m2b unchanged, 9 forms; i9b 37 -> 22: the fonts are nine plain variables, not SFontSlot g_fontSlots[3]: the four early font
loads are then the game's. Left: the xorps in front of the four c0 stores, the font name's load three stores earlier, and
XMM1 / XMM2 alternating over the tune loads (f18 written after f10 gives that, but moves the g_globalFont load: 24). h2f: 185 climber builds over statement order and operand forms, best 36, not landed. h1f (37 holds): font0 read at its store or through a reference 43, the font name
through a reference 44, i38 as members 45-52, the v1c zeros before c0 43. f42k 45 -> 37: `g_blurTune.f18 = 1.0f` written after f10 (tools/stmtsweep.py; 27 of
83 moves of the tune stores give the same 37): the emitted store order is unchanged, the 0.96 / 0.816 loads
alternate XMM2 / XMM1 as the game's; a second pass (c0[3] stored first) 35, not kept. esc638 56 -> 45: AssignRef on the v1c.x/v1c.y zero stores (54 single/pair
variants over the head stores; only the pair moved it), c0 stored one by one; left: the xorps still after the c0
stores (game first after the call), the font-slot loads (below); AssignRef on c0/0x3B0/b0c/v28/v30 on top: 45-80. Older: structure, frame, registers and the font blocks match; only scheduling differs: the game loads the font-table dict/font pointers (esi/edx/ecx) early between the first stores, ecx from [3E7B98] after the tune stores and eax=[3E7BA4] after the -1 stores, ours loads them right before the font stores; tried: CONV_STACK(gm), pad24, slot pointer reload per font, unescaped font table with dynamic init, hoisted locals for dict0/font0..2; esc370: dict0 + font2 locals at the font0 line (70), before v30 (83), before the +0x3B0 store (91), dict0 alone (56); c0[0..3] stored one by one (56: the game stores +0x38 first, ours +0x3C); escaping g_fontSlots (56), escaping the font-name pointers (64), giving them a dynamic initialiser (56); SetBlurTimes t68[3] now reads g_k3A7950 like the game (neutral); in ours g_globalFontName is the early load and the slot loads come late, in the game the reverse; best score 56)
Sets up the manager's blur effects: the debug vertex shader, the effect render targets, the view
defaults, the global blur tuning values and the three bitmap fonts, then selects view 0.

`v->i38[0] = 0;`
m36x: as members of v they do not alias v's later stores

`SVec2f &origin = ((SBlurEffectsView *)gm)->v1c;`
m29r: a second base name replaces esc638's AssignRef pair

m29r: group by group, the second group first: every load and store then has the game's register and address.
The first group first scores the same 16, but its stores are crossed (f10 where the game writes f00).

m36x: the two blur views (as in InitGlassOverlay) are bases of their own: +2 height for every store above them

`CFont **fonts = v->fonts;`
m29r: through their own pointer the font stores stay behind the float stores

`((SBlurEffectsView *)gm)->b49 = 0;`
m36x: another base than v: one successor more for the i38 stores

## 0x0002F380 CGraphicsManager::SetView

FUNCTION: 0x0002f380
esc622: MATCH (17 -> 0) with width/height/depth written through one `int *wh` slot at +0x108: the depth
store then stays before the ratio store (a depth-only slot left 7). History of the earlier attempts:
(regalloc/scheduling of the view-slot base and raster loads; tried: raw offsets, SGmView at this, int-arithmetic slot address, flag store last (57->53), SGmViewSlot array at this+0x90 (53->36); esc154: the slot written out at every use, `((SGmViewSlot *)(self + 0x90))[view].f`, gives the game's base ESI = this + view*0xA0 with +0x90 folded into each displacement (36 -> 17; a `views` array-pointer local stays 36); left: the tail schedule (game: h store and depth load before `xor eax,eax; test ebp,ebp`, ours after; flag first 27, `view ? 1 : 0` and re-reading +0x374 17); best score 17; esc310: the ddc import had moved the flag store before aspect/ratio and swapped them (28); restored ratio, aspect, flag (17); tried: ratio-first declaration, `bool split` local before the stores (24); esc580: `int split` local at each of 6 positions 17 (bool 24), depth local before the stores 32 / mid 17, w/h locals, a view pointer, `!!view`, float/unsigned/pointer depth copies, CONV_EXPOSE on aspect/ratio: all 17)
Sets up view `view`'s sub-rasters (the full back buffer, plus the second one if present) and
records its size, aspect ratios and depth value; remembers whether it is a split (non-zero) view.

`int *wh = &((SGmView *)(self + view * 0xA0))->width;`
esc622: width, height, depth through one slot

## 0x0002F480 CGraphicsManager::SetSplitViews

FUNCTION: 0x0002f480 ?SetSplitViews@CGraphicsManager@@QAEXXZ
esc622: MATCH (16 -> 0) with each view's depth written through a named `int *` slot (the esc590 lever);
the width/height/depth `int *` slot and a ratio/aspect `float *` slot also MATCH, an aspect slot stays 16.
History: (score 16 (esc341, from 55): width read before height/half in the top/bottom arm (the game's w in EDI under a local push edi: w is live across the cdq, so it cannot take EDX; 55 -> 25), views written through SGmViewSlot at self + 0x90 (+1 for the second; as SetView 0x2F380, esc154; the +0x370/+0x190 raster loads then stay after the stores, 25 -> 16); left: both views' depth store (+0x110/+0x1B0) sinks below the ratio store, the game keeps it before (SetView's open tail issue too); tried (esc341): one loop over the two views (54), inline helper per view (25), depth via this (25), width/height via int pointers (17 lines), depth before/after/last, aspect before ratio (all worse); earlier: rect declaration order, float locals first, RwRect[2] array, x/y store order; esc580: the same store-sink as SetView, whose esc580 forms (depth local/type, CONV_EXPOSE of the spilled aspect) all left it unchanged)
Sets up the two split-screen views (slots 0 and 1): the screen is halved (top/bottom when the
split flag at +0x0F is clear, left/right otherwise), both views take the same sub-rasters of the
back buffer and the aspect/ratio pair of the half-screen shape (4:3 or 16:9 source).

`int *d1 = &v1->depth;`
esc622: the depth store through a named slot stays before ratio

## 0x0002F650 RenderLoadingFrame

FUNCTION: 0x0002f650 ?RenderLoadingFrame@@YGXM@Z (m13r 74 -> 0: the two rule heights named in unused locals at the top. Before: m12r unchanged, 8 forms: a block border around the rules on top of the 34 form 40-65;m11r unchanged, 59 forms: `if (y > scale.y) origin->y = 0.0f; else origin->y = 0.0f;` in DrawLoadingRule 34, all 479 instructions, only the copied factor of scale.y * y left; m8r unchanged, ~32 forms of the rule helper: the game copies scale.y before the product with y; zero variable, operand orders, locals, references 74, others 162-413; m4b unchanged, 18 forms of the rule helper: CVec2 operators in the loop 624, corners as CVec2 temporaries 881;m2b unchanged, 29 forms: volatile scaling 139-413, own products 123-257, a ternary in the helper 902; 96.4%: frame, statics (guard bits of 0x754C30),
colours and the bar quads match. Left: the two Draw2DFlatRects calls set ECX (colour) before EAX (rects), the game
EAX first; in the rule quads the game keeps y in XMM7 and computes sy*y in a copy of sy, ours multiplies y in place.
h9b (74 holds): 150 climber builds and 12 single forms of the rule helper (y by reference, by pointer, by index into
s_loadingRuleY, both rules in one loop, six scaling loops, constructors), none lower.
f42k (78 holds): the rule helper with its loop operands swapped, `*=`, y by reference, q[1] / q[3] first, the y
components first, the scale in locals, Set(): same code; scaled on assignment without a loop 219, interleaved
per element 273, a named y + 2 179, y scaled first in the loop 166, a do-while walk 482; stmtsweep (374 moves)
best 76. l1b (74 holds): the bottom edge from the corner above it, a height variable, `+ zero` on any of the corners:
74 or 149-273. Draw2DFlatRects' set-up order is mixed over the game's 8 sites (argorder.py): not a declaration order)

Not used below, and no instruction comes from them. The compiler numbers a value where the source first names
it, and a product copies the factor with the later number: with the rule heights named before s_scale.y,
DrawLoadingRule's `scale.y * y` copies scale.y and keeps y, as the game does (m13r, 74 -> 0).
