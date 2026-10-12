esc68_culprits report

Summary: 1 culprit MATCH (Utf8ToUnicode 0x1B2C60), 1 culprit's final-link ENTRY fixed by a root cause (SetupFontText
0x1C1B20: an /ALTERNATENAME alias target keeps its declared convention), 1 improved but not applied (Alloc 0x1C6850).
About 110 tool calls; 3 of 9 culprits worked in depth, the rest were checked for the alias cause only.

TU counts (build/progress.json, per function; none dropped)
TU                         before   after
cg1/render2d/render2d_005  22/51    22/51
cg1/render2d/render2d_006  15/35    15/35
cg1/string/unicode          1/3      2/3   (+0x1B2C60)
frontend/widgets/C_vt_003AB490  5/13   5/13
frontend/widgets/C_vt_003AB4F0  2/8    2/8
frontend/widgets/C_vt_003AB5A0  4/9    4/9
game/gameobj               44/53    44/53
frontend/widgets/C_vt_003AB5D0  6/12   6/12
hud/awards                  2/4      2/4
hud/hud_002                 2/3      2/3
Whole tree (two full progress runs; per-function compare vs build/agent_esc68/progress_before.json): no MATCH lost by
these edits. Gains: 0x1B2C60 (this task) and 0x119D60 (permuter_r4, already committed). The second run shows
frontend/screens/C_vt_003AC03C.cpp failing to link (LNK2001 g_k3A7F34; 4 MATCHes show as lost). That comes from
another agent's uncommitted edit of harness/frontend/screens/C_vt_003AC03C.drv.cpp (it includes none of the files I
touched). Rebuild it once that agent has finished.

va | size | status | attempts | note
0x1C1B20 SetupFontText | 0xC4 | NONMATCHING in its harness (17 lines); ENTRY FIXED in the final link | 8 variants + 1 fix | ROOT CAUSE: finallink_m2 emitted it as plain thiscall (this=ECX, font and height on the stack). Its harness and the ebxhunt src-only sublink both give the game's ESI/EAX/XMM2. hud/hudwidget.h declared a second name for it, CHudSprite::SetFontText. finallink resolves that name with /ALTERNATENAME:?SetFontText@CHudSprite..=?SetupFontText@CFeSpriteDef.. (src-other-name). LTCG does not see the alias's callers as callers of the target, so R1 fails and the target keeps its declared convention. Fix: the 3 HUD calls (awards.cpp 0x5A010 x2, hud_002.cpp 0x4FA10) call ((CFeSpriteDef *)spr)->SetupFontText (the strikeout.cpp pattern); the declaration is removed from hudwidget.h; the stand-in in harness/hud/hud_text_standins.h is now CFeSpriteDef::SetupFontText. finallink_esc68 entry = game. Body (harness): the 1/w store is scheduled after the font/text stores, and the CVec2 temporaries sit 8 bytes higher (game: dead slot at esp+8, op results at 0x10, off/size share 0x18). Tried: Place() with a named or temporary sz (33 lines; height moves to the stack, ret 0x18), the SetupRect body as a local-class helper (53 lines, not inlined), off reused for size, block-scoped off, temporary off, sz local (all 17 lines, slots never move).
0x1B2C60 Utf8ToUnicode | 0x6A | MATCH | 10 variants | Index the table with `*src` itself, not a `first` copy: `while (*src != 0 && size > 1) { .. kTrailingBytesForUTF8[(UTF8)*src] .. }`. The case-3 read of *src then CSEs with the index's zero-extension: first in ESI, index in ECX, case 3 `mov eax,esi`, as in the game. The && condition keeps one exit tail. Annotation updated.
0x1C6850 CFeTexDict::Alloc | 0x64 | NONMATCHING (31 lines with the variant, 32 now); entry right | 13 variants | `CFeBlock *used = list->used; block->next = used; if (used) used->prev = block;` gives the game's entry loads and link stores. Left: the SIB order ([edx+eax+4], game [eax+edx+4]) and the game's null-path-first layout (`mov eax,8 / mov [eax+0x38],ecx`, three tail copies). Not applied (one line). Tried: if(!block){}else, goto done, an early-return arm, local-class Pop/Push/Get helpers (local-class statics are NOT inlined under /Ob1), (m_layers+layer), without CONV_STACK(parent) (same convention, so CONV_STACK is not needed). Added the mangled name to its FUNCTION line (variants.py found the bare name ambiguous with local-class helpers). Annotation updated.
0xCCC90 Func_CCC90 | - | not attempted (body) | 0 | Also an alias target (_f_000ccc90). That does no harm: its address is in .rdata (a vtable slot), so thiscall is right. The link entry differs from the body (push ecx/ebp: frame); the annotation already lists the register tries.
0x15F10 LoadStep | - | not attempted | 0 | A first draft linked with /FORCE:UNRESOLVED (about 45 callees without stand-ins); the first link diff is `lea esi; mov edi,esi` (ESI keeps the queue pointer). It needs a stand-in pass first; too big for this budget.
0xC9240, 0xB9620, 0xCBE40 | - | not attempted | 0 | Entries already right in finallink_m2 (link diff starts in the body); no alias. C9240's only diff is the scheduler's store order (p582).
0xD4700 | - | not attempted | 0 | esc67's buddy-client tail; out of budget.

Final-link effect (python build/agent_esc68/fdcmp.py finallink_m2 -> finallink_esc68, before the unicode change)
better 15, worse 10. MATCH row: identical 912 -> 913, masked-equal 1313 -> 1317, differs 365 -> 361.
Better: SetupStyledText 0x1C1BF0 (identical), SetupCaptionText 0x1C1C50, SetupStyledTextB 0x1C4EE0, SetupCaptionTextB
0x1C4F40, C_vt_003AB4F8::Slot0 0xCB380, PlaceLabel 0xCCF00, Func_D1830, FeRowSetText 0xE41A0, FeRowSetCaption 0xE4270,
FeRowUpdateText 0xE80D0, Func_EDC70, Func_EF450, RefreshItem 0xF1160, CheckForm 0x8EF10, CheckEmail 0x90F00.
Worse: the callers of the C_vt_003AB4C8::SetItem draft 0xEF600 (ShowMenuThreeCols/TwoCols/OneCol 0x79880/0x79A00/
0x79B20, 0x8D020, 0x8D330, 0x8D490, 0x8D590, 0xB2B90, 0xB2E50; 0xAB750 is a draft). SetItem calls SetupFontText
directly; with the real register convention its float parameter moved from XMM5 to XMM6. None of its callees touches
XMM4 or above (checked: 1C1B20, 1C0F50, 1C19A0, 1C6850, F9C00, 2DDF0, 1B2DF0, 1B2E60, 1B2EF0, 1C68C0), so the draft's
own body keeps one more XMM value live than the game's. The earlier masked-equal was a coincidence of the wrong callee
convention. SetItem 0xEF600 is now the culprit to fix (9 neighbours).
No fresh link after the Utf8ToUnicode MATCH: its 12 neighbours are not re-measured.

New matching rules (written to docs/research/final-link.md "esc68" and docs/RULES.md)
1. Alias target: a src function that finallink reaches through a `src-other-name` /ALTERNATENAME alias keeps its
   DECLARED convention in the final link (R1: the alias name's callers are invisible to LTCG), whatever its harness
   shows. ebxhunt's src-only sublink can't see it. Check: `finaldiff.py --show <va>` (the entry) and
   `grep "=?<target>" build/finallink*/link_pass2.rsp`. Fix: call the defining name and delete the second declaration.
2. UTF-8 decoders: index the table with the pointer read itself, not a `first` copy, and use one `while (a && b)`
   condition (0x1B2C60).
3. Local-class static member functions (`struct L { static T f() {..} };` inside a function) are NOT inlined under
   /Ob1 + LTCG. Don't use them to test "inline helper" hypotheses in variants.py; edit the TU with a file-scope `inline`.

Merge items for header owners / next batches
- The other 53 src-other-name aliases (build/finallink_m2/aliases.csv) carry the same exposure wherever the target's
  original convention is a custom one. Candidates (non-virtual, directly called): KeyLookup, SCarPartFx::Func_1318F0,
  CVehicle::Func_109560 (esc53: unifying cost 0x106D00), DvdFTell, RetireFinishedSlots, BreakerIdBody, BreakerAddHit,
  NotifyLobbyEvent, Func_FD710, Func_61FC0, ShowDiscError, SetItemOn, HudLoadSignTextures, Lerp, RenderStreamCube,
  DrawSplitBar, SetupBlobShadow, ResetBlurPassStates. A batch: for each, compare the link's entry with the original's
  (finaldiff --show), and unify the name where they differ.
- Next culprit: C_vt_003AB4C8::SetItem 0xEF600 (its float parameter needs XMM5: find the extra live XMM value in the
  draft body, R8c).
- CHudSprite and CFeSpriteDef are the same 2D-library sprite (esc53's view-class list). This task removed only
  SetFontText; SetImage etc. are still declared on both.

Split corrections: none.
Proposed config/symbols.csv rows: none (no new addresses).

Files changed:
src/hud/awards.cpp
src/hud/hud_002.cpp
include/hud/hudwidget.h
harness/hud/hud_text_standins.h
src/cg1/string/unicode.cpp
src/cg1/render2d/render2d_005.cpp
src/cg1/render2d/render2d_006.cpp
docs/research/final-link.md
docs/RULES.md
