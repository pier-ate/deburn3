# sa2: second reading of hud and score (round 4)

**Recorded: 21 files** (`build/coord/reviews_sa2.json`): 9 in src/hud and src/score (`hudmanager.cpp` and `score.cpp` only for what changed), 10 in include/hud and include/score (`crashbreakerwidget.h` only for what changed), and
render/`hudboostbar.cpp` and `boostwidget.h`, rvt's first readings (not changed). `hudcomponent.cpp` and `buttonwidget.h` were not in ready.py's list, but their renames are made. In rvu.md part 2 only hudscore is in my area.

## Read, not recorded

| File | Needs |
|---|---|
| include/hud/`racestate.h` | its file name: it holds the players' cars, not the race state (rv10 asked, rn3 did not do it); its CCarMgr is a second view of CEntityTable |
| src/hud/`hudscore.cpp` | still waits: `krRank*` is the counter, `krGauge*` and `krSlot*` the message line and the counter's fade; the names decide the order in memory. No false comment found |

`stats` in my task is frontend/screens/stats.cpp, outside my area: not read.

## Code changed

Only the harness has checked these (25 files with "hud" in the path: all match); the full link has not.
- `stylisedtext2d.cpp`, CEventRequest::Reset 0x5E6C0: members in place of `w[..]`, two unused locals out. **Look here first if the link differs.**
- `hudcomponent.cpp`: an empty `#ifdef B3_MVP` out. `hudscore.h`: one declaration written as two.

## False claims corrected

- `awardmessage.cpp`: the icon's time is a share of 1.5 s, not seconds: a pip needs 0.375 s, not 0.25. The title shakes about its place for 0.7 s, it does not spiral in. The slide-in is for bad news and crashes; its title comes letter by letter.
- `awardmessage.h`: no "timed texture holder"; Near and Far mean a row of icons and one with a trail.
- `stylisedtext2d.cpp`, `prompttext.h`: a text that is too wide gets narrower letters, not smaller ones; sizeIndex is their width; a quad of the gradient is cut into three parts, not four.
- `buttonprompt.cpp`: the 0.9 s after an explosion counts in crash mode only; the button's picture is 31 texels wide from (1,1), so it ends at 32, not 31.
- `hudwidget.h`: `u` and `v` are the shares of a bar's ends (rvt); state after ResetView. `aftertouchicon.cpp`: only the lit arrows get a glow.

## Wishes for renames

| Where | Old | New, and why |
|---|---|---|
| include/hud/racestate.h | file name | `playercars.h` |
| 0x55150, 0x54D90 | StrikePipDrawNear, StrikePipDrawFar | DrawAwardIconRow, DrawAwardIconTrail: nothing is near or far |
| 0x5C380; CStrikeSprite, CStrikeText, CStrikePip | StrikeSpriteDraw; Strike.. | PromptDrawDissolving; Award..: nothing is struck out |
| 0x5AC20, 0x5B670 | PromptDrawA, PromptDrawB | PromptDrawPlain, PromptDrawArriving |
| CStrikeText +0x2C; CPromptTextView +0x14 | timer; tableValue | flash; letterWidth |
| 0x54F680 | kBoostUV | kAftertouchUV (order of constants: full link) |

## Possible mistakes of the original, not in the list yet

- **0x5665F** (AwardMessageSquashOut): the title's height is worked out from the end of the stage (0.75 s), not of its own 0.2 s, so it is 1.225 and not 1 at the start, and falls from 0.325 to 0.1 in one step. Seen as a small jump
  when an award goes. Read in the source and the disassembly; not looked at in the game. Rather sure: with 0.7 s the two ends fit exactly.
- **0x4D310** (MessagesUpdate): a boost message whose time is up is taken out of the list and its `next` cleared before the loop goes on with it, so the messages behind it are not updated in that frame. One frame, hardly visible.
  Read in the source only; sure of the code.
