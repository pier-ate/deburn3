p535_sym report

Counts (matched/annotated), before -> after: score/score.cpp 48/72 -> 48/72; traffic/C_vt_003B1188.cpp 14/28 -> 14/28; vehicle/playercarrumble.cpp 24/57 -> 24/57. No MATCH lost, none gained.

Root causes
A) Wrong symbol substring (4 fns, real attempts): the annotation used the demangled name ("CVehicle::Func_11BC60") but case.map holds mangled names, so it never matched. Fixed to mangled substrings; all four now compared, all differ (existing NONMATCHING notes still describe them).
B) B3_MVP-only drafts (17 fns, none ever harness-built): the body sits inside #ifdef B3_MVP, which the harness never defines, so no symbol is emitted. These are 650-2075 byte drafts "not tried for a match"; promoting each out of B3_MVP drags in the MVP helper blocks (score.cpp 2192-2985 MvpFlat/MvpMad/slot-car globals; playercarrumble 3172-4053). Not feasible in the budget except the self-contained one below.
C) Stand-in masking (4 fns: 0x1239C0, 0x11AEF0, 0x109EA0, 0x122D00): the harness stand-in files define these functions as stubs, so the symbol IS emitted from the stand-in, and a "fixed" substring would compare the stub (fake "differs"). I tried it, then reverted those four annotations to the original text. Real fix = promote the draft out of B3_MVP and delete the stand-in (not done). 0x122D00 "ambiguous" = Mvp_GatherContacts_122D00 also matches harness_pin_Mvp_GatherContacts_122D00 in the map; use "?Mvp_GatherContacts_122D00@@YIX" once the real body is promoted.

Per function
playercarrumble.cpp
 0x11BC60 NONMATCHING (substring fixed; now compared; differs: EBX zero hoist, sub esp 0x2c vs 0x28)
 0x11A490 NONMATCHING (substring fixed; ESI/EDI roles swapped)
 0x11A8F0 NONMATCHING (substring fixed; car-id chain jump-threaded)
 0x11C490 NONMATCHING (substring fixed; loop counter slot)
 0x1239C0, 0x11AEF0, 0x109EA0, 0x122D00: not-attempted (cause C; harness stand-in, B3_MVP draft)
 0x117870, 0x11BE50, 0x123000: not-attempted (cause B: only exist under B3_MVP; callers: 11BE50 this=ECX arg stack ret 4 from 0x104C42/0x10F65D; 123000 this=ECX dt stack ret 4 from 0x11BEF7/0x12138E; 117870 this=ECX arg stack ret 4)
C_vt_003B1188.cpp
 0x122270 PartIntegrate NONMATCHING, now harness-built and compared (1 attempt). Promoted out of B3_MVP by closing/reopening the #ifdef around it, made non-static, annotation symbol PartIntegrate. Differs a lot: the game inlines Mat3Mul as SSE with rec in EBX; ours calls Mat3Mul out of line with rep movsd copies, frame 0x44+ vs larger.
 0x122830, 0x107950, 0x126D40, 0x126520: not-attempted (cause B, drafts inside #ifdef B3_MVP 834-1211 / 561-647)
score.cpp
 0x195DD0, 0x194EE0, 0x194A80, 0x1965F0, 0x195490, 0x1935F0 (ScoreUpdate): not-attempted (cause B; static Mvp* helpers inlined into ScoreUpdate under B3_MVP block 2192-2985; progress.py reads the FUNCTION annotation, there is no emitted symbol)

Files changed
 src/vehicle/playercarrumble.cpp (annotation substrings for 4 fns)
 src/traffic/C_vt_003B1188.cpp (PartIntegrate promoted out of B3_MVP, non-static, annotation)
 harness/traffic/C_vt_003B1188.drv.cpp (HarnessEntryPart)
 harness/traffic/C_vt_003B1188.standins.cpp (Orthonormalise stand-in, matrix=ESI)

New rules
 - Annotation symbol substrings must be mangled-name fragments ("?Func_11BC60@CVehicle@@"), not "Class::Name".
 - A stand-in definition of the same function makes the symbol "found" and compares the stub: check harness/<tu>.standins.cpp before trusting a "differs" on a draft.

Merge items: none. Proposed symbols.csv rows: none.
Pack gaps: no ctxpack exists for this task; tools/mvpdrafts.py + build/reports/mvp_drafts.csv gave the cause quickly.
