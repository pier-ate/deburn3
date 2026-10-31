ddc02 (2026-10-31): the live decompdecomp Burnout 3 project (Windows %USERPROFILE%\Decomp\burnout-3-burnout3, committed
state at c8847bc1; ddc01 came from the WSL copy, which stopped at cb8984a on 2026-10-21 and is an ancestor of it),
brought back with tools/ddcimport.py (--old import 3b8796d --old cb8984a, three-way merge for files edited here since).

va | size | status | attempts | note
0x13E640 | | MATCH | | audio_003
0x155900 | | MATCH | | audio_021
0x15DA10 | | MATCH | | camera C_vt_003A9384
0x159A80 | | MATCH | | camera C_vt_003A93BC
0x1588A0 | | MATCH | | GetLayoutBoxEndAt
0x1CE9F0 | | MATCH | | audiostream
0x1B8960 | | MATCH | | online_002
0x1BED00 | | MATCH | | online_009
0xA9590 | | MATCH | | COnlineScreen3ABE74::Activate
0xAAD00 | | MATCH | | OnlineInitTable
0x813B0 | | MATCH | | ExtrasListOpen
0x863F0 | | MATCH | | C_vt_003ABEEC
0x7AF50 | | MATCH | | C_vt_003ABFBC::Slot0
0x765E0 | | MATCH | | screens_009
0xD3D00 | | MATCH | | C_vt_003AB4A0::Slot0
0xC2360 | | MATCH | | C_vt_003AB5B8
0x3D690 | | MATCH | | CGraphicsManager::OpenRenderWare

ddc reports 3,264 matched: 42 in Ghidra's own text_* units (no TU here) and 3,222 in ours, of which 211 were not MATCH
here. Our harness on those 211: 83 MATCH (14 in ddc01, 70 in this round), 73 in TUs that don't build here
(undefined D_<addr> names, changed signatures: ddc links with /FORCE:UNRESOLVED), 21 match only with ddc's modified
headers (which broke 13 other TUs: SSoundConfig::m_00, Activate/Open return types), 26 differ, 6 have no address,
2 unpaired annotations. Selection: TUs with a gain and no loss, only the 12 headers whose changes are pure additions.
Of the 70, the 17 here are in TUs without raw D_ names. The other 53 (38 TUs) are in git stash ("ddc02 pending")
for a D_ cleanup pass (names and literals back, re-verify) before landing.
New in tools/ddcimport.py this round: several --old baselines, three-way merge, --conflict-theirs,
--include-only, and moving `extern "C"` lines out from between an annotation and its definition (15 NONMATCHING
functions dropped out of progress.json without it).

Merge items (headers, additions only): ai/airoad.h, audio/layeredloop.h, audio/sound3d.h,
cg1/lobbyclient.h, cg1/twod.h, core/vec2.h, frontend/online/onlinescreens.h, game/input.h, gamemodes/gamemode.h,
render/matrix2d.h, world/trafficaxle.h.
