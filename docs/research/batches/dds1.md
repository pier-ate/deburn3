dds1 report (ddc port, 15 functions): 12 MATCH, 3 not matched/not attempted

va | size | status | attempts | note
0x000503E0 | - | MATCH | 4 | hud_004 Refresh: ddc body; harness: real LapDistance (HUD_OWN_LAPDISTANCE) + hud_004.ftol2.nogl.cpp (HUD_OWN_FTOL2) + g_hudFont escape
0x000A7A00 | - | MATCH | 1 | online_004 Func_A7A00: ddc body (FeSetPrompt/PlayFeStartSound, no goto); g_fontSmall escape in driver
0x000B2860 | - | not-attempted | 0 | C_vt_003ABE84 (out of budget)
0x000A9120 | - | not-attempted | 0 | online_004 Func_A9120: ddc body read (back arm inside the pad loop, if/else-if chain, Play 0x87F985B778000000 in back arm); NOT applied: replace our body at src/frontend/online/online_004.cpp ~l.761-835 with ddc's b3_frontend_online_online_004.cpp l.769-835. Still NONMATCHING at 186.
0x0005EA00 | - | MATCH | 1 | eventrecords ApplyCars: ddc body (nested if, while for first loop)
0x0007A6C0 | - | MATCH | 2 | screens_014 Slot0: fieldMoved merge of Up/Down arms + SetText stand-in (screens_014.menu.cpp) uses text as shift count, flag + this
0x0019AE10 | - | MATCH | 1 | trackbloom: harness only: real 16-byte CLock slots (alternatename) + real CStaticWorld::Relocate via new harness/world/trackbloom.world007.cpp
0x001CAE30 | - | MATCH | 2 | audioengine StartChannel: clamp reads g_k3B168C[0], handleB local; Rw20BC60 stand-in body made different from Rw20BC40 (stops link folding)
0x00083500 | - | MATCH | 3 | C_vt_003ABED4 Activate: g_musicPlayer.m_538 branch; driver ActivateCaller via volatile pointer; g_feCurrentScreen/Phase/Flag/Timer in driver escape array
0x0004E1B0 | - | MATCH | 1 | hudsigns UpdateTransition: ddc temp names and per-component add
0x0010E610 | - | MATCH | 1 | crashprops SetPartTarget: ddc int copies, time local, s->m_flags |= 0x18, 2 != mode
0x00165750 | - | MATCH | 1 | race_001 Build: ddc body (ok in block, r, idx before x74)
0x00165840 | - | MATCH | 1 | race_001 Build2: same
0x001544C0 | - | MATCH | 2 | audio_020: volume scale read as extern const g_k3EC95C (added to rdataconst.h)
0x000ECA20 | - | MATCH | 2 | widgets_007: pivot cast inline + driver real-body CFeTexDict::Alloc (SS_ALLOC removed from drv)

TU: before -> now (matched functions per TU; before from tryfn at start where known)
hud_004: 2/3 -> 3/3
online_004 (frontend/online): 22/26 -> 23/26 (A9120 and 2 others unmatched)
eventrecords: 6/10 -> 7/10
screens_014: 4/5 -> 5/5
trackbloom: 1/2 -> 2/2
audioengine: 69/80 -> 70/80
C_vt_003ABED4: 6/12 -> 7/12
hudsigns: 5/7 -> 6/7
crashprops: 16/21 -> 17/21
race_001: 24/41 -> 26/41
audio_020: 41/45 -> 42/45
widgets_007: 3/17 -> 4/17
C_vt_003ABE84: 4/5 unchanged (not touched)
Lost functions: none seen (progress.py whole-tree count rose 3192 -> 3207 during the run; other agents also working).

Merge items / notes
- include/core/rdataconst.h: ADDED `extern const float g_k3EC95C;` (0x3EC95C is .data g_sfxScaleDefaults[9], never written). Final link: the library defines it in harness only; src use in audio_020.cpp Func_1544C0 should become g_sfxScaleDefaults[9] if the final link needs the real symbol (harness match needs the separate non-escaped object).
- harness/hud/hud_standins.h: added only #ifdef HUD_OWN_FTOL2 / HUD_OWN_LAPDISTANCE guards.
- Driver escape arrays for C_vt_003ABED4 include write-only globals (g_feScreenPhase, g_feFlag_55927F, g_feScreenTimer) as in ddc; this conflicts with esc236 but is the only form that matches.
- Rule: identical stand-in bodies fold under /LTCG ("instructions agree but addresses map inconsistently", score 2): give each a distinct body.
- Rule: an escaped array (g_sfxScaleDefaults) aliases differently than a lone extern const object; ddc's D_ scalar needs g_k-style const to reproduce.
- No annotation was changed to MATCH text for A9120 (still NONMATCHING). Annotated FUNCTION lines of matched functions now have the NONMATCHING text moved to a "(history: ...)" comment line.
- Ctxpack gaps: it did not list that ddc's drivers differ materially from ours (real-body stand-ins, escapes); diffing harness files with --strip-trailing-cr was the quickest route.
