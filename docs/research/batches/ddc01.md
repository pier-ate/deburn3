ddc01 (2026-10-31): work brought back from the decompdecomp Burnout 3 project (WSL ~/Decomp/burnout-3-burnout3,
imported from 2d39180b at its 3b8796d; brought back at cb8984a, committed state only) with tools/ddcimport.py.

va | size | status | attempts | note
0x209A0 | | MATCH | | CB3TwoPlayerSplitScreenStage::Start
0x157680 | | MATCH | | CheckVehicleDb
0xB34F0 | | MATCH | | COnlineScreen3ABE34::Func_B34F0
0x98050 | | MATCH | | COnlineScreen3ABE54::Activate
0xB2520 | | MATCH | | COnlineScreenSelection::Func_B2520
0xA80F0 | | MATCH | | COnlineScreen3ABDF4::Func_A80F0
0x991F0 | | MATCH | | COnlineScreen3ABE8C::Slot0
0x82BB0 | | MATCH | | C_vt_003ABFD4::Slot0
0x74940 | | MATCH | | C_vt_003AC0D8::Func_74940 (plain m_mode via MUSIC_MODE_VOLATILE; ddc's D_0038F358 replaced by L" ")
0x7FC60 | | MATCH | | NameEntryKey
0xEEF50 | | MATCH | | C_vt_003AB510::Func_EEF50
0x22520 | | MATCH | | C_vt_003AADEC::OnMessage
0x10F370 | | MATCH | | CPlayerCar::Func_10F370
0x19C740 | | MATCH | | CWorldStream::Start

Whole-tree trial first (all 264 changed files): 3,017 -> 2,071 under our harness, 21 gained and 967 lost. The decompdecomp
harness links with /FORCE:UNRESOLVED, so its agents rewrote named globals and float literals as undeclared raw
`D_<addr>` externs (e.g. ai_003, AB500) that never link here; 85 TUs stopped linking. Only the 21 TUs with a gain
and no loss were kept. 7 of those (AB500, screens_021, AB5A8, score, playercarrumble, radialblur, AB490: +7) put
raw D_ names in place of literals and named globals, so they are held back in a git stash for a cleanup pass.
The ~30 ddc matches in Ghidra's own text_* units have no counterpart here (0x94DD0, 0xFD7D0, 0xFE100 are game
handlers no TU owns yet; 0x11000 is the compiler's vector constructor iterator; the rest past the game code).

Merge items:
- include/audio/musicplayer.h: m_mode's qualifier is MUSIC_MODE_VOLATILE (default MATCH_VOLATILE); C_vt_003AC0D8 defines it empty.
- include/core/matrix.h: GetQuatOf case 1 computes the sum through locals d, e (both copies).
- include/game/savegame.h: SGameOptions +0x39 m_39 split out of the padding.
- include/render/matrix2d.h: CMatrix2D constructors.
- include/world/staticworld.h: CWaterType (0x28 bytes).
