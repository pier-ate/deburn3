# Matching notes: src/frontend/widgets/C_vt_003AB4E0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const float g_k395BE0    = 128.0f;`
0x00395BE0 (q37x: the copy all code reads)

## 0x000BD0D0 CB3CarouselComponent::Func_BD0D0

esc59 (esc44 wrapper): the callers of 0xBE250 hold CVec2 objects; called directly, the call took EBX away as
a parameter register below 0xBE250 (CIdList::CountOfClass 0x1574A0's this, shared with the matched
FeVehicleIndexInClass 0xBCA70). Called through this wrapper (no aligned object) it keeps EBX, as in the game.
CGt2dFrame::AddChild (0x1C1530) expanded in place, as C_vt_003AB480 writes it: the free-list pop, the
parent link, then the node reset.

## 0x000BD180 CB3CarouselComponent::Func_BD180

FUNCTION: 0x000bd180 ?Func_BD180@CB3CarouselComponent@@QAE_NHHH_N@Z
esc612 MATCH (38 -> 0): the AddChild expansion and ResetSpriteDef write the size pair through `CVec2 *sz` and
the AddChild's colour through `CVec4 *col` (the pos zeros then stay first in both groups and the 0x389568 load
lands after the size stores); a slot parent went before `add eax,8` (11), plain parent + size pointers 8.
History (esc531 63 -> 38: `CVec2 pivot` declared before `anchor` in both the caption and the bar blocks (the game stores the pivot zeros first); left: the first reset's stores (ours: size/colour, parent, pos; game: parent, pos, size/colour with the 72.0/y loads in between); esc397 128 -> 63:SetVariant takes an int (the game pushes EAX raw; char gave xor/mov cl), the inlined allocation is CGt2dFrame::AddChild (parent link at +0x48, `!used` arm first) followed by a second reset through the member, as Func_BAB00; left: the first reset's stores are scheduled after the 72.0/y loads (game: in source order, the loads in between), the caption anchor.y store lands before the pivot zeros, the bar's pivot/anchor stores and the CarArrow SetImage `this` in EDX (game ECX); tried before: sel-in-ESI via Raw<int>(0x230) for the second test, branch arms computing y/h together, CVec2 declaration order, bool c; esc397: a typed CGt2dFrame parent store (same as the int store))
Sets the widget up for a new list view: the caption text and bar (when `c`), the arrows with
their "CarArrow" images, the page caption, and the preview sprite at +0x214 (allocated from
g_feTextureId's block list, inlined here). `sel` (+0x230): 0 = car list, 1 = the other layout.

`w = krSlideDistance;`
(q37x) 0x00395BE4 by name: final-link.md "q37x"

`CVec2 anchor(0.0f, krShortHighlightY);`
0x395BFC, the second of the file's two 224s (q24x)

## 0x000BD5E0 CB3CarouselComponent::Func_BD5E0

FUNCTION: 0x000bd5e0
(esc81: the id local makes the game push `1` after the GetNthOfClass call; the nested call pushed it first)
Positions the list on a vehicle: normalises the class/slot for the paged mode, falls back to
the first available vehicle of the class, then stores the selection and rebuilds the list.

## 0x000BDD90 CB3CarouselComponent::Func_BDD90

FUNCTION: 0x000bdd90 (MATCH; m63x: plain C++, 0 as before. y written in BOTH arms of the state test puts index / the position in ESI / EDI and
3.0 in XMM0; it replaces m21w's equal arms and `s * one`. Older tries, all with one y behind the test: m8w-m21w.)
Position of list row `index` in the sliding list: rows are spaced by a mode-dependent step
below a base y, and while the cursor is moving (states 1-4) the whole list eases (a double
smoothstep of the state time) one step or slides sideways.

`slide = krItemMove;`
q24x: 0x56FFCC (96); was krMenuPromptRightEdgeOnScreen (594), which the harness masks

`if (Raw<int>(0x230) == 1 && m_234 == 2)`
f42d: re-read; with `mode` the mode == 0 arm is threaded past this test

`baseY = 231.902344f;`
0x4367E700 at 0x3B18A0 (esc208: was 231.902f)

`float y;`
m63x: written in both arms (the compiler joins them behind the position's load)

## 0x000BE1B0 CFeLobby::SetVariant

esc483: the game tests the index against -1 after the search (0xBE501 `cmp ecx,-1`).

esc483: the list loops expand CgsIDToTrimmedString 0x1AED30 too (CgsIDToString + the trim loop,
0xBE54D..0xBE57C); only the single-car arm calls it.

## 0x000BE250 Func_BE250

h7w (109, no change): 347 builds over the count declarations (order, chained, stack-pinned, exposed), the zero loop,
one shared i, the icon loop's forms and the store order: none below 109.
h10w 109 -> 74: the icon arm stores both counts through one named pointer (through two pointers 85). There is one
zero register now, as in the game. Left: it is EDI (game ESI), the zero loop's pointer / counter are ESI / EDX (game
EDX / ESI) and the two count slots are crossed; 13 forms of the declarations and of kind 2's loop: all 74, declaring
the counts before the zero loop 254. The loop bounded by counts[0] is 109 again.
h14w 74 -> 0: kind 2 counts in countA itself (4), countB is declared first (2), and the driver defines g_profile and
g_fe_44D0FA (undefined they shared one address, the last 2). The notes above and below are older.
FUNCTION: 0x000be250 Func_BE250 (older notes: f27a 109, unchanged: every remaining row follows from ONE decision at the top: ours keeps countA in EDI from its zero through the switch (`xor ebx,ebx; xor edi,edi`, `mov edi,[countA]` at the join) and so needs a second zero, the game keeps countA in memory only and one zero in ESI that is also countB / n / the icon loop's i (no fresh xor there, `mov [+0x24C],esi`), and reloads countA inside each arm (`mov edx,[esp+0x10]; mov eax,edx` in the icon arm). Not the helper's shape: the car-list body pasted into the function, pointer parameters and reference parameters give the same code. No change: an early return for kind 4, `int count = countA` in the icon arm, `countA = countB` at the top, the icon loop from countB; worse: the icon arm first 399, a function-level j for the icon loop 113. f21a 462 -> 109 (insns 615 vs 618): (a) the flag as `if (!FeInVehicleList(id)) flag = 0; else flag = FeCarUnlockedFlag(id);` (462 -> 310: the game zeroes CL on the search's fall-through, so the search index can use ECX and the id stays in EAX:EDX; `flag = 0` first kept CL busy and spilled the id; the positive if/else and a combined helper tail-duplicate, 560 / 554), (b) no `mode` local, w->m_mode re-read (-> 271), (c) kind 2 stores its loop counter, `countA = i` (-> 165; `countA++` in the loops 483, countA as the loop variable 262 with 257 moved rows), (d) ONE `int n` for the three car loops (the game keeps it in the dead argument slot: -> 142), (e) the single-car arm through a member-array view of the widget (`lea edi,[ebp+edx*4]`, +0xC folded into each store) with the flag by if/else (-> 109). Left: countA is register-cached across the switch in ours (a second zero register, a reload before the kind test) where the game keeps one zero register (ESI: countA, countB, n and the icon loop's i) and loads countA in each arm; the zero loop's pointer / counter registers (game EDX / ESI). Tried, no change: countB declared first, i at function scope, `+0x24C = 0`; worse: `int count[2]` (202), the icon loop bounded by countA (114). Earlier: w33b 594 -> 462 (skeleton diff 103 -> 47):(1) `a[i].f7 = a[i].f6 = x` (chain order: the game stores f6 first and walks its pointer based at f7, +7; `f6 = f7 =` stored f7 first and based the pointer at +6), (2) the three car loops index `a[countA]` / `b[countB]` (no `e++` pointer: the game computes `&a[countA]` after the CountOfClass call and walks it itself, +0x13), (3) `unsigned char flag = 0; if (FeInVehicleList(id)) flag = FeCarUnlockedFlag(id);` instead of the `? :` (the ternary's constant arm made VC tail-duplicate the entry stores into it: 554 -> 462). Left: countA/countB slots and frame 0x1c vs 0x20, EBX/ESI/EDI homes. Older: MVP draft, mvploop11; harness-visible since esc59: its callers reach it through FillEntries above, which keeps CountOfClass 0x1574A0's this in EBX for the matched FeVehicleIndexInClass 0xBCA70 (p566 had kept it under B3_MVP); esc483 1353 -> 594: CgsIDToString/Trimmed real bodies in the harness (were unresolved), kind 4 first with the fixed-icon kinds as the else arm, two mode-9 loops (B tests enabled before "all"), members re-read per use, walked entry pointers, IsEnabled expanded in mode 9 (FeListEnabled), FeCarUnlockedFlag via an index with the -1 test, the Trimmed trim loop expanded in the loops (FeCarThumbInline), case 1 reads the flag twice, the zero loop as four stores; left: the game's walked pointers are based at +7 (f7) where ours use +6/+0xC, frame 0x1c vs 0x20 (one more slot), countA/countB slots)
Fills the list's entries (this on the stack, ret 4). Kinds 0/1/2 (m_234) are 10/10/20 fixed entries with
flags from the profile; kind 4 is the car list: mode 9 lists the cars of the two classes at +0x254/+0x258
(into the A and B halves), otherwise the class m_mode, or only car m_260 of it.

`for (countA = 0; countA < 20; countA++)`
h14w: counted in countA itself (74 -> 4)

esc483: the fixed-icon kinds are the else arm (placed after the car list's return, 0xBEA10).

h10w: both counts stored through one pointer to the pair (+0x248 / +0x24C): 109 -> 74

The car list of Func_BE250 (kind 4). esc483: the game reads the class/mode/car members and the +0x265
"all" byte at every use, walks an entry pointer beside the count, and has two separate mode-9 loops
(A: the "all" test first; B: GetNthOfClass and the enabled test first).

`int n;`
f21a: one counter for the three loops (the game keeps it in one slot)

f21a: through the member-array view (the game forms w + countA * 12 and folds +0xC into each store)

esc43/esc44 (ported from ddc by esc265): Func_BCBA0 holds 16-aligned colours; calling these through
wrappers without aligned objects keeps Func_BDD90's index in EDX and SetupVehicleIcon's id in EBX, as in
the game.

m63x: the position is computed inside SetupIcon's argument list, as in the game (0xBCE71 stands between the pushes);
named, or through EntryPos, it comes in front of them (46).

## 0x000BCBA0 Func_BCBA0

FUNCTION: 0x000bcba0 Func_BCBA0 (MATCH; m63x 6 -> 0: Func_BDD90 returns the vector, so the lea of its hidden result pointer hangs on the call
and `push 0` comes before the colour's lea; the CONV_STACK pin on w is gone. m42x 14 -> 6: SetupVehicleIcon takes (.., size, id, flag).
Older: esc265 (ddc's body), lock[-4] as the icon slot, the locked tint by memcpy (a CVec4 assignment 142), h16w SetupIcon's order.)
Lays out the four visible entries around the cursor (this on the stack, ret 4): per entry a sprite at
+0x1EC (layer + 1), plus for a locked car a "?" sprite at +0x1FC. Cars (kind 4) get the vehicle icon in
the car's palette (120 high, 150 for the selected one); the other kinds their icon 60 wide.

The game pushes pal itself (0xBCD8C: no bool conversion) and SetupVehicleIcon stores the byte at
+0x31: the parameter is the palette index, declared bool (merge item, esc265). The byte read
passes the palette as the game does; `pal != 0` stored 1 for every non-zero palette.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CVec2 g_fe_406900(0.5f, 0.5f);`
0x00406900 (q31x: with the next eleven, from core/vecdata.cpp)
