# rf1: named members in the front-end widgets (2026-12-28)

`src/frontend/widgets/` and the headers in `include/frontend/` that declare its classes. No global was renamed, nothing was moved.

| | before | after |
|---|---|---|
| lines with a raw offset (`Raw<>`, `(char *)`, `IN_OBJECT`) in `widgets/*.cpp` | ~2139 | 214 |
| quality.tsv, whole tree: members / raw offsets | 4761 / 3310 | 4638 / 3150 |
| satnav.cpp, lines / raw offsets | 151 / 26 | 137 / 12 |
| postevent.cpp | 182 / 54 | 97 / 41 |
| carstats.cpp, carousel.cpp, crashtally.cpp, eventsummary.cpp: raw offsets | 29, 23, 20, 15 | 17, 1, 1, 3 |

About 30 file-local views replaced by members or shared structs: the on-screen keyboard's, heading's and tables' cells and grids, the help bar's and prompts' bars, the crash tally's sprites, the options menu's items, the car list's entries, satnav's two slide slots (now `CPickSlot`, `CPickCountSlot`). `CFeGrid` and `CFeTextBoxParams` have headers of their own. `CB3SatNavComponent`'s offset accessors are gone.

## Left, and why
- Fields of other classes: `CRacer` +0x16D0, +0x1754, +0x1970/+0x1980, +0x1984 (UTF-16 name); `g_raceState` +0x1198/+0x119C (medal tables), +0x19D0; `g_game` +0x2D09A, +0x2E0BA, +0x2E128, +0x2E148, +0x2E170, +0x2E178, +0x2E181/3; `SProfileRecord` +0x386 (event medals), +0x3CF (crash junctions), +0x447; `g_frontEnd` +0x232, +0x23C, +0x240 (`FeLoaderRaw`).
- heading.cpp: the `g_feScr_*` `IN_OBJECT` macros are places inside `g_screenMgr`; the screens' own classes must name them.
- `CFeWidget::Raw<>` stays: other folders use it.
- Second views needed for the bytes (ONLY-MATCHING): `CFeLobbyRow` (carstatbars), biased slot pointers in satnav (`CloseEventList`, `FadeOutSlots`, `FreeSlots`), `v = this` in tableselect and rewardtext.
- Second views not merged: `CFeLobbyEntry` / `CCarouselView` (= `CB3CarouselComponent`), `SBadgeView` in controllerremoved.h, `CPromptTextView` (four files), `SMenuBody` (= `COptionsItem`).
- Unknown: satnav `m_258`, `m_260`; functions `Func_C3E90`, `Func_CD7F0`, `Func_D4180`.

## Likely wrong names or types
- `CMenuItem::enabled` means greyed out; `highlight` is the "NEW" mark. Credits' `startInState3` sets `m_nextLine`.
- postevent: many `CFeSpriteDef *spr` parameters (`FeRowLabel`, `FeRowSetLabel`, `SetupValueRow`, `SetupFigureRow`, `FeFindRowSource`, `FeFindRowSprite`) are UTF-16 texts; `m_root` and `m_centre` are nodes.
- `CB3AwardTextComponent::Init` is the background's. `CB3AftermathComponent::GetCount` returns a texture, and so is `AddTallyRow`'s `count`. `CFeTallyObj::m_layerW` is the widget's `m_root`.
- `CFeLobbyEntry`: `player` is the car's texture, `count` the number of colours. `CFeSpriteDef::m_31` is the colour number of a vehicle icon. `SMenuHeader` is a `CFeListPos`.
- Pointers held in an `int`: `CFeRowItem::m_node`, `m_recordText`; a float held in one: `CB3TitleScreenComponent::m_openTime`. buddydisplay's `HeaderText` (+0xDA0) overlaps `m_nameA`.
- posteventpage.cpp reads `m_postEvent` +0x204 (= `m_finished`) and moviegains.cpp `m_awardText` +0x74 by offset.

## Behaviour of the game worth knowing
- satnav `OpenEventList` / `UpdateBars` loop to `m_count` over `m_entries[12]` with no check. `OpenEntryView`'s loop clears the pulse of `m_trackSprites[0]` each time, not `[i]`.
- vselect `Setup` frees a "NEW" label in layer + 2 but keeps the pointer. Globe `Prepare` counts `m_finished` / `m_total` anew for each region.
- satnav `CEventText::pad` was no padding: it is the event's text in the map's list, now `listText`.
