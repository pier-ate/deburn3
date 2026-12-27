# Matching notes: src/frontend/screens/C_vt_003ABEE4.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

## 0x0007BE00 C_vt_003ABEE4::Activate

FUNCTION: 0x0007be00 (f7d 52 -> MATCH: all seven entries through their own CMenuItem pointers (items, second .. seventh; 1 pointer 51, 3: 42, 5: 35, 6: 27, 7: 9) and the help string read into a local stored between list.pos and list.count (0x80290's form; 9 -> MATCH). History: esc404 149 -> 52: the game's frame is `and esp,-8` (a provider, alignscan realign8+pad): the driver now reaches Activate through ALIGN_UNTRUSTED_CALL so it is not AE in the harness either; that gave the game's prologue, this=EBX from [ebp+8], immediate zero stores (no xor ebx,ebx zero register) and the tail. Left: scheduling only: the game computes lea ecx,&m_list / lea eax,m_items between item[1]/item[2] stores and pushes &m_list after the item[5] stores, ours swaps the two lea registers and pushes earlier. Before: body and stores follow the game but the game loads `this` (EBX) only after the Reset block and interleaves the Setup argument pushes and the lea of the list/items among the item stores, while ours loads it first and keeps the pushes after the items; the final SetHelp/Func_7CB90 tail also reuses EBX differently; tried: SS_ stand-ins with R7B, escaped globals, named class members instead of a view pointer (fixed the zero-in-EBX), CONV_STACK_THIS before/after SetCurrentScreen)
Makes the screen current, snapshots the profile, fills in its seven entries and lays the menu out.

Every entry through its own CMenuItem pointer (f7d; 0x7B970's lever): each pointer local moves the
Setup call's &m_list / items leas and pushes one entry later, and all seven give the game's order.

## 0x0007C060 C_vt_003ABEE4::Slot0

FUNCTION: 0x0007c060 (MATCH since m22w, 15 -> 0: up and down share one body behind an `||`, plain C++; history: m18w 15 unchanged, 20 builds: equal arms on `(int)l > 0` give the per-arm lea, but in EAX / ECX and without the shared zero 87-134; separate ifs with the down arm right 23. m9w 15 unchanged, 23 forms: a list pointer per arm with borders inside the arms, equal arms on five values, volatile reads and stores of the position 20-34. m8w 15 unchanged, 12 forms: the list pointer set inside each test with equal arms 20-111, a BLOCK_BORDER before the tests 20 / 21. h17d 15 unchanged, 18 forms: direction and select helpers, ListPrev through a pointer / reference / int, separate ifs. esc257: ddc's `CFeListPos *l = EntryList(this)` before both tests (ListPrev(l), l->Next(), the up arm re-reads EntryList(this)->pos) 20 -> 15 (= ddc): ESI now holds the list, but formed once before the test where the game forms it inside each arm. Before: only the up arm: the game keeps the list pointer in ESI (lea esi,[edi+80Ch] after the push esi, then [esi] load/store, selection=esi) where ours addresses [edi+80Ch] directly; with a pointer local we get lea eax,[ecx-1] instead of dec ecx; everything else matches; tried: ListPrev inline, comma-local, pre-decrement, arm-local pointers, harness inline CFeListPos::Prev, ushort temp, sv57_09: shared else-block pointer local 21, arm-local `if (l->pos) m_selection = --l->pos; return;` 23, `ListPrev(list = ...)` 23, real member m_list 20, ListPrev if/else form 20; esc125: ListPrev with a pos value local 20, a derived-struct inline member Prev 20, `(l = EntryList(this))->pos != 0` in the && test 23; suspect: allocator materialises the pointer only with some IL shape not yet found, maybe an inlined header Prev with a different body; best score 20; esc286 on the 15 form: no shared local (EntryList(this) in each test) 20, nested `if (up) { l = ...; if (ListPrev(l)) {...; return;} }` 23, `ListPrev(l = EntryList(this))` / `(l = EntryList(this))->Next()` 23: an arm-local pointer is always folded into [edi+80Ch] addressing, so the game's per-arm lea esi looks like a shared local sunk into both arms)
f7d (15, unchanged): the game's up arm returns on its own and the down test follows it (`if (up && prev) {..;
return;} if (down && next) {..}` is the same code as the else-if). Two separate ifs with an arm-local `l` each and
`m_selection = l->pos` (pos-- in place, ListPrev(l), an `unsigned short *pos`): 23; an int `pos` local written
back: 30; the shared `l` with `m_selection = l->pos` in both arms: 21.
f38l (15, unchanged): six more arm-local forms (up arm nested with its own `l`, the down arm with its own `l` or
EntryList(this) twice, an int / unsigned short `pos` value, one function-scope `l` assigned in both tests) 23-30;
both arms setting m_selection with one Func_7CB90 call after them 55 (build/agent_f38l/s7c060_a.py). The game's
lea version is the smaller code (lea 6 + 3 + 3 bytes against 7 + 7), ours never forms it for two accesses.
While idle: accept leaves through the fade-out (phase 3), back leaves (phase 4), up/down move the
selection and rebuild the icon.

m22w: one body behind an `||`, the list pointer set in each operand and used in the body (15 -> 0): VC copies the
body into both paths and forms the pointer in each (0x7C1C1, 0x7C1EA).

p174_fe: the icon row the widget at 0x556E00 (C_vt_003AB5B0::Setup) gets from 0x7CB90 (q33x: vectors, from the header)

every field through v->list (an `SStatsList *l` local made the list a base register; esc197)

esc526 (esc501): IntToWStr through a forwarding wrapper, so the aligned 0x7C210 is not its direct caller
(R11 had sent dst to the stack; the game passes it in EAX).

Writes a signed number: the minus sign, then the digits of its magnitude. A function (h17d): the value is evaluated
before the destination, which gives the game's load order of row 3's sum.

## 0x0007C210 C_vt_003ABEE4::Func_7C210

FUNCTION: 0x0007c210 ?Func_7C210@C_vt_003ABEE4@@QAEXH@Z
h17d 25 -> MATCH: FormatStat as an inlined function (25 -> 12), and the callbacks as ONE array of 15 indexed
row * 3 + column like the cells, not rowTab[row].col[column] (12 -> 0; the third arm then takes the first arm's
plain store order). Earlier notes: (h14d 68 -> 25: InitStatsList in plain element order (x, y, flag of one item after the other). Left: the third arm's font store against its draw store (~200 orders of both cell arms: 25 at best), the load order of g_44D14C in row 3's sum (either operand order, a local, an inlined total: no change), a jmp over loop padding. h11d 352 -> 68:one ShowStatsList after the switch with `default: return;` (the game's arms share that tail; it also gives the zero register), InitStatsList's stores in the game's order, the value negated before the minus sign is stored. Left: XMM homes of colArr's floats, font load. Older: w52d 524 -> 354, insns 547 = game: (1) FormatPairAt hands FormatTextArgs the ADDRESSES OF ITS OWN PARAMS (&a, &b) instead of an `int pair[2]` local: the inlined varargs-style arg temps share slots with spills like the game's [esp+0x20] (524 -> 500); (2) case 0's col loop picks `text` into a local FIRST in each arm (before the pivot store) and stores .text after .colour (the game loads label[row]/text[row] into EDI at the arm head: 450 -> 360); (3) `cells[row * 3 + col].colour` in the `if (col == 1)` arm instead of `row * 3 + 1` (the constant-column form made a third strength-reduced pointer IV: 466 -> 450); (4) case 1's col-0 arm reads `name = v->label[row]` before the pivot store, col-2 arm stores style after draw (494 -> 466); (5) one function-scope `row` for all three row loops (slot [esp+0xc] shared: 360 -> 354). Left: the game's zero register EBX in case 1 (`xor ebx,ebx` after the (-1,-1) store: flag stores `mov [..],bl`, `cmp edi,ebx` for col == 0, `cmp eax,ebx` for rows) where ours keeps &list in EBX and uses immediates/`test`; &list spill [esp+0x24] vs ours [esp+0x20]; xmm numbering; InitStatsList store scheduling. Earlier: esc197 886 -> 535: InitStatsList and the case 0/1 row loops now address everything through v->list / v->cells[row * 3 + col] / v->list.rowTab[row].col[col] at every use (the l/c/k pointer locals made the list a base register and kept col from folding per arm); the block layout of the case 1 loop still differs (the game walks v->label with a stack-spilled pointer, row*3 in EAX); earlier notes: first drafts, 5 compiles: frame, switch order, FormatTextArgs/IntToWStr/FormatMoney/ECB60 calls and constants are in the game's shape, but the game has this in ESI and g_profile in EDI (loaded at entry) where ours has them swapped, the args pair of the inlined FormatBankText at [esp+0x20] (ours +0x28), and the game's row/column loops use a different strength reduction (running cell offsets 0xF0/0x24/4/0x20 spilled to the stack, eax += 3 per row) and keep the cell-pointer fill of case 0 as a third loop; tried: named view pointer vs (cast of this) macro, rec local vs direct g_profile, pair at function scope vs inline block, real AllGoalsDoneFor stand-in; not tried: per-row pointer walks; esc526 535 -> 524: IntToWStr through the StatsIntToWStr forwarder (dst EAX, conv SAME))
Fills the five label/value rows of the stats list for entry `sel` (this=ECX, sel=EAX): 0 is the
profile summary (score, ..., money), 1 the goals list with a car icon in the middle column; then
shows the list (g_widgetMgr+0x49D0).

## 0x0007CC90 FormatTextArgs

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CVec2 g_fe_403660(450.0f, 215.0f);`
0x00403660 (q33x: these six are vectors: they lie in the vectors' blocks)
