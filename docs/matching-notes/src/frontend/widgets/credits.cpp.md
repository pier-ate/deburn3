# Matching notes: src/frontend/widgets/credits.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`list->used = block->next ? block->next : 0;`
i4w: the null test sets the ECX / EDX order of the push

## 0x000C3370 C_vt_003AB518::Func_C3370

FUNCTION: 0x000c3370
(esc244, ddc body: the aligned entry comes from the named `size` local: a CVec2 temporary gave `and esp,-8`;
the driver calls it from an aligned helper as the game's FlowStepA/B/C do)
Resets the widget (state 3 when `startInState3`), clears its sprite cache and builds the root node: the
viewport rectangle (0x406EC0 .. 0x570410), registered as the widget layer's root.

## 0x000C3620 C_vt_003AB518::Release

FUNCTION: 0x000c3620 (i4w 4 -> MATCH: the null test in FeFreeNodeInline's unlink. Older: two register choices in the inlined root-block unlink: ecx reused for heap->freeList, mine edx then ecx; tried: loop forms, helper inline, heap local, freeList local, session hk1_18: inline unlink with node/parent re-reads (42), fl temp before/after unlink (4 / 38), else-arm first (15), slot pointer &heap->freeList (14), CFeBlockList reference (25) - the same ECX/EDX tie remains (best 4), FeFreeNodeInline helper as in C_vt_003AB488 with FreeChildren inside, list-before-block order = 24, d.root member access = 84; sv64_07 all 4: list-less node->parent->kids (21), next/prev/heap/freeList-slot locals, assignment-in-if, separate (list,mem) helper, node local, else-arm first (7); esc149: the real FreeChildren 0x1C1740 body in the driver instead of the stand-in: still 4 (reverted); the same ECX/EDX tie sits in 0xEA640, 0xB5AE0 and 0x1C9DE0 (one free-list push shape, robust to every local/order form); suspect: allocator tie in the join after the prev/next arms; esc318 class: scratch-register tie only (4 regalloc rows); esc563 (still 4): the game ALWAYS loads list->heap into the register of the else arm's `block->next` temp (201 free-list pushes scanned); ours picks EDX whenever the list sits in a callee-saved register, so the 10 game sites with else=ECX (0xB5AE0, 0xBF860 x2, 0xC3620, 0xC5670, 0xD9860, 0xE99A0, 0xEA640, 0xF0910, 0xF1DB0) all differ and no MATCH has that shape; tried: the real FeFreeRootSprite body inlined cross-module from the driver (list-first 24, block-first 4), bool-valued prev/next/fl tests, `&list` always-true tests, one shared void * for the else-arm next and heap (VC splits the webs: 4), heap local re-read; 600 s permuter --gen mix 4; esc640: ~110 probe variants (build/agent_esc640) prove the
choice source-invariant: VC rotates block-local scratch temps and the fall-through else arm's temp is the last
one before the push; only a different block order or an extra live temp flips it, both change the bytes
(ltcg-matching.md "esc640"); best score 4)
w20c (still 4): the twins 0xB8360/0xB8410 (CFeTallyObj::FreeSprites/FreeAll) have only the sprite FreeInline loop,
not the root-node unlink, so no new shape to port. The diff is the same two rows: the game keeps list->heap in the
register that then holds heap->freeList (ecx, the else arm's block->next temp), ours puts heap in edx.

esc44 wrapper: 0xC36F0 is a 16-class body (CVec4 copies); called straight from it, 0xC3D00's callee
0xC3E90 lost its EBX `this` to the stack (two levels down).

## 0x000C36F0 C_vt_003AB518::Func_C36F0

FUNCTION: 0x000c36f0 ?Func_C36F0@C_vt_003AB518@@QAEXH@Z
(esc244, ddc body: both 32-sprite loops are plain loops VC unrolls by 8; the sprites are read through
this+0x0C, not m_data, for the game's pointer bias)
Per-frame update (dt is a float passed as int, this=EAX): state 0 scrolls the cached sprites up while
the next entry's height is worked out, 1 starts the fade, 2 fades the sprites' alpha out, 3 waits.

## 0x000C3CA0 C_vt_003AB518::NextSprite

`int tex = g_feFade.m_texDict.m_textureId;`
esc70: the member keeps this load above the counter store

## 0x000C3D00 Func_C3D00

FUNCTION: 0x000c3d00
(esc244, ddc body.) Convention (as the game): w on the stack, kept in EBX, so 0xC3E90 gets this=EBX. Two
harness/caller pieces give it: 0xC36F0 calls it through the esc44 wrapper C518UpdateTarget, and the driver
takes its address from an aligned helper.
Works out the animated value's target from the current entry of the text table: moves its nodes,
the pixel height it needs (per kind, plus extras for some styles) and the rate to get there.

`CONV_STACK_ASM(w);`
esc692: w on the stack in the whole-program link too (it took EAX there, caller-pop)

## 0x000C3E90 C_vt_003AB518::Func_C3E90

FUNCTION: 0x000c3e90 ?Func_C3E90@C_vt_003AB518@@ (NONMATCHING h5w: MATCH once SetPromptText takes (font, pos, pivot, colour, a, b, c, height, text, d, maxWidth) and both vectors are argument temporaries, as below (with the text second: 57, or 32 with the pivot as a local); earlier: 39 -> 32: the prompt's position as an argument temporary (both as temporaries 57, only the pivot 42); tried: 9 SetPromptText parameter orders x 3 forms (39-90), an inlined prompt helper with 10 parameter lists (66), string slot pointer (51-59); left: strings[id] is read before the pivot stores in the game and h / strings take EAX / EDX (ours EDX / EAX); esc344 66 -> 39: the kind 8/9 arm reads the height
and the g_textBank->strings base into locals first (the game loads both before the pivot/pos floats); left: the
game loads strings[id] right after pushing &pivot, before the pivot/pos stores (a text local before/after
pivot/pos: 54-56), and h/strings registers swapped (EAX/EDX); see below; esc228: not a declaration order case, this=EBX follows the caller 0xC3D00's stack param; best score 107)
f9d: no change (39) from strings declared before h, h inline in the call, a `bank` local, a `spr` local before or
after the vectors; no h/strings locals at all 66.
esc76: promoted out of B3_MVP. It used to cost FeCentreNodes 0xC40C0 its match: its CVec2 locals make
0xC3D00 aligned (W) at the FeCentreNodes call, and FeCentreNodes, holding named CVec2 locals, then lost
its own `and esp,-8`. FeCentreNodes now stores temporaries into the members (esc75 rule) and keeps MATCH.
NONMATCHING: convention (this=EBX, style=EAX, id on the stack), block order, the font-text arm and the
tail match; the prompt arm and the banner arm schedule their loads differently (game: g_c518Heights[kind]
then g_textBank->strings before the two vectors are built and the text index after the pushes; ours
loads the strings base after the pushes; banner: g_fe_46465C / this->current loaded earlier in the game).
Tried: if/else order (id != 0xF90 first matches the game's layout), vector declaration order (pivot
before anchor matched the font arm; size, pivot, pos for the banner).
esc228 (mixconv "short": the game's extra register is `this`=EBX, ours pushes it): not a declaration-order
case (style is the only scratch param and already EAX). The caller is the cause: the game's 0xC3D00 keeps
its stdcall stack param (the game pushes w at 0xC3781), ours gets w=EDI/EAX. PIN_FUNC(Func_C3D00) in the
driver reproduces that (0xC36F0 450 -> 415, 0xC3D00 125 -> 115) but this function then realigns
(`and esp,-8`) and still takes this on the stack (107 -> 151): reverted; next step is R7d on the pinned
build (why our C3E90 is not entered aligned from C3D00).
Lays the next cached sprite out for text id `id` (style's low byte = kind): a banner icon (id
0xF90, kind 10), a prompt text (kinds 8 and 9) or a font text in a g_feFade colour. Returns the
sprite, or 0 when nothing was laid out. this=EBX, style=EAX, id on the stack.
esc244: `style` is an unsigned short (0xC3D00 passes its table word unwidened, ddc's finding).

## 0x000C40C0 FeCentreNodes

Temporaries stored into the members, not named CVec2 locals: the game realigns here (and esp,-8)
although 0xC3D00 calls it aligned; named locals make it W and the realign goes (esc75/esc76).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`SC518Entry g_c518Table[706] = {`
0x003EB150 (q31x: from core/gamedata.cpp)
