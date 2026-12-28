# num2: names for numbers and locals in the menu screens

**Files:** all of `src/frontend/screens`, `src/frontend/{loadscreen,carslots,fefade}.cpp` (60 files changed) and their headers.
`qualitymap.py --show` finds 77 bare numbers in them, 722 before. Arguments that it does not count (headings, prompts, results) are
named too. Short locals and parameters have names, and long functions (the opening and the input of most screens) a comment above each
step; I did not count these functions.

**New shared lists** (added only): `frontend/widgetmgr.h` `MSGBOX_`, `ANSWER_`, `HINT_`, `PADARROW_`, `HEADING_`, `PROFILEBOX_`,
`PROFILEANSWER_`; `frontend/screenmgr.h` the rows, entries, states and phases of the pages, in their classes;
`gamemodes/stagelogic.h` `RESULTSPAGE_`; `game/eventrequest.h` the steps of loading a car and its picture; also `feicons.h`,
`frontend/tip.h`, `frontend/medalprogress.h`, `frontendrequest.h`, `score/scorestate.h`, `fx/screenflash.h`, `core/textids.h`.

**Stays a number, because nothing proves the name:**
- the save system's events 0x32, 0x37, 0x39, 0x3A and its states 0x12 and 9 (newprofile, saveprofile, choicebox);
- `g_soundMgr.m_musicMode` 1 to 4, the background's style, `Notify(0x19)` in resulttally, `g_localFinishState` 3;
- prompt bits from 0x80000000 on (as an enumerator the first would be negative), and `~4ULL`, `~0x10ULL`: a signed enumerator under
  `~` gives another 64-bit mask. A comment beside the masks says what they are;
- places 1 to 3 and runs of texts counted from a first one; `m_0B`, `m_68`, `m_170`, `m_179`, `m_10`.

**What I would do, but not in this round:**
- delete the `#if 0` block in `worldmap.cpp` (an old wrong Update, 280 lines; 14 of the 77 numbers are in it);
- one helper for "make the screen current", "leave the screen" and "show the box with its two buttons", which most screens write out
  (needs the full link);
- `FindCarOfClass` / `g_carClass` in the car unlocks mean what a car is won with, not its class;
- `ELanguage` belongs in a more general header than `frontend/flow.h`;
- three files have a constant of their own named `krTableHeight`; `datacheck.py` mixes them up (its WRONG row for lapboard 0x89330).

**Checks:** `progress.py --no-map` on `frontend/`, `gamemodes/`, `score/`, `game/`, `world/` and `app/`: every function matches, 4254 of
4254 in the merged record. No full link; the renamed locals and parameters still need one.
