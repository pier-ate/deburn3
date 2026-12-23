i6o (Opus): online menu screens, fifth pass (branch wave-i)
Scores are harness scores (progress.py / show.py) at the start of the batch -> now. 0 MATCHes lost.

va | size | status | attempts | note
0x96FE0 | see symbols.csv | MATCH 389 -> 0 | ~4 specs | C_vt_003ABF84.cpp; rules 1, 2. In the relink: 51 (merge item 1)
0xA1AC0 | 0xB7A | MATCH 518 -> 0 | ~6 specs | C_vt_003ABF34.cpp; rules 3-7. In the relink: 280 (see LINK)
0x90FC0 | see symbols.csv | NONMATCHING 918 -> 16 | px..px6, ~70 single forms + climbs | C_vt_003ABFAC.cpp; rules 8-14; one behaviour bug
   fixed. Left, both in SetupBarHere: `divss xmm6,xmm5` one row later than the game, `[eax+0x28] = a` later. In the relink: 16.
0x9CB60 | see symbols.csv | NONMATCHING 705, unchanged | p9c, p9d, p9e | see NOT LANDED
0x8F580 | - | not attempted (640) | 0 | source read only: frame 0x48 vs our 0x38; the pads and the account block want separate
   slots; RegisterEaAccount's store order; the e-mail buffer goes through ECX
0xACB90 | - | not attempted (666) | 0 | not opened
Step 2 (0xABE10 73, 0xA3D80 66) and step 3 (all): not attempted. 0x92B30, 0xB1190, 0xB3340, 0x923F0 were already MATCH.

NOT LANDED: 0x9CB60
  My batch tool (bat4.py: many copies of the body as free functions in one link) reported 491. The same text in the real
  source and harness scored 932 (this in [ebp+8] instead of EBX from the row loop on), against 705 for the old source.
  Not the cause: the panel helper's text type, CONV_STACK_THIS, LobbyRequestGetId resolved or not. Source and harness are
  back to their old text. The draft is build/agent_i6o/lead_9cb60_batch491_real932.cpp.txt.
  CONV_STACK_THIS() is not needed there: `this` stays on the stack without it.
  What the game does that the draft does not: the text-box block keeps the text in ESI and the sprite in EDI; 0x4D617E is
  read once, before the 0x10 test; the total/current pair is written by three tail-duplicated stores.
  LESSON: a batch score is a lead only. Score the form in the real TU before tuning further.

NEW RULES
1. Copy of a template record inside an inline helper, then every field set through the FULL table path
   (g_table[i][j].f), not one reference used for both: VC keeps the overwritten template stores and the
   game's two bases ([eax+..] and [ecx+abs]). 0x96FE0 389 -> 51.
2. A pointer saved to a stack slot over a call although it stays in EAX all through the callee: the callee
   is a COMDAT in the game. `extern inline __declspec(noinline)` stand-in for CFeTextRecord::operator=
   0x75950: 0x96FE0 51 -> 0. The whole-program relink, where it is still a plain function, gives exactly 51.
3. Strength-reduced loop over parallel record arrays: arrays of typed structs (view->label[r].size) give the
   game's base displacement; RawAt<T>(this, off + stride * r) does not. 0xA1AC0 238 -> 94.
4. A UV rect copy helper that takes four CVec2 & components instead of two rect references lets VC sink the
   stores past the next vector. 0xA1AC0 126 -> 63.
5. An array element accessed through its full path in an if/else chain on the indices, not through a `T &col`
   reference: the indices are propagated as constants per arm. 0xA1AC0 518 -> 238 (with int counters).
6. A long run of table initialisers whose constants the game hoists: write the source in plain memory order,
   cell by cell; the scheduler gives the game's order. 0xA1AC0 63 -> 18.
7. (not isolated) `(void *)g_int` against `*(void **)&g_int` moves where the load lands. 0xA1AC0 last rows.
8. The widget accessor Raw<T>(off) is called OUT OF LINE in very large functions once the inline budget is spent
   (`mov ecx,off; mov eax,this; call`): use a TU-local macro or direct cast. Seen in the 0x90FC0 and 0x9CB60 drafts.
9. CFeSpriteDef::SetupTextBox 0x1C2790 with FeWrapLine 0x1C1060 writes only XMM0-5: a caller that keeps a float in XMM7
   across it needs the REAL bodies in its harness. 0x90FC0 139 -> 89; a clobber-only leaf moved `this` out of EBX (955).
10. 0xE3140 Func_E3140 writes only XMM0-3: the caller keeps the row pitch in XMM5 over its loop (0x90FC0).
11. A float passed BY VALUE to an inlined helper that both arms of an `if` call is loaded before the branch; by const
   reference it is loaded in each arm (0x90FC0, s_size.x). By value 82, by reference 100.
12. Reciprocals: `1.0f / width` from the PARAMETER instead of `1.0f / size.x` from the local vector makes VC load 1.0
   afresh for each division, as the game does (0x91562, 0x915ED). 0x90FC0 82 -> 22.
13. Text-box parameter block order offset, font, scale, size (font before scale): 0x90FC0 22 -> 16.
14. Scroll set-up head: m_active = true; the width; m_0B = false; layer. 0x90FC0 89 -> 82.

LINK (step 4)
Harness-MATCH functions of this folder that differ in build/ltcgfull_i4 (fullwhy.py), apart from the two new MATCHes, whose
objects there predate this batch:
  0x9F790 OnPlayerName 3       frame 0x104 for 0x100
  0xA30D0 UpdateHints 172      not diagnosed
  0xA2640 SetRowLabel 43       not diagnosed
  0x923F0 Slot0                instructions agree; the game's callee 0x93890 is two functions of ours (0x10092920, 0x10092950)
  0xA66A0 Activate 81          ours starts with an extra memory-to-immediate cmp; not diagnosed
  0xAE800 160                  mostly stack slots; not diagnosed
  0xAF090 72                   the game keeps 0x56F230 / 0x56F228 in XMM3 / XMM2, ours reloads: both ALREADY in data_noescape
  0xA86D0 75                   not diagnosed
  0x96520 PollAuth 14          the reverse: the game reloads 0x57BC3C at +19f, ours keeps it
data_noescape.csv rows: NONE proposed. No new candidate was proved.
One relink (build/relink/i6o: i4 with the three changed TUs replaced; the harness stand-ins do not apply there):
  0x96FE0 51, 0xA1AC0 280, 0x90FC0 16 (dllcmp.py). Its --score pass was cut off by my timeout, so gained / lost over the
  whole tree is NOT known. 0xA1AC0's difference is float constants loaded at other places and in other registers from the
  cell table on; the global behind it is not identified (an exported float is likely, rule 11 of i5o; not tested).

MERGE ITEMS
1. src/frontend/screens/screens_008.cpp: CFeTextRecord::operator= 0x75950 should be `extern inline` (COMDAT, rule 2);
   the relink shows 0x96FE0 needs it. The change itself is not tested. Re-score the callers: 0x759F0 (call at 0x75B8C),
   0x96FE0 (0x970FF) and the function with the call at 0xCF5F9.
2. harness/frontend/online/textpanel_stubs.h has a new opt-in branch TP_FONTTEXT_REAL (the real SetupFontText). Nothing
   uses it since 0x9CB60 was put back; keep it for the next attempt there or drop it. The default branch is unchanged.

BEHAVIOUR
- 0x90FC0 FIXED: the list's down arrow was drawn over the top row. The draft multiplied (rows - 1) * pitch by 0.0; the
  game does not (0x9143B..0x91453). The same slip as esc473's in Setup 0xE2D80. The up arrow does have the zero factor.
- 0x96FE0, 0xA1AC0: offsets and constants compared with the game, no behaviour bug.

UNSAFE FORMS: none added. MATCH_VOLATILE: none added.

CHECKS: progress.py --force on the changed TUs (C_vt_003ABF84, C_vt_003ABF34, C_vt_003ABFAC) and on the TUs that include
textpanel_stubs.h (003ABE7C, 003ABE04, 003ABE54, 003ABE74, 003ABECC, 003AC0C0, online_002, xblserver): 0 lost.
switchcheck: no row in the changed functions. annbind: clean. constset on 0x90FC0, 0x96FE0, 0xA1AC0: no row.
fieldcheck and argroles: checked no useful rows for these three (fieldcheck reported 0 functions checked; argroles covered
one function, 8 call sites, no finding). Do not read them as a clean result.

FILES CHANGED
src/frontend/online/C_vt_003ABF84.cpp, C_vt_003ABF34.cpp, C_vt_003ABFAC.cpp
harness/frontend/online/C_vt_003ABF84.refresh.cpp, C_vt_003ABFAC.activate.cpp, textpanel_stubs.h

SPLIT CORRECTIONS: none.
SYMBOLS: none.
