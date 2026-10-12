p573_escape: p572 link-escape rule applied across the tree

Method: finallink (build/finallink_p573, baseline), finaldiff/finalclass, then per-function diff dump of all B
functions (finaldiff --show); a global was added only where the first difference was a load of that global hoisted above
a store in ours (orig reloads it after the store) and the TU's harness escapes it (declared + defined in that harness).
Links: baseline p573 -> p573b (first 5 TUs) -> p573c (all edits below). Each link ~3.5 min.

Group counts (finalclass.py, whole link)
  baseline : A 679 / 174672 B, B 225 / 67264 B (B0 5)
  p573b    : A 679, B 199 (-26)
  p573c    : A 679 / 174672 B, B 195 / 60208 B (B0 3)     (net -30 B functions)
  New non-identical functions: none (set of A+B members only shrank; no class changes). Crosstab: "relocated operands
  only" 1205 -> 1236 (+31), "harness MATCH lost in link" 904 -> ~874.
TU harness counts: unchanged for every touched TU (whole tree stays 2603 matched / 4245 attempted; loadscreen 36/44,
C_vt_003AB4B8 2/6, others unchanged), each rebuilt with progress.py --force after the final edit.

TUs changed (link-escape arrays, all selectany, removed by /OPT:REF, no image bytes)
  src/debug/entitymgr.cpp           g_linkEscapeEntityMgr  { &g_effectTarget }    EntityMgr_ResetEffects 0x1AABD0 (loaded [0x4A1D04] first)
  src/frontend/loadscreen.cpp       g_linkEscapeSession    { &g_session, &g_textBank, &g_44D14C, &g_73B8A8 }
        fixed 0x60DC0 0x60EE0 0x610D0 0x611F0 0x61420 0x617D0 0x61930 (+ 0x61BF0 class), and the g_session hoists in
        0x198250 (CRacerEndBlock) 0x24BB0 (gamemodes_007) in other TUs
  src/ai/ai_016.cpp                 g_linkEscapeAiWorldTime { &g_worldTime }       AIBehaviour_End 0x16A310, CAIPlanner::Reset 0x179760,
        CScrapeEmitter::AddPoint 0x44EF0, CTrackAudio 0x151990 (hoisted [0x60EA20] load)
  src/frontend/widgets/C_vt_003AB4B8.cpp  g_linkEscapeFeWidget { &g_feNextLayer, &g_feWidgets }  ~12 CFeWidget Init functions
        (C_vt_003AB478/4A0/4B8/4C8/4D0/4E0/500/520/558/578/588/5D0, carstats 0xBFC40 ...): the widget ctor reloads both after stores
  src/net/netsession.cpp            g_linkEscapeNetScreen  { &g_activeScreen }     CNetSession::Func_FCD60 0xFCD60
  src/vehicle/vehicle_014.cpp       g_linkEscapeSnapshot   { &g_gameMode }         CSnapshotBuffer::FillHeader 0x190110
  src/frontend/widgets/C_vt_003AB500.cpp  g_linkEscapeFe500 { &g_fe_463D4D }       Func_E6780 0xE6780: the hoisted load is gone
        (function still B: remaining je/mov-eax,esi order inside the tail, not an escape issue)
Total 26 functions left the group-B list in p573b, 4 more (0x190110 0x61420 0x617D0 0xFCD60) in p573c.

Finding: the effect of an array is NOT purely TU-local nor purely global. g_worldTime (array in ai_016) fixed functions in
ai_003, ai_017, fx_001, audio_015 (TUs whose harnesses do not escape it); g_session (array in loadscreen.cpp) fixed
loadscreen and 0x198250/0x24BB0 but NOT 0xFCD60 (netsession.cpp, which spells the same address g_activeScreen: a
different symbol, needs its own array) and not 0x190110 (g_gameMode, a different global). Rule of thumb: one array per
symbol is enough for the link, put it in a TU whose harness defines and escapes it; same-address alias symbols are separate.

Tried and reverted: g_fe_463B74 in flow_019.cpp for COnlineScreen3ABE74::SelectRow 0xAA240: ABE74's own harness does not
escape it, so not added (SelectRow stays B). Same for 0x87BA0 (screens_026: g_fe_463D4F), 0x1A3970.

Not this cause (scanned the other B functions' first diffs): register allocation / push order (the majority), callee
conventions (0x24940, 0x1521C0 etc.), 0x16A950 (store/load order of rdata-like floats), 0x110E0 loadqueue g_fileDevice,
0x536C0 CHud::Render, ctor-order cases in C_vt_003AB5A8.

Merge items: none (no shared header touched).
Proposed symbols.csv rows: none.
Context-pack/tool notes: finalclass.tsv has no "global read" hint; the scan script build/agent_p573_small.py (first diff
lines where ours has an extra absolute-address load) found the candidates quickly and could become finalclass --hoist.
finaldiff.py --show accepts many VAs at once (one run for all 225 B functions, ~20 s).

Files changed:
  src/debug/entitymgr.cpp
  src/frontend/loadscreen.cpp
  src/ai/ai_016.cpp
  src/frontend/widgets/C_vt_003AB4B8.cpp
  src/frontend/widgets/C_vt_003AB500.cpp
  src/net/netsession.cpp
  src/vehicle/vehicle_014.cpp
(flow_019.cpp was edited and reverted to its original text.)
