ddcb5 report

va | size | status | attempts | note
0xB8690 | 0x9b | MATCH | 1 | ddc body: MATCH_VOLATILE on the m_extra[0] test + layer/dict locals (widgets_002)
0xECA20 | 0x137 | NONMATCHING | 1 | ddc body (unsigned long root, int layer local) still score 6, same as before; ddc's own note is the same
0x17DF50 | 0xd4 | MATCH | 2 | ddc body via BreakerFindCarN forceinline helper (made it the indexed form, no pointer) 47 -> 0; 0x17DB20 unchanged (score 41, was NONMATCHING)
0x17E2F0 | 0x192 | NONMATCHING | 0 | ddc's version is itself NONMATCHING (score 78, same as ours); untouched
0x5EA00 | 0x188 | NONMATCHING | 0 | ddc's version is itself NONMATCHING (66); untouched
0x5FD30 | 0x230 | NONMATCHING | 1 | ddc's SetupOnlineRaceArm forceinline helper + (unsigned) switch: still 16, kept (annotation note retained)
0x179D0 | 0x94 | MATCH | 1 | open-coded body with the dead zone as extern const g_k384A80 supplied by a non-/GL file (see rules)
0x4FA10 | 0x289 | NONMATCHING | 0 | ddc's is the same body and also NONMATCHING; untouched
0x50200 | 0x1cd | MATCH | 2 | ddc body: ((CFeSprite*)label)->SetText direct, bar via uv pointer + Place(HudDrawBar), labelPos/barSize/barPos locals; 58 -> 22 -> 0
0x503E0 | 0x3a9 | NONMATCHING | 1 | ddc's RacerLapDistance/DistanceToGo helpers: 319 -> 296; remaining diff mostly regalloc (this/leader in ecx vs edx) and IntToWStr stand-in
0x54240 | 0x81 | NONMATCHING | 0 | ddc's version NONMATCHING too; untouched

TU: widgets_002 HEAD 13/20 -> 14/20 (Rebuild matches; other functions unchanged)
TU: widgets_007 HEAD 3/17 -> 3/17
TU: C_vt_003B122C HEAD 15/21 -> 16/21
TU: fx_002 unchanged
TU: eventrecords unchanged (6/10)
TU: game_002 HEAD 9/10 -> 10/10
TU: hud_002 unchanged
TU: hud_004 HEAD 1/3 -> 2/3
TU: hud_010 unchanged
Full-tree progress.py after: 3178 matched, 0 ERROR; no MATCH->other regression versus build/progress.json at start.

Rules learnt
- game_002 ButtonAPressed (esc11 constant-hoist order): matches only with the dead zone read as `extern const float g_k384A80` that the harness defines in a non-/GL file (harness/game/game_002.consts.nogl.cpp); the kPadDeadZone constexpr or a visible initialiser gets folded and loads the constants in the other order.
  29 other harness files #include src/game/game_002.cpp and don't define g_k384A80; to keep them linking, src/game/game_002.cpp has `float g_k384A80Default = 0.15f;` + `#pragma comment(linker, "/alternatename:?g_k384A80@@3MB=?g_k384A80Default@@3MA")`. Those TUs (flow_005 etc.) link and keep their matches. Check the final link: the extra unreferenced global should be dropped by /OPT:REF, but ltcgfull should be run.
- ddc's harness drivers use typo'd macros (SS_ALIGNED_LLEE, SS_ALIGNED_RAME) that compile as unresolved calls under /FORCE:UNRESOLVED: a ddc "MATCH" of those can't be trusted to reproduce here.
- hud widgets: call CFeSprite::SetText directly through a ((CFeSprite *)sprite) cast (the hudwidget.h comment says so), not CHudSprite::SetText.

Merge items: none (no existing header declaration changed; no headers touched).

Split corrections: none.

Proposed symbols.csv rows: none.

Pack gaps: the pack listed ddc functions that are NONMATCHING in ddc (0x17E2F0, 0x5EA00, 0x4FA10, 0x54240); ddc's own FUNCTION line notes say so.
