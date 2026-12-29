# ty2: casts to a second view in the game object, the profile folder and the menu widgets (2026-12-29)

**Views gone.** `RaceField` and all `p + 0x..` for the parts of the game object (gameobj.cpp; now members of b3game.h, the clock at
0x7040 is `clock`); the private text bank file (languageselect.cpp); the `SSaveBlock` casts in OnMessage (profiles.cpp);
`SPeerMsgWords` and the `int[]` row with its ROW_ words (afterrace.cpp, now an `SOnlineBoardRow`); `SFeKeyBox`, `SFeTextStyle`
(onscreenkeyboard.cpp); `CRowQueue` and `Q/Kind/Arg/Value/Columns(this)` (resulttally.cpp, now members of
`CB3CrashAftermathPage`, 0x17C bytes checked); `CCarouselView/Row/Entry/Picture` (carousel.cpp and five users, now
`CB3CarouselComponent`).

**Views that stay, and why.**
- gameobj.cpp `BY_ADDRESS` (0x15A60, 0x15F10, 0x165F0): a store through an address made from `char *` is scheduled differently from
  a member's. `CPlayerFlowStorage::Construct`: no typed class for its parts yet.
- profiles.cpp `g_slotData` is `char *`: its mangled name decides the order of the data.
- afterrace.cpp `(SResultMsg *)&row`, `(const SResultRec *)`: private records of networkplayer.cpp.
- onscreenkeyboard.cpp `(CFeStyledCell *)`: same layout as `CFeTextRecord`; one of the two should go, but many files use both.
- table.cpp: `grid` stays `const void *`. `CFeGrid` (fegrid.h) and `STable` (onlinetable.h) are one record declared twice with other
  member names; merging them touches some 15 files (next job).
- `(CFeSpriteDef **)g_feBoardBars` in the result boards: the array's type `char[16]` is part of its link name; it really holds up to
  ten sprites.
- records.cpp ResetEventRecords (addresses worked out as integers), carousel.cpp `lock[-4]`: only these forms match, says the source.

**Parameter types corrected.** AddRow / ReplaceRow / StoreRow `(const SOnlineBoardRow *)`; `CB3HUDPrimaryMessage::Init(.., CB3HUDScore *)`;
`PrepareCrashAftermathPage(CB3CrashAftermathPage *)`; `FeDrawKeyBox`, `FeKeyCellMeasure`, `FeKeyCellDraw`; CB3TableComponent's
PrepareSplitBackground and PrepareRowBackgrounds (places `const CVec2 *`, bars `CFeSpriteDef **`); `CSaveJob::m_block`, `m_blocksEnd`.
Undefined declarations removed: `ApplyIncrease`, `HighlightKey(bool, int, int)`.

**Forms that failed.** `Entry *e = &m_entriesA[i]` in the carousel's SetColour and SlotColour (the offset goes into the address);
`m_entriesA[i].colour` written out matches. Members in place of `BY_ADDRESS` at the places above.

**To watch in the full link.**
- New mangled names: all of the functions above and the carousel's SlotColour, SlotCar, NextColour, SetColour. Four strings in
  config/finallink_steers.json and two `/alternatename` in screenmgr.cpp follow the new ReplaceRow / AddRow names.
- The local copies `rows = Q(this)` of resulttally.cpp are gone (the harness does not show such a loss, "i56").
- b3game.h: only members with names in place of padding; the offsets are checked in the header.
