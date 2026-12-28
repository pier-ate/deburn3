# dr3: the menus, online screens, HUD, audio and network as a newcomer reads them

Comments only, continuing dr1. `commentcheck.py`: 0 files with other code, no address gone. `progress.py` on 10 of the touched files: all 106 functions match.

## Read and fixed

- **Online screens** (src/frontend/online, their headers): what each screen shows, its states and steps, what its results mean.
- **menuflow.h**: a table "menu state -> file" at the top; wrong class remarks corrected. **flow/**: the files that call films "notice", "message", "hint" or "legal" now say so.
- **World Tour map** (widgets/satnav.cpp): spoke of a "picker" of "vehicles"; now the map, its locations, race events and crash junctions.
- **Screens by what they show**: settings, gameplay settings, extras (the films), progress, records, trophies, replay, pause menu (rows and prompts).
- Widgets' roles, the front end's update, the end of a race, online error codes, some class lines in audio and cg1. A few heads were simply wrong (spherequery.cpp "2D library", filmmenu.cpp "car classes").

## Left

- Not read line by line: many of the functions over 120 lines outside the online screens. Their head comments were read and mostly suffice; only the ones that contradicted the code were changed.
- profile, core, input and app: only the file heads were read, no change needed. `CVec2f`, `CVec3f`, `CAudioGame1150/1A90`, `CVoiceList`, `CTrafficAudioCar`, `CFeStreamVoice` have no line of their own on their role.
- `.cpp` heads of nine online screens and three flow files still name the `...PageStorage` twin.

## Hindering, not in dr1

1. `g_hudShowIcon` is the setting "Crash mode impact time: automatic"; screens/displayoptions.cpp is the GAMEPLAY settings screen.
2. Films under other names: flow/legal, titlemessage, message, noticechoice, eventhint, screens/notice, `CFlowMessage`, `NoticeStyle`. flow/modetext.cpp is the replay state; screens/filmmenu's `SClassMenu` is CB3MyBurnoutExtrasPage.
3. `ShowLoadFailedPrompt` (online/terms.cpp) asks "Contact me about EA products"; `LobbyFlowStartGame` goes back to the online lobby; password.cpp / `PASSWORD_STATE_*` create a game.
4. `enabled` in nameentry's SItem and friendslist's SEntry means disabled.
5. widgets/promptbox.cpp and messagebox.cpp each hold the class the other is named after; CB3PromptBarComponent is not the prompt bar (that is CB3PromptsComponent); felobby.h is the carousel.
6. eatos.cpp: `m_phase` is the row, `s_dayIds` are the genders; the account forms' "count" and "columns" are the row and the number of rows. `g_onlineRowTexts2` are car classes.
7. `PollMarkPrompt` / `PollUninvitePrompt` block and unblock mail; `PollInvitePrompt0-2` answer a friend request; the numbers in `PollDialog4/8/10/14` mix hex and decimal.
8. gamebrowser.cpp: the parameters `value`, `level`, `kind`, `cls` of OnlineAddGame and its local `distance` don't say what they hold.
9. Three private views of each account screen; `CheckSize_COnlineScreen...` typedefs keep old names; CB3CrashNavPage has two.
10. Wrong place: net/fesprites.h (menu sprites), net/acosdeg.cpp and normalisefast.cpp (maths), cg1/render2d/movieplayer.cpp (a camera), cg1/online/pool.cpp and packedtable.cpp.
11. Never reached: terms.cpp state 13, the NFSConfirm state, eventsetup mode 3, the parent's e-mail step. `IsReliableMsgType` is called but its answer is not used.
12. Probably a mistake of the original: lobbypage.cpp mixes up the sizes of `m_noCarBuffer` and `m_optionsText`.
13. No tool prints a game text by its number, and CONTRIBUTING doesn't say how to look one up. That is the quickest way to learn what a screen is; `strings[0x25F4 / 4]` is text 0x97D, "GAMEPLAY".
