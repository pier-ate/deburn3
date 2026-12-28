# num3: names for numbers, locals and steps in the widgets and sprites of the front end

Folders: `src/frontend/widgets`, `src/frontend/render` and their headers. Every file changed matches in the harness (`progress.py
--no-map <file>`), and so do 22 users outside the folders (screens, online, HUD, events, profile, sfxplayer). No full link was run.

**Done.** All files of the two folders that `qualitymap.py --show` listed. What it still lists there: 51 numbers, 4 functions with
short names (reasons below).
- New lists: `FEICON_`, `FEICONKIND_`, `FEBOX_` (feicons.h), `FEPANEL_`, `FELISTBAR_` (barsprites.h), `FETEXT_` (fespritecore.h),
  `CB3BackgroundComponent::STYLE_`, `MSGBOX_ ANSWER_ HINT_ PADARROW_ HEADING_ PROFILEBOX_ PROFILEANSWER_` and the steps of the
  credits, loading strip, tables and connection picture (widgetmgr.h), `LOAD_ NOISE_ SHOT_` (carview.h), `STYLE_` (chatdisplay.h),
  `CREDIT_` (credits.cpp); entries added to `TEXT_`, `SOUND_` and `CB3MoviePage::KIND_`.
- New locals: carstats, rewardimage, credits, medalprogress, connectionanimation, voptionsselect, scrollvselect, vselect, helpbar,
  loadingstrip, table, onscreenkeyboard; in render textsprites, textwidth, listbar, menutext, boxsprite, panelsprite, metersprite.
- Steps in the long functions of the same files, and in satnav, postevent, carousel, tip and buddydisplay.

**Stays, and why**
- Meaning not proven: credits line kinds 2, 3, 5, 7, 8, 9; background style 6, message box mode 1, chat style 0 and prompt type 0/1
  (no caller found); `OnMessage(5, ..)`; `m_0B`; satnav `m_6fc m_718 m_260 m_714`, view state 4; globe `busy = 2`.
- Places, not states: rows and keys of the keyboard, rows in profilemessagebox, scrollvselect, rewardtext and recordlist.
- postevent: `.. + 5` as an enum changed the code (DRIFT in PrepareSummary), taken back.
- Short names: `LookBasis`, `DrawTallySprite`, `FeInlinePromptText`, `DrawTextSpriteCb` (its a, b, k, d are plain vector sums).

**Same numbers in other folders** (the names exist now)
- `m_background.Open(0/1)` → `STYLE_`; `m_prompts.Prepare(0x101, 3)` → `HINT_`, `PADARROW_`; `SetupPanelEx(.., 0x1b, ..)` →
  `FEPANEL_BOX`; `m_chatDisplay.Prepare(1/2/3)` → `STYLE_`; `m_carView.m_shot = 0` → `SHOT_WAIT`.
- `SetText(.., 0x21, ..)` → `FETEXT_`; `SetupText(.., 5, ..)` → `FEBOX_` (screens, online, HUD).
- `CFeSpriteDef::SetupText` and `DrawFeTextSprite` draw a box, not a text: a better name would be `SetupBox` / `DrawFeBox`.
