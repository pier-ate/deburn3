esc25 - callee bodies disabled because the real body changed their LTCG convention

va       | size  | result                    | attempts | note
0xEDAF0  | 0x17D | NONMATCHING (now ENABLED) | ~12 | convention now = game (mode=AL, text=ECX, this stack, a8=XMM6, ret 0x18); caller 0xEDA80 MATCH with the real body linked. Left: the game hoists the arms' common Alloc set-up (push g_feTextureId; mov ecx,&g_feTexDict) into the entry block, and stores g_feTextBoxParams in another order.
0xEDA80  | 0x6E  | MATCH (kept)              | -   | caller of 0xEDAF0; matches against the real 0xEDAF0 now.
0x12C3F0 | 0x136 | NONMATCHING (disabled)    | ~10 | two body causes found (box pointer copy local -> this leaves the stack; dword return = int result) but this still gets ECX (game EAX: our -1 return value claims EAX). The int return also costs 0x12C5F0 against the stand-in, so the header was reverted to unsigned char.
0x12C5F0 | -     | MATCH (kept)              | -   | still matches against the stand-in.
0x163630 | 0x183 | NONMATCHING (disabled)    | ~14 | entry convention reproduced exactly (prev=ESI direct, next=ECX, m1=EAX, m0 stack->EDX, slot=EDI) as `CVec4 CKey::Hermite(const CVec4 *m1, const CKey *next, const CVec4 *m0, float t)` on the PREVIOUS key, no CONV_STACK(m0), m0 used after m1. Left: row 2/3 store order, HermiteBasis 0x162070 takes the return slot on the stack (ours) and PosAt 0x163C90 swaps its m0/m1 stack slots, so 0x163C90 would be lost. Not applied; the note in src/camera/cameratuning.cpp has the recipe.
0x163C90 | -     | MATCH (kept)              | -   | still against the stand-in.
0x14FC80 | -     | not-attempted             | 0   | out of budget (audio_015 needs new stand-ins); see the note: params.m_sound forwarded in EDI = probably an R3b copy local too.
0x14FE60 | -     | not-attempted             | 0   | as 0x14FC80.

Counts: 1 body enabled (0xEDAF0, convention fixed, caller still MATCH); 0 new matches; 3 of 4 pairs attempted.

New matching rules (docs/research/ltcg-matching.md "Disabled callees: the convention comes from the callee's own body (esc25)"; RULES.md R3c):
1. A named copy of a global (`int root = g_feTextureId;` used by the Alloc in each arm) swaps the scratch params:
   0xEDAF0 with it: text=EAX, mode=CL; without it (g_feTextureId read in each call): the game's mode=AL, text=ECX.
2. Of several tied pointer params (each used once per arm after a call) the LAST-declared gets the one register home;
   0xEDAF0 needed text declared after textPos/textPivot (stack order then matches the game's).
3. When three scratch candidates compete and one must leave (here because a pinned stack param's load temp takes one
   scratch register), the FIRST-declared goes to ESI (direct, never written), the last-declared gets ECX and the
   middle EDX. Toys (free __stdcall HermiteSeg): (prev,m1,cur) -> prev=ESI,m1=EDX,cur=ECX; (m1,cur,prev) ->
   m1=ESI,cur=EDX,prev=ECX; (cur,prev,m1) -> cur=ESI,prev=EDX,m1=ECX. A member's `this` is first-declared, so a
   game member whose `this`-like object sits in ECX while another pointer is in ESI is usually a member of the OTHER
   object (0x163630 is called on the previous key).
4. A pointer local over an indexed array element (`const SPartBox *box = base + i;`) acts as a copy local: with it
   0x12C3F0's `this` became a stack param re-homed in EBX; indexing at each use put `this` in a register.

Split corrections: none.

Merge items for header owners:
- include/frontend/widgetmgr.h: C_vt_003AB550::Func_EDAF0 is now (bool mode, const CVec2 *textPos, const CVec2 *textPivot,
  const unsigned short *text, float height, float a8, int a9, int a10) (only caller 0xEDA80 updated, casts its int text).
- include/camera/cameratuning.h (proposed, not applied): CKey::Hermite -> `CVec4 Hermite(const CVec4 *m1, const CKey *next,
  const CVec4 *m0, float t)` called on keys[i]; the harness stand-in in harness/camera/cameratuning.drv.cpp must change with it.
- include/physics/partfx.h (proposed, not applied): CPartDyn::Func_12C3F0 probably returns int.

Files touched:
- src/frontend/widgets/widgets_010.cpp (0xEDAF0 enabled; 0xEDA80 call updated)
- include/frontend/widgetmgr.h (Func_EDAF0 declaration)
- harness/frontend/widgets/widgets_010.textpos.cpp (Func_EDAF0 stand-in removed; SetupTextBox 0x1C2790 and SetPromptText 0x5AA60 stand-ins added)
- src/camera/cameratuning.cpp, src/physics/physics_002.cpp (notes only)
- docs/research/ltcg-matching.md (new section), docs/RULES.md (R3c)
- include/physics/partfx.h, harness/physics/physics_002.standins.cpp: int return tried and reverted (content unchanged; line endings may now be LF)

Symbols rows: none new (all addresses already in config/symbols.csv or placeholders).

Regression check: full progress.py before (build/agent_esc25/before.json) vs after (build/agent_esc25/after.json): no match lost.
Two TUs (frontend/flow/C_vt_003AC148, frontend/online/C_vt_003ABDEC) failed in the full run with a transient
"cannot open case.obj" link error; re-run individually they are 2/3 and 1/2 as before. Gains in the diff come from
other agents' concurrent work. Final tree: 2202 matched / 3064 attempted.
