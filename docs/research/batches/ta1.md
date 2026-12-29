# ta1: second round of reviews, online screens and menu flow (round 6)

Area: `src/frontend/online`, `include/frontend/online`, `src/frontend/flow`, `src/online`, `include/online`.
48 files reviewed (evidence in `build/coord/reviews_ta1.json`); 6 of them had no reader before: `flow/yesno.cpp`,
`online/gameoptions.cpp`, `online/lobbypage.cpp`, `boardinput.h`, `onlinetable.h` and `lobbyerrorbox.h`.
Only comments were changed; `commentcheck.py` has no row for a file of this area.

## Read but not recorded

| File | What it needs |
|---|---|
| `include/frontend/online/friendslist.h` | Read, but its claims were not compared: `friendslist.cpp` still waits for `CBuddyList`. Read the two together. |

## Wrong claims corrected

- `lobbyflow.h`: `request` is not always 0x55DF90; the lobby hands over its own `m_gameInfo`.
- `flow/lobbyroom.cpp`: named a function that does not exist as the twin of `OpenLobbyStatisticsResult`.
- `flow/saveprofile.cpp`: `FlowPickNext` is in `flow/autosave.cpp`, not `takedowns.cpp`.
- `flow/afterrace.cpp` 0x6A480: `m_sent` is for this console's racers only; for the others it is the slot's `resultShown`.
- `nameentry.cpp`: the arrows are dimmed, not highlighted, at the ends of the list.
- `online/signin.cpp`: 0xB44D0 prepares the lobby client, it does not connect it.
- `lobbypage.cpp`: comment with constant names that no longer exist; `VOICESTATE_` for `NETVOICE_` (also in `include/net/netmsg.h:43`, not my area).
- `boardinput.h`: its functions are in three files, not one.
- `screenclasses.h`: the names its `#define`s replace are in no header any more.

New facts, now in comments: `OpenRankQuery` always returns true, so the error message of the rankings is never seen; `g_signInTermsFlag`
has no effect; nothing sets `PHASE_LINK`; results 0x1C, 0x29 and 0x47 are given by no code.

## Wishes

| Now | Wish | Why |
|---|---|---|
| `FlowState170_LinkDown` (`flow/signin.cpp`) | remove | no caller; needs the full link |
| `#define SOnlineCell` .. (`screenclasses.h`) | remove, 12 lines | no effect |
| `BoardApply(bool flag)` (`boardinput.h`) | `fit` | the name in its body |
| `row * 5` in `gamebrowser.cpp` (425-865) | `COLS` | the number of columns has a name; needs `progress.py` |
| `Show(.., 2)` (`flow/rankings.cpp`) | `MSGBOX_OK` | code change, needs `progress.py` |
| prompt bits from 0x100000000 on | names in `widgetmgr.h` | bare numbers in `prompts.cpp`, `lobbypage.cpp`, `friendslist.cpp`; `afterrace.cpp` names one itself |

`include/frontend/frontendrequest.h:123` (not my area) says `m_canReplay` is for a crash event. It is also set for a crash party and
for two players (`raceresults.cpp`, `FillCrashPartyResults` and the function that ends near line 426).

## Possible mistakes of the original game

`original-bugs.md` has 0x9A3A0 / 0x9A8D0 with "not known" for what the player sees. From the code (sure of the code, not tried in the
game): the unwritten byte is always 0, "race", so a change from a race or a road rage to a crash mode keeps the number of the
chosen track as the number of the crash event. After choosing the fifth track the fifth unlocked event is selected instead of
"random". `SetupCrashOptions` does not limit the number, so with fewer unlocked events than that the row reads an entry behind the list.
