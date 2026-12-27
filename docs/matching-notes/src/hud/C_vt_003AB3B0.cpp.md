# Matching notes: src/hud/C_vt_003AB3B0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003AB3B0: the game's source file of row 110 of config/xcu/header_profiles.csv. Part of hud_010.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x00053ED0 CB3HUDPos::Init

FUNCTION: 0x00053ed0
f11b 70 -> MATCH: `totalPivot.x = 0` and the `number` sprite read are written in EACH arm of the m_compact test.
With one `totalPivot.x = 0.0f;` before the `if`, totalPivot was live in the block that holds the bar code, so
the bar's operator temporaries could not share its slot and took a slot of their own (frame 0x58 for 0x48, 58
stack-slot rows). VC merges the two stores back in front of the branch after the frame is packed, so the code is
the same and only the slots move (70 -> 7); `number` loaded per arm frees AL for the m_compact byte (7 -> 0).
History (esc668 71 -> 70: the label's pivot/pos in a block closed after SetText and a
second `CVec2 pos` beside totalPivot: the two pairs now cross as in the game (game: label pivot 0x20 / pos 0x28,
total pos 0x20 / pivot 0x28), but every slot is still 0x10 (CVec2s) or 0xc (dwords) higher: the game keeps
`size` in an 8-byte slot of its own at 0x10 (shared later with the `*lp = CVec2(..)` temporary and Lerp's pb)
next to pool/view at 8/0xc, ours puts size.x in view's dword (0x18), size.y at 0x1c and the lp temporary in a
further slot (0x20). No change (70): the bar section in a block from width / bar / size on, size alone in a
block, a named CVec2 for the lp value; pos declared before or after totalPivot (same code); pos before pivot
in the label block 78; only pivot in the block 79. Before: esc616 98 -> 71: bar u/v through `float *uv = &bar->u` (hud_007's esc107 form,
76) and the label's pos through a named CVec2 pointer (71); left: the 0x10-larger frame (58 stack-slot rows); no
effect: totalPivot as a reference to pivot (the game's slots suggest one variable), the HUD Place inline for the bar.
Older: esc228declaration orders (player, flashLead, useSlot, compact, anchor, flags) and 3 others all 206: this stays on the stack (game this=EBX); esc422: the cause was the driver (R7d): HarnessEntry's CVec2 PivotPos result aligned its frame; with that call in a noinline helper this=EBX as in the game (206 -> 185), and pos written per member in both compact arms (no CVec2 temporary) 185 -> 106; left: the frame is 0x10 larger (pool/view spilled to [esp+0x10]/[esp+0x18], game [esp+8]/[esp+0xc], every slot above shifted 0x10), g_textBank loaded before the text stores, bar->u/v stored after pos/size (game between); best score 106. esc506: the driver escapes g_textBank (the game loads it after the m_totalText stores) 106 -> 98; escaping g_hudGridBottom/Left too 131; left: the frame (0x58 vs 0x48: ours bins view/pool/Lerp's pb,t,pa into 8-byte slots shared with CVec2 temporaries, the game packs them as consecutive dwords at 8/c/0x10) and the bar u/v store order; tried esc506: no width local (117), texScale inlined (131), no pool local (169), pivot/pos declared first (198), pool before view (122), view/pool assigned after declaration (98))

esc668 (esc667 rule 1): the label's pivot/pos live in their own block; the game reuses their slots
for the later operator temporaries and for the total's pos/pivot (crossed: pivot's slot = pos).

esc347: CFeSprite::SetText called directly, not through CHudSprite's forceinline view (esc230's view
cost 206 -> 276 here; one direct call of the two is enough)

esc422: pos written per member (the game stores both halves straight into pos, no temporary)

## 0x00054240 CB3HUDPos::Update

FUNCTION: 0x00054240
esc252 (ddc's form): countChanged as a flag set by an if, the two position tests and the flag each
`goto changed`, the pulse decay then `goto done` (was 88 with the bool-expression / else-if form).

esc683: the lead-flash tick through an inline candidate. Refresh is an aligned frame; its direct call took
FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.

## 0x000542D0 CB3HUDPos::Refresh

FUNCTION: 0x000542d0
(esc616 23 -> MATCH: the closing pos/size stores through named CVec2 pointers `ps`/`sz` (17, 9), and m_progress read
in both m_useSlot arms with the `progress` local after the test (the game tests the bool, then loads m_progress).
Older: esc428 231 -> 23:the lead-flash test is `if (lf <= 0) t = 1; else {..}` (the game's fall-through arm is t = 1), pos/pivot are written half by half in the game's store order (no CVec2 temporaries), m_posText before m_totalText, and the closing pos/size update reads m_sprites[POSITION] at every use (the game reloads it after the pos store). Left: the colour2 dword-copy store order and the pos store scheduled late; a `bool useSlot` local changed nothing. Permuter candidate.)
