# tp2: one record for the rows of the menus, the boards, pointers kept as int (front end, profile)

Lines flagged by `tools/qualitymap.py` in `src/` and `include/` of frontend and profile:

| | lines | names | members | raw offsets | work notes |
| --- | --- | --- | --- | --- | --- |
| before | 411 | 46 | 295 | 16 | 50 |
| after | 301 | 46 | 185 | 16 | 50 |

**Merged**
- `SMenuBody`, `SEaEntry`, `COptionsItem` and `COption` are one `COption` (include/frontend/menuoption.h) with the full `EOptionKind`. Every file matches with
  the unsigned count and kind: none needed its own struct or a cast for the sign.
- `SResultRowV`, `SResultRowR`, `SResultEntry` of profile/records.cpp are `SResultRow` (include/profile/records.h, with `car2`, `colour2`).
  `MergeResults` keeps its two local copies of parameters (ltcg-matching.md "i56").

**Names and types**
- Boards: `SOnlineBoardRow` (finish reason, tie break, pickups, score stolen), `CFeTextRecord` (outline colour and size, shadow offset).
- Pointers now: `CStrikePip::texture`, `CBlankWidget::m_texture`, the background's `m_picture` (was `m_handle`), a layer's `m_clipNode` (a `CGt2dFrame`),
  `m_recordText`, `m_workText` of the player's statistics, the player and soundtrack of the soundtrack page (with its song and its copy of the soundtrack).
- The value texts of the results table were passed as `CFeSpriteDef *`; they are UTF-16 texts. The title screen's `m_openTime` is a float.
- `CFeViewRecord +0x30` is `m_oneQuad`, as in render/water.cpp; the old comment ("set once the record is complete") was wrong.

**Left, and why**
- `m_0B` (every widget) and `m_68` (background): only cleared, about 130 of the 185 lines. Also only cleared or written: satnav `m_260`, `m_6fc`,
  `m_714`, `m_718`; `m_1f4`, `m_808`, `m_940`, `m_968`, `m_1934`, `m_1938`, `m_c4`, `m_10C`, `m_170`, `m_179`.
- `CFeRowItem::m_node` stays an int: `CFeTexDict::Alloc` takes its parent as one, so a pointer would only move the casts.
- `g_strikePipLayers` holds textures as int: a global, so `CStrikePip::Setup` casts.
- Raw offsets in worldmap, joingame, rankings, drivermenu, twoplayernames, onscreenkeyboard, rewardtext; `.bss` globals; classes named by address.

**Likely mistakes seen, not changed**
- gameoptions.cpp `SelectOnlineTrack` (0x9BF20) passes `BodyDisabled` to `SetItemEnabled(3, ..)`; the three Setup functions pass `!BodyDisabled`.
  Probably the original's slip.
- `FeFindRowSource` and `FeFindRowSprite` return the text of a value; their names say otherwise. `AddRow` / `ReplaceRow` take a row pointer as int.
- config/xcu/row_functions.csv still says SEaEntry; config/symbols.csv has no row for `InitYesNo` (0x8DC60).

**For the merge**
- port/frontend/pcsettings.cpp uses the merged struct and does not compile without its change, which is not committed: build/tp2_port.patch in this worktree.
- Not made: a port build and a full link. Small inline helpers of the menu screens went away with the merge, so the full link should be compared.

**Checks:** full `progress.py` 4254/4254 and 433/433, no ERROR line; `datacheck.py --report`: the 605 rows of frontend and profile are the same as before.
