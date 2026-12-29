# xb1: the widgets' common opening, `CFeWidget::Prepare` and `CB3BackgroundComponent::BeginOpen`

The lead of xa1 (`m_0B` and `m_68` are only cleared) was right: the stores are two inline functions which the compiler expanded.
Checks: 4254 of 4254 and EA 433 of 433, 665 WRONG and 6 ORDER as before, 802 of 802 files compile for the PC. No full link was run.

## What stood there

| Places | Form | Now |
|---|---|---|
| 92 | `m_active = true; m_0B = false;` side by side: 68 alone at the start of a widget's own method (or of a copy of one in a screen), 24 inside the background's start | `CFeWidget::Prepare()` |
| 5 | the same two stores with something between (a float constant: `friendslist`, `nameentry`, `crashselect`) or under two names (`lobbypage`, twice) | `CFeWidget::Prepare()`; the order had only been a way to write the scheduler's result |
| 2 | background starts with the stores in another order (`cheatmenu`, `posteventpage`) | `BeginOpen` |
| 5 | `m_active = false; m_0B = false;` and the layers: `Register` itself, three `Init` and a copy in `raceresults.cpp` | `Register(n)`; the copy `FeRegisterWidget` (31 calls) is gone |
| 1 | read: `satnav.cpp`, `m_showCount = m_0B`, a zero for the bytes | unchanged |

On closing only `m_active = false` is stored, never `m_0B`.

The background: 26 places cleared `m_68`, all of them the start of `Open` (0xB9620). 24 now call `BeginOpen(style)`: 23 in the screens
and flow states, and `OpenBackground` (`backgroundopen.h`). Statement order in it is `Open`'s own; one form serves all, where the written-out copies
had five orders. By-products: `CB3LoadingScreenPage::Activate` needs no `backdrop` argument (both arms store `g_frontEndShared.m_loading`, just
set to true in one of them), and `records.cpp` calls `SetCurrentScreen(this)` again, without the equal arms and the `BLOCK_BORDER`.

## Kept written out

- `CB3BackgroundComponent::Open` itself (0xB9620): it needs its layers read through `this`, `BeginOpen` needs them from `g_widgetMgr`.
- `pausemenu.cpp` `FeFaderBegin` (0x85F70): with the call 18 instead of 0 (one register, where the layer is loaded); 8 forms tried.
- `CONV_ALIGN16_OBJ()` stays at the call sites that had it.

`OpenBackground` with a constant style in place of the whole block (tried in `resulttitle.cpp`, 0x76110) loses the function's stack alignment, so the screens
call the common start only.

## Risk in the whole link

| Form | Risk |
|---|---|
| `CFeWidget::Prepare` (plain inline, two stores) | small: expanded at all its sites in the harness, the largest functions included. An out-of-line copy would be a new 9-byte function |
| `Register` (plain inline as before), now 31 times in `InitFrontEndWidgets` (0x60570) instead of a `__forceinline` copy | the one to look at first. If it stays a call there: `__forceinline` on `Register` |
| `BeginOpen` (`__forceinline`) | none for a copy; plain inline stayed a call in 0x787C0 and 0x76110 |
| two new inline methods in headers that many files include | registers can change in files that never call them. With `BeginOpen`'s body in `widgetmgr.h`, 0x5F4A0 (`game/eventrecords.cpp`) loaded two values in the other order; so the body has a header of its own, `include/frontend/backgroundstart.h`, for its 22 users, and only the declaration is in the class |

## The two flags

No proven name, so both stay numbers, now stored in three places each. The `-O0` map of the PS2 prototype has `CB3MenuComponentBase::Construct(int)`
(72 bytes), `Prepare()` (44), `Release()` (48) and `IsActive()` (28), and no other method that could read or set a second flag. `Prepare` has room for two stores.
For the background it has `Prepare(EB3BackgroundType)`, `PrepareBorders`, `PrepareGrid`, `PrepareFullScreenBorder`, `GetLoadingTipStringID` and `UpdateLoadingBar`:
the last two are not in the Xbox class, and `m_68` may be a leftover of them, but nothing shows it.

## For the rename at the end

| Old | New | Proof |
|---|---|---|
| `CFeWidget::Register` | `Construct` | PS2 `CB3MenuComponentBase::Construct(int)`: the one argument is the number of layers |
| `CB3BackgroundComponent::Open` | `Prepare` | PS2 `Prepare(EB3BackgroundType)`, the class's only method with the style |

## Wish

The same step for the table's selection bar: PS2 `CB3TableSelectComponent::Prepare(int, CGt2dObjectTable *, const CB3MenuComponentSelectionData *)`. Its body (`Prepare`,
`m_list`, `m_shown = -1`, `m_firstLine`, `m_table`) stands written out seven times: `gamebrowser`, `joingame`, `lobbypage` (2), `lobbyroom`, `playerlist`, `rankings`.

Mistakes of the original: none found.
