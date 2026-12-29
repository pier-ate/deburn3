# rv3: readability reviews of ai, camera, hud, track

27 of 120 files reviewed (`build/coord/reviews_rv3.json`): 15 hud, 4 track, 4 camera, 4 ai. The rest of the area is unread, except for the following.

## Read but not recorded

| File | What it needs |
|---|---|
| hud/hudwidget.h, hudsigns.cpp, hudmanager.cpp, timewidget.cpp (second half) | renames: `layer`, the widget globals |
| hud/pos.cpp, letterbox.cpp, messagewidget.cpp/.h, crashcombo.cpp/.h, buttonprompt.cpp + buttonwidget.h | renames below; comments are done |
| hud/strikeout.cpp/.h, primarymessage.cpp | names for `pad03C`, `layerA/B`, `m_2c`, `m_30`; CStrikeSprite / CStrikeText are partial copies of the sprite |
| hud/hudscore.cpp, barwidget.h | names for `m_c0`, `m_138` ..; `m_padE8` = the score's digits |
| hud/awards.cpp, awardswidget.h, crashtimer.cpp, countdownwidget.h | CAwardProgress, CCountdownCar, CRacerTimer to be replaced by CRaceProgress / CRacer |
| hud/aftertouchicon.cpp, blankwidget.cpp, stylisedtext2d.cpp | constants named after the boost; purpose unknown; read in part only |
| track/gamedata.cpp, series.h | type of `m_event` |
| track/lastturn.cpp, crashtournament.h, texdict.h, roaddebug.cpp | second descriptions of CB3TurnBasedCrashChallenge and CPackedTexture; doubled code |
| camera/mountcamera, orbitcamera, pathcamera (.cpp/.h) | "mount" misleads; CChaseState is a second CB3BehaviourRotate; floats hidden in `m_pad3C` / `m_pad0C` |

## Wishes for renames

| Where | Old | New, and why |
|---|---|---|
| CHudPoolRec +0x0C; CHudView | `layer` | `clipNode`; the root node: neither is a layer |
| CB3HUDManager | `colourHi` / `Mid` / `Lo`, `barColour` | orange, red, yellow, white: what they are |
| 0x3FE268, 0x3FEFE8 | `g_strikeWidget0/1` | `g_primaryMessage0/1`, like the class |
| 0x3FDE70, 0x3FEEE8 | `g_awardsWidget0/1` | `g_takedownsWidget0/1` |
| 0x3FDC00, 0x3FED50 | `g_barWidget0/1`; `g_popupBarWidget` | `g_scoreWidget0/1`; `g_crashComboWidget` |
| 0x3AB35C | `CB3HUDLap` | impact time prompt: has nothing to do with laps (if the name is ours) |
| CMessageWidget +0x134 | `m_flag` | `m_sizeIndex` |
| pos.cpp; 0x54F7A0 | `LeadFlashTick`; `kTextLeftEdge` | `LastPlaceTick`; it is the lower right corner (a constant's name decides the data order) |
| CB3HUDCrashCombo; CB3HUDTakedowns +0x94 | `m_spriteA/B`; `m_icons` | `m_line` / `m_panel`; `m_showNext` |
| CB3ChampionshipChallenge +0x0C | `int m_event` | `CSeriesStage *m_firstStage` |
| CB3BehaviourRaceCarFollow | `m_mount`, `g_camMount*`, file mountcamera | `m_tuning`, `g_camFollow*`, followcamera |

## False claims corrected
- scorelist: lists the blue team's cars, not every unfinished racer. mountcamera: only the view behind the car, no bumper view.
- tournament, racetasks.h: turns of Crash Party, not races. series.h: every World Tour event, not only a Grand Prix.
- timerwidget.h: a size code is a backslash and a digit. texdict.h: CTexture is not RwTexture. neartrafficdebug: its caller.
- hudwidget.h (pools, frames, split screen scaling), messagewidget.h (`m_flag`, `m_style`), primarymessage (second pool), strikeout.h (`m_timer`).

## Possible mistakes of the original game (from reading, not tried in the game)
- 0x59716: the ellipsis' width is not multiplied by the letter height; a shortened name can reach into the distance.
- 0x5A640: the timer takes its other pool flags from the view's first pool. 0x4F020: the label is placed before the icon beside it.
- 0x5A920: a code in the last two places puts the final 0 one behind the buffer. 0x2D6C0: two humans with equal points would be swapped for ever.
- 0x526C0: rectMin is set twice, rectMax never. 0x50F60: the bottom bar's position is set twice.
