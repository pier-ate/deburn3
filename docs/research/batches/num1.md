# num1: names for numbers and locals in the menu flow and the online screens

**Files:** all of `src/frontend/flow`, `src/frontend/online`, `src/online` and their headers. `qualitymap.py --show` finds 51 bare
numbers in them, 1,063 before; short names 1, 6 before. Headings, prompts and results of screens are named too, and the parameters of
callbacks. Long functions have a comment above each step; I did not count these functions, nor those with new locals.

**New shared lists** (added only): `frontend/fefade.h` `RESULT_`, `gamemodes/savestate.h` `ESaveEvent`, `app/feloader.h` `EFeMovie`,
`frontend/flow.h` `ELanguage`, `cg1/lobbyclient.h` `LOBBYGAME_SYSFLAG_STARTED` and `LOGINNEEDS_`, `onlinefe.h` `FRIENDANSWER_`,
`core/textids.h` `TEXT_FEEDBACK_`; each online screen has its states, rows and actions in its class.

**Stays a number, because nothing proves the name:**
- the save system's events 0x32, 0x37, 0x39, 0x3A and states 3, 4, 5, 7; link errors 3 to 6; connect 0x1C, 0x29;
- `finishReason`, stage kind 6 of a series, case 4 of postevent, languages 4 to 6 in formattext (its header clashes);
- prompt bits from bit 32 on, pad entries 21 and 22 in friendslist, panel styles, record sizes in submitranking;
- `m_0B`, `m_28`, `m_68`, `m_940`, `m_968`, and raw offsets in worldmap, joingame, rankings.

**What I would do, but not in this round:**
- rename `FlowState170_ModeN`, `FlowState17C_`, `FlowState130_`, `FlowStepA-D`, `kSeq4xx`; `BUDDYSTATE_6` (the player appears offline);
  `settingsScreen` in online/rankings and the "option" names in playerstats, which mislead;
- use `LOGINNEEDS_` and `LOBBYGAME_SYSFLAG_STARTED` in `src/cg1/online/lobbyclient.cpp`;
- `ONLINEERROR_NO_SLOTS` also means "mailbox full"; `m_1934` and `m_1938` are written but never read.

**Odd in the original:** the two result texts in `SendEnteredText` are the wrong way round. `SubmitRanking` files a team crush under the
single player's crash record (`CD`) and a party crash under the team's (`DCD`).

**Checks:** `progress.py --no-map` on the three folders and seven users outside them (saveflow, moviescreen, mainmenu, feloadtask,
voicepeers, lobbyclient, screenmgr): every function matches. `datacheck.py --report`: the same rows for these folders as in the main
checkout's report. No full link; the renamed locals and parameters still need one.
