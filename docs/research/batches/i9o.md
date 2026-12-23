i9o (Opus): online menu screens, eighth pass (branch wave-i)
4 harness MATCHes from source changes (0xA2C20, 0xA16E0, 0xAB850, 0xA6140), 1 more from a fresh build only (0xB15A0), 4 improved
(0xA9D10 93 -> 19, 0x96BA0 42 -> 19, 0xA3D80 66 -> 54, 0xA3460 10 -> 2), 0 lost in frontend/online.
Link (relink i9o_b on ltcgfull_i8): 0xA2C20 and 0xA16E0 match there too, 0 lost.
NOT CHECKED IN THE LINK: 0xAB850 and 0xA6140. They came after both relinks of this batch were used (see LINK).

va | size | status | attempts | note
0xA2C20 | - | MATCH 8 -> 0 | ~155 | C_vt_003ABF34.cpp, rule 1
0xA16E0 | - | MATCH 8 -> 0 | with 0xA2C20 | same helper
0xAB850 | 88 insns | MATCH 8 -> 0 | 19 | C_vt_003AC0F0.cpp, rule 3
0xA6140 | 171 insns | MATCH 2 -> 0 | 13 | online_003.cpp, rule 3
0xB15A0 | 44 insns | MATCH 19 -> 0 | 0 | C_vt_003ABF9C.cpp, code unchanged: a fresh build gives 0, cause not looked for. It already matched in ltcgfull_i8
0xA9D10 | 307 insns | NONMATCHING 93 -> 19 | ~95 | ShowTextPanel's caption arm (i9s's lead) + stand-in 0xE2880 uses the list first. Left: a scratch-register
        rotation from the colour loop on (46 forms, none below 19)
0x96BA0 | 215 insns | NONMATCHING 42 -> 19 | ~72 | the totals flag read into a local before the four cell stores. Left: 0.0 in XMM0 before those stores, the
        flag in CL (ours AL), the colour's register over the row loop
0xA3D80 | 286 insns | NONMATCHING 66 -> 54 | ~40 | the empty string stored before the text pointer. The 0x47B / 0x5AD lead is NOT a wrong field: they are
        string numbers (0x47B * 4 = 0x11EC, 0x5AD * 4 = 0x16B4) that the game keeps in EAX beside the load. No form keeps them
0xA3460 | 438 insns | NONMATCHING 10 -> 2 | ~31 | rule 1. Left: the m_w49D0 block pointer in ECX, game EDX. Still 10 in the link
0x9CB60 | 622 insns | NONMATCHING 55, unchanged | ~27 | ShowTextPanel here gives 106 (110 in the link): the zero stays in EDI over the block, the game evicts it.
        The hand-written block is kept
0xAA4D0 | 532 insns | NONMATCHING 327, unchanged | ~100 | plain colour copies give 186-190 but lose 13 audio functions in the link (relink i9o_a) and the
        harness MATCHes of 0xA9590 and 0xAA2F0: rejected again (w55b saw 11)
0x97EE0 | 80 insns | NONMATCHING 22, 0 in scratch | 7 | needs the merge item below
0x9FC20 | 129 insns | NONMATCHING 18, unchanged | 59 | scopes, inline helpers, text at function scope: none below 18
0x9C910 | 135 insns | NONMATCHING 16, unchanged | 13 | pair stores through setters, one-word structs, memcpy
0xA9A90 | - | NONMATCHING 16, unchanged | 25 | entry access forms and compare forms
0xA0BF0 | - | NONMATCHING 2, unchanged | 17 | the setter of rule 3 with and without the clamp
0xA76D0 | - | NONMATCHING 3, unchanged | 16 | same setter
Read only, nothing tried: 0xAEE30 57, 0x95190 39, 0xABE10 22, 0xA4220 18, 0x9C360 10, 0x9FA60 10, 0x9D580 8, 0xB1660 7, 0x9EE60 6, 0x9BF20 2,
  0x90C50 11, 0x759F0 43, 0x97520 9, 0x90FC0 16
Not solved: 0xA1AC0 (280 in the link) and 0x9F790: no work beyond the scores
Not attempted: 0x8E8D0

RULES
1. A colour built in place whose neighbour address computation is scheduled one step late = the colour comes from an inline helper that
   RETURNS it by value (`static __forceinline CVec4 OnlineBlack()`). Filling it through a pointer gave 0xA2C20 only; by value 0xA16E0 too.
2. Callee parameter order again (h5h): ReportPlayer 0x1BD630 as (persona, feedback) gives 0x97EE0 0.
3. A list record set by hand (`list->count = n; list->pos = 0;`) with the count in the wrong register: use the inline setter
   SetListPos(list, int pos, int count), position first. The count must be an int parameter (unsigned short 3, unsigned char 14, count
   first 8). Menu items the same way through SetItem(item, text, enabled): that alone gives 0xA6140, whose `items` local was the
   obstacle. Worth a scan of near misses outside this folder that set a CFeListPos or CMenuItem field by field.
4. A flag tested after a run of stores but loaded before them = a local read there (0x96BA0).

LINK
relink i9o_a (textpanel.h users, ABF34, ABF94, AC08C, eatos, scratch ABE74 with plain colour copies, scratch ABE7C with ShowTextPanel):
  7 gained, 13 lost, all audio.
relink i9o_b (the real sources of the same files + C_vt_003ABF9C): 3906 -> 3913, 0 lost. Gained 0xA2C20 0xA16E0, and 0x932B0 0x95510 0x977D0
  0x9E880 0xA4CB0, which are earlier batches' changes the snapshot does not have. So the only differences between a and b are the two
  scratch files; the losses go with the plain colour copies, as w55b found.
Scores in i9o_b: 0xA9D10 21, 0x96BA0 19, 0xA3460 10, 0xA3D80 131, 0x9CB60 59, 0xAA4D0 327, 0xA1AC0 280.
i9o_b predates the 0xAB850 and 0xA6140 changes. In it both old forms score 8. For 0xA6140 the differing rows are the harness's own two plus an
  address artefact; the rows of 0xAB850 were not compared. A sublink of 151 objects was tried and says nothing (its callees are missing).
  PLEASE score both in the next full link, and revert them if they do not match there.

BEHAVIOUR: no bug found.
UNSAFE FORMS: none added.

MERGE ITEMS
- ReportPlayer's parameter order, all together: include/cg1/lobbyclient.h:283 `void ReportPlayer(const char *persona, int feedback);`,
  src/cg1/online/online_006.cpp:9 `(const char *MATCH_VOLATILE persona, int feedback)`, harness/cg1/online/online_006.drv.cpp:14
  `ReportPlayer(screen->m_persona, screen->m_reason)`, harness/frontend/online/online_standins.h:499, and both calls in
  src/frontend/online/C_vt_003ABE04.cpp (155, 217) `ReportPlayer(m_persona, m_list.pos)`, the second with
  `TagFieldStartString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PERS", m_persona);` in place of the `rec` local.
  Scratch: 0x97EE0 22 -> 0, 0x1BD630 stays MATCH. Not checked in the link. Specs: build/agent_i9o/s7e.py `o_n`, s7f.py `o`.
- include/frontend/textpanel.h now holds SetupStyledTextInline (guard FE_STYLED_TEXT_INLINE) and the member re-read in BuildText's caption
  arm; src/online/online_003.cpp may call it instead of its own copy.

CHECKS
progress.py --force on every TU of frontend/online after the textpanel.h, ABE74, ABF34 and ABF84 changes, then on online_003 and C_vt_003AC0F0:
  against the scores saved before the batch only the nine functions above changed, none for the worse. switchcheck, constset, argroles on the
  five changed TUs and storec --sites --matches on the eight changed functions: 0 rows. annbind: no hit.
Not run: a full-tree progress.py, ltcgfull.py. src/frontend/widgets/widgets_010.cpp was not re-scored: it names textpanel.h only in a comment.

FILES
include/frontend/textpanel.h
src/frontend/online/C_vt_003ABE74.cpp, C_vt_003ABF34.cpp, C_vt_003ABF84.cpp, C_vt_003ABF9C.cpp (annotation only), C_vt_003AC0F0.cpp, online_003.cpp
harness/frontend/online/C_vt_003ABE74.results.cpp
SPLIT CORRECTIONS: none. SYMBOLS: none.
