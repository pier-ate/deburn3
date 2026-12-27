# Matching notes: src/frontend/widgets/C_vt_003AB5A0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`int g_buttonTextIds[15] = { 425, 426, 429, 286, 427, 428, 3984, 3984, 3984, 3984, 0, 0, 0, 0, 0 };`
0x003EBC5C (b6x: 15; g_promptButtons holds 0-14, 15 = none)

(q31x) From screens_026.cpp: the game has them between the button texts and the data of render_r329.cpp.

(q27x) Date and playing-time formats; nothing reads them.

## 0x000CBDE0 C_vt_003AB5A0::SetPrompt

---- widgets_003.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x000cbde0
Callers 0x75E8D, 0x7765D, 0x88466, 0x8AB3E, 0x8AC3E, 0x934BA, 0xB3BFA (all on g_widgetMgr+0xE70).

## 0x000CBE40 C_vt_003AB5A0::SetPromptTexts

FUNCTION: 0x000cbe40 ?SetPromptTexts@C_vt_003AB5A0@@QAE_NHPBG00H_N@Z
m23w 6 -> MATCH: the five zero stores at +0x20 are two arrays (labels[2], icons[3]), each through its own pointer.
Older notes: (m16w 6 unchanged, 17 builds: +0x70 / +0x74 set by an inlined helper 12-19, as one CVec2 28-95, +0x70 / +0x74 / +0x44 / +0x95 through the label or +0x68 pointer 22-38. m12w 6 unchanged, 8 forms: +0x70 through p68 or a reference 22, 30.0 in a local 12-60, an equal-arm label store 6. m9w 6 unchanged, 20 forms: each LayoutPrompt argument in equal arms on another 6, the +0x70 store's address in equal arms 22-37. m8w 6 unchanged, 24 forms: volatile and reordered +0x70 / label stores 6-16, equal arms on LayoutPrompt's arguments 6, a BLOCK_BORDER 6 / 51. h18w 12 -> 6: the +0x70 store after the first two pointers (858 store orders, 163 with AssignRef: none better); h14w 31 -> 12: the five zero stores +0x20..+0x30 through one named pointer; left: two of LayoutPrompt's pushes one or two stores early; about 700 store orders: 10 / 11 only in orders with no reason behind them, not kept; older: f43b 96 -> 31: (1) the +0x60 flag store written after m_active / m_0B (stmtsweep; the game still emits it first): 88; (2) the rows pick written out in each arm of the overlay.m_active if / else, the closed arm without Release tests (the game's 0xCC03F block never tests m_active; one shared pick re-tests it on both paths, the tests copied into the closed arm 145, a bool local 110-116): 31. Left: the game interleaves the first LayoutPrompt's pushes with the +0x74 .. +0x44 stores, ours pushes first (a second sweep of 15 moves: no change). Before, w27b 126 -> 96: the overlap test is one `||` chain `a.y > b.y || (first && b.bottom > first->y) || (!first && b.bottom > a.bottom)` (the game's second `cmp edx,ebx` at 0xCBF49 is the third operand's `!first`, entered from the second's fall-through; `je` for first == 0 jumps past it); swapping the overlay arms (`!m_active` first) 98. Left: the game threads the known `m_active == 0` into the zero arm (no Release test, direct `jg` into the shared push block) and tail-duplicates the `rows` dispatch into both arms; LayoutPrompt's constant pushes interleave with the +0x20..+0x44 stores. Older: esc618 181 -> 126:+0x68
through a named CVec2 pointer (164), `first` read in the else arm of the first overlap test (159), the rows arms in
the game's order (151), declared bool / returns true: the game ends `mov al,1` (126; widgetmgr.h + 5 stand-ins);
left: the LayoutPrompt pushes interleave with the +0x20..+0x44 zero stores in the game, the overlap compare loads.
Older: frame (and esp,-16), convention and control flow match; the game keeps this=EDI and g_feTextureId/style in ESI (we swap ESI/EDI), schedules the stores/constant loads differently, tail-merges the three D4700 arms differently and returns `mov al,1` (our decl is void); tried: tex local vs direct g_feTextureId, CVec2 temp vs float zero, CVec4 dead local for the frame; esc547 191 -> 181: the prompt byte stored after the tex load (183), g_graphicsManager.m_font escaped in the driver (the game loads it after the +0x84 store); left: LayoutPrompt's pushes scheduled earlier in ours)
Shows a button-prompt bar: allocates the two layout sprites, lays the rows out (a second time
with the other boxes when they overlap) and slides the overlay widget to fit the row count.

`CVec2 *p68 = &Raw<CVec2>(0x68);`
esc618: through a named CVec2 pointer (esc610 form): 181 -> 164

m23w: two arrays (SPromptBarView: labels[2], icons[3]), each through its own pointer (6 -> 0)

`else if (g_promptButtons[mode].first != 15)`
esc618: the game's arm order (`je` to rows = 0 last)

f43b: the rows pick is written out in each arm. The open arm re-reads m_active after the three stores
(`mov al,[0x550CBA]` behind `cmp eax,1`) and tests it per row arm; the closed arm (0xCC03F) has no
Release test at all and jumps into the open arm's D4700 tails.

## 0x000CC080 C_vt_003AB5A0::LayoutPrompt

h7w 83 -> 13 (template climb): style pinned with CONV_STACK (not exposed), rowCount = 2 stored inside each arm (VC
merges them), the label loop indexes v->rows[i] (no walker), rowCount / +0x5C stored through a pointer, the icon
height through a local. Left then: `top = boxA[1] + boxB[1]` (the game loads boxA[1] first and the boxB pointer late;
~90 spellings of the sum and its place: 13 or worse) and the `mov al,[mode]` one row late.
m8w 8 -> MATCH: the sum goes into a local in front of the mode read, with a volatile read of boxA[1] ONLY (of boxB[1] 13,
no volatile 15), and is stored behind it.
FUNCTION: 0x000cc080 ?LayoutPrompt@C_vt_003AB5A0@@QAEXPBM00PBG11H@Z
History before the match (h8w 13 -> 8:the mode read before the top sum. Left: boxB loaded one row late and the sum's two loads crossed; `boxA[1] + boxB[1]` with the mode first puts boxB in ESI (8). ~525 forms of the sum / mode / pulse statements: none under 8; h1j 151 -> 83: the row set-up is an inlined helper taking the row's pointer, `extra` is read before the rowCount store, title.z / .w are set before .x / .y; left: the game reloads v->mode after the two arms join (+0xEC), ours keeps it in AL from the first test, and the style load and boxB's register follow from that; tried: cursor / rowCount helpers, mode through Raw or a reference, a row-count getter 98-136, rowCount = 2 inside each arm 81 (not kept). f43i 173 -> 151 (CONV_EXPOSE(style) for the dead CONV_STACK pin: style is read from [ebp+0x20] at 0xCC113 and 0xCC13C); w49ag 197 -> 173: a file-local overlay SPromptBarView (named fields, rows[2] of {text, a, b}) and a `SPromptRow *row = v->rows` used for the early row stores and walked (`row++`) in the label loop: the byte [edi+0x94] is then reloaded after the row stores like the game, the loop (walker in [esp+0x10], labels pointer in EBX) and the 244-insn count match; left: VC hoists `lea ecx,[edi+0x10]; mov [esp+0x10],ecx` to the first row store (the game does it at the loop pre-header and stores [edi+0x10] directly), so the row stores go through ECX, and the later reloads (after the 0xC/0xE/0x48/0x5C/0x50 stores) are not reproduced; variants: row[i] indexing with no walker 225 (reload and direct stores like the game, but the loop indexes [edi+ebx*8+0x10]); walker declared only before the loop and the early stores through v->rows[] 263 (no reload); a copy `text = row` as the loop walker 191. Before that: w32e 197 unchanged; the reload of the mode byte [edi+0x94] after every row store is the biggest row group: the stores to +0x10/+0x14/+0x15/+0x18/+0x1C/+0x1D through a row-struct pointer local (`SPromptRow *prow = (SPromptRow *)&Raw<char>(0x10)`) make VC reload the byte like the game (197 -> 188) but also add `lea eax,[edi+0x10]` (247 insns vs 244) and a cached `cl`: not kept (cast row struct, the game has no lea); bool instead of char stores, stores through `char *self = (char *)this`: no change (VC proves the offsets disjoint); the game also holds 0xF in EDX (`mov edx,0xf` then `cmp ecx,edx`, `cmp [idx*8+tbl],edx`) and re-reads boxB [ebp+0xc]; f13d: BEHAVIOUR FIX boxA is the panel ANCHOR and boxB its SIZE (the game passes [ebp+8] in ESI = SetupPanelEx's first parameter, [ebp+0xc] in ECX = its third; g_promptLayoutA = {64,112},{513,241}); ours had them swapped. Also: `char mode` local for the rows test, rows / m_0C as if/else, textScale through a CVec2 temporary. Older: prologue (and esp,-16 via the CVec4 {pivot,anchor} locals), stack convention and body structure match; we cache boxB/mode in ESI/EAX where the game reloads [ebp+0xc] and re-reads byte [edi+0x94] after each byte store, differ in local slot order (tex at esp+0x10, rows esp+8) and constant loads; tried: no CONV_STACK, CONV_STACK on all 7, CVec2 locals, CVec4 pair locals)
Lays the prompt rows out inside the three boxes (boxA = panel size, boxB = panel anchor, boxC =
text-box anchor; each a {x, y} pair): the panel, the row labels (or, in mode 8, the icon rows)
and the title text box. this=EDI, seven stack arguments (ret 0x1C).

`float *pulse = &v->m_5C;`
h7w: stored through a pointer (the game's position in the block)

matching: the volatile read of the first operand keeps the order of the two loads and of the mode read behind them (m8w)

esc683: the two cues through inline candidates. Slot0 is an aligned frame; its direct calls took FindSound
0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.

## 0x000CC440 C_vt_003AB5A0::Slot0

FUNCTION: 0x000cc440 ?Slot0@C_vt_003AB5A0@@UAEXH@Z
h15w MATCH 146 -> 0: the held row's icon is placed by its own PlaceIcon call. PlaceIcon does not read its third argument,
so the two calls merge and only the game's `cmp esi,eax` without a branch is left (0xCC85F); that one compare also puts
n and hold in the game's stack slots. History:
h9w 515 -> 146 (~550 builds over hand-written alternatives): the row count is computed with n = 0 as its third
value and tested once (VC threads the known arms: the game's `n = 3` block behind the dispatch, and `this` moves to
EDI); one function-scope CVec2 for the row writes; the colours through a pointer and the held flash through the
draw data; `held` named before the mode test in the first 3/4 loop. Left: the slots of n and of t / hold are
exchanged (+0x14 / +0x18), `dt` is the second operand of the pulse's addss.
w52b (515 unchanged, note only): the diff is mostly a global ESI/EDI swap: the game homes `this` in EDI (push ebx; push
esi; push edi; mov edi,ecx at entry) and the CVec4/row-pointer webs in ESI, ours the reverse with `push edi` late
(regwebs.py: every web swapped, weights equal: this w=63, 16+5L). Conventions of all callees agree (conv verdict), no
call-site audit row; w16a rule 1 (most uses -> ESI) puts `this` in ESI, so the game's `this` must rank below the
block-local webs: a lever would lower this's counted uses (re-reads of +0x94 through a local are CSE'd) or raise the
first-defined local; not tried (budget).
NONMATCHING: w33b 1723 -> 515 (insns 668 -> 587, game 583; skeleton diff 899 -> 52). What moved it, in order:
(1) no `mode` local: the game re-reads [this+0x94] at every use (PROMPT_MODE) and picks the row sprite with a
BRANCH `mode == 8 ? icons[i] : labels[i]` (ROW_SPRITE; a sete/lea offset form was the old draft): 1723 -> 1351;
(2) the clamp is core/maths.h ClampF (the game's maxss/minss through [esp+0x18..0x24]); (3) `CVec2 p = s->pos;
p.x = ..; s->pos = p;` (the game copies y through EDX); (4) the cases in SOURCE order 2, 5, 3/4 (the game's
block order; ours had 3/4 before 5): 1320 -> 515; (5) the alpha store is written once per mode arm (the
game has two colour temporaries, [esp+0x30] / [esp+0x40]). Left: this in EDI / n spilled to [esp+0x14] (ours this
ESI, n kept in EBX), frame 0x44 vs 0x34 (the game does not overlap the two colour temporaries with the
case-2 ClampF slots), the `n = 3` arm of the prologue sits after the switch in the game (ours inline: `n = 3`
first / `else if` forms made it worse, 523), the held label's m_2C store is `add ecx,0x20; [ecx+0xc]` (a
pointer to the +0x20 sub-object, then +0xC) with the compare after the load, `u` goes through a stack slot in the
game ([esp+0x28]: store + reload between the multiply and `1 - u`, not ClampF), loop-pointer idiom. The
kRowWindow/kRowWindowInv/kHoldInv values are inferred, not read from the XCU snapshot.
w59d (515 unchanged): tried the prologue as `if (first == 0xF) { mode != 8 -> return; n = 3 } else { n = word; n == 0 -> return }`
(526) and `int n = 3` first with `else if (mode != 8) return` (523); both keep the else arm between the then arm and the
switch dispatch, the game puts it AFTER the dispatch (then arm falls into `mov edx,[phase]`, the n = 3 arm ends in `jmp` back);
no source form found. regwebs: in the game the colour-copy / counter webs (esi, 12 sites `mov esi,ecx`, w=32) rank above `this`,
ours ranks `this` first; no lever moved it.
Per-frame update of the button prompt: phase 2 slides the rows in with a stagger, phases 3 and 4 fade them
out, phase 5 moves the cursor (re-placing the old and new rows) and pulses the chosen row's label.
w33b: the game re-reads the mode byte [this+0x94] at every use (the float / dword stores in between may alias
it), so there is no `mode` local; the row sprite is a branch between the label array (+0x20) and the icon
array (+0x28).

## 0x000CCC90 C_vt_003AB5A0::Func_CCC90

FUNCTION: 0x000ccc90 ?Func_CCC90@C_vt_003AB5A0@@QAEXXZ
(MATCH m10w 131 -> 0, 54 builds: (1) the null is a memset local, which VC does not see as the constant 0: it gets a register of its own (EDI)
and the byte store and byte tests stay out of it (131 -> 76); (2) the slot tests of both loops read the slot in equal arms on `v`, which
puts `this` above the null (ESI, 76 -> 7); (3) the driver calls it directly from an unaligned function, as the game's callers do (7 -> 0:
`mov ecx` in front of the pops). Older, all with the constant 0: h1j 154 -> 131:the re-open arm is Func_D5DA0's body inlined with the saved flags / count read in the argument list (ReopenPrompts), so the pair is tested in EAX:ECX and copied to EDI:hi in the arm; the freed slots as two unrolled loops (no effect). Left: only the zero register (EBX, the game EDI). Lab: any single byte use (the m_active store, the flag60 test or one m_active test) puts the zero in EBX; with none at all it goes to EBP; getters, casts, an early return: 131. History: f43b 159 -> 154: the saved count is tested in memory and read into `c` only in the re-open arm, as the game (`cmp [esi+0x90],edi`, then `mov esi,[esi+0x90]` at the arm's head); the zero register is unchanged (with it in EDI the game keeps the flags pair in EAX:ECX for the test and copies it to EDI:EBX in the arm); the flags re-read in each place 172, direct byte tests 161. w20d 159: root cause is the register of the constant zero, not the statements: the game's zero web sits in EDI (xor edi,edi just before the first pointer test) because it has NO byte use (m_active = 0 is `mov byte [esi+0xa],0`, the 0x60 and overlay tests are `mov al,[m]; test al,al`, the same default form as 0xD5DA0), so its temp is EBX and nothing is saved in EBP; ours has byte uses of the zero (`mov [esi+0xa],bl`, `cmp byte,bl`) which restrict the web to EBX and push the tail's three values into EBP; the matched twins 0xD1440/0xB8A10 do use bl for the same byte store (the zero web is shared with the pointer zero there); w20d tried (all 159, tail-form identical): `bool`/`unsigned char` 0x60 test in place of the char local, overlay.m_active tested directly, Func_D5DA0 for the else arm (177); open question: what source makes the byte stores/tests leave the pointer-zero web; the game keeps the null in EDI (ours EBX, hoisted so the m_active store uses bl), stores m_active as an immediate, tests the overlay byte with `mov al,[x]; test al,al` and tail-jumps direct to 0xD5AD0 while we emit a vcall/ebp save; tried: qualified CB3PromptsComponent::Release(), bool/char locals for the 0x60 and m_active tests, volatile m_active store (any byte use of the zero forces EBX), layer+1 fix)
Release (vtable slot 1): frees the layout sprites and heap blocks, then re-opens the overlay
widget with the saved parameters (or releases it when they are all zero).

## 0x000CD2A0 C_vt_003AB5A0::Poll

p5x: vtable 0x3AB5A0 slot 1 is 0xCCC90 itself: one function under two names (as CB3TableComponent's, widgets_007.cpp).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
