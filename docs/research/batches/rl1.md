# rl1: what each class is (front end, HUD, app, assets, game, modes, score, profile, online, net, input)

Comments only. About 790 class and struct definitions in these folders; 192 had no comment of their own. About 150 now
have a role comment, and some ten comments that gave only an address or a vague word were rewritten. Nothing was compiled.

Without a comment of their own (41 in the listing), and why:
- 27 are the main class of a header whose first lines describe it (most HUD widgets, CFrontEndRequest, COption,
  CFeTextRecord, CGameOptions, CB3NetworkPlayer, CRecentPlayers, CLock ..).
- 11 share the comment above the struct before them or a group comment (SFeCell and SFeGrid, CCameraHolder, SQuadUV,
  SPadVtBlock, SMeetFlag, SSplitTrack and SSplitSeg, CWorldRaceView4D8 and CWorldRaceView, SLobbySlot19View); two
  (CB3CheatBoolItem, SNearMatrix) have one that the listing does not see.
- SVehicleFlags in net/netsession.cpp: another partial declaration of the struct in debug/entitymgr.h; left to the merge.
- Role not certain: CB3OnlineWaitPage and CWaitForButtonPage (no code is known that opens them), SListBarShape (no reader).

Wrong comments corrected:
- screenmgr.h: CB3ChallengeInfoPage was "the pause menu" (it is the title and targets at the start of an event), CB3PausePage
  "the online menu" (it is the pause menu), CB3MoviePage "attract/intro movie", CB3ConfirmPage "one button" (yes / no), and
  a sentence about three C_vt_ classes that no longer exist.
- saveflow.cpp: the five states of the save flow were listed as reset, load, save, delete, idle; they are idle, check before a
  save, save, load, check at the start. The members of CSaveFlowObject still have the old names (m_load, m_delete, m_idle).
- flow/awards.cpp: mode 2 of the points screen is CRASH $, not BURNOUT POINTS. flow/options.cpp: m_fromPause is right.
- satnav.h: g_crashEventPaths has one path per crash junction, not per vehicle.

Names that mislead (not renamed): CListFooter in online/playerstats.h (the columns' measures) and CListItem (a row's),
CB3HUDLap (a button prompt), CNetMsgCarEvent (a step of the online mode), SEntryRing (a list, not a ring), SPickList5 and
SPickList2 (a junction and an event on the map), CFeBounds (blur settings), CFeItem480 and CFePair480.
