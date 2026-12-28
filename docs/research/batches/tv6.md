# tv6: are the names true? frontend/widgets, render, online; src/online

**How far.** Read whole, every claim against its readers and writers: recordlist, satnav, postevent, crashtally, crashtallysprites,
textsprites, boxsprite and their headers. Of the other files only what is new since 1e592264c was read, all of it for sense, and
part of it checked against the code: gamebrowser, joingame, lobbypage, playerlist, lobbyroom, friendslist, terms, messagereply,
submitranking, uploadresults, globe, heading, credits, carousel, carstats (camera), connectionanimation, loadingstrip, messagebox,
rewardtext. **Not checked** beyond that reading: rankings, rankingchoice, signin, playerstats, newsandterms, reportplayer, gameoptions,
table, vselect, voptionsselect, onscreenkeyboard, eventsummary, profilemessagebox, and the old names and comments of all of these.

**Counts** (rounded; checked against the code, about 850 claims, some 400 of them new since 1e592264c):

| | comment | local, parameter | enum constant | member | function | `kr` constant, table |
|---|---|---|---|---|---|---|
| false | 41 | 20, and 3 macros | 2 | 7 | 8 | 47 |
| of these new | 11 | 0 | 2 | 0 | 0 | 0 |

Corrected in place: comments, locals, macros. The rest is in `build/names2/tv6.csv` (59 rows, all "sure").
**The worst**
- `TEXT_LETTERS_PASSWORD` is the set of letters for *names* and `TEXT_LETTERS_MAIL` the one for *passwords* (all ten uses).
- The satnav's and post-event page's `kr` constants: a `Time` that is a count, a `RowY` that is a distance, `krIntroStepA..L`.
- `CFeTallyObj::FreeAll` frees only the icons; a local `breakerFlag` was the stolen score, not the crashbreaker.
- post-event page: the summary's value was said to be uncovered; a copy of it grows out of it and fades.
- lobbypage.h: "a prompt waits for its answer" is the kind of the message box (`MSGBOX_OK`).
- crashboard: `g_boardCaption..` was the cell with the total of both players (now `g_boardTotal..`).
- textsprites: the third pass of the title takes light away; the comment said that it adds.

**For the matching notes.** In textsprites.cpp the locals `c0` and `c1` cannot be renamed: with longer names 0xF6DC0, 0xF7C20 and 0xF8B90
no longer match. The locals beside them can. A comment there says so.

**Unclear.** What the kinds 1 to 7 of a credits line stand for; the game flags 1 and 4; what `m_flag` of terms.h is for. Derived `kr`
constants with false names (heading `krArrow..`, postevent) got comments only, because their names decide their order.
Outside my folders: `g_goalCarTable` (goalslot.cpp, 0x39FB00) holds the trophy (0 to 3) of each of the 20 targets, no car.

Checks: `progress.py --no-map` over the whole tree: 4254 of 4254, EA 433 of 433, no ERROR or DRIFT. No full link.
