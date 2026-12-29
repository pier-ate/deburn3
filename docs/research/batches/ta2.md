# ta2: second round of reviews, widgets, screens and front-end headers (round 6)

Area: `src/frontend/widgets`, `screens`, `render`, the `.cpp` files directly in `src/frontend`, the headers directly in
`include/frontend`. 62 files reviewed (evidence in `build/coord/reviews_ta2.json`), all that were on the list. First readers:
`fecommon.h`, `fetext.h`, `onscreenkeyboard.h`, `raceresults.h`, `savescreen.h`, `trackselector.h`, `newtarget.cpp`.

Comments only, but for two names, which `commentcheck.py` shows as code: the parameter `border` of `SetupMovieSpriteWithBorder`
(`fecommon.h`, was `scale`) and the local `parent` in `prompts.cpp` (was `texId`, `texDictId`). `progress.py --no-map` for
`prompts.cpp` and `satnav.cpp`: 4254 of 4254. No full link was run.

Of `screenmgr.h` about a dozen pages were compared with their `.cpp` files; the others were only read.

## Wrong claims corrected

- `postevent.cpp`: the player's row pulses twice, not once, before a series counts; `twoplayerwins.h` is not about a crash-breaker screen.
- `satnav.cpp`: three globals called blocks of the texture heap are a flag and two sprites; the badge of a list row is never seen
  (alpha 0); the list begins at x = 400, the location's box is 416 wide.
- `satnav.h`: eight descriptions, for example `UpdateBars` slides the rows in and fades nothing.
- `heading.cpp`: the title does not slide, a moving clip rectangle uncovers it.
- `fetextrecord.h`: `m_outlineColour` is the shadow's colour. `fefade.h`: what nine colours are for (`m_caption2` is red).
- `rewardtext.*`: `m_mode` is a `KIND_` of the movie page. `posteventpage.cpp`: `ready` means still counting.
- `onscreenkeyboard.cpp`: row and column, not type and index. `toursetup.h`: nothing to do with the World Tour.

## Wishes

| Now | Wish | Why |
|---|---|---|
| `CFeTextRecord::m_outlineColour` | `m_shadowColour` | see above |
| `CB3AwardTextComponent::Init` 0xB95B0 | `CB3BackgroundComponent::Init` | it is the background's (also sc2) |
| `DrawFeFlagBox`, `g_feFlagBoxTexture` | `DrawFeDirectionPad`, `g_feDpadTexture` | texture "dpad" |
| `CB3MessageBoxComponent::m_oldFlagBox` | `m_oldArrows` | the saved `PADARROW_` bits |
| `STourSetup` | `SPartySetup` | not the World Tour |
| `CB3TabbedDisplayComponent::SRow::bar` | `text` | holds a text |
| `Cursor..` helpers in `carstatbars.cpp` | `Bar..` | they draw the bars |
| `CPickSlot::spr0`, `spr1`, `spr2` | `panel`, `name`, `line` | as in `CPickCountSlot` |
| `PickE0740`, `PickE0250` (`satnav.cpp`) | `CallBuildEventSlots`, `CallUpdateEventSlots` | named by address |

## Possible mistakes of the original game (read in the code, none tried in the game)

| Address | What the code does | What a player sees | Sure |
|---|---|---|---|
| 0xE83C0 | `CentreItemY` moves a row's bar and texts, not its shadow | While two rows of the standings change places their shadows stay behind | code: yes |
| 0xD80E0 | A crash junction with a car to win counts also after gold; a race does not | The World Tour map would go on showing the car's sign there | only if such a junction exists; not checked |
| 0xC4AC0 | `CB3EventSummaryComponent::Show` keeps 10 characters for a target; "$1,000,000" needs 11 with the end | The end of the text overwritten by the next | only with a target of a million; not checked |
| 0xEC920 | `FeFitText` measures a name in the ordinary font, 0xEB5E0 draws it in the small one | Long names cut a little too early in the records | code: yes |
| 0xF0372 | `CB3VOptionsSelectComponent` reads in front of its list | Nothing known | code: yes |
| 0xC8F10, 0xC9460 | The heading's wide picture opens at x 0 and leaves from x 30 | Perhaps a jump when the main menu closes | no |
