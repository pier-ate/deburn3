# lo1: the last lines of the quality map apart from members

At the end 4254 of 4254 functions match, EA 433 of 433, no ERROR or DRIFT; `datawrong.tsv` is unchanged (1132 rows). No full link, no PC build.
File names 13 -> 0, names 55 -> 43, raw offsets 54 -> 18, work notes 8 -> 0. Of these, 20 raw offsets and 3 work notes went by a change of the counter, not of the source (below).

**Files:** seven that hold only constants of headers are `headerconstants.cpp` in their folders (profile, audio, gamemodes, ai, fx, world, frontend/render); `online_r273` -> `panelconstants`,
`render_r337` -> `iconwindows`, `render_r091` -> `inchinmetres`, `render_r068` -> `unreadconstants`, `C_vt_003AA0E0` -> `gravityconstants`. `render_017.cpp` held one comment and is deleted, with its row 594 of `link_order.csv`.
Their functions stay where they are: which one belongs to which file is only a guess.

**Names:** `func_00011000` -> `ConstructArray` (also in finallink.py, `finallink_steers.json`, port/); `g_3EAD58` -> `g_unusedCountdown` (nothing starts it); the second names `g_47A0D4` and `g_flow47A104` of two members are gone.

**Members instead of offsets**
- `SLobbyPlayer::m_params` (+0x40, EA's `aParam`), `CLobbyClient::m_slot` -> `m_playerParams`. PlayersChanged compares the players' settings, not their names as its comment said.
- `SFeTextTail` is in `frontend/fespritecore.h`; its `zero` is `glow`. CoronaFxDraw's flash follows `m_lastExplosionTime`. `CEventRequest::m_unread[3]`, `RwFrame::modelling`, `CB3TrafficVehicle::m_type` in FxBeginResult.

**qualitymap.py:** a number outside the brackets of `At()`, `CAR_AT(..)`, `malloc(..)` or `strlen(..)` is no raw offset; `0..255 -> 0..120` and QUICK MATCH are no work notes. Tests in `test_srctext.py`.
One of the 20 is still an offset in truth: the macro `OUTER_PIECE(pairs, off)` in partdamage.cpp, whose offset is a parameter.

**What stays**
- 43 lines with names by address: data that nothing reads (`g_unread..`, `g_3EBDC4` ..) or that is only cleared (`g_45D124`, `g_499E48`, `g_fe4A1D68`), and `g_549280`, whose product nobody uses. No evidence for a name.
- Raw offsets, each with a comment: worldmap.cpp (8; four tries, always the same two loads exchanged, also with the search left raw and only what follows it typed), netsession.cpp (2; a shift gives other code),
  onscreenkeyboard.cpp (1; `context` differs). Not tried again: streaks.cpp (2), rankings.cpp (2), joingame.cpp (2), trackaudio.cpp (1, the listener's position).

**Constant data renamed:** none. Initialised data: `g_unusedCountdown` 0x3EAD58 (graphicsmgr.cpp).

**Watch in the full link:** the order round 0x3EAD58; the call at 0xFC40B (`ConstructArray`); the places of the renamed files' constants; one object file fewer; lensflare.cpp includes `vehicle/vehiclesim.h`,
crashrecorder.cpp `traffic/trafficcar.h`; PlayersChanged, CoronaFxDraw and FxBeginResult read through members.
