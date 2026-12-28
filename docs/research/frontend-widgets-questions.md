# Front-end widget classes: questions for the user

The front end has 45 widget classes, each with a single instance in `g_widgetMgr` (0x54FF30). Most
of them are still named after their vtable (`C_vt_003ABxxx`), and many of their fields exist only as
offsets (`m_5c`, `Raw<int>(0x240)`, `m_data[...]`). The game is linked with LTCG, so a correct type
or layout in a shared header moves every function that uses it, including the screens that inline
widget code. This sheet asks the questions that only someone who knows the game well can answer.

**How to answer.** Write your answer after `A:` under each question, in one line. Use `?` for
"don't know" and `skip` for "not worth it". A short "yes" is enough when the guess is right. Some
questions are marked *xemu*. Each of those gives a memory address (instance + offset; the widget
instances never move), the width of the value and an in-game action. Watching that address in xemu
settles the question even if you don't remember the answer.

**Evidence used** (all reproducible, scratch scripts in `build/fewq/`):
- **The English text bank.** `Data/Globalus.bin` on the disc is the language file. Its layout is
  `u32 hash, u32 hash, u32 count (3985), u32 16`, then `count` u32 offsets, then UTF-16 strings,
  and string `id` is `g_textBank->strings[id]`. `build/fewq/textbank.py` decodes it to
  `build/fewq/textbank.tsv`. Every text id quoted below (`241 "NEW RACE EVENT"`) comes from it. This
  is new: no earlier doc decoded it.
- **Callers and screen uses.** For each widget instance, every TU that pokes its fields directly is
  listed in `build/fewq/facts/_instances.txt`, from `build/fewq/facts.py`.
- **The PS2 prototype link map** (`docs/research/ps2-map.md`). Its front end is built from
  `CB3*Component` classes with two virtuals, the same shape as our I11 widgets, so each section
  proposes a PS2 analogue with a confidence. These are evidence for a name, not proof.
- Unmatched bytes are from `build/reports/blockscan.tsv` and `build/progress.json` (2026-10-17):
  the size of every function in the class that is NONMATCHING or not decompiled.

## Summary

Sorted by unmatched bytes. "Qs" is the number of questions in the section.

| # | Class | Guess | Unmatched bytes | Qs |
|---|---|---|---|---|
| 1 | C_vt_003AB4D0 | World Tour region map: location pins, crash junctions, event list panel (PS2 CB3SatNavComponent) | 39,453 | 15 |
| 2 | C_vt_003AB500 | Post-event results/stats table (PS2 CB3PostEventComponent) | 19,041 | 12 |
| 3 | C_vt_003AB520 | Records / trophy-goal list (category list + table) | 10,954 | 10 |
| 4 | CFeTallyObj | Crash-mode end-of-run bonus tally (inside C_vt_003AB488) | 8,245 | 9 |
| 5 | C_vt_003AB530 | World Tour globe + progress strip (PS2 CB3GlobeComponent) | 7,932 | 8 |
| 6 | C_vt_003AB538 | Message/choice box + save-slot statistics box (PS2 CB3MessageBoxComponent) | 7,688 | 8 |
| 7 | C_vt_003AB5A8 | On-screen keyboard (PS2 CB3OnScreenKeyboardComponent) | 7,053 | 8 |
| 8 | C_vt_003AB4C8 | Vertical options/settings menu with value column (PS2 CB3VOptionsSelectComponent) | 6,282 | 8 |
| 9 | C_vt_003AB5D0 | Bottom button-prompt bar, 64-bit prompt mask (PS2 CB3PromptsComponent) | 6,174 | 8 |
| 10 | C_vt_003AB560 | Online friends list (PS2 CB3BuddyDisplayComponent) | 5,955 | 8 |
| 11 | C_vt_003AB4E8 | 3D car viewer / showroom turntable (PS2 CB3CarViewComponent) | 5,728 | 8 |
| 12 | C_vt_003AB490 | Screen title / heading banner (PS2 CB3HeadingComponent) | 5,059 | 7 |
| 13 | C_vt_003AB4F0 | Front-end background: menu video, fade, borders (PS2 CB3BackgroundComponent) | 4,963 | 8 |
| 14 | C_vt_003AB480 | Pre-race event briefing panel (PS2 CB3EventSummaryComponent) | 4,900 | 6 |
| 15 | C_vt_003AB4C0 | Bottom help bar: help text, prompts, cash ticker (PS2 CB3HelpBarComponent) | 4,300 | 7 |
| 16 | C_vt_003AB4E0 | Car-select list with class pages and colours (PS2 CB3CarouselComponent) | 4,238 | 9 |
| 17 | C_vt_003AB5A0 | Modal message box with 0-2 buttons + language chooser | 4,222 | 7 |
| 18 | C_vt_003AB558 | Standard vertical text menu (PS2 CB3VSelectComponent) | 3,843 | 7 |
| 19 | C_vt_003AB4A8 | Framed results/list table (PS2 CB3TableComponent) | 3,402 | 8 |
| 20 | C_vt_003AB588 | Scrolling list picker, cursor fixed mid-list (PS2 CB3ScrollVSelectComponent) | 3,377 | 6 |
| 21 | C_vt_003AB578 | TOP SPEED / WEIGHT stat bars on SELECT CAR | 3,240 | 6 |
| 22 | C_vt_003AB518 | End-credits crawl | 3,023 | 6 |
| 23 | C_vt_003AB478 | Reward caption over the reward movies (PS2 CB3RewardImageComponent?) | 2,826 | 5 |
| 24 | C_vt_003AB5C8 | "MEDALS AWARDED" panel of the PROGRESS screen | 2,787 | 6 |
| 25 | C_vt_003AB540 | Online lobby chat log (PS2 CB3ChatDisplayComponent) | 2,586 | 7 |
| 26 | C_vt_003AB5B8 | "Connecting" animation, possibly never shown (PS2 CB3ConnectionAnimationComponent) | 2,553 | 4 |
| - | Base / manager | CFeWidget, g_widgetMgr, the two small online helpers AB550 and AB590 | - | 5 |

Total: 26 classes plus the base section, 206 questions.

**One conflict to settle.** Two sections propose CB3MessageBoxComponent: C_vt_003AB538 (the
choice box with modes and save slots) and C_vt_003AB5A0 (the modal OK / CANCEL / YES / NO box).
Questions 6.1 and 17.1 are the identity questions. Answering both settles which is which.

**Found while writing this sheet** (code facts, no answer needed):
- `src/frontend/widgets/C_vt_003AB478.cpp`, `Func_B8BC0` reads `g_textBank->strings[0xAA6]` ("GET
  BRONZE IN RIVIERA BURNING LAP..."). The game at 0xB905A reads `[ecx+0x2C98]`, which is id 0xB26
  "UNLOCKED!". The function is NONMATCHING anyway. 0xB8DA0 (935 bytes, not decompiled) is its tail.
- CFeWidget slot 0 is `Update(float dt)`. `loadscreen.cpp` passes `*(int *)&dt` to it, so the `int`
  parameter is really a float.

## Base classes and the widget manager

- **CFeWidget** (`include/frontend/feheap.h`): vptr, `m_next` +0x04, `m_layer` +0x08 (short),
  `m_active` +0x0A, `m_0B` +0x0B. Slot 0 is Update(dt) and slot 1 is Release.
- **CWidgetMgr** (`include/frontend/widgetmgr.h`): 45 members from 0x54FF30. C_vt_003AB4F0 sits at
  +0, so the manager's address is also that widget's `this`.

**Questions**

1. **+0x0B `m_0B` (bool), every widget.** About 70 activation sites clear it together with
   `m_active = true`. No front-end code sets it to 1, and one widget copies it to its own +0x34.
   Candidates: (a) "closing / fading out", (b) "input locked", (c) a leftover from the PS2 base
   class. If you have time, watch byte 0x554943 (AB590's `m_0B`) while you open and leave an online
   list. Does it ever become 1? A:?
2. **C_vt_003AB550, the instance at 0x554960 (g_widgetMgr+0x4A30), size 0x40.** Twelve online
   screens drive it inline (70 `Raw` pokes): +0x30 is a text sprite (`SetupTextBox`) and +0x34 is
   a panel sprite behind it. Screens show text like 165 "RETRIEVING GAMERTAG…" and 18 "SIGNING IN
   TO XBOX LIVE…" in it. Is it the centred "please wait" status panel of the Xbox Live screens? A:?
3. **C_vt_003AB590, the instance at 0x554940 (g_widgetMgr+0x4A10), size 0x20.** Six online screens
   (lobby, rankings, friends) set it up inline. They set +0x0C to a list position, +0x10 to the
   AB4A8 table's text object and +0x14 to a sprite block, store -1 at +0x18 and 2 at +0x1C. The
   guess is the scroll bar next to an online list (PS2 CB3ScrollBarComponent). Do the online
   rankings and friends lists have a scroll bar or scroll arrows at their side? A:?
4. **AB590 +0x1C (int, set to 2) and +0x18 (int, set to -1).** Candidates: +0x1C = style or arrow
   count, +0x18 = last position drawn (-1 forces a redraw). Which? A:?
   *xemu*: watch dwords 0x554958 and 0x55495C while scrolling the ONLINE RANKINGS list.
5. **Widget naming scheme.** The PS2 prototype called these `CB3<Name>Component` (CB3HeadingComponent,
   CB3PromptsComponent, ...). Should we rename the Xbox classes the same way where a section's
   identity is confirmed (e.g. `C_vt_003AB490` to `CHeadingComponent`), or keep our `CFe*`
   style? A:yes

## 1. C_vt_003AB4D0: World Tour region map (location pins, crash junctions, event list panel)

- **Vtable** 0x3AB4D0 · **instance** g_widgetMgr+0x70 = 0x54FFA0, size 0x9F0 · **source**
  src/frontend/widgets/C_vt_003AB4D0.cpp (+ widgets_004..006) · **header** include/frontend/C_vt_003AB4D0.h
- **Unmatched** 39,453 bytes in 31 of 47 functions (29 NONMATCHING, 2 not decompiled: 0xDE9B0, 0xDF990; 16 MATCH)
  · **PS2 analogue** CB3SatNavComponent (medium-high; see the mapping table below)
- **Guess**: the **World Tour map**. After "SELECT REGION" the player sees one region's map: USA has 9
  pins, Europe 12, Far East 7. Each pin is a location (SILVER LAKE, WATERFRONT, ALPINE ...) with a
  "%1 EVENTS AVAILABLE" / "NEW RACE EVENT" caption, and some pins are **crash junctions**. Selecting a
  pin opens the event list for that location. (confidence: high)
- Our header calls the class "event / vehicle picker" and the flag at +0x8E6 `m_isVehicle`. The
  evidence says that is a mislabel: the "vehicle" rows are the **crash-junction pins**. Text 2850
  "NEW CRASH EVENT" is used for every non-event row, and the PS2 class has `IsCrashJunction()`, an
  8-byte getter of the same shape as this flag.

**Evidence**
- text ids (FUN_0DF990 at 0xDF990, not decompiled): 2472 "NEW SPECIAL EVENT", 241 "NEW RACE EVENT", 239 "NEW ELIMINATOR EVENT",
  2470 "NEW ROAD RAGE EVENT", 242 "NEW FACE OFF EVENT", 243 "NEW BURNING LAP EVENT", 240 "NEW GRAND PRIX EVENT",
  2850 "NEW CRASH EVENT", 280 "EVENT AVAILABLE", 238 "ALL EVENTS COMPLETE", 237 "%1 EVENTS AVAILABLE";
  Func_DF960 (0xDF960) picks these by GetEventType: 1 race, 2 grand prix, 6 eliminator, 7 road rage, 8 face off, 9 burning lap;
  244 "NEW" (0xDA0B0, a badge).
- Pin titles: the table g_pickTitleText (0x39F9B0, 28 rows = 9 + 12 + 7) holds text ids from 0x4EB:
  - USA: WATERFRONT, DOWNTOWN, SILVER LAKE, LAKESIDE GETAWAY, KINGS OF THE ROAD, MOUNTAIN PARKWAY;
  - Europe: WINTER CITY, ALPINE, FROZEN PEAK, ALPINE EXPRESSWAY, CONTINENTAL RUN;
  - Far East: RIVIERA, VINEYARD, COASTAL DREAM.
- Pin kinds: the table g_pickKindIdx (0x39F990) holds 0 or 2 per pin. Mode word 0x2F means "this pin
  lists career events"; any other value is a crash/vehicle pin (3 of 9, 4 of 12, 3 of 7).
- used by screens:
  - C_vt_003AC0D8 calls Func_D8530(0/1, region, b). Its header texts are 227 "SELECT REGION", 232
    "SELECT LOCATION", 234-236 "WELCOME TO THE USA/EUROPE/FAR EAST... PLEASE SELECT A LOCATION" and
    245 "SELECT EVENT". Page 0 is the region list at widget +0x5D60, page 1 the map, pages 2/4 the
    event list.
  - flow_004 (C_vt_003AC13C::OnMessage) reads +0x254 and +0x8E6.
  - audio_020 (the music player) reads CurrentTrack() 0xE2780 and +0x8E6 to pick the track bank.
- layout:
  - three regions. `Func_D80E0` keeps four counters per pin: events listed (+0x78C+slot*4, up to 12
    each), unlocked (+0x71C), won (+0x7FC) and with reward (+0x86C).
  - event rows per region are 6 / 8 / 4 (RegionCounts "full"), so the crash pins take the ids after
    them.
  - backdrop: a black rect, six tiles, two panel images, crosshair bars, a track outline (0x2D8 rows
    from GetTrackInfo), a list panel (SUiPanel::Init) and up/down arrows (+0x220/+0x224).

**PS2 CB3SatNavComponent mapping** (sizes in bytes; PS2 first)
| PS2 method (size) | our method (size) | confidence |
|---|---|---|
| GetCurrentTrackID (80) | CurrentTrack 0xE2780 (95) | high |
| IsCrashJunction (8) | `m_isVehicle` +0x8E6 flag (set from g_pickKindMode != 0x2F) | medium-high |
| MoveSelectorLeft/Right (376/400) | MovePrev 0xE1130 (191) / MoveNext 0xE11F0 (220), both call Rebuild | medium |
| PanelSelectPrev/Next (60) | PrevEntry 0xE21D0 (668) / NextEntry 0xE2480 (740) (seek to next unlocked entry) | low-medium |
| CalculateNumUnlockedEvents (360) | Func_D80E0 (775) / RefreshStatus 0xD8400 (201) | medium |
| Prepare(level, region, dir) (2388) + Construct (332) | Func_D8530 (4577, opens for page/region) + Init 0xD7F00 (466) | medium |
| ZoomIn/ZoomOut (216/188), Panel2In/Out (52/20) | state 5 / 6 of Func_E1F10 (slide in / out via Func_E12D0) | low-medium |
| UpdateTrackOutline (460) | Func_DAED0 (1435) / Func_DB4E0 (3815): GetTrackInfo into +0x2D8 | low-medium |
| PrepareTrackIcons/UpdateTrackIcons(Anim) (1724/364/664) | Func_DDCF0 (1314), Func_DAC70 (596 blink sprites) | low-medium |
| PreparePanel/UpdatePanel/ReleasePanel (1272/552/328) | Func_E1CA0 (622 list panel), Func_DA0B0 (2121) | low |
| Release (600) | Release 0xD9860 (2117) | medium |
| UpdateMap (1548), MenuPhaseUpdate (2772), Update (392) | Func_E1F10 (665, state switch) + Func_E0080/E0250 | low |

**Methods** (biggest unmatched first). The 16 that MATCH: FeSetPairAlpha, FeSlotSlideTo,
CFeFlashSprite Init/CopyFrom/SetPhase, Init, IndexOfId, FeBlend, PlaceBar, UpdateBars, E0440,
E09F0, E0E80, MovePrev/Next, E1AF0, PrevEntry/NextEntry/SelectedId/IsSelectedLocked.

| VA | name | size | status |
|---|---|---|---|
| 0xD8530 | Func_D8530 (open for region/page) | 4577 | NONMATCHING 1538 |
| 0xDB4E0 | Func_DB4E0 (detail/reveal state, 35 calls) | 3815 | NONMATCHING 1475 |
| 0xDC3E0 | Func_DC3E0 ("CarArrow" texture, arrows/entries) | 3693 | NONMATCHING 1457 |
| 0xD9860 | Release | 2117 | NONMATCHING 208 |
| 0xDA0B0 | Func_DA0B0 ("NEW" badge, list panel) | 2121 | NONMATCHING 936 |
| 0xDE220 | Func_DE220 | 1931 | NONMATCHING 1537 |
| 0xD77A0 | FeDrawFlash | 1630 | NONMATCHING 505 |
| 0xDF990 | FUN_0DF990 (NEW x EVENT captions) | 1739 | not decompiled |
| 0xDAED0 | Func_DAED0 | 1435 | NONMATCHING 568 |
| 0xD6D20 | Func_D6D20 | 2272 | NONMATCHING 1468 |
| 0xDDCF0 | Func_DDCF0 (five backdrop sprites) | 1314 | NONMATCHING 279 |
| 0xE12D0 | Func_E12D0 (in/out phase animation) | 2075 | NONMATCHING 887 |
| 0xDD250 | Rebuild (12 entries) | 985 | NONMATCHING 154 |
| 0xD6980 | FeSlotSlideFrom | 914 | NONMATCHING 264 |
| 0xDA910 | Func_DA910 | 827 | NONMATCHING 270 |
| 0xD80E0 | Func_D80E0 | 775 | NONMATCHING 497 |
| 0xE0740 | Func_E0740 | 677 | NONMATCHING 300 |
| 0xDF6E0 | Func_DF6E0 | 634 | NONMATCHING 121 |
| 0xE1F10 / E1CA0 / E0250 / E0080 / DAC70 / DD9C0 / DD850 / DF960 / E0CA0 / D9730 / D8400 / E2780 / D7E00 | smaller | 48-665 | NONMATCHING |
| 0xDE9B0 | FUN_0DE9B0 | 691 | not decompiled |

(Sizes are decimal. The per-function VA, size and score list is in
build/fewq/facts/widgets/C_vt_003AB4D0.txt.)

**Questions**  (answer after `A:`; `?` = unknown)

1. **[identity]** Is this the World Tour region map? That is the screen after "SELECT REGION", with
   the location pins (SILVER LAKE, WATERFRONT, ALPINE...), the "%1 EVENTS AVAILABLE" caption, and
   the event list that opens when a pin is selected. A:yes
2. **[+0x8E6 `m_isVehicle` (bool, 0x550886)]** Is a "vehicle" row really a **crash junction** pin,
   one of the pins that hold the crash events (PS2 `IsCrashJunction`)? If yes we rename it
   `m_isCrashJunction` and the g_vehicleIds list becomes the crash junctions. If not, what are those
   pins? A:
   *xemu*: watch byte 0x550886 while moving the cursor over the pins in USA; is it 1 only on the crash-junction pins?
3. **[pin counts]** The code gives region 0 (USA) 9 pins, Europe 12 and Far East 7. Of those, 6/8/4
   are "event" pins and 3/4/3 are crash junctions. Does the on-screen map show those counts? A:
4. **[+0x8E4 state byte, 0x550884]** Func_E1F10 switches on it:
   - 1: blend the corner to the layout point (0.4 s);
   - 2: browse the pins (blink/idle);
   - 3: detail/reveal for the selected pin;
   - 4: nothing;
   - 5: slide in;
   - 6: slide out.

   Which is which in game? The guess: 5 = zoom into the region, 6 = zoom back to the region list,
   2 = browse, 3 = event list shown. A:
   *xemu*: watch byte 0x550884 entering a region (SELECT REGION > USA), moving the cursor, pressing A, backing out.
5. **[+0x27C `m_pos`, 0x55021C, and +0x25C `m_index`, 0x5501FC]** Is m_pos the highlighted pin
   index (0..8 in USA)? And is m_sel (+0x250, word, 0x5501F0; the screen indexes m_entries[m_sel])
   the highlighted row of the event list inside a pin? A:
   *xemu*: watch dword 0x55021C while moving left/right on the map; word 0x5501F0 while moving in the event list.
6. **[+0x254 `m_region`, 0x5501F4]** Is it 0 = USA, 1 = Europe, 2 = Far East? The code's tables
   (6/8/4 events, 9/12/7 pins) and the screen strings 379-381 (USA/EUROPE/FAR EAST) say so. A:
7. **[per-pin counters +0x71C, +0x78C, +0x7FC, +0x86C (0x5506BC, 0x55072C, 0x55079C, 0x55080C; 4
   bytes per pin)]** Func_D80E0 fills four counters per pin: listed events (<=12), unlocked, "won"
   (+0x7FC) and "with reward" (+0x86C). Which of them do you see on screen? Is "%1 EVENTS AVAILABLE"
   unlocked minus won? And what is the +0x86C one: the gold medal or star icon, or the number shown
   next to the pin? A:
   *xemu*: open a pin where you have 2 unlocked and 1 won event, read the four dwords for that pin.
8. **[captions]** The two caption sprites (slots at +0x40 and +0x80, `FeSlotSlideTo/From`) slide in
   as you move between pins. The guess is that the first slot holds the pin name plus the "NEW RACE
   EVENT / %1 EVENTS AVAILABLE / ALL EVENTS COMPLETE" text, and the second the event kind or track
   picture. Which text sits where? (The assumption is name above, availability below.) A:
9. **[+0x8EC text pointer, +0x8E9 flag]** +0x8EC is set to one of the "NEW ... EVENT" strings,
   "%1 EVENTS AVAILABLE", "EVENT AVAILABLE" or "ALL EVENTS COMPLETE". With +0x8E9 = true, "%1 EVENTS
   AVAILABLE" is formatted into a buffer at +0x930. When a pin has several new kinds, which caption
   wins: the first match in list order, or a kind priority? A:
10. **[+0x704 timer (float)]** It is used 40 times as the sliding/reveal time, running from 0 to
    g_fe571668 in states 5 and 6. +0x708 and +0x9B0 are also float timers, and +0x710 is the 0.4 s
    blend. Is +0x704 the zoom-in/out time, and does it reach about 0.5 s? A:
    *xemu*: watch float 0x5506A4 while entering/leaving the region map (it should ramp 0 .. N then reset).
11. **[+0x290 (byte, 0x550230)]** It is set to true at the end of every update state and to false at
    open. Is it a "map is ready" flag, or the flag that lets the cursor move? A:
12. **[+0x2A4 status[i] (int per pin, 0x550244)]** Value 4 selects text 238 "ALL EVENTS COMPLETE"
    (offset 0x3B8 / 4). What are the other values 0..3? The guess: 0 locked, 1 new, 2 available,
    3 in progress, 4 complete. A:
13. **[arrows +0x220 / +0x224]** The header calls the two sprites ArrowUp/ArrowDown, and Func_DC3E0
    allocates a "CarArrow" texture. Are these the pin-scroll arrows, or the pointer arrow above the
    current pin? A:
14. **[track outline +0x2D8 (rows of CVec2 from GetTrackInfo)]** Func_DAED0/DB4E0 build an outline of
    the pin's track (PS2 `UpdateTrackOutline`). Is it the little map outline that appears for a
    selected location? A:
15. **[PS2 mapping]** Do these look right?
    - MovePrev/MoveNext = left/right on the map;
    - PrevEntry/NextEntry = up/down in the event list, skipping locked entries;
    - Func_E12D0 = zoom in/out of the region;
    - Func_D8530 = open the region screen.

    Any you know to be wrong? A:

## 2. C_vt_003AB500: the post-event results / stats table (rows of racers, event stats and score breakdowns)

- **Vtable** 0x3AB500 · **instance** g_widgetMgr+0x6620 = 0x556550, size 0x208 · **source**
  src/frontend/widgets/C_vt_003AB500.cpp · **header** include/frontend/C_vt_003AB500.h
- **Unmatched** 19,041 bytes in 33 of 61 functions (the rest MATCH) · **PS2 analogue** CB3PostEventComponent
  (PrepareStatEntry / PrepareStandingsEntry / PrepareStandings; medium); CB3TableComponent and
  CB3EventSummaryComponent are the alternates (low)
- **Guess**: the results table shown after an event. CMaskScreenView (screens_026) and the flow
  class C_vt_003AC150 drive it. It has up to 8 rows (`m_items[8]`, stride 0x24), and each row is a
  bundle of sprites (caption, name, value, icon, prompt). What the rows contain depends on the mode
  `m_134`. Rows can also tick numbers up with a cash sound (0xE7A70, 0xE8BC0).
  (confidence: medium-high)

**Evidence**
- text ids (exact, from the text bank):
  - 598 "Pending" (0xE5570, online racer row);
  - 2480-2491 are the "RACE RESULTS / CRASH RESULTS / GP RESULTS" titles. They are not used here but
    on the screens that own the widget;
  - the Crash-mode score breakdown (0xE6F60): 2499 "VEHICLE DAMAGE", 2500 "CASH BONUSES", 732
    "MULTIPLIER", 2531 "AFTERTOUCH", 2532 "SIGNATURE", 2533 "STANDARD", 2524 "TAKEDOWN BONUS", 2525
    "AGGRESSIVE DRIVING", 2527 "CRASH BONUS", 2526 "DRIVING SKILLS", 2522 "TOTAL";
  - 0xE7640, 0xE6CB0, 0xE44D0: 2520 "GLOBAL CRASH $ TOTAL", 2530 "GLOBAL TAKEDOWN TOTAL", 2521
    "GLOBAL BURNOUT POINTS TOTAL", 2528 "WIN CAR AT:", 3060 "TARGET ACHIEVED", 3061 "YOU HAVE WON A
    CAR!";
  - 2509 "TOTAL WINS" (0xE68F0);
  - 2492-2497 "NEW CAR / EVENT / AWARD UNLOCKED" and the "%1 NEW ..." plurals (0xE66B0).
- The small text-id helpers decode as (all checked against the text bank):
  - `FeTextIdForType` (0xE4BA0): type 6 -> 0x9CA "×4", 5 -> 0x9C9 "×2", 4 -> 0x9CB "½", else 0x9CC "-".
    These are the **multiplier/bonus-type labels of a row**; callers: FeFindRowSprite (0xE5B90) and 0xE6F60.
  - `FeTextIdForFlag` (0xE51F0): bit 1 -> 0x360 "BEST LAP", 2 -> 0x35D "TAKEDOWNS", 4 -> 0x28E
    "LONGEST DRIFT", 8 -> 0x28D "LONGEST ONCOMING", 0x10 -> 0x9C5 "CRASH $", 0x20 -> 0x9C6 "COMBINED CRASH $".
    So the flag word `g_frontEndRequest.m_1c` (0x463C94) selects which **per-event record rows** (best lap,
    takedowns, longest drift/oncoming, crash $) are listed; the row value comes from FeFindRowSource (0xE4E10).
  - `FeTextIdForBit` (0xE6160): bit 1 -> 0x35E "BURNOUT POINTS", 2 -> 0x9C2 "RACE POSITION", 4 -> 0x362
    "TOTAL TIME", 8 -> 0x35D "TAKEDOWNS", 0x10 -> 0x9C3 "VEHICLE DAMAGE", 0x20 -> 0x9C4 "CASH BONUSES",
    0x40 -> 0x363 "MULTIPLIERS", 0x80 -> 0x9C5 "CRASH $", 0x100 -> 0x9C6 "COMBINED CRASH $",
    0x200 -> 0x366 "VEHICLES TOTALED". These are the **result columns** (second request word 0x463C98).
- used by screens:
  - screens_026 (CMaskScreenView: Func_87AD0/87B40/87BA0), with the title texts "NEXT RACE",
    "CONTINUE", "RETRY RACE", "RESTART GP", "RESULTS" and "BEST LAP/TOTAL TIME/TAKEDOWNS";
  - C_vt_003ABF4C (Func_76430) and C_vt_003ABE6C (Func_76110);
  - flow/C_vt_003AC150 (calls Func_E9C50) and widgets/C_vt_003AB4B0.
- inline pokes from screens: +0x138 (row count) and +0x13C (timer), +0x204 (last dword).
- layout: rows centred on x=200 (0xE7640 builds), spacing 40 or 60 (Func_E5390: 60.0f; Func_E54F0 uses
  g_k39697C), row text scale g_feRowTextScale (0x4083D0).

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xE8BC0 | `?` (counting/animation pass, "slot 1") | 0xD21 | NONMATCHING 1263 |
| 0xE6F60 | Func_E6F60 (Crash breakdown rows) | 0x6D9 | NONMATCHING 1362 |
| 0xE5B90 | FeFindRowSprite | 0x5A7 | NONMATCHING 1064 |
| 0xE84E0 | Func_E84E0 (per-frame update, slot 2?) | 0x581 | NONMATCHING 209 |
| 0xE5570 | Func_E5570 (online racer row) | 0x425 | NONMATCHING 416 |
| 0xE4E10 | FeFindRowSource | 0x3B9 | NONMATCHING 626 |
| 0xE6320 | Func_E6320 (tally row) | 0x38A | NONMATCHING 301 |
| 0xE3B70 | DrawFeRowText | 0x313 | NONMATCHING 229 |
| 0xE7640 | Func_E7640 (win-a-car / global totals) | 0x26B | NONMATCHING 263 |
| 0xE68F0 | Func_E68F0 (TOTAL WINS row) | 0x276 | NONMATCHING 179 |
| 0xE3F20 | SetRowType | 0x25F | NONMATCHING 119 |
| 0xE99A0 | Release | 0x2A2 | NONMATCHING 84 |
| 0xE7A70 | Func_E7A70 (number format/tick) | 0x1D0 | NONMATCHING 116 |
| 0xE44D0 | Func_E44D0 | 0x1F3 | NONMATCHING 81 |
| 0xE4A30 | Func_E4A30 (clear rows) | 0x170 | NONMATCHING 85 |
| 0xE5270 | Func_E5270 (record rows from flag word) | 0x11C | NONMATCHING 183 |
| 0xE6200 | Func_E6200 (result-column rows) | 0x11F | NONMATCHING 124 |
| others | 17 smaller NONMATCHING (0xE4410, 0xE46D0, 0xE47B0, 0xE48E0, 0xE4990, 0xE5B10, 0xE6C40, 0xE6CB0, 0xE6B70, 0xE79A0, 0xE9C50, 0xE53E0, 0xE66B0, 0xE4270, 0xE4340, 0xE8A70) | | |
| MATCH | 28 functions, e.g. Init, FeRowSetText, FeTextIdFor*, FeRowRefreshItem, SwapRows, CentreItemY, Slot0, Func_E78B0 | | |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the table shown after an event finishes? It would hold the racers and
   positions, the per-event records, the Crash score breakdown and the "NEW CAR UNLOCKED" tally. If
   not, what is it? A:
2. **`m_134` (int, 0x556684) mode**: the values seen are:
   - 0: Func_E5390, record rows from the flag word;
   - 1: Func_E54F0, one row per racer, series positions;
   - 2: Func_E59A0, online racers with "Pending"/"Timed Out";
   - 5/6: Func_E6780 sets `(mode==2)+5`, the unlock tally rows;
   - 7: the initial value, in Release/setup.

   Which screens are modes 0, 1, 2, 5 and 6? Name them, e.g. 0 = single-event records, 1 = Grand
   Prix standings, 2 = online results, 5/6 = crash unlock tally. A:
   *xemu*: watch dword 0x556684 while finishing a race, then opening the standings.
3. **`m_138` (int, 0x556688) row count**: is it the number of rows in use, and does the table hold at
   most 8 rows (`m_items[8]`)? Screens also poke it inline. Count the rows on screen in a full
   8-player online result and in a 6-racer GP standings: is 8 the cap? A:
   *xemu*: watch dword 0x556688 on the results screen.
4. **`m_1c8[]` per-row type bytes (+0x1C8, 8 entries) and `m_1c8[8+i]` (the second byte)**:
   SetRowType(index, a, b) stores a, then b. The values of a seen so far:
   - 0: record row;
   - 1: result column, with b = 1 or 4;
   - 6: racer row, with b = 3;
   - 0xB: win-a-car, with b = 5?;
   - the initial value is 0xC/5.

   What are the row kinds called, and what is b (column style, or number of cells)? A:
5. **`m_13c` (float at 0x55668C)**: it is used as a timer: 0xE7EA0 computes `t = m_13c - pos` and
   plays the first-arrival cue once. Is it the clock for the rows' count-up animation (numbers
   ticking up, "cha-ching")? A:
   *xemu*: watch float 0x55668C on the Crash results screen while the total counts up.
6. **Counting numbers (0xE7A70 + sfx PlayCash/PlayCountdown in 0xE8BC0)**: do the cash/points values tick up
   from 0 with a sound while the results appear, and do rows reveal one at a time? A:
7. **Record row kinds (`FeTextIdForFlag`, bits 1..0x20)**: BEST LAP, TAKEDOWNS, LONGEST DRIFT,
   LONGEST ONCOMING, CRASH $, COMBINED CRASH $. Are the rows with bit 0x10/0x20 (crash $) shown only
   in Crash mode, and the others in race modes? Which rows show a second sprite
   (FeFindRowSource(flag, 1) when `g_fe_463D4D` is set): a "versus" or team-mate value? A:
8. **`g_fe_463D4D` / `g_fe_463D4F` / `463D50` / `463D51` flags (bools)**:
   - 4D gates a second value per row and a "names" row (FeRowSetNames, "Change Names"?);
   - 4F picks row type 4 vs 1;
   - 51 is tested before the online rows.

   Are these (a) two-player/split-screen, (b) online, (c) team (Team Crush / co-op)? Which is which? A:
   *xemu*: watch bytes 0x463D4D, 0x463D4F, 0x463D50, 0x463D51 in single player, split-screen, and an online lobby.
9. **Row item sprites `CFeRowItem` (stride 0x24)**: `m_00` is the caption, `m_04` unknown, `m_08`
   the row root, then `m_0C` .. `m_10[5]` the cell sprites. On screen a racer row shows the
   position, the name, an icon and what else? Name the five cell sprites in order (position / name
   / car icon / time or score / points). A:
10. **`Raw` fields +0x180..+0x1C0 (per-slot ints/pointers)**:
    - +0x180[slot] gets series[0x2C+racer*4] (a score or points total);
    - +0x1A0[slot] gets series[0x14+racer*4] (the previous score?);
    - +0x1C0[slot] gets the finishing position.

    Which is "points this round" and which "total points"? A:
11. **`FeTextIdForType` ×2 / ×4 / ½ / "-"**: these label row types 4/5/6/other (0xE5B90, 0xE6F60).
    Are they the **bonus multipliers** in the Crash breakdown ("AFTERTOUCH ×2", "SIGNATURE ×4"),
    with "½" for a halved bonus and "-" for none? Which rows on screen show ½? A:
12. **`FeRowSetCaption`/"WIN CAR AT:" (0xE7640)**: is "WIN CAR AT: <points>" the line under a GP or
    Challenge result that shows the target score for the next car (via FindNextCar)? And is "TARGET
    ACHIEVED" what it shows once the target is reached? A:

## 3. C_vt_003AB520: records / trophy-goal list (left category list + right-hand table)

- **Vtable** 0x3AB520 · **instance** g_widgetMgr+0x5B58 = 0x555A88, size 0x1C8 · **source**
  src/frontend/widgets/widgets_007.cpp (shared with C_vt_003AB4A8; Init lives in C_vt_003AB500.cpp:1708) ·
  **header** class in include/frontend/widgetmgr.h (`char m_data[0x1bc]`, everything else is `Raw<T>(off)`)
- **Unmatched** 10,954 bytes in 9 of 11 functions. SelectPrev/SelectNext match, and 0xEBB00 is not a
  function: it is the middle of 0xEB5E0.
- **PS2 analogue** (low): CB3VSelectComponent / CB3TableSelectComponent for the left list,
  CB3MyBurnoutRecordsPage for the records content.
- **Guess**: the vertical list of record/goal categories on the left (bars you move Up/Down through), with the
  detail page on the right: Race Records per track, Crash Records per car, Team Crush records, and the
  Takedown-goal (trophy) pages. (confidence: medium-high)

**Evidence**
- Setup(mode, idLo, idHi, selected, useHeap, f) is called:
  - with mode 0/1/2 from C_vt_003ABFB4. There this+4 = 0/1/2, and Left/Right steps through the ids
    of m_w6EF0;
  - from OpenDetail (screens_020): caption 3230 "RACE RECORDS" = mode 0 (tracks), 656 "CRASH
    RECORDS" = mode 1 (cars), 669 "TEAM CRUSH" = mode 2 (cars);
  - with mode 3 from the Extras goal screen (screens_021). Its caption is 434 "TROPHIES" and its help
    is 3113 "COMPLETE ALL 5 TARGETS TO WIN A TROPHY. GET ALL 4 TROPHIES TO WIN A CAR!";
  - with mode 4 from C_vt_003AC064::Show(index), a flow step after an event, titled from
    g_feStepTextIds[index].
- text ids:
  - mode 0's four rows: 659 "TOP LAP TIMES", 658 "TOP TAKEDOWNS", 662 "LONGEST DRIFT", 663 "LONGEST
    ONCOMING";
  - the single row of modes 1/2: 2539 "CRASH DOLLARS";
  - the four rows of modes 3/4 (table at 0x39FB50): 1754-1757 "EASY / ADVANCED / EXPERT / CHAMPION
    TAKEDOWNS";
  - 5 goal texts per row (table at 0x39FB60, 20 ids 0xB3D..0xB50), from 2877: "2 WALL TAKEDOWNS IN A
    RACE", "1ST CAR TAKEDOWN", "5 TAKEDOWNS IN A RACE", ...;
  - column titles: 644 "NAME", 645 "TIME", 646 "CAR", 680 "TAKEDOWNS", 2455 "CRASH $", 420 "P1",
    421 "P2".
- layout:
  - left list: rows at y = 120 + i*pitch (pitch g_fe_571AEC), row height 32. The selected bar is
    widened to g_fe_571AD4, the others are 256 wide.
  - right table: a 3-column header strip (x = g_fe_571AA8 / 571B94 / 571B64), 5 data rows, and a
    grey rule under the header at y=160.
  - mode 0 data: g_progress + track*0x230 (+0x8C takedowns, +0x118 / +0x1A4 distances), 5 records of
    0x1C bytes each (name, car index, car frame, value).
  - mode 1: g_progress+0x4EC0 + car*0x17C. Mode 2: +0x4F4C, 0x30-byte records (two names).

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xEAC60 | FeListScroll (rebuilds the right-hand page for row `cur`) | 0x942 | NONMATCHING 1237 |
| 0xEC2E0 | FeListUpdate (thin highlight bars beside the list) | 0x61C | NONMATCHING 560 |
| 0xEB5E0 | Func_EB5E0 (3-column record rows incl. car icon; absorbs 0xEBB00) | 0x50B (+0x31C) | NONMATCHING 1464 |
| 0xE9DA0 | Setup | 0x464 | NONMATCHING 598 |
| 0xEBE20 | Func_EBE20 (goal rows: arrow + label per goal) | 0x4B2 | NONMATCHING 765 |
| 0xEA220 | Slot0 (per-frame: backdrop alpha, goal pulse) | 0x400 | NONMATCHING 143 |
| 0xEA640 | Release | 0x304 | NONMATCHING 4 |
| 0xEAA10 | Select | 0x245 | NONMATCHING 139 |
| 0xEC920 | FeFitText (cut long names, add "& ") | 0xE6 | NONMATCHING 18 |
| 0xEA950 / 0xEA9B0 | SelectPrev / SelectNext | 0x57 / 0x5B | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the left-hand category list of the Records screens (Race Records / Crash
   Records / Team Crush) and of the Takedown-goal (trophy) pages, with the table or goal list shown
   on the right? A:
2. **Setup mode `+0xC8` (and its copy at `+0x104`)** takes the values 0..4. The reading:
   - 0 = Race Records for one track (4 rows);
   - 1 = Crash Records for one car (1 row);
   - 2 = Team Crush records (1 row, two player names);
   - 3 = Extras > Trophies list (4 rows, no animation);
   - 4 = the post-event goal list, with the animated "just met" goal (C_vt_003AC064).

   Right? A:
   *xemu*: dword 0x555B50 while opening Records (Race / Crash / Team Crush) and the Extras trophies page.
3. **Row labels of mode 0**: the four rows are "TOP LAP TIMES / TOP TAKEDOWNS / LONGEST DRIFT /
   LONGEST ONCOMING" in that order, and the right table shows TIME / TAKEDOWNS / distance / distance
   for rows 0..3. Both distance column titles are id 0x2AA. Does row 2 show LONGEST DRIFT and row 3
   LONGEST ONCOMING? A:
4. **Table size**: the right-hand table always has 5 entries (top 5 per record, 5 goals per trophy). Right? A:
5. **+0x108 `f` (int, 1 for modes 3/4 and 0 otherwise)**: it changes where the highlight panel ends
   (`(count-1)*18 + count*32 - 1.9` instead of the fixed 571BD4) and draws the extra bar in
   FeListUpdate. Does it mean "the page is a trophy goal list, not a records table"? Candidates:
   (a) trophy page, (b) "has no right-hand frame", (c) 2-player. A:
   *xemu*: read the dword at 0x555B90 in Records vs Trophies.
6. **+0x10D (signed char) `goal slot`**: it is only used in mode 4. It comes from FindGoalSlot() and
   picks which of the 5 goal rows pulses (timer at +0x100, a float; -1.0 = idle). Is it the index
   of the goal you just completed, or of the next goal you are chasing? A:
   *xemu*: byte 0x555B95 and float 0x555B88 on the post-event goal screen.
7. **Record names**: names longer than the box are cut and end in the two-character string `L"& "`,
   probably a font glyph shown as an ellipsis "...". Does a long gamertag in the Records page end
   in "..."? A:
8. **Empty record rows** show "-" ("--" or "-" for the value; `L"#@|^"` is the default-name marker).
   Do unused rows show a dash with a plain icon, without a car? A:
9. **Car column (modes 0 and 1)**: a car picture on the far right. In mode 2 (Team Crush) the third
   column is text ("CRASH $") instead. Correct? A:
10. **The `0x60` row count / `0x64` selected row**: `Raw<int>(0x60)` is 4 (modes 0/3/4) or 1 (modes
    1/2), and `Raw<int>(0x64)` is the highlighted row, which C_vt_003ABFB4 keeps when Left/Right
    changes the track or car. Is that how it behaves: the selected row stays when you flip to the
    next track? A:
    *xemu*: dwords 0x555AE8 (count) and 0x555AEC (selected).

## 4. CFeTallyObj: the Crash-mode end-of-run bonus tally (prompt banners + bonus icons)

- **Not a widget-manager class.** It is the 0x6C-byte sub-object at +0x10 of widget C_vt_003AB488
  (g_widgetMgr+0x6468 = 0x556398, size 0xE0), so the object lives at **0x5563A8**.
  - **source**: src/frontend/widgets/widgets_002.cpp (0xB5D80-0xB8850).
  - **headers**: include/frontend/fetally.h (CFeTallyObj, CFeTallySprite, FeTallySetMode) and
    include/frontend/C_vt_003AB488.h (the widget; its `m_a4[0x3C]` is unnamed).
- **Unmatched** 8,245 bytes in 8 of 22 functions · **PS2 analogue** none clear (CB3PostEventComponent::PrepareStatEntry / CB3EventFinishedComponent are the nearest, low)
- **Guess**: the banner-and-icon animation shown after a Crash-mode run (Crash Junction). It shows
  "CASH BONUS", rows of 38x38 bonus icons (Crashbreaker, x2/x4 multiplier, Heartbreaker) and the
  cash amounts popping in, then the medal text and "TOTAL SCORE". In 2-player it shows "%1 WINS!",
  "DRAW" or "COMBINED SCORE" instead. (confidence: medium-high)

**Evidence**
- 0xB5D80 (TallyStartRow) is called only by C_vt_003AC0A4::Func_72FE0, from its row queue. It has
  a 21-way switch on a row type, with a per-type duration table at 0x3953C8 (0.9, 0.4, 0.7, ...
  2.0 s).
- text ids: 2215 "CASH BONUS", 2216 "CASH MULTIPLIER", 2217 "HEARTBREAKER", 2439 "STEALER ACTIVATED!", 613/614/615 "YOU WON A BRONZE/SILVER/GOLD MEDAL",
  2569 "DRAW", 752 "%1 WINS!", 734 "TOTAL SCORE", 751 "COMBINED SCORE". (12 "ENTER PASS CODE" / 13 are push constants, not text ids.)
- sound cues per type: CSfxPlayer::PlayCashBonus / PlayCBreak / PlayMulti / PlayNMulti / PlayHBreak / PlaySteal / PlayMedal / PlayCount.
- Bonus counts (GetCount, C_vt_003AB488 +0xA4..+0xBC): there are 7 modes. Points per mode
  (FeTallyPoints): 1 and 4 = 5000, 2 = 10000, 3 = 20000, 5 = x2, 6 = x4, 7 = -1.
- Two columns of 5 icon sprites (`m_rows[2][5]` at +0x7C, 38x38, 40 apart): the left column is
  player 1's, the right player 2's.
- CFeTallyObj holds two halves, left and right (`m_sprite[2]`, `m_extra[2]`, `m_v[2][2]`, text
  `m_text[2]`), and centred text for single player (`m_b56`).
- The sprite draw callback DrawTallySprite (0xB6F90-0xB7996, including the middle at 0xB7120
  "HUD_Strikeout") animates the icons with effect bits: 1 glow, 2/4 squash, 8 swell, 0x10 slide up
  with number, 0x20 shrink ring, 0x40 fade.

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xB5D80 | TallyStartRow (21 row types) | 0xB6A | NONMATCHING 1525 |
| 0xB6F90 (+0xB7120) | DrawTallySprite (draw callback; 0xB7120 is its middle) | 0x196 + 0x868 | NONMATCHING 941 |
| 0xB7E60 | CFeTally::Update (per-frame pop-in, slide-off) | 0x4F8 | NONMATCHING 371 |
| 0xB7A30 | FeTallySetMode (14 prompt modes) | 0x3F6 | NONMATCHING 634 |
| 0xB79A0 | CFeTallyObj::Init | 0x86 | NONMATCHING 101 |
| 0xB8690 | CFeTallyObj::Rebuild | 0x9B | NONMATCHING 8 |
| 0xB6ED0 | CFeTallySprite::Setup | 0xBE | NONMATCHING 8 |
| 14 others | ResetTally, FreeRows, FeTallyAwardRows, AddTallyRow, GetCount, FeTallyPoints, AddPoints, FreeSprites, FreeAll, ShowCentre/Left/Right, RebuildPair | | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the Crash-mode result bonus sequence: Crashbreaker / multiplier /
   Heartbreaker icons stacking up, then the cash total? Are the left and right halves Player 1 and
   Player 2 in Team Crush / Double Impact? A:
2. **Bonus modes 1..7** (`GetCount(mode)`, counts at 0x55643C + 4*(mode-1)):
   - 1 = 5000-point bonus, 2 = 10000, 3 = 20000;
   - 4 = Crashbreaker (+5000);
   - 5 = x2, 6 = x4;
   - 7 = Heartbreaker (-1).

   What are the in-game names of the three cash-bonus tiers (1, 2, 3), and which icon does each
   use? A:
   *xemu*: after a Crash run, dwords 0x55643C..0x556454 should equal the number of each icon shown.
3. **Order of the banners** (row types 0, 7, 8, 14..20). Our reading of the sequence:
   1. "CASH BONUS" prompt;
   2. icon rows (type 3);
   3. cash amount rows (types 4/5);
   4. "CASH MULTIPLIER" (7);
   5. "HEARTBREAKER" (8, big 52-pt text);
   6. "STEALER ACTIVATED!" (14);
   7. medal text (17);
   8. "%1 WINS!" / "DRAW" (18);
   9. "TOTAL SCORE" / "COMBINED SCORE" (19 / 20).

   Is that the on-screen order? A:
4. **"STEALER ACTIVATED!"**: type 14 uses mode 12 (`m_b58`, a sprite that slides down to y = 255)
   and the sound PlaySteal. What is the stealer in Crash mode (a Crashbreaker stolen by the other
   player?), and what is the thing that slides down? A:
5. **`m_extra[2]`** (+0x18): the two big sprites built by Rebuild/RebuildPair, with a count in invX.
   What are they: the multiplier badges ("x2"/"x4"), or the bonus-count readout? A:
6. **Medal prompt layouts**: FeTallySetMode modes 2/3/4 are three text styles, and type 17 picks 2
   for gold, 3 for silver, 4 for bronze. Do the three medal banners differ in size, colour or
   position? A:
7. **`m_b56`** is 1 for one centred text and 0 for a left/right pair; **`m_b57`** means a slide-off
   is in progress and **`m_b58`** a slide-down. Is the single-player tally one centred column and
   the 2-player one two columns? A:
8. **Timing**: the row clock is +0xD4 (start) / +0xD8 (duration, 0.4 .. 2.0 s from the table). Do
   the rows advance on a fixed timer in game, or wait for a button? A:
   *xemu*: floats 0x55646C (start time) and 0x556470 (duration), dword 0x556474 (icon index being popped).
9. **Running cash per column** (+0xCC / +0xD0 = 0x556464 / 0x556468, with the FeTallyPoints steps
   added by AddPoints): is the number shown with each amount row the running total, growing 5000,
   10000, ...? A:

## 5. C_vt_003AB530: the World Tour globe (rotating globe + progress strip)

- **Vtable** 0x3AB530 · **instance** g_widgetMgr+0x5D60 = 0x555C90, size 0xC0 · **source**
  src/frontend/widgets/C_vt_003AB530.cpp (0xC5B20-0xC7C60) · **header**: the class is in
  include/frontend/widgetmgr.h (`m_54`, `m_58`, `m_5c`, `m_60`, `m_64`, `m_blk[9]`); everything
  else is `FLD(off)` in the source.
- **Unmatched** 7,932 bytes in 2 of 5 functions (Func_C5B20 0xB5B, Slot0 0x13A1)
- **PS2 analogue** CB3GlobeComponent (high): Prepare(EB3TrackRegion) = Func_C5B20, PrepareSpinning =
  Show, PrevRegion/NextRegion = Func_C7C20, Update(float) = Slot0, plus Release and
  SelectCurrentRegion.
- **Guess**: the 3-D globe on the World Tour region-select screen (C_vt_003AC0D8), with the progress
  strip along the bottom. It also spins idle behind the online menus. (confidence: high)

**Evidence**
- callers:
  - Func_C5B20 / Func_C7C20: C_vt_003AC0D8 (World Tour).
  - Show (spinning only, state 8): the online screens AC08C ("LOBBY SELECT"), online_003 ("XBOX
    LIVE", "QUICK MATCH", "OPTIMATCH") and ABDEC ("RECORDS", "WORLD'S TOP DRIVERS", "CRASH MASTERS").
- Three regions: events and cars are tallied by the first letter of the variant/vehicle name: 'U' (region 0), 'E' (region 1), 'A' (region 2), over 73 events and 100 vehicles (g_events, g_vehicleIds).
- Per region pitch/yaw (degrees): {25, 245}, {30, 0}, {12, 95} (0x3967B4 / 0x3967C0); camera positions kGlobeCamA (75, -10, 500) big, kGlobeCamB (0, 0, 101) parked.
- State machine `m_54`:
  - 8 = idle spin (online menus, 20 deg/s);
  - 0 = fly in (1.5 s, then PlayGlobeHigh);
  - 1 = the strip appears; 2 = hold with the strip;
  - 3/4 = turn to region m_5c (the short way round, 0.25 s);
  - 5/6 = fly out (0.25 s);
  - 7 = parked small.
- Strip: 9 sprites, centre y 343, on a 500x64 plate at (320,345).
  - On the left, a region emblem (texture 0x4645C8, one uv quadrant per region) with "n/" and "m".
    A second emblem and count pair on the right (x 410..530) shows the totals.
  - Counts: `FLD(0x70+i*4)` is done per region, `FLD(0x7c+i*4)` the total per region, `FLD(0x88)`
    done overall and `FLD(0x8c)` the overall total.
  - "Done" means the profile byte is 3, for events (profile+0x386+j) and vehicles (profile+0x3CF+j).

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xC6720 | Slot0 (update state machine) | 0x13A1 | NONMATCHING 2267 |
| 0xC5B20 | Func_C5B20 (build strip for region `sel`) | 0xB5B | NONMATCHING 1288 |
| 0xC6690 / 0xC7AF0 / 0xC7C20 | Show, Release, Func_C7C20 (start turn) | 0x82 / 0x12A / 0x34 | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the rotating globe on the World Tour region-select screen with the progress strip at the bottom? A:
2. **Region index `m_58` / target `m_5c`**: which regions are 0, 1 and 2? Our reading from the name
   letters and the yaw: 0 = USA (yaw 245), 1 = Europe (yaw 0), 2 = Asia/Far East (yaw 95). Right? A:
   *xemu*: dword 0x555CE8 (current) / 0x555CEC (target) while moving the cursor over the globe.
3. **State `m_54` (0x555CE4)**: the reading is 8 idle spin, 0 fly-in, 1/2 strip shown, 3/4 turning
   (3 one direction, 4 the other), 5/6 fly-out (leaving the globe for the event list), 7 parked. Does
   this match what you see? That is: the globe zooms in when you enter, turns left/right between
   regions, and flies away when you pick a region. A:
   *xemu*: dword 0x555CE4 during the screen; it reads 8 on the online menus.
4. **Does Left/Right wrap around** from the last region back to the first, turning the short way
   round? Func_C7C20 picks direction 3 or 4 based on that. A:
5. **Strip numbers**: the strip shows a big `n/` and a small `m` next to an emblem, and again for the
   totals on the right. Our code counts events and cars together (73 events + 100 vehicles, "done"
   when the state is 3). What do the two numbers mean on screen? Events completed / total events in
   the region, cars unlocked / total, or both added together? A:
6. **The two emblems** (textures 0x4645C8 and 0x464504; the first has one quadrant per region plus
   a "total" quadrant): what are they: a region flag or medal, a car, a trophy? A:
7. **Strip fade (+0x6C)**: the strip fades in over 0.25 s after arriving, and fades out (0.25 s) when
   turning. Does the strip disappear while the globe turns between regions? A:
8. **`m_60`/`m_64` (floats)**: m_60 = state timer, m_64 = idle-spin angle in state 8. Any other use? A:

## 6. C_vt_003AB538: message box / choice box, plus the save-slot statistics box (CB3MessageBoxComponent)

- **Vtable** 0x3AB538 · **instance** g_widgetMgr+0x68F0 = 0x556820, size 0x5E0 · **source**
  src/frontend/widgets/C_vt_003AB538.cpp · **header** class in include/frontend/widgetmgr.h (`m_data[0x5d4]` opaque)
- **Unmatched** 7,688 bytes in 8 of 13 functions; the big ones are D0890 (score 925), Slot0 (1387)
  and D2020 (2350).
- **PS2 analogue** CB3MessageBoxComponent (high):
  - `Prepare(EB3MessageBoxType, const ushort*)`, 1056 bytes = Func_D0890 (0x4DF);
  - `Prepare(EB3MessageBoxType, EGlobalStrings)`, 76 bytes = Func_D0860 (0x29);
  - `Release`, `Update` and `Construct` are all present.
- **Guess**: the front end's modal message / choice box ("Would you like to save your profile?"
  YES/NO, "Autosaving", "Save successful"...). In mode 6 it doubles as the 3-slot profile list with
  a statistics panel (NAME, DATE OF SAVE, PLAYING TIME, EVENTS UNLOCKED, GOLD MEDALS).
  (confidence: high)

**Evidence**
- text ids (Func_D19F0, exact): 416 "YES", 417 "NO", 424 "CONTINUE", 429 "RETRY", 402 "LOAD PROFILE", 403 "SAVE PROFILE",
  405/406 "AUTOSAVE (ON)/(OFF)", 407 "NEW PROFILE", 2468 "PROFILE %1", 2223 "Unusable".
- text ids (Func_D2020): 2225 "Empty", 136 "Unusable Burnout 3 Profile", 2226 "Not enough free blocks to save new profile",
  2572 "NAME", 2573 "DATE OF SAVE", 2574 "PLAYING TIME", 1213 "EVENTS UNLOCKED", 2576 "GOLD MEDALS", 2577 "%1/%2/%3",
  2578..2581 "%1 HOUR(S) %2 MIN(S)".
- callers (Func_D0890, 27 sites): the profile screens (screens_014/016/017/019), CPopupView
  (C_vt_003AC0E8), flow_003 and the C_vt_003AC1xx flow handlers. Typical call texts by mode:
  - mode 0 (no buttons): 2241 "Loading", 2240 "Saving", 2239 "Autosaving";
  - mode 1: 2236 "Would you like to save your profile?", 2237 "Autosave will be disabled. Are you
    sure?", 3072 "Autosave will be enabled. Are you sure?", 2238 "This ... Profile already exists
    ... Overwrite", 2244 "If your progress has not been saved then it will be lost. Continue
    anyway?", 134 "Continuing to the Xbox Dashboard ...";
  - mode 2: 2222 "Save failed!...", 2235 "Save successful";
  - mode 3: 135 "Load Failed!...", 136, 2243 "Autosave Failed. Retry?";
  - mode 4: 2232 "Burnout 3 requires a Profile ...".
- Func_D1660 (poll, MATCH) returns:
  - 0 YES, 1 NO, 2 CONTINUE, 3 RETRY;
  - 4 LOAD, 5 NEW (mode 4), 6 SAVE, 7 AUTOSAVE toggle, 8 NEW (mode 5);
  - 9/10/11 slot 0/1/2 (mode 6, not for greyed slots);
  - 12 Back, 13 nothing.
- mode 6 behaves differently by screen. When `g_feCurrentScreen` is s17D8 (C_vt_003AC0B0) it is the
  load list; when it is s17E4 (C_vt_003ABF54) or s1810 (C_vt_003ABEF4) it is the save list. In the
  save list an empty slot is greyed with "Not enough free blocks" when the Xbox has too few.
- layout: panel centred at (320,240) (g_feScreenCentre), items slide in from the left over 0.4 s in phase 2, selected item pulses.

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xD2020 | Func_D2020 (statistics / "Empty" / "Unusable" box of slot `pos`) | 0x988 | NONMATCHING 2350 |
| 0xD0D80 | Slot0 (per-frame: slide-in, highlight, pulse) | 0x69C | NONMATCHING 1387 |
| 0xD0890 | Func_D0890 (Prepare: lay out box) | 0x4DF | NONMATCHING 925 |
| 0xD19F0 | Func_D19F0 (fill item table by mode) | 0x3F5 | NONMATCHING 382 |
| 0xD1E10 | Func_D1E10 (box text sprite, returns panel size) | 0x20E | NONMATCHING 19 |
| 0xD1440 | Release | 0x211 | NONMATCHING 19 |
| 0xD29C0 | NewestSaveSlot | 0xC8 | NONMATCHING 170 |
| 0xD0860 | Func_D0860 (Prepare with text id) | 0x29 | NONMATCHING 24 |
| 0xD1660 / D1830 / D1930 / D2A90 / D2B90 | poll, label layout, selection bar, FormatThreeNumbers, FormatTwoNumbers | | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the modal message / choice box (also the profile "slot 1/2/3" list with a statistics panel)? A:
2. **+0x90 `mode` (byte)**: the code uses:
   - 0 = text only (Loading/Saving/Autosaving);
   - 1 = YES/NO;
   - 2 = CONTINUE;
   - 3 = CONTINUE/RETRY;
   - 4 = LOAD PROFILE/NEW PROFILE, on the CPopupView screen. The first item is greyed when no
     saves exist;
   - 5 = LOAD/SAVE/AUTOSAVE (ON|OFF)/NEW (4 items);
   - 6 = the 3 profile slots + stats.

   The PS2 calls this `EB3MessageBoxType`. Which in-game dialogs are modes 4 and 5 (the profile menu
   where you pick Load / Save / Autosave / New)? A:
   *xemu*: watch byte 0x5568B0 while opening the profile menu (expect 5) and starting without a profile (expect 4).
3. **+0x14 + i*8 `highlighted` (one byte per item; item table at +0x10, 8 bytes each)**: it is set
   for slots that are "Unusable", or (in the save list) that cannot be written. Such slots are
   dimmed and refuse selection. Is the right name "disabled/greyed"? A:
4. **+0x6C `flag` (bool, first argument of Func_D0890)**: it is true for only one of the two mode-6
   calls, and with it the greyed items are dimmed further during the fade. Which of load list / save
   list passes true? A:
5. **Mode 6 screens**: s17D8 = load-profile list; s17E4 and s1810 = save / new-profile list. Which is which
   (load, save over existing, create new)? A:
6. **Stats panel order and date** (Func_D2020, 5 rows x 2 columns): the rows are NAME, DATE OF SAVE,
   PLAYING TIME, EVENTS UNLOCKED, GOLD MEDALS. Is that the on-screen order? And on a USA disc, is
   the date (format "%1/%2/%3") shown D/M/Y or M/D/Y? A:
   *xemu*: open Load Profile, move to a used slot; note date against the system clock.
7. **+0x68 (int) start slot**: it is set from NewestSaveSlot() when mode 6 opens, so the cursor
   starts on the most recently saved slot. Is that what you see? A:
   *xemu*: dword at 0x556888 after opening the list.
8. **Mode 5 item 4**: the fourth entry uses text 407 "NEW PROFILE", the same text as the second item
   of mode 4. Does the profile menu show LOAD / SAVE / AUTOSAVE / NEW in that order? A:

## 7. C_vt_003AB5A8: on-screen keyboard (text entry for names, passwords, e-mail, game name)

- **Vtable** 0x3AB5A8 · **instance** g_widgetMgr+0xF40 = 0x550E70, size 0x3220 · **source**
  src/frontend/widgets/C_vt_003AB5A8.cpp · **header** include/frontend/C_vt_003AB5A8.h
- **Unmatched** 7,053 bytes in 11 of 30 functions (Func_CE2B0 0xAC8 score 1646 is the biggest)
- **PS2 analogue** CB3OnScreenKeyboardComponent (high):
  - `SetAllowableCharacters(EGlobalStrings)` = Func_D0120;
  - `SetDisplayText(ushort*/char*, bool)` = SetText / SetTextUtf8;
  - `AddCharToString` = Func_CFA90;
  - `RenderCell`/`RenderCellWithTriangle` = FeKeyCellDraw/FeDrawArrowCell;
  - `SetupTable` = Func_CE2B0;
  - `SetupKeys(bool,bool,bool)` = Func_CED80B (shift/alt/symbols);
  - `SelectNextUp/Down/Left/Right` = the page moves.
- **Guess**: the on-screen keyboard: 5 rows x 15 key cells, Shift / Caps Lock / Accents or Alphabet
  / Symbols / Space / Backspace / Done, a blinking cursor, and '*' masking for passwords. It is not
  the "music-player panel" the header and source comments currently call it. (confidence: high)

**Evidence**
- text ids (Func_CE2B0, exact): 628 "Shift", 629 "Caps Lock", 630 "Alphabet", 631 "Accents",
  632 "Symbols", 635 "Space", 636 "Backspace", 637 "Done" (also the strings "TButton" and "Buttons").
- The key rows are text-bank strings:
  - 638: letters + accents + punctuation, "&$";
  - 639: the same with "#~^";
  - 640: QWERTY + digits;
  - 641: QWERTY + accents;
  - 642: QWERTY + symbols;
  - 3139: QWERTY letters + digits only (passwords).
- used by screens (Func_CDDD0 show/hide, 59 callers):
  - profile name entry: screens_016 FeProfileScreenStart, screens_017, screens_019
    NameEntry/ConfirmNameEntry, screens_014 StoreName/HideKeyboard, screens_013 "ENTER NAMES";
  - EA account forms: eatos ("ACCOUNT NAME", "PASSWORD", "CONFIRM PASSWORD", "EMAIL") and
    C_vt_003ABFAC ("CHOOSE A NEW NAME", "SELECT EA PERSONA");
  - Create Game: C_vt_003ABE54 ("GAME NAME", "PASSWORD", "RANK LIMIT");
  - join-game password: C_vt_003ABE7C ("Enter game password");
  - friends mail / feedback (C_vt_003ABE14, C_vt_003ABF34, online_004) and friends list search
    (C_vt_003ABF94).
- fields the screens poke (Raw offsets):
  - +0x30D4: the typed text (UTF-16 pointer; 31 uses);
  - +0x320C: the max length (9 for the profile name, 0x10/0x11 for account names, default 0x40);
  - +0x1C: a bool (password mask);
  - +0x3208: the key-row text id. The screens set 0x27E, 0x280 and 0x282; the Create-Game password
    and the join password set 0xC43.
- internals:
  - +0x0C: cursor index;
  - +0x10/+0x14: the current key page (type, index), from the pairs at g_fePageIds 0x3973C4;
  - +0x18/+0x19: left/right Shift state; +0x1A: alt (accents); +0x1B: symbols;
  - +0x1D: "fresh entry" (the first key replaces the whole text);
  - +0x1E/+0x20: cursor blink (0.5 s);
  - +0x3210/+0x3214/+0x3218: the saved prompt-bar flags. While shown, the keyboard sets the prompt
    flags 0x40000104 with c=0xF, and it restores the old ones on hide;
  - +0x3080: greyed-key flags (0x4B bytes = 75 = 5 x 15 cells);
  - +0x30CC/+0x30D0: the window of text shown (start/end); +0x30D8: display buffer;
  - +0x30DC..: the 75 two-character key labels.
- layout: key grid is 5 x 15; glyph atlas offsets vary by language (g_language 4, 5, 6, 11).

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xCE2B0 | Func_CE2B0 (SetupTable: builds the key table) | 0xAC8 | NONMATCHING 1646 |
| 0xCF820 | FeDrawArrowCell | 0x26B | NONMATCHING 196 |
| 0xCF2E0 | Func_CF2E0 (select key page by (type,index)) | 0x22D | NONMATCHING 303 |
| 0xCD7F0 | Func_CD7F0 (glyph UVs, text heap carve) | 0x2B9 | NONMATCHING 208 |
| 0xCF640 | FeDrawScaledText | 0x1DB | NONMATCHING 121 |
| 0xCDAD0 | Func_CDAD0 (build keyboard sprites) | 0x1DC | NONMATCHING 19 |
| 0xCFA90 | Func_CFA90 (one key press) | 0x1C3 | NONMATCHING 32 |
| 0xCFDE0 | Func_CFDE0 (add a text line) | 0x15C | NONMATCHING 7 |
| 0xCF510 | FeKeyCellDraw | 0x126 | NONMATCHING 110 |
| 0xCE140 / 0xCE080 | Func_CE140 / Func_CE080 (page moves) | 0xBB / 0xBD | NONMATCHING 136 / 96 |
| rest (19 funcs, SetText, SetTextUtf8, CDDD0, CED80B, CF0D0, ...) | | | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the on-screen keyboard (rows of letter keys, Shift, Caps Lock, Accents/Alphabet, Symbols, Space,
   Backspace, Done), used in name entry and the EA / friends text forms? A:
2. **+0x10/+0x14 `m_page` (type,index)** and `g_fePageIds`: the table holds five pairs (1,1) (2,1)
   (3,1) (4,1), then (3,9) (4,2) (4,8) (4,12) (4,14) (2,11). The code walks `type` 1..4 with `% 5`.
   Is `type` the key ROW 1..4 of the keyboard (row 0 being the text line) and `index` the key within
   the row? Then the pairs are the special keys: Shift (1,1), Caps Lock (2,1), Accents/Alphabet
   (3,1), Symbols (4,1)... A:
   *xemu*: watch dwords 0x550E80 / 0x550E84 while moving the cursor along the bottom row.
3. **+0x3208 key-row layout id**: the values are:
   - 0x27E: default letters + accents, in every name entry;
   - 0x280: QWERTY + digits, in friends search;
   - 0x282: QWERTY + symbols, for the Create-Game game name;
   - 0xC43: QWERTY letters + digits only, for passwords.

   Is this really a choice of allowed characters (PS2 `SetAllowableCharacters`) rather than a
   layout? A:
   *xemu*: dword 0x554078 when opening Create Game > GAME NAME vs PASSWORD.
4. **+0x320C max length** (dword 0x55407C): it is 9 for the profile name (screens_016/017/019), 0x10
   for friends search, 0x11 for one account form and 0x40 by default. Does the profile name really
   stop at 8 characters (9 including the terminator)? A:
   *xemu*: type until the keyboard stops accepting letters on New Profile.
5. **+0x1C bool (password mask)**: set in eatos for PASSWORD / CONFIRM PASSWORD and cleared otherwise. Do those fields show '*'? A:
6. **+0x1D "fresh entry"**: when a form opens with default text, the first key press replaces the whole text. Right? A:
7. **+0x18 / +0x19**: two bools, and the effective shift is +0x18 xor +0x19. Func_CF2E0 highlights
   type 1 for +0x18 and type 2 for +0x19. Are they the left and right Shift keys, or Shift and Caps
   Lock? If the latter, which is which? A:
8. **+0x3210..0x3218 saved prompt flags**: while the keyboard is shown, the bottom prompt bar is
   replaced with flags 0x40000104 (Close, Select, Change) and c = 0xF, and the old bar comes back on
   hide. Is that what you see (Select = press the key, Close = done)? A:

## 8. C_vt_003AB4C8: the vertical options/settings menu (labels on the left, value column on the right)

- **Vtable** 0x3AB4C8 · **instance** g_widgetMgr+0xB9C = 0x550ACC, size 0xF0 · **source**
  src/frontend/widgets/C_vt_003AB4C8.cpp · **header** include/frontend/C_vt_003AB4C8.h
- **Unmatched** 6,282 bytes in 5 of 15 functions (SetItem, Slot0, Func_EF170, Func_EFC60, Release)
- **PS2 analogue** CB3VOptionsSelectComponent (SetYesNoOption, SetOptionText, OpenList,
  SetEnabledState); high for the on/off, enabled and slider behaviour.
- **Guess**: the options-style menu used by Settings (audio, video, controller), the profile and
  online forms (name entry, e-mail, the EA TOS form) and menu lists of up to 9 rows.
  (confidence: high)

**Evidence**
- text ids: 422 "Yes", 423 "No" (the value text of SetItem type 6; the code reads strings[0x698/4]
  and [0x69C/4]); the string "volumebar" (the HUD texture used for slider types 7/8).
- used by screens (callers of Func_EF170 = open menu, and of SetItem/SetItemOn/SetItemEnabled):
  - C_vt_003AC0F8 (ShowMenuOneCol/TwoCols/ThreeCols);
  - screens_024 (C_vt_003AC0E0), screens_022/C_vt_003AC0D0, C_vt_003ABFD4, C_vt_003AC04C,
    C_vt_003ABF1C (ShowMenu/Two/Three), screens_013 (NameEntryActivate);
  - online: eatos (EaFormShow, FinishForm, CheckForm, email), C_vt_003ABECC, C_vt_003ABE54/84,
    C_vt_003AC0B8.

  21 callers open it and 39 set items: this is the generic menu.
- layout:
  - item rows are 32 px apart (`y = i*32 + m_E4`), with `m_E4 = centreX - columns*32/2`;
  - the label is at x = 68, the value column at x = `g_fe_572104[type]` (per type), frame width 256-5;
  - the item label is 40 high when selected and 28 otherwise, shrunk to fit, falling back to the
    small font under 18;
  - rows slide in and out with a stagger in screen phases 2-4.
- fields:
  - `m_0C`: the menu header (the count is in `columns`; `CFeListPos` pos/count);
  - `m_10`: the item records, 0x14 bytes each: +0 label, +4 text buffer, +8 data, +0xC byte, +0xD
    type, +0xE disabled;
  - `m_lists[4][9]`: per-row sprites (0 label, 1 value box, 2 value text/bar frame, 3 slider fill/notch);
  - `m_extra[9]`: number buffers for type 5;
  - `m_A4/m_A8`: the two selector arrows (bobbing with +0xE8/+0xEC);
  - `m_D0` highlight bar, `m_D4` frame, `m_D8` parent;
  - +0xDC selected row, +0xE0 label flash timer, +0xE4 top y.

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xEFF90 | Slot0 (per-frame: slide in/out, selection change, arrow bob) | 0x960 | NONMATCHING 1746 (MVP draft) |
| 0xEF600 | SetItem (value column by item type) | 0x610 | NONMATCHING 1654 |
| 0xF0910 | Release | 0x392 | NONMATCHING 164 |
| 0xEF170 | Func_EF170 (open menu) | 0x2D4 | NONMATCHING 121 |
| 0xEFC60 | Func_EFC60 (selector arrows) | 0x264 | NONMATCHING 78 |
| 0xEFA90 | FUN_0EFA90 (not decompiled, 0x50) | 0x50 | not decompiled |
| MATCH | Init, Func_EF450, MoveBar, SetItemOn, SetSeparatorOn, SetItemEnabled | | |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the settings-style menu (rows with a label on the left and an Off/On, number, text or
   slider value on the right, e.g. Options > Audio, Video, Controller)? If not, what is it? A:
2. **Item type byte `CItem4C8.type` (+0xD of each 0x14 record)**: the values are:
   - 0: an action (no value);
   - 1 and 2: fixed text (the same code);
   - 3: text from a string table, by value;
   - 4: a text-bank id table;
   - 5: a number;
   - 6: an Off/On box (Yes/No strings 0x698/0x69C). A note also calls 6 the "separator";
   - 7: a slider with a bar (value*0.046875 of the "volumebar" texture, value 0..20);
   - 8: a notch (a marker moved by value, 19 steps?).

   Name them. Which settings are types 7 and 8 (e.g. SFX volume, music volume, camera position)? A:
3. **Types 1 vs 2**: they are identical in SetItem, but Func_EFC60 treats 2..8 as selectable (with
   arrows) and 1 not. Is type 1 a read-only value (e.g. a displayed name or code) and type 2 a
   left/right choice? Name a screen row for each. A:
4. **Types 7/8 slider range**: the slider fill is `value * 0.046875` of a 0.9375-wide strip (20
   steps), and the notch is at `(value + 9) * g_fe_5720A4 + x`. How many steps does the volume bar
   have in game (count the segments)? Are 7 and 8 both volume bars, 8 with a single moving notch? A:
5. **Item record byte +0xC (`((uchar*)it)[0xC]`)**: Slot0 uses it as a multiplier for type 8. What
   is it: the max value, the step count, or the notch offset? A:
6. **Max rows**: the arrays are `[4][9]`, so 9 rows is the cap. Is the longest menu in game 9 rows,
   and which one is it? Also, the header field is called `columns` but is really the row count: are
   the three "columns" of C_vt_003AC0F8::ShowMenu*Cols three *styles* of the same list rather than
   three real columns? A:
7. **+0xDC selected row and +0xE0 flash timer**: +0xDC starts at -1 and tracks the highlighted row.
   +0xE0 is -1 when idle, or counts 0..0.4 s for the label flash after a move. Is the "flash" the
   selected label blinking or zooming when you move the cursor? A:
   *xemu*: watch dword 0x550BA8 (selected row, = 0x550ACC+0xDC) while moving the cursor in Options > Audio;
   float 0x550BAC (+0xE0) for the flash; float 0x550BB0 (+0xE4) = top y of the first row.
8. **`FUN_0EFA90` (0x50 bytes, not decompiled)**: it sets a "volumebar" image with 408A38 (0,16).
   It is probably the volume-bar notch/redraw for one item (the tail of SetItem). Does a slider ever
   get drawn twice with different art (e.g. an "on" and an "off" half)? A:

## 9. C_vt_003AB5D0: bottom button-prompt bar (CB3PromptsComponent), driven by a 64-bit prompt-flag mask

- **Vtable** 0x3AB5D0 · **instance** g_widgetMgr+0xD80 = 0x550CB0, size 0xB8 · **source**
  src/frontend/widgets/C_vt_003AB5D0.cpp · **header** class in include/frontend/widgetmgr.h (`m_data[0xac]`)
- **Unmatched** 6,174 bytes in 6 of 13 functions; the large ones are Slot0 (1210), Release (1216)
  and Func_D4C80 (933).
- **PS2 analogue** CB3PromptsComponent (high):
  - `Prepare(unsigned, unsigned)`, 1232 bytes = Func_D4700 (0x57D);
  - `SetCurrentPrompts(unsigned, unsigned)`, 96 bytes = Func_D5DA0 (0x25);
  - `CreatePrompt(EButton, EGlobalStrings)`, 440 bytes = AddHint (0x14A);
  - `CreateTalkPrompt(bool)`, 452 bytes = Func_D4180 ("CHANGE VOICE OUTPUT");
  - `Update(float)` = Slot0, and `Release`.

  The PS2 mask is 2 x 32 bits; the Xbox one is one 64-bit value.
- **Guess**: the "button hints" bar along the bottom of every menu ([glyph] Back, [glyph] Select, ...). (confidence: high)

**Evidence**
- 130+ callers of Func_D4700 (every screen). Func_D5DA0 releases the bar if it is active, then calls
  Func_D4700 (re-show with new flags).
- state (instance 0x550CB0):
  - +0x10 flags lo (0x550CC0), +0x14 flags hi (0x550CC4);
  - +0x18 `c` (0x550CC8): 3 for most screens, 0 for some online screens, 0xF for the keyboard;
  - +0x1C..+0x44: 11 text sprites; +0x48..+0x70: 11 button-glyph sprites (indexed by slot);
  - +0x74..: 5 + 5 "label" sprites (SWITCH TEAMS, voice output, NEXT SOUNDTRACK, music mode, chat);
  - +0x9C/+0xA0: the "flag box" (Change); +0xA4: the buddy notification icon;
  - +0xA8: slide timer (0..0.4 s); +0xAC: "hold hidden"; +0xB0..+0xB2: "had message / game invite /
    invite".
- the bar slides in during screen phases 2 and 5 over 0.4 s and out in 3/4; hints with y >= 416 slide.
- The `slot` argument of AddHint is also the button glyph index (`SetupButton(..., slot)`), so each
  row below is shown with a particular controller button. The code doesn't say which.

**Mask decoding.** Text ids are resolved from the text bank; `slot` is the glyph/sprite index. In
each slot only the FIRST set bit (reading top to bottom) wins, and its text and glyph are shown.

| slot | bit(s) -> text id "text" |
|---|---|
| 0 | 0x1 -> 317 "Back"; 0x2 -> 318 "Cancel"; 0x1000 -> 428 "NO"; 0x8000 -> 429 "RETRY"; 0x20000 -> 328 "Quit"; 0x800000 -> 754 "Quit To Lobby"; 0x40000 -> 749 "Replay"; 0x80000 -> 600 "Winning Replay"; 0x100000 -> 326 "Leave Game"; 0x1000000 -> 130 "Sign out"; 0x40000000 -> 3067 "Close" |
| 1 | 0x4 -> 319 "Select"; 0x8 -> 320 "Confirm"; 0x10 -> 324 "Continue"; 0x800 -> 427 "YES"; 0x4000 -> 425 "OK"; 0x2000 -> 429 "RETRY"; 0x200000 -> 753 "Continue To Lobby"; bit 38 -> 3133 "Create Game"; bit 39 -> 3062 "Next Round"; bit 40 -> 3149 "OptiMatch" |
| 2 | 0x400 -> 918 "Start Game"; 0x80 -> 325 "Resume" (scale 0.24: left-aligned) |
| 3 | 0x20 -> 323 "Profile" |
| 4 | 0x40 -> 19 "Friends"; bit 36 -> 3056 "Options"; 0x10000 -> 1041 "Delete" |
| 6 | 0x4000000 -> 2438 "Color" |
| 7 | 0x80000000 -> 2511 "Change Names" |
| 9 | bit 32 -> 40 "Appear Offline"; bit 33 -> 41 "Appear Online"; bit 35 -> 3042 "Driver Details" |
| 10 | bit 34 -> 32 "Search" |
| 5 (voice) | 0x200 / 0x400000 -> 20 "CHANGE VOICE OUTPUT" (two anchor positions) |
| label L | 0x2000000 -> 327 "SWITCH TEAMS" |
| label R | 0x20000000 -> 455 "NEXT SOUNDTRACK" |
| label F | 0x10000000 -> 453 "PLAY TRACKS RANDOMLY", 0x8000000 (alone) -> 454 "PLAY TRACKS SEQUENTIALLY" |
| label A | bit 37 -> 3066 "Chat" |
| flag box | 0x100 -> 321 "Change" (with a flag-box glyph; its x moves when 0x80000000 is also set) |

Common values seen in screens: 0x105 = Back + Select + Change, 0x145 = + Friends, 0x41 = Back + Friends, 0x10 = Continue.

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xD5180 | Slot0 (slide, notification icon + sound) | 0x934 | NONMATCHING 1210 |
| 0xD5AD0 | Release | 0x2B9 | NONMATCHING 1216 |
| 0xD4C80 | Func_D4C80 (squeeze text to fit neighbours) | 0x4E4 | NONMATCHING 933 |
| 0xD4700 | Func_D4700 (Prepare: mask -> hints) | 0x57D | NONMATCHING 10 |
| 0xD4500 | FUN_0D4500 (label with glyph slot 0xFF?) not decompiled | 0xD8 | not decompiled |
| 0xD4080 | BuildPromptLabelAlt ("Chat") | 0xF8 | NONMATCHING 9 |
| 0xD3F30 / D4180 / D42E0 / D43D0 / D44D0 / D45E0 / D5DA0 | AddHint, voice, label L/R/F, flag box, re-show | | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the bottom prompt bar ("[A] Select  [B] Back" etc.)? A:
2. **Glyph per slot**: AddHint(slot) both positions the hint and picks the controller glyph
   (g_feButtonSizes, slots 0..10; slot 4 is 30 px wide, slots 5/6 18 px). The slots carry:
   - 0: Back/Cancel/Quit/Close;
   - 1: Select/Confirm/Continue/YES/OK;
   - 2: Start Game/Resume;
   - 3: Profile;
   - 4: Friends/Options/Delete;
   - 6: Color;
   - 7: Change Names;
   - 9: Appear Online/Offline/Driver Details;
   - 10: Search.

   Which button is each slot: A, B, X, Y, Black, White, Start, Back, left trigger, right trigger? A:
3. **Slots 5 and 8** are never passed to AddHint here. Slot 5 is the voice-output glyph
   (Func_D4180) and slot 8 the music-mode glyph (BuildPromptLabelFlag; the D-pad? a stick click?).
   Which buttons do "CHANGE VOICE OUTPUT" and "PLAY TRACKS RANDOMLY/SEQUENTIALLY" show? A:
4. **0x100 "Change" flag box and `c` (+0x18)**: SetupFlagBox takes `c`, which is 3 on most screens,
   0 on some online screens and 0xF when the keyboard is up. Does the glyph show two arrows or two
   triggers (left and right), with `c` selecting which are lit? A:
   *xemu*: dword 0x550CC8 in Profile screens (expect 3) vs the keyboard (0xF).
5. **Slot 4 hint (0x40 Friends vs bit 36 Options)**: both share slot 4, and the buddy-message arrow
   (+0xA4) appears only when 0x40 or bit 36 is set. On the main menu, does the Friends hint show a
   small arrow or envelope when you have mail or an invite? A:
6. **0x2000000 SWITCH TEAMS / 0x20000000 NEXT SOUNDTRACK / bit 37 Chat** have their own anchor
   positions (g_feLayoutPos[2], [4], [6]). Are they left-centre, right-centre and right? A:
7. **Priority inside a slot**: e.g. 0x1 "Back" outranks 0x2 "Cancel". Do any screens set both (and which text do you see)? A:
8. **+0xAC "hold hidden"** (byte at 0x550D5C, set by screens_026, C_vt_003ABF4C and C_vt_003ABEDC):
   the bar slides away although the screen is still active. Which screens hide the bar like this? A:

## 10. C_vt_003AB560: online friends (buddy) list with Name / Presence columns (CB3BuddyDisplayComponent)

- **Vtable** 0x3AB560 · **instance** g_widgetMgr+0x4BF0 = 0x554B20, size 0xE90 · **source**
  src/frontend/widgets/C_vt_003AB560.cpp · **header** include/frontend/C_vt_003AB560.h
- **Unmatched** 5,955 bytes in 3 of 7 functions (BB320 score 1240, BBB90 713, BAB00 691)
- **PS2 analogue** CB3BuddyDisplayComponent (high):
  - `Prepare`, 1772 bytes = Func_BAB00 (0x810);
  - `SetupBuddyData`, 2152 bytes = Func_BBB90 (0x752);
  - `Update(float)` = Slot0 (0x7E1);
  - `GetSelectedBuddyName(char*)` = Func_BC490, `HandleInput` = Func_BC2F0, plus `SetFocus(bool)`
    and `Release`.
- **Guess**: the friends roster table on the online Friends screen: 9 visible rows of icon + name +
  presence text, scrolling, with message / invite / pending / blocked icons. (confidence: high)

**Evidence**
- text ids:
  - 38 "Name", 39 "Presence" (column headers, Func_BAB00);
  - 21 "Offline", 22 "Online", 25 "Blocked";
  - the literal "Offline" at 0x3B1654 is the fallback status string;
  - 16 "This game cannot be played online ..." and 100 "LEAVING THE GAME NOW ..." are stray pushes,
    not text ids.
- used by screens:
  - C_vt_003ABF94, the main Friends screen (Activate, EnterBrowse, PollRosterList, PollNameEntry);
  - C_vt_003ABE14, friends mail (clears the row flags at 0x11C + row*0x30);
  - C_vt_003ABF34, online_004 (gets the selected name), and the flow class C_vt_003AC1CC (name of
    the selected buddy).
- layout:
  - root at (48,112), panel 544 x 272, table 536 x 272 (g_fe_406780..406794);
  - 9 rows of 4 cells (icon, second icon, name, state) plus a header row;
  - row fields at +0x110 + row*0x30; name text colours at +0x760, state at +0xA30.
- state:
  - +0x0C: the online count at the last refresh (-1 = unknown). Func_BBB90 plays a sound cue when it
    grows;
  - +0x10: "someone had a message";
  - +0xE7C: highlight sprite;
  - +0xE78: CFeListPos (pos, count, <= 9);
  - +0xE80: first visible roster index (scroll);
  - +0xE84: input enabled.
- icon selection (Slot0): our source reads the texture index from `g_carSlots+0x5F0..0x60C`, which
  is really a table of icon textures. The icons: 0x60C invite to join, 0x5FC message, 0x5F8 game
  join, 0x5F0 pending request, 0x5F4 invited, 0x600 blocked, 0x608 online-not-in-game.
- state text rule (Func_BBB90): a pending request shows text 25 "Blocked" (!), state 0 shows text 21
  "Offline", states 1..5 show the status text from the roster entry or text 22 "Online".

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xBAB00 | Func_BAB00 (Prepare: build table, panel, cells) | 0x810 | NONMATCHING 691 |
| 0xBB320 | Slot0 (poll roster, pick icons, new-message cue) | 0x7E1 | NONMATCHING 1240 |
| 0xBBB90 | Func_BBB90 (SetupBuddyData: refresh the 9 rows) | 0x752 | NONMATCHING 713 |
| 0xBC2F0 / BC3E0 / BC490 / BBB10 | HandleInput, re-anchor highlight, GetSelectedBuddyName, Release | | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the Friends list table (columns Name / Presence, 9 rows, scrolls with up/down)? A:
2. **Row count**: 9 visible rows. Is that what you see on the Friends screen before it scrolls? A:
3. **Icons** (the first icon cell of each row), in priority order: 0x60C, 0x5FC, 0x5F8, 0x5F0,
   0x5F4, 0x600, 0x608. Which means what? The guess:
   - 0x60C = a friend invited you to a game;
   - 0x5FC = unread mail (envelope);
   - 0x5F8 = the friend's game is joinable;
   - 0x5F0 = request received; 0x5F4 = request you sent;
   - 0x600 = blocked; 0x608 = online.

   Correct, or which differ? A:
4. **Text 25 "Blocked" on pending rows**: Func_BBB90 shows text id 25 when the roster flag == 1,
   the same flag the icon code treats as "pending request" (0x5F0). Does a friend request row read
   "Blocked"? If not, is flag == 1 really "blocked"? A:
5. **State text**: for an online friend with a status text we show that status (e.g. a game name, or
   "Playing Burnout 3"). Text ids 23 "Away" and 24 "Do Not Disturb" are not used here. What do you
   see for a friend in a game, in a lobby, and away? A:
6. **+0x0C online count**: one sound plays when the number of online friends goes up (0x565A446C...)
   and a different one, the new-message cue (0x937D5199...), otherwise. Do you hear the first when a
   friend signs in? A:
   *xemu*: dword at 0x554B2C (this +0x0C) while a friend signs in.
7. **+0xE84 `input enabled` (byte 0x5559A4) and +0xE7C highlight sprite**: both are set when the
   screen takes focus. Does the cursor highlight appear only when the list has focus, and not while
   the keyboard or a dialog is up? A:
8. **Scrolling**: +0xE80 is the first visible index (dword 0x5559A0) and +0xE78 the pos/count (pos
   0..8). With more than 9 friends, does the cursor stay on the bottom row (pos 8) and scroll the
   list when you go past the 9th? A:
   *xemu*: with more than 9 friends watch 0x5559A0 as you press down past the 9th.

## 11. C_vt_003AB4E8: the 3D car viewer (showroom turntable with the "camera change" flash)

- **Vtable** 0x3AB4E8 · **instance** g_widgetMgr+0x60C0 = 0x555FF0, size 0x100 · **source**
  src/frontend/widgets/carstats.cpp · **header** include/frontend/C_vt_003AB4E8.h
- **Unmatched** 5,728 bytes in 8 of 17 functions: LookBasis, CamLookAt, Func_BFCB0,
  RegisterVehicleValues, Func_C0230, Func_C07E0, Func_C0960, UpdateFlash. (Func_C1350 matches.)
- **PS2 analogue** CB3CarViewComponent (high). SetVehicleToView, UpdateLoadState, UpdateScanLine,
  UpdateCameraNoise and UpdateMaskCarChangeState map onto the Func_C0230 load state machine, the
  flash and the camera shots.
- **Guess**: the 3D car view of the car-select, garage and car-unlock screens. It loads the chosen
  car into one of two show-car slots, swaps it in when it has loaded, and spins it on a turntable.
  When the car changes it plays a short camera-swing intro, then a white flash and a "Camchange"
  texture sequence. (confidence: high)

**Evidence**
- strings: textures "Camchange", "Camchange2".."Camchange5" (0xBFCB0): five static-like frames stepped through (m_d0[5]) when the car changes.
- value registry: RegisterVehicleValues binds per-slot "Mass (Kg)" and "Max Speed In Boost" (cfg
  ../Export/ValueDB/VehiclePhysics/%s.cfg, groups "Physics/Vehicle", "Physics/Race Car/Misc"). So
  the viewer can show or tune the car's physics numbers live.
- used by screens: CCarUnlockScreen::Show (moviegains), OpenCarShow (C_vt_003AC044, text 362 "SELECT
  CAR"), CExtrasCredits::Show (C_vt_003ABFB4, text 435 "YOUR GARAGE"), and C_vt_003ABF5C
  (SetSelection with the lobby slot's car). feloadtask also reads +0xAE.
- also touched by C_vt_003AB4E0 (the car list) at +0xAE, and C_vt_003AB578 at +0x10/+0x14/+0xA4/+0xAE.
- layout:
  - +0x20 is an embedded C_vt_003A9AEC (a view target or camera, 0x50 bytes);
  - the turntable angle +0x88 spins at 20 deg/s, wrapping at 360;
  - fov = 45/m_8c; camera distance m_84, height m_80;
  - shots (+0xE8) 0..3 swing the camera in over 3 s (clock +0xEC; angles 145/185/145 at 0x3EB140),
    and shot 4 is the turntable.

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xC0960 | Func_C0960 (intro/shot camera, shots 0..4) | 0x8EE | NONMATCHING 191 |
| 0xC0230 | Func_C0230 (show-car load/swap state machine, m_a4) | 0x5AA | NONMATCHING 137 |
| 0xBFCB0 | Func_BFCB0 (Open: textures, fade/flash sprite) | 0x361 | NONMATCHING 42 |
| 0xC0080 | RegisterVehicleValues | 0x15D | NONMATCHING 64 |
| 0xC07E0 | Func_C07E0 (turntable camera) | 0x17E | NONMATCHING 20 |
| 0xBFBE0 / 0xBFB50 | CamLookAt / LookBasis | 0x58 / 0x8B | NONMATCHING 24 / 23 |
| 0xC12A0 | UpdateFlash | 0xA9 | NONMATCHING 6 |
| MATCH | Init, SetSelection, SetSlotFlag, UnregisterValues, StartFlash, Func_C1350 (fade-out + voice stop), Slot0, Release | | |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the rotating 3D car view in Select Car / Your Garage / the car-unlock
   screen, with the static "camera change" flash when you switch cars? If not, what is it? A:
2. **+0xE8 `m_e8` (int, shot 0..4)**: shots 0..3 swing the camera in from a start offset over about
   3 s, and 4 is the free turntable. Do you see 4 different intro camera moves (e.g. front, side,
   rear, top) when a car is first shown? Which screen uses which, and in what order? A:
   *xemu*: watch dword 0x5560D8 (and float clock 0x5560DC) when opening Your Garage / Select Car.
3. **+0x0C `m_0c` (byte)**: it is set to 1 right after the intro swing starts the flash
   (`StartFlash(0.5)`); +0xFC `m_flashing` is the flash flag. Is +0x0C "intro finished" or
   "turntable allowed"? A:
   *xemu*: byte 0x555FFC and byte 0x5560EC while the white flash plays.
4. **+0xA4 `m_a4` (0/1) and +0xA8 `m_a8` (0..3)**: a4 is 0 when idle and 1 while waiting for the new
   car to load. a8 is a countdown or step: 3 on a change, 1 when done. What does a8 count: frames
   spent waiting for the "camera change" static? A:
   *xemu*: watch dwords 0x556094 and 0x556098 while scrolling the car list quickly.
5. **+0xAD/+0xAE `m_slotA`/`m_slotB` (-1 none)**: A is the car being loaded, B the car on show.
   feloadtask and the lobby also use B as the "lobby cursor" car. Which of the 5 g_feShowCars slots
   hold the previous and the current car? Is the car on screen always slot B? A:
   *xemu*: bytes 0x55609D, 0x55609E.
6. **+0x90 `m_90` (byte)**: when it is set, the camera is shifted sideways by one row (an offset
   along the car's right axis). Is this the garage's "car on the left of the screen" (leaving room
   for the stats panel), vs the centred car of Select Car? A:
   *xemu*: byte 0x556080 in Select Car vs Your Garage vs unlock screen.
7. **+0x98 `m_vehicle` (CgsID, 8 bytes)**: the wanted car, looked up in g_feShowCars. Does it hold
   the CgsID of the car shown? And what are +0xE4 `m_e4` ("flash") and +0xAC? A:
   *xemu*: qword 0x556088 when changing car.
8. **RegisterVehicleValues**: does the game ever show "Mass (Kg)" / "Max Speed In Boost" on screen
   (in a stats panel), or is this a dev-only value tuner? If shown, on which screen? A:

## 12. C_vt_003AB490: the screen title / heading banner (text with an icon, slides in and out)

- **Vtable** 0x3AB490 · **instance** g_widgetMgr+0xA98 = 0x5509C8, size 0x2C · **source**
  src/frontend/widgets/C_vt_003AB490.cpp · **header** class in include/frontend/widgetmgr.h
- **Unmatched** 5,059 bytes in 8 of 13 functions: FeTitleBackDraw 892, FeTitleSetStyle 401,
  FeTitleApplyStyle 284, Slot0 263, FeArrowDraw 160, SetText 31, SetupFull 33.
- **PS2 analogue** CB3HeadingComponent (high): Prepare(text, EHeadingType) = SetText(style, text);
  Update = Slot0, the slide animation; SetAwardHeadingString = the pending text at +0x20.
- **Guess**: the heading at the top of nearly every front-end screen (title text such as "SELECT
  CAR"), with a style that picks the icon/arrow and a banner behind it. (confidence: high)

**Evidence**
- SetText (0xC9240) has 90 callers, almost every screen. The style is its first argument:
  - 5: flow screens, headdu, C_vt_003ABEEC;
  - 0xE = 14: nearly all menu and online screens. It is the "plain caption of the current event":
    FeTitleEventTextId (0xC8710) picks the text from the race/event state;
  - 7: flow_003, text 0xCA3;
  - 0xA/0xB/0xC: FeTitleApplyStyle 0, 1, 2, variants of the "%1 WINS!" / DRAW / "WHEN CRASHING
    HOLD THE A BUTTON FOR AFTERTOUCH" caption;
  - 0-2: an arrow with a sound (g_sfx.PlayMedal);
  - 4: a 320x80 banner icon;
  - 6-9: an icon from g_feTitleIconIdx[type].
- text ids: 752 "%1 WINS!", 2569 "DRAW", 2 "WHEN CRASHING HOLD THE A BUTTON FOR AFTERTOUCH" (FeTitleApplyStyle), 18 "SIGNING IN TO XBOX LIVE" (push-imm guess in FeTitleLayoutText).
- crossfade: a new SetText while the heading is shown stores the pending text in +0x24 as a text id
  (short; 0xF90 = none, anything below 0xF90 is a text-bank id) or in +0x20 as a pointer. Slot0 then
  fades out (+0x1C timer, 0.4 s), swaps the text and fades back in.
- screens that poke it inline:
  - screens_004 and C_vt_003ABF14 (an inline copy of FeTitleSetStyle);
  - C_vt_003ABEDC writes +0x24 = 0xC1 and +0x20 = 0. This is the "held" prompt: it sets text id
    0xC1 temporarily, a replacement heading while a button is held;
  - screens_026/027 (+0x20/+0x24).

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xC7FF0 | FeTitleBackDraw (the banner strip drawing) | 0x712 | NONMATCHING 892 |
| 0xC8F10 | FeTitleSetStyle | 0x2F5 | NONMATCHING 401 |
| 0xC8CD0 | FeTitleApplyStyle | 0x23F | NONMATCHING 284 |
| 0xC9460 | Slot0 (slide/fade) | 0x36A | NONMATCHING 263 |
| 0xC7CF0 | FeArrowDraw | 0x215 | NONMATCHING 160 |
| 0xC7F10 | SetupFull | 0xD3 | NONMATCHING 33 |
| 0xC9240 | SetText | 0x12B | NONMATCHING 31 |
| MATCH | SetupArrow, FeTitleEventTextId, Func_C8A60, SetArrow, FeTitleLayoutText, Release | | |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the big title/heading at the top of every menu screen, with the page-name
   text sliding/fading when it changes? A:
2. **+0x26 `style` (signed char)**: the values seen are:
   - 0, 1, 2: arrow + PlayMedal sound;
   - 4: banner icon;
   - 5: the default heading, plain;
   - 6-9: an icon;
   - 10/11/12: the win/draw/aftertouch captions;
   - 14: the current event caption.

   Which in-game headings are these? For example, are 0/1/2 the post-race "medal" headings
   (gold/silver/bronze arrow)? What do 6-9 show: different icons for which screens? A:
   *xemu*: byte 0x5509EE on: main menu (5?), race result, an online menu (14?), movie screen.
3. **+0x24 `m_24` (short) / +0x20 `m_20` (ptr)**: the pending replacement heading. An id below
   0xF90 is a text id, 0xF90 means "none", and +0x20 holds a direct string pointer. To confirm:
   while you hold a button on a menu (C_vt_003ABEDC), does the heading change to text 193 (0xC1)
   for as long as you hold it? What is text 193 in game? A:
   *xemu*: short 0x5509EC and dword 0x5509E8 on that screen.
4. **+0x1C float**: the crossfade timer: -1 when idle, then 0..0.4 s of fade-out followed by
   fade-in. Is the fade time really 0.4 s (about 24 frames), and does the heading slide vertically? A:
   *xemu*: float 0x5509E4 when you change the heading.
5. **+0x27 / +0x28 bytes**: +0x27 means "the arrow icon needs re-placing" (set by styles 0-2,
   cleared in phase 5); +0x28 means "the text slides in from the side this time". With styles 0/1/2,
   is an arrow icon visible to the left of the heading? A:
6. **Heading text anchor**: FeTitleLayoutText right-aligns the text to the left of the arrow and
   shrinks it to fit. On screen, is the heading right-aligned (the text hugging the arrow/icon),
   shrinking for long titles like "WAITING FOR OTHER PLAYERS"? A:
7. **Style 14 (`FeTitleEventTextId`)** looks up the heading in many per-event and per-game-mode
   tables (about 30 globals). Is style 14 the event-name heading of the World Tour / Single Race
   screens ("CRASH", "ROAD RAGE"...)? A:

## 13. C_vt_003AB4F0: the front-end background (letterboxed menu video, fade, borders)

- **Vtable** 0x3AB4F0 · **instance** g_widgetMgr+0 = 0x54FF30, size 0x70 · **source**
  src/frontend/widgets/C_vt_003AB4F0.cpp · **header** class in include/frontend/widgetmgr.h (current name "the screen fader/overlay")
- **Unmatched** 4,963 bytes in 6 of 8 functions: Open 879, Func_BA1C0 400, Slot0 254, FadeTo 233,
  Update 16, Close 8. (Start and Release match.)
- **PS2 analogue** CB3BackgroundComponent (high): Prepare(EB3BackgroundType) = Open(mode);
  PrepareBorders(float) = the FadeTo/Func_BA1C0 border quads; UpdateLoadingBar; Update(float) =
  Slot0.
- **Guess**: the full-screen background layer of the menus. The looping front-end video plays in a
  352-pixel-high strip (y 64..416) between two black borders, and fades in and out; the mode picks
  the variant. (confidence: high)

**Evidence**
- Callers:
  - 68+ screens call `Open(0)`: every menu, online and popup screen.
  - 25 screens touch +0x5C/+0x60/+0x64..+0x69 inline (see _instances.txt). They are the car-show and
    garage screens, awards and movie screens: ABEFC, AC06C, moviegains, AC044, ABFB4, AC014,
    screens_025/026/027, flow_003/007, ...
  - ABE24 and ABF14 use Open(1). C_vt_003ABFB4 and C_vt_003AC044 inline `style = 0xB; FadeTo(-1)`.
- Open(mode):
  - 0/1: the movie strip, 64..416 (352 high). Mode 0 starts the loader's movie if g_feLoader+0x240
    != 0x1A. Fade 0.8 or -1;
  - 2: a full-screen 480 picture plus a 10x10 marker (the boot/intro movie);
  - 3/6: a plain full-screen rectangle;
  - 5: a letterbox texture, 0..384;
  - 7: nothing;
  - 8: start only when m_64 (the flag at 0x55927D) is set;
  - 9: fade to 1.0 or 0.8 depending on that flag;
  - 10: the movie strip fading in;
  - 11: no sprite (the car-show screens: only the border/fade quads).
- Sprites:
  - +0x24..+0x2C: four border/overlay quads (FadeTo);
  - +0x34: a camera-tinted image;
  - +0x38..+0x44: the loader picture sprites (Func_BA1C0: "picture + bottom strip + two icon quads");
  - +0x48: a fifth sprite, rebuilt when t >= 0.

  The source notes that the car-select screen shows the stale movie texture as noise if Func_BA1C0
  is skipped.
- time: Slot0 uses `g_feLoader+0x22C * 0.001 + 0.44` as a clock for mode 10 (movie fade-in).

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xB9620 | Open | 0x5D7 | NONMATCHING 879 |
| 0xBA1C0 | Func_BA1C0 (picture + strip quads, t) | 0x4D6 | NONMATCHING 400 |
| 0xBA6A0 | Slot0 (per-frame fade, movie load) | 0x2BB | NONMATCHING 254 |
| 0xB9D10 | FadeTo | 0x3E9 | NONMATCHING 233 |
| 0xBA100 | Update | 0xB1 | NONMATCHING 16 |
| 0xBA990 | Close | 0x161 | NONMATCHING 8 |
| MATCH | Start, Release | | |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the menu background: the looping video behind the front-end menus in a
   letterboxed strip, with black bars above and below, and the fade to dim (0.8) or full black? If
   not, what is it? A:
2. **+0x69 `m_style` (char = the Open mode)**: the values are 0 (most menus), 1 (ABE24, ABF14), 2
   (intro/boot movie), 3/6 (plain rectangle), 5 (letterbox texture), and 8/9/10/0xB. Which screens
   show a plain black or grey panel (3/6)? The full-screen video (2)? No video, only the border
   quads (0xB: Select Car, Your Garage)? A:
   *xemu*: byte 0x54FF99 on main menu, Select Car, Your Garage, an online menu, the logo movies at boot.
3. **+0x5C `m_fade` / +0x60 `m_fadeTime` (float)**: +0x5C counts 0..0.4, then goes to -1 (fade
   done). +0x60 is -1 except in style 10. Is the fade-in a ~0.4 s dissolve of the movie strip when a
   menu opens? A:
   *xemu*: float 0x54FF8C right after opening a menu.
4. **+0x64 `m_64` (bool, = flag at 0x55927D)**: it toggles dimming (0.8 vs 1.0) in styles 8/9. What
   does 0x55927D mean: an overlay such as a pause screen or popup being up, or "in race"? A:
   *xemu*: byte 0x54FF94 and byte 0x55927D when opening a popup over a menu.
5. **+0x65..+0x67 (bools)**: 65 = "needs the camera set up once the movie streams", 66 = "movie
   loaded", 67 = "movie frame ready" (only then is the strip shown). Is that right? Does the video
   appear a moment after the menu does? A:
   *xemu*: bytes 0x54FF95/96/97 when entering a menu for the first time.
6. **+0x68 `m_68` (bool)**: cleared in Open, and screens poke it. What sets it? Candidates:
   (a) "video stopped/paused", (b) "borders hidden", (c) "loading tips on". A:
7. **Loader state 0x1A / 0x17** (g_feLoader+0x240 = 0x4D4248; 0x4D4244 is compared with 0x17):
   Open(0/1) sets 0x1A, and 0x17 seems to mean the video is playing. Is that "playing the menu
   video" vs "loading"? A:
   *xemu*: dwords 0x4D4244 and 0x4D4248 while a menu video plays vs while loading.
8. **Loading bar / tip text**: the PS2 class also drew a loading bar and tips, but no such code has
   turned up in the Xbox widget. Does the Xbox menu background ever show a loading bar or tip text
   (e.g. between the menu and a race)? A:

## 14. C_vt_003AB480: the event-briefing panel (objective text + Gold/Silver/Bronze target rows) of the pre-race info screen

- **Vtable** 0x3AB480 · **instance** g_widgetMgr+0x5AD0 = 0x555A00, size 0x6C · **source**
  src/frontend/widgets/C_vt_003AB480.cpp · **header** include/frontend/C_vt_003AB480.h
- **Unmatched** 4,900 bytes in 4 of 8 functions: Show 0xAEB (score 626), BuildRow 0x426 (454),
  Release 0x3AB (48), Init 0x68 (24). Slot0, FeSplitTitleText and FeFormatByteText match.
- **PS2 analogue** CB3EventSummaryComponent (medium): PrepareEventEntry(int, const ushort*, const
  ushort*) matches BuildRow(index, caption, value, wide); Prepare(EResultsPageType) ~ Show(mode);
  Release/Update/Construct = Release/Slot0/Init. A possible alternative is CB3DemoRaceInfoPage (a
  page, not a component).
- **Guess**: the "event info" card shown before a race starts. screens_002 `C_vt_003AC054::Open`
  sets the title (FACE-OFF / ELIMINATOR / RACE GRAND PRIX / TIME ATTACK / RACE) and then shows this
  widget. It holds a two-line objective text (e.g. "BEAT THE MEDAL TIME ON A SINGLE LAP!"), up to
  three rows (the target per medal or place) and a footer number line. (confidence: medium-high)

**Evidence**
- The only user is C_vt_003AC054::Open (screens_002). It calls `m_w5AD0.Show(mode)` with `mode =
  g_race.current->mode->Slot13()` (1..20, the event kind). The title comes from the same switch:
  text 0xF9, 251 "FACE-OFF", 252 "ELIMINATOR", 253 "RACE GRAND PRIX", 330 "RACE", 332 "TIME
  ATTACK"; rival-car events use the car name.
- Show switch (mode -> two text ids, rows):
  - 1: text 2402 "BEAT THE MEDAL TIME ON A SINGLE LAP!", 3 rows of times (g_raceState+0x1198 times in kRacerOrder, AddTime);
  - 2: 2403 "MAKE RIVALS CRASH TO WIN TAKEDOWNS!", 3 rows = takedown counts (g_raceState+0x119c), row text 3108 "TAKEDOWNS";
  - 3: 2404/2405 "BEAT YOUR RIVAL TO WIN THEIR CAR!";
  - 4: 2408/2409 "LAST PLACE RACER IS / ELIMINATED ON EACH LAP!", with rows "1", "2", "3" and
    "st/nd/rd PLACE" (3100-3102);
  - 5: 2410/2411 "PUSH YOUR DRIVING SKILLS TO THE EDGE / TO WIN THIS RACE SERIES!";
  - 6: 2412/2413 "SMASH THROUGH TRAFFIC / TO BEAT THE CRASH $ TARGETS!", with 3 money rows
    (FormatMoney, GetStats) and a footer "CRASHBREAKER IN %1 WRECKS" (3107);
  - 7/11/16: 2401 "FIGHT THROUGH TRAFFIC TO WIN THE RACE!", split over two lines;
  - 8: 2418/2419;
  - 9: 2416/2417 "MAKE RIVALS CRASH TO BEAT / THE TRACK TAKEDOWN RECORD!";
  - 10: 3099 "LAST MAN STANDING OR FIRST TO %1 TAKEDOWNS WINS!";
  - 12: 2420/2421 "TEAM UP AND FIND THE ROUTES / TO THE BIGGEST SMASH!";
  - 13/18: 2426/2427 "IT'S A TEAM TAKEDOWN CHALLENGE! / BLUE RACES AND RED CHASES!";
  - 14/19: 2414/2415 "DRIVE AGAINST THE CLOCK / AND BEAT THE TRACK RECORD!";
  - 15/20: the event name text (0x242+kind / 0x2f4+kind) plus a footer count;
  - 17: 2422/2423 "FIGHT FOR CRASH $! / WHO CAN CAUSE THE MOST DESTRUCTION?".
  - row labels (BuildRow prompt) = text 740/741/742 "GOLD!" "SILVER!" "BRONZE!"; value string e.g. times / "1st PLACE".
- layout:
  - the two title lines sit at y = 220 + 36*i (140 + 36*i when there are rows); the footer at y 360
    (big) or 400;
  - three item records of 0x14 bytes at +0x0C (sprite, pair, 2 pointers);
  - the frame node at +0x60; +0x64 is the row count (0 or 3).
- Slot0 only fades the frame with g_feScreenPhase (colour.w = fade for phases 2-4).

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xC4AC0 | Show(mode 1..20) | 0xAEB | NONMATCHING 626 |
| 0xC4690 | BuildRow(index, caption, value, wide) | 0x426 | NONMATCHING 454 |
| 0xC5670 | Release | 0x3AB | NONMATCHING 48 |
| 0xC4620 | Init | 0x68 | NONMATCHING 24 |
| MATCH | Slot0, FeSplitTitleText, FeFormatByteText | | |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the card shown between the event intro and the race: the objective in two
   lines, plus three Gold/Silver/Bronze target rows when the event has medals? If not, what is it? A:
2. **Row semantics**: each row shows a left caption ("1", "2", "3", or a time or money value) and a
   prompt label GOLD!/SILVER!/BRONZE! with an arrow icon. In a Time Attack / Takedown / Crash event,
   do rows 0..2 show Bronze/Silver/Gold in that order, top to bottom? And in a Face-Off/Eliminator,
   "1st/2nd/3rd PLACE"? A:
3. **`m_rows` (+0x64 = 0 or 3)**: does every event type with a bare two-line description (e.g.
   "FIGHT THROUGH TRAFFIC", "DRIVE AGAINST THE CLOCK") show no rows, with only Time / Takedown /
   Crash / Race-series events showing 3 rows? A:
   *xemu*: dword 0x555A64 on the info screen of: a Race, a Road Rage, a Crash event, a Time Attack.
4. **mode numbering 1..20** (the event kind, `mode->Slot13()`). The guesses from the table above:
   - 1 = Time Attack (single-lap medal);
   - 2 = Road Rage (takedowns);
   - 3 = Face-Off (beat the rival);
   - 4 = Eliminator;
   - 5 = Grand Prix;
   - 6 = Crash (money targets);
   - 9 = Takedown record;
   - 10 = Last Man Standing;
   - 13/18 = Team;
   - 14/19 = Time Attack record;
   - 12/17 = Crash record/Co-op.

   Please correct the list (event kind -> number). A:
   *xemu*: find where the mode is held (it is passed to Show; watch the area around 0x555A00, or
   screens_002's argument). Or just name the event for each intro you recall.
5. **Footer number line** (`extra`, y 360/400): modes 6, 10, 13-15 and 18-20 use it, with text
   3099/3107 ("LAST MAN STANDING OR FIRST TO %1 TAKEDOWNS WINS!" / "CRASHBREAKER IN %1 WRECKS"). Is
   it a big centred number with a caption (the target takedown count or wreck count)? A:
6. **Online/lobby**: when g_fe_5A3759 is non-zero, modes 15/20 use a custom text instead of the
   event name (g_raceState+0x19d0, perhaps a player-typed name). Is that the online "game name" or
   host message? A:

## 15. C_vt_003AB4C0: the bottom help/prompt bar (scrolling help text, one- and two-line prompts, cash ticker)

- **Vtable** 0x3AB4C0 · **instance** g_widgetMgr+0xD08 = 0x550C38, size 0x78 · **source**
  src/frontend/widgets/C_vt_003AB4C0.cpp · **header** include/frontend/C_vt_003AB4C0.h
- **Unmatched** 4,300 bytes in 8 of 15 functions · **PS2 analogue** CB3HelpBarComponent
  (SetString, Update, Prepare(selection, scrolling text), CrashScorePrepare, AwardPrepare; high)
- **Guess**: the help bar along the bottom of menus. In mode 0 it scrolls the help text of the
  highlighted entry (marquee, DrawHelpBox) and swaps the text when the list's selection changes.
  Modes 1/2 are the one- and two-box variants that show a money amount ticking up with a count
  sound (PS2 CrashScorePrepare / AwardPrepare). Mode 3 is a plain one-line prompt.
  (confidence: medium-high)

**Evidence**
- It has no text-bank ids of its own: the callers pass the text in.
  - SetHelp has 30+ callers across the menus: C_vt_003ABE4C (autosave texts), the C_vt_003AC10C
    flow, C_vt_003ABEDC, C_vt_003ABE9C ExtrasListOpen, and online screens.
  - SetText has 18 callers: online lists, xblserver connect/poll, the terms text.
- Func_CA3A0 is the two-line variant: two sprites plus two money texts via FormatMoney. Its helper
  `Func_CA700` sets a money text and plays the count sound (`g_sfx.Play`, volume 0.25).
  - Func_CA3A0 is called only from screens_005 Func_72A30.
  - Func_CA700 is also called from C_vt_003AC0A4::Slot0/Slot2 and widgets_002 0xB5D80.
- Func_CA200 (one-line prompt, SetPromptText) is called only from CMovieScreen::Play (0x782F0), so
  it is shown over the movie.
- Func_C9F50 (an empty box, just the root node) is called from OpenCarShow, CExtrasCredits::Show,
  C_vt_003AC03C::Show (titles "SIGNATURE TAKEDOWNS", "SPECIAL EVENT POSTCARD", "NEW CRASH HEADLINE"),
  screens_027, C_vt_003ABF14 and COnlineScreen3ABF34::Open.
- layout: bar centre x = g_fe_570868 (0x570868), y = g_fe_570848, box width g_fe_57087C (608 = screen width
  minus margins), height 28; text scale 28, marquee scroll offset +0x24 of the text sprite, gap +0xC.
- fields:
  - +0x0C list pos pointer, +0x10 help-text table;
  - +0x28..+0x44: the saved size/pos of the two money sprites;
  - +0x48/+0x4C: two 16-wchar money buffers; +0x50: width;
  - +0x54/+0x58: pulse start times;
  - +0x5C..+0x68: slide-in bounds; +0x6C: slide flag;
  - +0x6D: last shown index (signed char, -1 = none); +0x6E: mode;
  - +0x6F/+0x70: pulsing flags.

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xC9B00 | FeHelpLayoutLine (one word of marquee text into quads) | 0x40D | NONMATCHING 715 |
| 0xCA8F0 | Slot0 (slide, pulse, marquee, swap help text) | 0x410 | NONMATCHING 791 (MVP draft) |
| 0xCA3A0 | Func_CA3A0 (two-line cash prompt) | 0x357 | NONMATCHING 255 |
| 0xCA090 | SetHelp | 0x16D | NONMATCHING 24 |
| 0xCA200 | Func_CA200 (one-line prompt) | 0x19A | NONMATCHING 74 |
| 0xC9F50 | Func_C9F50 (empty box) | 0x140 | NONMATCHING 17 |
| 0xC9870 | CFeHelpBox::Setup | 0x111 | NONMATCHING 6 |
| MATCH | DrawHelpBox, SetHelpOne, Func_CA700, SetText, Release, UpdateBounds | | |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the help text bar at the bottom of menus, where the hint for the
   highlighted entry scrolls sideways? If not, what is it? A:
2. **Mode byte `+0x6E` (0 / 1 / 2 / 3)**: the reading is:
   - 0 = help (SetHelp, Func_C9F50);
   - 1 = one money box? (CA3A0 without text2);
   - 2 = two money boxes (CA3A0 with text2);
   - 3 = one-line prompt (CA200).

   Which screens use modes 1 and 2: the pre-race or Crash-mode bet amounts, the Road Rage "paying"
   screens, the garage? (The CA3A0 caller is screens_005 Func_72A30; the CA700 callers are
   C_vt_003AC0A4::Slot0/Slot2.) A:
   *xemu*: watch byte 0x550CA6 (= 0x550C38+0x6E) on a normal menu (0), Crash mode, the screen at
   screens_005.
3. **Two-line prompt** (CA3A0): the left text is at x=45, and the second text is right-aligned at
   (screen right - 120). Is it a bar like "CRASH $ <amount>   <amount>" with the amounts counting up
   (money from FormatMoney)? Which two screens use it? A:
4. **Marquee scroll**: help text scrolls when it is wider than the box. The 0x24 offset increases by
   dt, and FeHelpLayoutLine lays the text out again word by word, slanted by 0x5708C4 (italic). In
   game, is it a continuously looping marquee with a visible gap between repeats? A:
5. **The two pulsing arrows/boxes (+0x6F/+0x70; 0.8 s, growing to 1.5x)**: when do they pulse? For
   example when an amount changes (the count-up tick), or when left/right is pressed on an option? A:
6. **+0x6D "last shown index"**: the help text is picked by `texts[*list]` and swapped when it
   changes. Is it exactly the selected row of the menu below (no separate help list)? Can an entry
   have no help (null text)? A:
7. **Slide**: during screen phases 2..4 the bar moves down by `32*progress`; in phase 5 it rests.
   Does the bar slide in from the bottom when a menu opens? A:

## 16. C_vt_003AB4E0: the car-select list / lobby (CFeLobby): vertical car list with class pages and colour variants

- **Vtable** 0x3AB4E0 · **instance** g_widgetMgr+0x61C0 = 0x5560F0, size 0x268 · **source**
  src/frontend/widgets/C_vt_003AB4E0.cpp · **header** include/frontend/C_vt_003AB4E0.h. `g_feLobby`
  is this widget too: include/frontend/felobby.h, with
  `CFeLobby::SlotCar/SlotIndex/SetVariant/NextVariant`.
- **Unmatched** 4,238 bytes in 4 of 29 functions: Func_BE250 0x80E (score 1666), Func_BCBA0 0x34A
  (428), Func_BD180 0x3F9 (128), Func_BDD90 0x13D (80). The other 25 match.
- **PS2 analogue** CB3CarouselComponent (high):
  - ScrollUp/Down/Left/Right and CanScroll* = BeginStep*/BeginPage* and Can*;
  - GetClassString = FeLobbyPageTextId;
  - PrepareCarSelect(class, int, class, int) = Func_BD5E0;
  - IsUnlocked(int) = FeVehicleAvailable;
  - GetEntryCarID = SlotCar.
- **Guess**: the scrolling car list of the Select Car screens. Up/down moves the cursor through the
  cars of a class, left/right flips to the previous/next class page ("COMPACT SERIES" .. "SPECIAL
  SERIES"), and a button cycles the colour variant of the highlighted car. (confidence: high)

**Evidence**
- text ids (FeLobbyPageTextId 0xBCEF0): page 0 = 3034 "COMPACT SERIES", 1 = 3035 "MUSCLE SERIES",
  2 = 3036 "COUPE SERIES", 3 = 3037 "SPORTS SERIES", 4 = 3038 "SUPER SERIES", 6 = 3039
  "HEAVYWEIGHTS", others = 3040 "SPECIAL SERIES". (Page 5 is missing from the switch.)
- Car names come from g_carTextIds[FindCarIndex(SlotCar(pos))], with fallback text 0x4EA = 1258.
  The page arrows use the "CarArrow" texture.
- used by screens:
  - C_vt_003AC044 (title text 362 "SELECT CAR", 2510 "%1 SELECT CAR"). Its Slot0 (the menu input)
    calls BeginStep*/BeginPage*/CanStep*/CanPage*/EntryFlag/NextVariant/SlotCar;
  - C_vt_003ABF5C (the same input calls, for the lobby);
  - C_vt_003AC03C (Show: sets up the list; the postcard texts 1751-1753 are elsewhere in it);
  - C_vt_003ABFB4 (435 "YOUR GARAGE"): `Func_BD5E0(0, 9, -1, 0, true, true, 0)` = class 0, mode 9
    (paged), no selection;
  - C_vt_003AB578 and carstats read +0x244 (the cursor).
- layout (Func_BD180) has two variants:
  - sel 0: the car list box at x 32, width 128, height 344, from y 72, with a bar at y 224 (width
    +16);
  - sel 1: a narrow list at x 96, width 96, height 312.

  The list slides according to m_state (0 = idle) and m_stateTime. The arrows use the pivots from
  0x406900 and are 12x24.
- entries: two arrays of 20 x 12-byte records, at +0x10 and +0x100. Byte 3 of each record is a
  per-entry flag (EntryFlag(i)): the car is "owned/enabled", or "the cursor is on it"?
- other fields:
  - m_234 = 4 selects array B while the state is 3 or 4 (animating);
  - m_pos (+0x244) cursor, m_prevPos (+0x240), m_count (+0x248), +0x24C unknown;
  - m_page (+0x258), m_mode (+0x25C; 9 = paged), +0x250 variant index, +0x254;
  - +0x260: -1 = "the list has fixed arrows";
  - +0x230 sel: 0 = the car list, 1 = the other layout;
  - sprites: +0x20C list text, +0x210 bar, +0x214 node, +0x218 page caption, +0x21C car name,
    +0x220/0x224 up/down arrows, +0x228/0x22C left/right page arrows.

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xBE250 | Func_BE250 (fills the entry arrays from the vehicle list, g_carIds, g_goalSet) | 0x80E | NONMATCHING 1666 |
| 0xBD180 | Func_BD180 (Open the list: layout, arrows, sprites) | 0x3F9 | NONMATCHING 128 |
| 0xBCBA0 | Func_BCBA0 (builds the visible rows with car icons and names) | 0x34A | NONMATCHING 428 |
| 0xBDD90 | Func_BDD90 (row position for index) | 0x13D | NONMATCHING 80 |
| MATCH (25) | Init, Update, Slot0, Release, Func_BD5E0 (PrepareCarSelect), FeVehicleIndexInClass, FeVehicleAvailable, Can/Begin Step/Page, EntryFlag, NextVariant, SetVariant, SlotCar, FeLobbyPageTextId, Func_BCF50, Func_BD0D0, Func_BD730, Func_BD9C0, FeLobbyCursorHasVariants | | |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the car list in Select Car: up/down through the cars of a class,
   left/right to change the class page, one button to change colour? A:
2. **List shape**: is it a vertical list of rows (name + icon), or a 3D/sideways carousel? How many
   cars are visible on screen at once, and do they scroll one at a time? (The arrays have 20
   entries and the list box is 344 px high.) A:
3. **Class pages** (+0x258 `m_page`, 0..6): the code maps 0 COMPACT, 1 MUSCLE, 2 COUPE, 3 SPORTS,
   4 SUPER, 6 HEAVYWEIGHTS, and anything else SPECIAL. Is there a page 5 in game (e.g.
   "Hotrod"/"Classic"/"Bonus")? What are the real page names and their order? A:
   *xemu*: dword 0x556348 while pressing left/right in Select Car; list the pages in order.
4. **+0x25C `m_mode` (9 = paged)**: mode 9 shows the class caption with left/right arrows. Which
   other values exist (0..8), and where are they used? Your Garage uses 9; the lobby/online car pick
   may use something else. A:
   *xemu*: dword 0x55634C in Select Car vs Your Garage vs World Tour car pick.
5. **+0x230 `sel` (0 = car list layout, 1 = narrow layout)**, passed as `Func_BD5E0(cls, mode, sel,
   ...)`. Which screen uses the narrow layout (x 96, 96 wide)? A colour/variant picker? A:
   *xemu*: dword 0x556320.
6. **+0x238 `m_state` (0 idle, 1..4) and +0x234 `m_234` (4 = use array B in states 3/4)**: the
   states are the scroll animations (step up/down, page left/right). Which is which? The guess:
   1 step back, 2 step forward, 3 page back, 4 page forward. A:
   *xemu*: dword 0x556328 (state) and float 0x55632C (time) while scrolling up/down vs flipping class.
7. **+0x250 variant (`SetVariant`) / FeLobbyCursorHasVariants**: are the variants alternate colours
   or paint jobs? Is there a button in Select Car that cycles them, and do only some cars have
   them? A:
   *xemu*: dword 0x556340 when pressing the variant button.
8. **Entry flag (the byte at +0x13 and +0x103 of the 12-byte records)**, read by EntryFlag(i). What
   does it mean? (a) car unlocked/owned, (b) a "new car" marker, (c) car selectable by this player
   (not taken). A:
9. **+0x248 `m_count`** (the number of entries on the page) and **+0x264**: is +0x248 the number of
   cars on the current page? It should flip between values such as 5 and 8. A:
   *xemu*: dword 0x556338 while flipping pages.

## 17. C_vt_003AB5A0: the modal MESSAGE BOX (text + 0-2 buttons OK / CANCEL / RETRY / CONTINUE / YES / NO), plus the language-flag chooser

- **Vtable** 0x3AB5A0 · **instance** g_widgetMgr+0xE70 = 0x550DA0, size 0x98 · **source**
  src/frontend/widgets/C_vt_003AB5A0.cpp (+ widgets_003.cpp `SetPrompt` 0xCBDE0) · **header** class in include/frontend/widgetmgr.h
- **Unmatched** 4,222 bytes in 4 of the TU's 9 functions: Slot0 0xCC440, LayoutPrompt 0xCC080,
  SetPromptTexts 0xCBE40, and Func_CCC90 = Release 0xCCC90. PlaceLabel, PlaceIcon, MoveBar,
  Func_CD190, Poll and widgets_003's `SetPrompt` MATCH.
- **PS2 analogue** `CB3MessageBoxComponent` (medium): Prepare(EB3MessageBoxType; text) ~
  SetPrompt(+Texts) + LayoutPrompt, Release ~ Func_CCC90. It is NOT `CB3PromptsComponent`, which is
  the bottom button-hint bar, already identified as C_vt_003AB5D0.
  - **Integrator's note:** section 6 matches CB3MessageBoxComponent's two `Prepare` overloads to
    C_vt_003AB538 by size (1056/76 bytes vs 0x4DF/0x29). That makes 538 the PS2 message box, so
    this class probably has a different PS2 ancestor, or was new on the Xbox.
- **Guess**: the centred dialog box used for every "Are you sure you want to quit?", "SIGNING
  IN...", "Leaving in N seconds", error and confirmation message. It has a title text over a
  highlight bar and 0, 1 or 2 stacked button labels, moved with up/down, and `Poll` returns the
  chosen button id. Mode 8 is a different use: the 3-flag LANGUAGE chooser at first boot.
  (confidence: high)

**Evidence**
- Call sites: SetPromptTexts 93 (through the inline `FeSetPrompt`), Func_CCC90 98, Poll 64. It is
  the generic dialog of the whole front end.
- `g_promptButtons` (0x3EBC98) is 9 `{first, second}` pairs (15 = none) that index `g_buttonTextIds`
  (0x3EBC5C): 0 "OK" (425), 1 "CANCEL" (426), 2 "RETRY" (429), 3 "CONTINUE" (286), 4 "YES" (427),
  5 "NO" (428). So the prompt kinds are:
  - 0 and 1: text only;
  - 2: OK; 3: CANCEL; 4: OK/CANCEL;
  - 5: RETRY/CANCEL; 6: RETRY/CONTINUE; 7: YES/NO;
  - 8: three icon rows (flags).
- `style` (4th arg) = the button id that starts highlighted: YES/NO callers pass 5 (NO), OK/CANCEL callers pass 1 (CANCEL), single OK passes 0.
- used by screens (title texts):
  - quit/retire/restart confirmations: C_vt_003ABEEC (282 "RESUME", 291 "Are you sure you want to
    quit?");
  - C_vt_003ABF04 and screens_026 (3 "Leaving in %1 seconds", 292 "Are you sure you want to leave?
    Not all racers have finished");
  - about 14 online screens (eatos, C_vt_003ABF34, C_vt_003ABF94, C_vt_003ABE34 ...): "SIGNING IN",
    errors;
  - headdu (2428 "Select Language").
- While the box is open (flag clear), it re-opens the hint bar C_vt_003AB5D0 (`m_w0D80`) with mask
  0x104 for 2 buttons, 4 for 1 button and 0 for none. The old mask is saved at +0x88..+0x90 and
  restored by Release.
- layout (.data 0x4077A0):
  - box pair A is `{64,112} {513,241} {320,240}`; the retry pair B is `{64,80} {513,321} {320,240}`
    (taller and starting higher). B is used when the text overlaps the first row (+0x95 = 1);
  - row pitch = icon height 32 + 2; the icon is 42 x 32 (0x4077D8); the bar edge is at 640.
  - The source calls the first pair `size` and the second `anchor`, but the arithmetic says the
    first is the top-left and the second the size.
- fields (relative to the widget):
  - +0x0C short cursor row, +0x0E short row count;
  - +0x10/+0x18 button label pointers; +0x20.. row sprites; +0x28.. icon sprites (mode 8);
  - +0x44 bar, +0x48 row last drawn, +0x50 float y of row 0, +0x5C float flash timer;
  - +0x60 bool "flag";
  - +0x80 panel, +0x84 title text box;
  - +0x94 char kind, +0x95 bool second layout.

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xCC440 | Slot0 (per-frame: rows slide in, fade out, cursor, flash) | 2089 | NONMATCHING 1723 |
| 0xCC080 | LayoutPrompt (panel, row labels or icon rows, title text box) | 959 | NONMATCHING 242 |
| 0xCBE40 | SetPromptTexts (allocs, layout twice if overlapping, hint bar) | 561 | NONMATCHING 217 |
| 0xCCC90 | Func_CCC90 = Release (frees sprites, restores hint bar) | 613 | NONMATCHING 165 |
| 0xCCF00 / 0xCCFF0 / 0xCD0A0 | PlaceLabel / PlaceIcon / MoveBar | 232 / 174 / 229 | MATCH |
| 0xCD190 / 0xCD2A0 / 0xCBDE0 | Func_CD190 (re-lay title text) / Poll / SetPrompt | 266 / 176 / 91 | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the dialog box you see for "Are you sure you want to quit?" and for the
   online "SIGNING IN..." and error boxes? Is it also the language chooser at first boot? A:
2. **[prompt kinds]** The kind byte (+0x94, 100 callers) is an enum we want to name. From the button
   pairs: 0/1 text only, 2 OK, 3 CANCEL, 4 OK+CANCEL, 5 RETRY+CANCEL, 6 RETRY+CONTINUE, 7 YES+NO, 8
   language icons. Do you remember a box with RETRY+CANCEL or RETRY+CONTINUE? No caller in our
   source uses kinds 5/6. And what is the difference between kinds 0 and 1? Both are text only;
   0 uses panel style 0x11B unless flagged. A:
   *xemu*: byte 0x550E34 while each box is up.
3. **[+0x60 flag, SetPrompt's last arg]** It is true for the "Leaving in %1 seconds" countdown
   (screens_026) and the CMask prompts. When it is true, the panel style is 0x1B and the hint bar is
   left alone. Is it a "timed / non-blocking box", with its text updated every second through
   Func_CD190? What would you call it? A:
   *xemu*: watch byte 0x550E00 while the countdown box is up (and while a normal quit box is up).
4. **[kind 8, language chooser]** Kind 8 shows 3 flag rows and returns 6+row. The game stores the
   language as 0 (English), 10 (Dutch? "HeadDu") or 5 (Spanish, "HeadSp"); 11 maps to start row 9,
   which is past the 3 rows. How many flags are on the first-boot language screen, which languages
   are they, and what is language code 11? A:
   *xemu*: word 0x550DAC = cursor row and word 0x550DAE = row count (3) on that screen.
5. **[floats inferred, not read]** kRowWindow 0.4 and the inverses 2.5 (its own and kHoldInv) are
   inferred from the arithmetic. kPromptScale 0.6, kBarEdge 640 and kBarSlide (= 0.6*40+4 = 28?)
   are set by static initialisers, and `g_promptBoxTextH` (0x570C64) reads 0 in the image. Please
   read the floats at 0x570D04, 0x570CD4, 0x570C88, 0x570CC4, 0x570C84, 0x570C8C and 0x570C64 while
   a box is open. A:
6. **[box size]** The normal box is 513 x 241 at (64,112), about 80% of the screen width, in the
   upper middle. A long message makes it 513 x 321, starting at y=80. Does a long text (e.g. the
   3393 "Leaving the game now will end this session..." box) really produce a taller box? A:
   *xemu*: byte 0x550E35 (0 normal, 1 taller layout).
7. **[hint bar]** With two buttons the bottom hint bar shows mask 0x104, with one button mask 4. Are
   these "A SELECT / B BACK"-style hints? Does the hint bar vanish for kinds 0/1 (no buttons)? A:

## 18. C_vt_003AB558: the standard VERTICAL TEXT MENU (up to 9 items, sliding highlight bar, optional "NEW" tag per item)

- **Vtable** 0x3AB558 · **instance** g_widgetMgr+0xAC4 = 0x5509F4, size 0xD8 · **source**
  src/frontend/widgets/C_vt_003AB558.cpp · **header** class in include/frontend/widgetmgr.h
- **Unmatched** 3,843 bytes in 4 of 8 functions: Slot0 0xF1410 (NONMATCHING 1894), Setup 0xF0EA0
  (291), Release 0xF1DB0 (129), MoveBar 0xF1320 (84).
- **PS2 analogue** `CB3VSelectComponent` (high; method mapping under Evidence).
- **Guess**: the left-aligned list of menu choices: text at x=84, centred on y=240, 30 px high (40
  px for the selected one), with the bar sliding under it. The pause menu, Extras, Options, cheats,
  the World Tour submenus and the online menus use it. The same widget is also the narrow
  right-hand REGION list of the World Tour screen (x=440, y=150, width 136). (confidence: high)

**Evidence**
- 33 `Setup` call sites in about 20 screens. A typical call is `Setup(84, 240, 30, 40, &list, items,
  false, width, false)`. The online ones (C_vt_003ABF34, C_vt_003AC0F0) pass `22/26, 30/34, centred
  = true`, and add their own panel sprite at +0x60 from outside.
- PS2 method mapping (sizes in bytes, PS2 / Xbox):
  - Prepare(bool; 4 floats; selection; entries) 668 / Setup 695;
  - Prepare(selection; entries) 52 / SetupDefault 39;
  - PrepareItem(int; float; bool) 220 / RefreshItem 445;
  - SetItemEnabled(int; bool) 44 / SetItemDisabled 41;
  - ForceLead(bool; bool) 144 / SetFlags 79;
  - Release 180 / Release 479;
  - Update(float) 2976 / Slot0 2444.
- items are `CMenuItem {text, enabled, highlight}` (8 bytes). The list is a `CFeListPos {pos,
  count}` shared with the screen: the screen moves `pos`, and the widget only reads it.
- RefreshItem:
  - the label colour is `g_feFade.colour[style]`, where style is 2 if `enabled`, else 1 for the
    selected item, else 0;
  - the selected item is drawn `selH` (40) high and the others `itemH` (30). Text wider than the
    menu width (`+0xC0`) is shrunk to fit;
  - if `highlight` is set, a second small sprite above the item holds text 244 "NEW" (pivot 0.5,
    1.15; 0.75 x the item height).
- Slot0:
  - while the timer +0xC4 is running (>= 0), the items slide in or out on their own (0.4 s);
  - otherwise they follow the screen transition: phase 2 slides in, 3/4 slide out but keep the
    selected item, and 5 is steady;
  - in phase 5 the root fades in over 0.4 s. A selection change plays the move sound, redraws the
    old and the new item, moves the bar and flashes the new item for 0.4 s.
- fields:
  - +0x0C list pointer, +0x10 items pointer;
  - +0x14..: 9 label sprites; +0x38..: 9 "NEW" sprites; +0x5C bar;
  - +0x60: an optional panel (the screens allocate it);
  - +0xA4 int shown selection, +0xA8 root node;
  - +0xAC float slide start x (x +- 320), +0xB0 itemH, +0xB4 the selected height (our name `gap`),
    +0xB8 y of item 0, +0xBC x, +0xC0 max text width;
  - +0xC4 float slide timer, +0xC8 float flash timer, +0xCC float root fade timer (0..0.4);
  - +0xD0 bool, +0xD1 bool (Setup's last arg), +0xD2 bool, +0xD3 bool, +0xD4 bool centred.

**Methods**
| VA | name | size | status |
|---|---|---|---|
| 0xF1410 | Slot0 (slide in/out, selection change, flash) | 2444 | NONMATCHING 1894 |
| 0xF0EA0 | Setup (9 args: x, y, itemH, selH, list, items, centred, width, flag) | 695 | NONMATCHING 291 |
| 0xF1DB0 | Release | 479 | NONMATCHING 129 |
| 0xF1320 | MoveBar | 225 | NONMATCHING 84 |
| 0xF1160 / 0xF0E70 / 0xF1F90 / 0xF1FC0 | RefreshItem / SetupDefault / SetItemDisabled / SetFlags | 445 / 39 / 41 / 79 | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the menu list on the left of the pause menu / Extras / Options / online
   menus: big white text, the selected entry bigger, a bar sliding behind it? A:
2. **[CMenuItem.enabled and the three colours]** `enabled` picks colour style 2; otherwise the
   selected item uses style 1 and the rest style 0. Is style 2 the normal available entry, with 0/1
   the greyed-out (locked) look? Or is style 2 a special highlight, e.g. gold for "new/unlocked"?
   What should the field be called instead of `enabled`? And what do the three colours look like
   (unselected, selected, third)? A:
   *xemu*: on a menu with a locked entry, read the three CVec4 colours (r,g,b,a floats) at 0x557880,
   0x557890 and 0x5578A0. Also read `items[i].enabled`: dword 0x550A04 points at the items, and the
   byte is at ptr+4+8*i.
3. **[CMenuItem.highlight]** An item with this flag gets text 244 "NEW" drawn small above it. Where
   do you see a "NEW" tag over a menu entry (e.g. Extras after unlocking something, a new online
   mail)? A:
4. **[+0xD0 bool]** screens_026 (the in-race / results menu) sets it from the screen's `m_48`. In
   phase 5 it makes the whole menu fade OUT over 0.4 s instead of in (root alpha). When is a menu
   faded out while still open: a dialog on top, a sub-screen? A:
   *xemu*: byte 0x550AC4 while the pause menu is open, then open a quit confirmation on top.
5. **[Setup last arg +0xD1 flag, `m_AC`]** When it is true, the items slide in from the right (x +
   320) instead of from the left (x - 320). Every call site we have passes false. Do any menus slide
   in from the right? A:
   *xemu*: byte 0x550AC5.
6. **[SetFlags(a,b) = PS2 ForceLead(bool, bool)]** From Slot0, while the timer +0xC4 runs:
   - `a` (+0xD2) true = slide OUT, held at the end; false = slide IN (SetFlags first redraws every
     item off-screen);
   - `b` (+0xD3) true = the selected item stays, flashes and fades while the others slide away.

   The World Tour region list (screen C_vt_003AC0D8, text 227 "SELECT REGION", items 379.. USA /
   EUROPE / FAR EAST) pokes `D2 = D3 = 1` and starts the timer when you pick a region, then later
   calls `SetFlags(false, true)`. Is the sequence: pick a region, the other entries slide away and
   the chosen one flashes, then the list slides back in with the next page (tracks / events)? A:
7. **[max items]** The widget has room for 9 labels (`sprites[18]` = 9 labels + 9 NEW tags). Does
   any menu have more than 9 entries and scroll, or is 9 the limit (cheats list, extras)? A:

## 19. C_vt_003AB4A8: framed results / list table (row bars + optional scroll arrows)

- **Vtable** 0x3AB4A8 · **instance** g_widgetMgr+0x49D0 = 0x554900, size 0x40 (only +0x0C..+0x38
  are used) · **source** src/frontend/widgets/widgets_007.cpp (0xECA20-0xED2C0), widgets_008.cpp
  (DrawFeIconRow), widgets_009.cpp (ED6C0, SetArrows) · **header** class in
  include/frontend/widgetmgr.h (`m_data[0xa8]` is an oversize placeholder)
- **Unmatched** 3,402 bytes in 7 of the 12 functions listed. ED090, SetArrows, ED680 and ED6A0
  match; Slot0 is the shared nop and Release is ED140.
- **PS2 analogue** CB3TableComponent (medium): Prepare / PrepareRowBackgrounds /
  PrepareSplitBackground / RenderCarIcon. CB3ScrollBarComponent would be the arrows.
- **Guess**: the generic table panel behind multi-line text tables: results lists, the game lists of
  the online screens, the profile stats box and the Extras goal list. It holds one text sprite for
  the whole table (a single rich-text layout, with a line count at +8), one slanted row-bar sprite
  per line and, when asked, two scroll arrows. (confidence: medium)

**Evidence**
- Builders (all in this file):
  - ECA20: panel + header strip (m_flags = 5);
  - ECB60: rows + optional arrows (m_flags 9 or 0x19);
  - ECE60: rows over a string list (0x19);
  - ED090: text + panel (flags 0..3);
  - ED6C0: lays the table out again after the text changed;
  - ED140 (= Release): frees everything;
  - SetArrows(0/1/2).
- used by screens (callers of ECB60/ED090/ED140/ECE60):
  - race results: `LayoutResultCells` (screens_008, "ROUND %1", "%1 WINS!");
  - the post-race records table (screens_026: "BEST LAP", "TOTAL TIME", "TAKEDOWNS");
  - BoardShow (screens_030: "STATUS", "BONUS");
  - crash results (online/C_vt_003ABF84: "CRASH SCORE $", "BONUSES", "MULTIPLIER", "TOTAL SCORE",
    "VEHICLES TOTALED", "COMBINED SCORE");
  - the profile stats box (online/C_vt_003AC094: "FAVORITE CAR", "DRIVER NAME", "BURNOUT POINTS",
    "CRASH DAMAGE", "TAKEDOWNS", "EVENTS COMPLETED");
  - the online lobby and game lists (ABE74, ABE7C, ABF34, ABF9C, AC0F0). The ED090 calls with
    texts like "BLOCK MAIL" are push constants, not text ids;
  - the Extras goal list, C_vt_003ABEB4 (SetArrows when the list can scroll; 25 = the last first
    row).
- ED140 (the Release) has 30+ callers across the online screens: the table is closed whenever a screen leaves.
- sprites:
  - the row bars use HudDrawBar, with a slant of 19/38 on the 32-unit grid;
  - the arrows use the "CarArrow" texture (24x12 each, uv .3125): one at the top right of row 0,
    one at the bottom of the box;
  - `g_feArrowsEnabled` (0x4A1D70) is the `a` of the last ECB60.

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xECB60 | Func_ECB60 (table with rows, optional scroll arrows) | 0x2FF | NONMATCHING 263 |
| 0xED280 | DrawFeIconBox (inline car/icon image in text, draw callback) | 0x2A4 | NONMATCHING 130 |
| 0xECE60 | Func_ECE60 (rows over a string list) | 0x222 | NONMATCHING 119 |
| 0xED6C0 | Func_ED6C0 (re-lay the row bars after text changed) | 0x1D9 | NONMATCHING 140 |
| 0xED530 | DrawFeIconRow (draw callback, widgets_008) | 0x144 | NONMATCHING 118 |
| 0xECA20 | Func_ECA20 (panel + header strip) | 0x137 | NONMATCHING 6 |
| 0xED140 | Func_ED140 (= Release) | 0x131 | NONMATCHING 25 |
| 0xED090 / 0xED8A0 / 0xED680 / 0xED6A0 | ED090, SetArrows, SizeFeIconRow, SizeFeIconBox | small | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the translucent table/list panel behind the results tables, the online
   game lists and the profile stats box (and not a message box)? A:
2. **`m_flags` (+0x30)** bits:
   - 1 = backing panel;
   - 2 = the panel hugs the text rect;
   - 4 = a header strip below the first line (ECA20);
   - 8 = one row-bar sprite per line;
   - 0x10 = the first line (the heading) has no bar.

   The values used are 5, 9, 0x19 and 0..3. Does a results table have a heading line (column
   titles) drawn without its own row bar, with a bar for every row under it? A:
   *xemu*: dword 0x554930 while a results table is up (0x19 = headed table, 9 = headless).
3. **Row bars**: white slanted parallelogram bars (ratio 19:38) behind every row, drawn by
   HudDrawBar. Is that what the rows of the results tables look like? A:
4. **Scroll arrows (`m_arrow0/1` +0x34/+0x38, `g_feArrowsEnabled` 0x4A1D70)**: two "CarArrow"
   arrows, at the top right and the bottom of the box, dimmed at either end: SetArrows(1) lights the
   top one, (2) the bottom one, (0) both. Do they appear only on scrollable lists, e.g. the Extras
   goal list with 20+ entries? A:
   *xemu*: dword 0x4A1D70 (1 when arrows are shown) on the Extras goal screen vs a normal results screen.
5. **+0x1C (int) and +0x18 (sprite array)**: `Raw<int>(0x1C)` holds either a row count (ECE60:
   `rows`) or a pointer to the first panel. +0x18 points at an array of per-row sprites that the
   calling screen owns. Is "rows" the number of visible rows (e.g. 12 on the game list)? A:
6. **ECB60 parameter `flag`** (bool): it selects 0x19 instead of 9, so the first bar starts at row 0
   rather than row 1. Which screens show a table whose first line is NOT a heading (crash results?
   the profile box?)? A:
7. **Inline icons**: DrawFeIconBox / DrawFeIconRow draw car pictures inside the table text (COMPCAR1
   is the fallback). Where do car pictures appear inside a table: result rows, the profile's
   "FAVORITE CAR", the online player lists? A:
8. **Row-count variants**: ECA20 (header strip, flags=5) is only reached from the online screens
   ABF34 (lobby), AC0F0 and ABF9C (settings/leaderboards, "TOP 100"). Is it the two-part panel
   (title strip + body) of those screens? A:

## 20. C_vt_003AB588: the SCROLLING list picker (cursor row in the middle, rows above/below fade out, up/down arrows) of the online and picker screens

- **Vtable** 0x3AB588 · **instance** g_widgetMgr+0xC8C = 0x550BBC, size 0x5C · **source**
  src/frontend/widgets/C_vt_003AB588.cpp · **header** class in include/frontend/widgetmgr.h (`m_data[0x50]`, every field is `Raw<>(off)` in the source)
- **Unmatched** 3,377 bytes in 5 of 6 functions: Setup 0xE2D80 (NONMATCHING 547), Slot0 0xE33B0
  (784), Func_E3140 (120), Func_E3980 (93), MoveBar 0xE32F0 (22). Only Init 0xE2D30 MATCHes.
- **PS2 analogue** `CB3ScrollVSelectComponent` (medium-high). Sizes, PS2 / Xbox:
  - Prepare 1084 / Setup 945;
  - PrepareItem(int) 344 / Func_E3140 415;
  - Update 1912 / Slot0 1463;
  - Release 216 / Func_E3980 366;
  - Construct 76 / Init 73.
- **Guess**: a vertical list that scrolls under a FIXED cursor row. The selected entry is drawn big
  (40 px) in the middle row, the rows above and below get dimmer with distance, there is an up
  arrow above and a down arrow below, and a bar slides behind the cursor row. It is used for long
  lists: the online LOBBY SELECT list, the RECORDS categories, SELECT GAMERTAG, the FRIENDS and EA
  persona lists, and the numbered vehicle/junction picker. (confidence: medium-high; the PS2 name
  and the 7-row cursor-in-the-middle shape agree)

**Evidence**
- `Setup(list, items)` call sites and their screen titles:
  - C_vt_003AC08C: 108 "LOBBY SELECT", 111 "RETRIEVING LIST OF GAMES FROM EA", 116 "NO GAMES FOUND";
  - C_vt_003ABDEC: 643 "RECORDS", with 647 "WORLD'S TOP DRIVERS", 648 "CRASH MASTERS", 650
    "AGGRESSIVE ONLINE RACERS", 653 "LONGEST ONCOMING", 654 "LONGEST DRIFT";
  - C_vt_003ABE34: 118 "SELECT GAMERTAG", 87 "CREATE NEW ACCOUNT", 141 "MANAGE ACCOUNTS";
  - C_vt_003ABEBC (screens/): 715 "Random", a numbered list "n. <vehicle>", 344 "JUNCTION
    SELECTION", 2852 "SELECT JUNCTION %1".

  C_vt_003ABF94 (26 "FRIENDS") and C_vt_003ABFAC (1035 "SELECT EA PERSONA") do NOT call Setup.
  They repeat its body inline with 5 rows, centre row 2, pivot x 0.5 (centred text) and different x
  constants (0x571968, 0x571920).
- Setup: 7 rows (`+0x58`), cursor row 3 (`+0x59`), row sprites at +0x14.., arrows +0x30/+0x34, bar +0x38; row pitch `g_fe_5718AC` (0x5718AC), width = screen width - 30 - 64.
- Func_E3140(row): `delta = row - centreRow` and item = list[pos + delta] (a blank " " outside the
  list). The colour depends on |delta|:
  - 0: the selected colour (0x557890), 40 px high;
  - 1: normal;
  - 2: normal x CVec4 0x408310;
  - 3: normal x CVec4 0x408320.

  The text is shrunk to the width at +0x50.
- Slot0:
  - phase 2 slides the rows in with a stagger; 3/4 slide them out (3 keeps and flashes the
    selected row);
  - phase 5 redraws all rows when `list->pos` changed (with the move sound, except on the first
    draw), then flashes the cursor row for a fraction of a second;
  - the up arrow takes the highlight colour when pos == 0, the down arrow when pos == count-1.
- fields:
  - +0x0C list pointer, +0x10 items pointer;
  - +0x14..: the 7 row sprites; +0x30 up arrow, +0x34 down arrow, +0x38 bar;
  - +0x3C last drawn pos;
  - floats: +0x40 y of row 0, +0x44 x of the rows, +0x48 x of the arrows, +0x4C pivot x (0 left,
    0.5 centred), +0x50 max text width, +0x54 flash timer;
  - +0x58 char row count, +0x59 signed char cursor row;
  - +0x5A bool: every site in our source sets it to false.

**Methods**
| VA | name | size | status |
|---|---|---|---|
| 0xE33B0 | Slot0 | 1463 | NONMATCHING 784 |
| 0xE2D80 | Setup | 945 | NONMATCHING 547 |
| 0xE3140 | Func_E3140 (redraw row) | 415 | NONMATCHING 120 |
| 0xE3980 | Func_E3980 (free sprites) | 366 | NONMATCHING 93 |
| 0xE32F0 | MoveBar | 188 | NONMATCHING 22 |
| 0xE2D30 | Init | 73 | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the list with a big highlighted entry in the middle, smaller and dimmer
   entries above and below it, and a small arrow above and below the list (e.g. Online > LOBBY
   SELECT, RECORDS, FRIENDS)? Which of those screens scroll like that? And which one is the
   numbered "1. <vehicle name>" list (C_vt_003ABEBC)? A:
2. **[row counts]** Setup builds 7 visible rows with the cursor on row 3, so 3 dimmer rows on each
   side. The inline copies in FRIENDS (C_vt_003ABF94) and EA PERSONA (C_vt_003ABFAC) use 5 rows,
   the cursor on row 2, and centred text. Count the rows, including the dim ones, on LOBBY SELECT /
   SELECT GAMERTAG and on FRIENDS: is it 7 and 5? A:
   *xemu*: byte 0x550C14 (row count) and byte 0x550C15 (cursor row) while each screen is open.
3. **[fade with distance]** The rows are tinted: the selected row in the selected colour, rows +-1
   normal, and rows +-2 and +-3 multiplied by two colours (the CVec4 at 0x408310 / 0x408320, both
   1.0,... in the image). Do you see the rows getting dimmer 1 -> 2 -> 3 steps away? If you can,
   read the two CVec4 at 0x408310 and 0x408320. A:
4. **[arrows]** The up arrow takes the highlight colour when the cursor is on the first entry, the
   down arrow when it is on the last. Does a lit or differently coloured arrow mean "you cannot
   scroll further this way", or the opposite? A:
5. **[+0x5A bool]** It switches Func_E3140 to "no dimming with distance; enabled entries take the
   highlight colour", but every call site writes false. Is there any list (friends? gamertags?)
   where all rows keep the same brightness and some entries are coloured? A:
   *xemu*: byte 0x550C16 on those screens.
6. **[layout floats]** The geometry is set at run time (it reads 0 in the image). Please read these
   floats:
   - 0x5718AC (row pitch), 0x5718C4 (default text height);
   - 0x57191C (row x), 0x5718E0 (arrow x), 0x57190C (arrow offset);
   - 0x571970 (list centre y), 0x571890 (screen width);
   - 0x571950 and 0x5718C8 (bar);
   - 0x571940 and 0x5718B4 (slide window and its inverse);
   - 0x5718C0 and 0x571888 (flash length and scale).

   A:

## 21. C_vt_003AB578: the TOP SPEED / WEIGHT stat bars under the car on the SELECT CAR screen

- **Vtable** 0x3AB578 · **instance** g_widgetMgr+0x6428 = 0x556358, size 0x40 · **source**
  src/frontend/widgets/C_vt_003AB578.cpp (also holds `CFeLobby::SlotIndex` 0xBEB10, which is not a member of this widget) ·
  **header** include/frontend/C_vt_003AB578.h
- **Unmatched** 3,240 bytes in 3 of 8 functions: Open 0xBEC10 (NONMATCHING 1595), Release 0xBF860
  (NONMATCHING 8) and FUN_0BF650 0xBF650 (not decompiled). Init, RefreshTargets, Update, Slot0 and
  SlotIndex MATCH.
- **PS2 analogue** none clear. The nearest is the stat panel inside `CB3CarViewComponent`; nothing
  reaches medium.
- **Guess**: two small stat meters that ease to the highlighted car's values. They are the labels
  "TOP SPEED" (text 366) and "WEIGHT" (text 368), each with a 10-step bar made from the "CarArrow"
  texture under it, in the bottom-right strip of the car-selection screen (screen C_vt_003AC044,
  362 "SELECT CAR"). (confidence: medium-high on the screen, high that it is two stat bars; what the
  bar looks like on screen is unverified)

**Evidence**
- the only opener is `OpenCarShow` 0x717B0 (screen C_vt_003AC044, 362 "SELECT CAR", 2510 "%1 SELECT CAR") with `Open(carId != 0)`.
- Open builds:
  - a clip root node at (0,384), 640 x 32, on its three layers;
  - per stat, a label text (small font, 20 px high) at `(256 + 384*cx, 384 + 32*cy)`, with
    `g_carCursorPos` = {0.481, 0} and {0.789, 0}: so x = 441 and 559, y = 384, centred;
  - per stat, two "CarArrow" images of 96 x 12.8 px (0.25*384 by 0.4*32) at (256 + 384*cx, 408): a
    dim copy (0.3 grey, layer +1: the empty track) and a white copy (layer +2: the fill).
- Update: each bar's value `m_cur` eases towards `m_target` at 3 per second (minimum 0.1 when
  falling). It is then quantised to tenths, `(int)((v + 0.0001) * 10) * 0.1`, and sets the white
  image's width (96 * v) and its texture window. That makes a TEN-step bar.
- RefreshTargets:
  - target[0] = clamp((m_w60C0.m_phys[slot][1] - 140) / 65, 0.1, 1): the per-slot 'boost speed',
    140..205;
  - target[1] = clamp((m_phys[slot][0] - 500) * 0.0005, 0.1, 1): the 'mass', 500..2500;
  - both are 0.1 when no car is selected (slot -1) or when `m_a4 == 1`.
  - `m_phys` is at 0x556000 (C_vt_003AB4E8 at 0x555FF0 + 0x10).
- visibility:
  - `m_want` (+0x3C) is set when the lobby entry's `flag == 0` for the highlighted entry. That is
    the second group of 20 entries when the lobby kind is 4, and in the in-race states 3/4;
  - the bars show only when `m_want && !m_3e`, where `m_3e` is Open's argument;
  - the three layers are switched on and off together (state 0 only).
- the strip also holds GRIP (text 367 "GRIP" is next to 366/368 in the bank) but no code of this widget draws it.
- fields:
  - +0x0C `m_a[2]`: the dim images (layer+1);
  - +0x14 `m_sprites[2]`: the white images (layer+2);
  - +0x1C `m_b[2]`: the label texts (layer);
  - +0x24 `m_cur[2]`, +0x2C `m_target[2]`;
  - +0x34 root, +0x38 clip root;
  - +0x3C `m_want`, +0x3D `m_shown`, +0x3E `m_3e`.

**Methods**
| VA | name | size | status |
|---|---|---|---|
| 0xBEC10 | Open | 2211 | NONMATCHING 1595 |
| 0xBF650 | FUN_0BF650 (unknown; reads the same 0x406A30 tune block; 404 B) | 404 | not decompiled |
| 0xBF860 | Release | 625 | NONMATCHING 8 |
| 0xBF4C0 / 0xBF5F0 / 0xBF7F0 | RefreshTargets / Update / Slot0 | 291 / 96 / 106 | MATCH |
| 0xBEB80 / 0xBEB10 | Init / CFeLobby::SlotIndex | 138 / 107 | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** On the SELECT CAR screen, do two stat labels, "TOP SPEED" and "WEIGHT", appear at
   the bottom right (about x = 440 and 560, y = 384), each with a small bar under it that grows or
   shrinks when you change car? A:
2. **[GRIP and the third stat]** Text 367 "GRIP" exists next to TOP SPEED and WEIGHT. Is a GRIP bar
   shown anywhere (this screen, the car show, a garage), and by which widget? Or was it cut? A:
3. **[which value is which]** The reading: the bar under TOP SPEED is the slot's `m_phys[1]`
   (140..205), and the bar under WEIGHT is `m_phys[0]` (500..2500, probably kg). Is a heavier car a
   longer WEIGHT bar, and a faster car a longer TOP SPEED bar? Are 140 and 500 the values of the
   slowest and lightest cars in the game? If so, `m_phys` becomes {mass, topSpeed}. A:
   *xemu*: floats 0x556000 (slot 0 [0]), 0x556004 ([1]), 0x556008, 0x55600C (slot 1) while stepping through cars, next to the bar length.
4. **[10 steps]** The bar is quantised to tenths. Does it look like 10 notches or chevrons that
   light up one by one, rather than a smooth bar? A:
5. **[when are the bars hidden]** They show only for entries whose lobby flag is 0 (`m_want`,
   0x556394), and never after `Open(b = true)` (`m_3e`, 0x556396; b means the car-select entry has
   a preset vehicle id). Which entries hide the bars: a locked car, the "Random"/empty slot, the
   opponent's car? And when do you get `b = true`? A:
   *xemu*: bytes 0x556394, 0x556395, 0x556396 while moving over locked / unlocked cars.
6. **[CFeLobby::SlotIndex, +0x08 `index`]** It returns `index % player.count` (0 in the in-race
   states). Is it the variant/colour of the selected car, changed with left/right? Should it be
   called `colourIndex`? A:

## 22. C_vt_003AB518: the END-CREDITS crawl (706 scripted text lines scrolling up over the ending movie)

- **Vtable** 0x3AB518 · **instance** g_widgetMgr+0x7580 = 0x5574B0, size 0xB4 · **source**
  src/frontend/widgets/C_vt_003AB518.cpp · **header** class in include/frontend/widgetmgr.h (`m_data[0xa8]`, the real layout is the local struct `C518Data`)
- **Unmatched** 3,023 bytes in 5 of 9 functions: Func_C36F0 0xC36F0 (NONMATCHING 450), Func_C3E90
  0xC3E90 (107), Func_C3370 0xC3370 (220), Func_C3D00 0xC3D00 (125), Release 0xC3620 (4). Slot0,
  IsDone, NextSprite and FeCentreNodes MATCH.
- **PS2 analogue** none (there is no credits component in the PS2 class list).
- **Guess**: the scrolling credits: "A Criterion Games Production / in association with Electronic
  Arts / Criterion Games / Head of Criterion Games - Fiona Sperry ... EA STUDIO TEAM ... QUALITY
  ASSURANCE ... song credits ... Dedicated to ... So close no matter how far". It can be preceded
  by the preface "CONGRATULATIONS - YOU HAVE COMPLETED THE BURNOUT RACE AND CRASH TOURS WITH ALL
  GOLD MEDALS". (confidence: high)

**Evidence**
- table `g_c518Table` (0x3EB150): 706 entries of `{text id, style}` (0x2C2, the end test in
  Func_C3E90).
  - Entries 0-2: 905 "CONGRATULATIONS", 3131 "YOU HAVE COMPLETED THE BURNOUT RACE", 3132 "AND CRASH
    TOURS WITH ALL GOLD MEDALS".
  - Entry 3: 3984 (0xF90 = "no text"), which draws the 400 x 100 banner image.
  - Entries 4-6: 3394 "A Criterion Games Production", 3395 "in association with Electronic Arts",
    3396 "Criterion Games".
  - Then names and roles (3267 "Head of Criterion Games", 3268 "Fiona Sperry"), 3421 "EA STUDIO
    TEAM", the QA lists, 3625 "SATELLITE IMAGERY", the songs ("Fall Apart", "Always You",
    "Orpheus"...) and 3628 "Dedicated to".
  - It ends with 3631 "So close no matter how far...".
- `style & 0xFF` is the line kind (with its count in the table):
  - 0 x121: names;
  - 1 x28: job titles;
  - 2 x1: "EA STUDIO TEAM";
  - 3 x1: "Criterion Games";
  - 4 x226: name lists;
  - 5 x11: section headings such as "QUALITY ASSURANCE MANAGEMENT";
  - 6 x268: small print ("Performed by ...", "Written by ...", copyright);
  - 7 x45: quoted song titles;
  - 8: "CONGRATULATIONS"; 9 x2: the preface lines;
  - 10: the banner image;
  - 11: the last dedication line.

  `g_c518Heights` (0x396384) gives the height per kind: 28 28 36 48 25 25 22 22 40 28 120 24 px.
  `g_c518Colours` (0x3963B4) picks a g_feFade colour per kind: 1, 3, 3, 3, 1, 3, 1, 3, 0x11, 0x11,
  0x11, 0.
- extra gap after a line (Func_C3D00): kind 1 +20, kind 2 +60, kind 3 +120, kind 5 +16, kind 7 +10
  px. The style flags:
  - 0x100 / 0x200 add a full 320 px;
  - 0x2000 doubles the height;
  - 0x400 (129 entries) pairs the line with the next one and centres the two around the middle of
    the screen with a 16 px gutter (FeCentreNodes);
  - 0x1000 sets the scroll speed to 70 px/s, 0x8000 to 90 px/s (e.g. 3471 "EUROPEAN CERTIFICATION
    GROUP").
- timing: `Slot0` runs Func_C36F0, then eases the speed `value` (+0xA4) to `target` (+0xA8).
  - State 0 scrolls the 32 cached sprites up by `value*dt`. When the wait `m_9C` is over, it lays
    out the next line (`Func_C3D00`). At the end of the table it waits 160/speed seconds.
  - State 1 waits 3 s, state 2 fades all sprites out in 1 s, and state 3 waits 0.1 s.
  - Then `IsDone()` (state 3 and timer 0) lets the movie screen C_vt_003ABEFC (phase 2) finish.
- opened by the movie screens:
  - `Func_C3370(false)` from the flow: flow_003 FlowStepA/C, the `m_keepMusic` movie, movie index 2;
  - `Func_C3370(true)` from flow_007, and from `CMovieScreen::Play` when its flag byte is set.

  `flag` sets the start index +0x94 to 3, so it SKIPS the three preface lines.
- fields:
  - +0x0C: a ring of 32 sprites (index `counter % 32`); +0x8C current sprite; +0x90 root clip node;
  - +0x94 table index (-1 = finished), +0x98 counter;
  - floats: +0x9C wait before the next line, +0xA0 end timer (-1 = unused), +0xA4 speed, +0xA8
    target speed;
  - +0xAC state 0..3.

**Methods**
| VA | name | size | status |
|---|---|---|---|
| 0xC36F0 | Func_C36F0 (per-frame state machine) | 1383 | NONMATCHING 450 |
| 0xC3E90 | Func_C3E90 (lay out line `id` of kind `style` in the next sprite) | 560 | NONMATCHING 107 |
| 0xC3370 | Func_C3370 (open/reset; flag skips the preface) | 479 | NONMATCHING 220 |
| 0xC3D00 | Func_C3D00 (work out the next line's height and the wait) | 397 | NONMATCHING 125 |
| 0xC3620 | Release | 204 | NONMATCHING 4 |
| 0xC3550 / 0xC3C70 / 0xC3CA0 / 0xC40C0 | Slot0 / IsDone / NextSprite / FeCentreNodes | 194 / 39 / 82 / 162 | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the credits roll that plays over the ending movie (and from Extras >
   Credits)? Which image appears after the first lines (the 400 x 100 banner, entry 3): the Burnout
   3 logo, the Criterion logo? Where does it come from? A:
2. **[flag = skip preface]** `Func_C3370(true)` starts at entry 3, without "CONGRATULATIONS ... ALL
   GOLD MEDALS". Does the roll that starts right after beating the game show the CONGRATULATIONS
   text first, while the one started from the Extras menu goes straight to the banner? A:
   *xemu*: dword 0x557544 (table index) right after the credits start: 0 or 3.
3. **[line kinds, enum]** Please confirm the look of the 12 kinds so they can be named:
   - 0: a person's name (white, 28 px);
   - 1: a job title (28 px, another colour, gap after);
   - 2: a company heading, "EA STUDIO TEAM" (36 px);
   - 3: the big "Criterion Games" (48 px);
   - 4: names in team lists (25 px);
   - 5: a section heading (25 px, e.g. "QUALITY ASSURANCE MANAGEMENT");
   - 6: small print (22 px);
   - 7: a song title (22 px, in quotes);
   - 11: the final "So close no matter how far" line.

   Which are wrong? A:
4. **[two-column lines, flag 0x400]** 129 entries pair a line with the next one around the centre
   of the screen: the first ends 16 px left of the middle and the second starts 16 px right of it.
   In the credits, is that "ROLE | NAME" in two columns? Which side is the role? A:
5. **[scroll speed]** The normal speed is 70 px/s, and 90 px/s after some lines (e.g. "EUROPEAN
   CERTIFICATION GROUP", a QA list). Does the crawl speed up during the QA lists, or in any other
   part? A:
   *xemu*: float 0x557554 over time (70 or 90).
6. **[end]** After the last line the roll holds about 2 s, waits 3 s, fades all text out over 1 s
   and ends; the movie screen waits for it (`IsDone`). Is the last thing on screen the dedication,
   alone, before the fade? That is "Dedicated to ...", then the closing line 3631 "So close no
   matter how far...", a kind-11 line with the 320 px gap flag. A:

## 23. C_vt_003AB478: the REWARD CAPTION over the reward movies ("CONGRATULATIONS" + two message lines [+ car name "UNLOCKED!"])

- **Vtable** 0x3AB478 · **instance** g_widgetMgr+0x6868 = 0x556798, size 0x88 · **source**
  src/frontend/widgets/C_vt_003AB478.cpp · **header** include/frontend/C_vt_003AB478.h
- **Unmatched** 2,826 bytes in 4 of 6 functions:
  - Layout 0xB9180 (NONMATCHING 210), Func_B8BC0 0xB8BC0 (395), Setup 0xB8850 (50);
  - FUN_0B8DA0 0xB8DA0, 935 bytes, not decompiled. It is the tail of Func_B8BC0's code: the
    "UNLOCKED!" and car-name part.

  Slot0, Release and Init MATCH.
- **PS2 analogue** `CB3RewardImageComponent` (medium-low: it has PrepareStrings /
  GetUnlockedRewardString, but no size match).
- **Guess**: the text caption shown over the reward movies and screens after you earn something. It
  shows a big "CONGRATULATIONS" with a two-line message below ("YOU WON A TAKEDOWN TROPHY!", "YOU
  GOT A NEW SNAPSHOT FOR YOUR PHOTO ALBUM!", "A NEW CAR HAS BEEN DELIVERED TO YOUR GARAGE" ...),
  fading and pulsing in with sounds. For a new car it adds the car's name and an "UNLOCKED!" label.
  (confidence: medium-high)

**Evidence**
- `Setup(mode, arg)` opens it. It is called from:
  - flow_003, the post-event movie flow: modes 8, 9, 0xB;
  - C_vt_003ABFEC `CMovieScreen::Play`: mode `a`;
  - moviegains `CCarUnlockScreen::Show`: mode 7, arg = car index.

  `Func_B8BC0` builds the sprites, and `Layout` animates them. Slot0 calls Layout only in mode 7, or
  while the loader state `g_fe_4D4244` (g_feLoader+0x23C) is 0x17.
- text ids per mode (the Func_B8BC0 switch). Text 905 "CONGRATULATIONS" is always the first line,
  at (320,180), 40 px; line 1 is at (320,220), 24 px; line 2 is 26 px below it.
  - 1: 2866 "YOU WON A TAKEDOWN TROPHY!";
  - 2: 2867 "YOU GOT A NEW SNAPSHOT" / 2868 "FOR YOUR PHOTO ALBUM!";
  - 3: table 0x395710[arg]: 2871/2872 "YOU'RE INVITED TO A SPECIAL EVENT / IN THE USA", 2873/2874
    "... IN EUROPE", 2875/2876 "... IN THE FAR EAST";
  - 4: 2863 "YOU COLLECTED A" / 2864 "SPECIAL EVENT POSTCARD!";
  - 5: 2865 "YOUR CRASH MADE HEADLINE NEWS!";
  - 7: 2869 "A NEW CAR HAS BEEN DELIVERED" / 2870 "TO YOUR GARAGE", plus the car name
    `g_carTextIds[arg]` (1258 "UNKNOWN TRACK" when arg < 0);
  - 8: table 0x395728[arg]: 3126 "YOU HAVE COMPLETED THE BURNOUT RACE TOUR" / 3127 "... CRASH
    TOUR";
  - 9 and 10: 3233 "YOU HAVE UNLOCKED A NEW EVENT" / 3234 "ON ANOTHER CONTINENT";
  - 11: 3120.. "YOU HAVE COMPLETED THE FIRST/SECOND/THIRD LAP" + "OF THE BURNOUT CRASH TOUR" (arg
    3: 3231 "FOURTH LAP" / 3232);
  - mode 6 is not handled.
- BUG in our source: for the car case `Func_B8BC0` loads `strings[0xAA6]` ("GET BRONZE IN RIVIERA
  BURNING LAP TO UNLOCK THIS EVENT."). The game code at 0xB905A loads `strings[0xB26]` = 2854
  "UNLOCKED!", as the not-decompiled tail FUN_0B8DA0 shows.
- Setup tuning:
  - element start times come from the floats `g_trailDefs[6]` (0x419188): `{1.0, 1.5, 1.5, 0, 0}`
    in modes other than 7, `{0.5, 1.0, 1.0, 0, 0}` in mode 7;
  - fade-in durations are 0.3 0.3 0.3 0.25 0.6 s (0x3956E0);
  - fade-out starts `{2.5, 2.0, 2.0, -1, -1}` after each element's start;
  - `+0x74` = 1.0 (or `g_fe_56FCA4` in mode 7): once `m_time` passes it, the "A" hint is added to
    the hint bar (moviegains).
- Layout per element:
  - 0 and 3 fade in with the sound `g_sfx.Play(channelB, 0xB9A33E7654300000, 0.7)`;
  - 1 and 2 pulse in size (sine, +-5%) with sound 0x1423F0;
  - 4 (the car name) with sound 0x142420.
- fields:
  - +0x0C: 5 sprites (0 CONGRATULATIONS, 1 line 1, 2 line 2, 3 the "UNLOCKED!" label, 4 the car
    name);
  - +0x20: 5 played-sound flags;
  - +0x28/+0x30: the base positions, and +0x38/+0x40 the base sizes, of lines 1 and 2;
  - floats: +0x48 start[5], +0x5C end[5], +0x70 time, +0x74 hold time;
  - +0x78 int arg, +0x7C int mode;
  - +0x65 bool (false) and +0x66/+0x67 bools (true), set by Init; we don't use them.

**Methods**
| VA | name | size | status |
|---|---|---|---|
| 0xB9180 | Layout (animate the 5 elements) | 1031 | NONMATCHING 210 |
| 0xB8DA0 | FUN_0B8DA0 (tail of the sprite builder: "UNLOCKED!" + car name) | 935 | not decompiled |
| 0xB8BC0 | Func_B8BC0 (build sprites for the mode) | 474 | NONMATCHING 395 |
| 0xB8850 | Setup(mode, arg) | 386 | NONMATCHING 50 |
| 0xB8A10 / 0xB89E0 / 0xB95B0 | Release / Slot0 / Init | 422 / 43 / 97 | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** After you finish an event or unlock something, does a movie play with
   "CONGRATULATIONS" and a two-line message underneath ("YOU WON A TAKEDOWN TROPHY!", "A NEW CAR HAS
   BEEN DELIVERED TO YOUR GARAGE"...)? Is that this caption? A:
2. **[mode enum]** The modes:
   - 1 takedown trophy;
   - 2 new snapshot;
   - 3 special-event invitation (arg 0/1/2 = USA/EUROPE/FAR EAST);
   - 4 postcard;
   - 5 headline news;
   - 7 car delivered (arg = car index);
   - 8 tour completed (arg 0 = race tour, 1 = crash tour);
   - 9 and 10 new event on another continent;
   - 11 crash-tour lap N completed.

   Mode 6 is missing from the code: do you know of a sixth reward (e.g. a medal or rival-car
   message)? And how do 9 and 10 differ, given they show the same text? A:
   *xemu*: dword 0x556814 (mode) and 0x556810 (arg) while each reward movie plays.
3. **[car delivery layout]** For mode 7, the car name and the "UNLOCKED!" label go to anchors
   (0,380) and (0,330) with pivot (1,1), apparently the lower right. (Our source loads the wrong
   text for the label; see the bug above.) Where on screen are the car's name and the "UNLOCKED!"
   label, which is on top, and is the name drawn larger or in a colour? A:
4. **[timing]** Is this the sequence?
   - CONGRATULATIONS pops in after about 1 s, with a sound;
   - the two lines pulse in 0.5 s later;
   - everything fades out about 2 s later. In mode 7 the times are 0.5 s / 1.0 s, and the car name
     stays;
   - the "A" button hint appears only after about 1 s.

   If you can, also read the floats 0x56FCA4 (hold time in mode 7) and 0x56FCA0 (flash scale of
   lines 0/3). A:
5. **[loader state 0x17]** In modes other than 7, `Layout` runs only while dword 0x4D4244
   (g_feLoader+0x23C) equals 0x17. Is 0x17 "a movie is playing", with 0x18 the state after it? The
   name candidate is `LOADER_STATE_MOVIE`. A:
   *xemu*: dword 0x4D4244 before / during / after the reward movie.

## 24. C_vt_003AB5C8: "MEDALS AWARDED" panel of the PROGRESS screen (3 rows x 3 columns: Total / Race / Crash)

- **Vtable** 0x3AB5C8 · **instance** g_widgetMgr+0x6548 = 0x556478, size 0xD8 · **source**
  src/frontend/widgets/C_vt_003AB5C8.cpp · **header** include/frontend/C_vt_003AB5C8.h
- **Unmatched** 2,787 bytes in 4 of 8 functions: LayoutMeters 0xD2D50, Layout 0xD3060 and Open
  0xD3590 are NONMATCHING. BuildPanel, FreeSprites, Release and SetValue MATCH.
- **PS2 analogue** none found (no medals/progress component in the PS2 list).
- **Guess**: the right-hand panel of the **PROGRESS** screen (screen C_vt_003ABF44, text 431
  "PROGRESS", 1775 "CHECK HOW FAR YOU HAVE PROGRESSED THROUGH THE WORLD"). It is titled "MEDALS
  AWARDED" and shows, for each of 3 rows, a meter bar plus "earned/total" for the tab chosen in the
  menu (RACE / CRASH / TOTAL). (confidence: high on the screen, medium on the row meaning)

**Evidence**
- text ids: 2475 "MEDALS AWARDED" (the panel title, BuildPanel 0xD2C40).
- The screen C_vt_003ABF44 (Show 0x80290) builds the menu items 2535 "RACE", 2536 "CRASH", 2537
  "TOTAL" and 437 "STATS". It calls `m_w6548.Open(1)`, then for each cursor item FreeSprites,
  m_current and Layout:
  - item 0 (RACE) sets m_current = 1;
  - item 1 (CRASH) sets 2;
  - item 2 (TOTAL) sets 0;
  - item 3 (STATS) shows no tab.

  So column 0 = TOTAL, 1 = RACE, 2 = CRASH.
- used by screens: C_vt_003ABF44 only. It uses +0x00 and +0xD4 (= m_current), Open, FreeSprites,
  Layout and SetValue; its Slot0 (0x804D0) calls SetValue.
- data: Open (0xD3590) builds nine string pairs from the tables at 0x44D170 (column 0, stride
  0x14) and 0x44D1C8 (columns 1/2):
  - the label is `a+b+c` (a number) and the value `/d` (e.g. "12/36");
  - numbers go through IntToWStr, with a minus sign when negative;
  - the tables are zero in the image: game code fills them at run time, not this TU.
- layout:
  - the panel is 368 x 240 at (240, 96) (0x571154/130/9C/170), the title at (0, 76);
  - each row has a meter (CFeSpriteSetup::SetupMeter c,b,a,rest), three bars 95 wide, and a label
    + value text pair;
  - the rows are at g_meterPosY[3] (0x5711FC), the columns at g_meterPosX[3] (0x571208).

**Methods**
| VA | name | size | status |
|---|---|---|---|
| 0xD3060 | Layout | 1314 | NONMATCHING 596 |
| 0xD2D50 | LayoutMeters | 777 | NONMATCHING 382 |
| 0xD3590 | Open | 696 | NONMATCHING 213 |
| 0xD3860 | FreeSprites | 530 | MATCH |
| 0xD2C40 | BuildPanel | 258 | MATCH |
| 0xD3AD0 / 0xD3A80 | SetValue / Release | 30 / 76 | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)

1. **[identity]** Is this the "MEDALS AWARDED" box on STATS > PROGRESS (menu RACE / CRASH / TOTAL / STATS)? A:
2. **[rows]** What are the 3 rows (meter + "n/total")? The three regions (USA / Europe / Far East),
   the three medals (gold / silver / bronze), or something else? The per-row sprites (`m_a/m_b/...`)
   get renamed to match. A:
3. **[cell fields a, b, c, d]** Each cell holds five ints `a, b, c, d, e`: at 0x44D170 + row*0x14
   for column 0, and at 0x44D1C8 + row*0x28 + (col-1)*0x14 for columns 1/2. The label shows a+b+c
   and the value "/d"; the meter has three coloured parts, c, b and a, plus the remainder d-a-b-c.
   Are a, b, c the gold, silver and bronze medals (or finished/won/perfect), and d the total
   available? A:
   *xemu*: open PROGRESS, read the dwords at 0x44D170.. (15 ints for column 0) and compare with the numbers drawn.
4. **[+0xD4 `m_current` (0x55654C)]** Is it 0 = TOTAL, 1 = RACE, 2 = CRASH, as above? The screen's
   cursor 0 (RACE) selects 1. A:
   *xemu*: watch dword 0x55654C while moving the cursor on RACE / CRASH / TOTAL.
5. **[panel position]** The box is 368 x 240 at (240, 96), the right half of the screen next to the
   menu. Does that match what you see? A:
6. **[STATS]** The fourth menu item (STATS, text 437) frees the sprites and shows no medal tab. Does
   it open another screen with different content instead of the panel? A:

## 25. C_vt_003AB540: online lobby chat / message log (10-row text box)

- **Vtable** 0x3AB540 · **instance** g_widgetMgr+0x4160 = 0x554090, size 0x870 · **source**
  src/frontend/widgets/C_vt_003AB540.cpp (0xC1630-0xC2360) · **header** include/frontend/C_vt_003AB540.h (`m_0C[0x854]` is hiding most fields)
- **Unmatched** 2,586 bytes in 4 of 6 functions (C1630, C1BD0, C1ED0, C21F0; C1970 and Release match)
- **PS2 analogue** CB3ChatDisplayComponent (high): SetOrientation(EB3ChatDisplayOrientation) =
  Func_C1630(style); Prepare = Func_C1970/C1BD0; AddNewMessage(name, text) = Func_C1ED0;
  CheckTextLengths(int) = Func_C21F0; Release.
- **Guess**: the scrolling chat/status log of the online lobby and in-room screens: a name column
  and a text column, ten lines, with long lines wrapped. (confidence: high)

**Evidence**
- callers:
  - `COnlineScreen3ABF34::Open` (the lobby; text 936 "Welcome to game %1"). It calls
    Func_C1970(2) when you are the host and connected, Func_C1970(3) otherwise;
  - `COnlineScreen3ABDF4::Open` (the in-room screen): Func_C1970(1), with the texts 3057 "In room
    %1", 921 "CHAT", 1046 "JOIN GAME", 1047 "CREATE GAME", 1048 "VIEW PLAYERS";
  - `OnPlayerName` (0x9F790, a lobby callback), which appends a line with `tag` + name;
  - the welcome line (ABF34 0x9EA20, tag = g_lobbyRequestData).
- Four layouts (Func_C1630, `style`). It copies four CVec2 (pos, pivot, size, box) to +0x840:
  - style 0: pos (48,192), size (560,96);
  - style 1: pos (304,128), size (305,241). This is the right half of the screen, used in-room by
    online_004, which also pokes it inline;
  - styles 2 and 3: pos (0,158) / (0,174), with the size (0,..) set at run time.
- 10 rows of two text cells each:
  - a short name buffer of 0x11 wide chars, shown as "name:" via `"%s:"`;
  - a long text buffer of 0x40 wide chars.

  The font is g_fontSmall, 23 high. FeWrapLine wraps the text to the box width, and each new line
  shifts the others up one.
- 0xC1ED0 pushes the constant 17 = "Your Xbox does not have enough free blocks". It is a push, not a
  text id: the widget doesn't use the text bank.

**Methods** (biggest unmatched first)
| VA | name | size | status |
|---|---|---|---|
| 0xC1630 | Func_C1630 (layout for style 0..3) | 0x32F | NONMATCHING 20 |
| 0xC1ED0 | Func_C1ED0 (append a message) | 0x306 | NONMATCHING 140 |
| 0xC1BD0 | Func_C1BD0 (set-up) | 0x285 | NONMATCHING 304 |
| 0xC21F0 | Func_C21F0 (re-wrap rows) | 0x160 | NONMATCHING 95 |
| 0xC1970 / 0xC1E60 | Func_C1970 (buffers), Release | 0x253 / 0x63 | MATCH |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity]** Is this the chat/event log box in the online lobby (and in the in-room screen), listing player lines? A:
2. **Style 0..3** (`Func_C1630`/`Func_C1970(mode)`): 1 = the in-room screen (the right-half box,
   305x241 at (304,128)), 2 = the lobby as host, 3 = the lobby as client, 0 = a wide box at the
   bottom (560 wide). Which screens show style 0? How do 2 and 3 differ on screen (y 158 vs 174,
   size)? A:
   *xemu*: float at 0x5548D0 (x, 48.0 / 304.0 / 0.0) and 0x5548D4 (y, 158.0 / 174.0) when entering the lobby as host vs as a guest.
3. **What goes in the log?** AddNewMessage(text, tag): ABF34 adds "Welcome to game %1" (tag =
   request data), and OnPlayerName adds a line for each player callback. Does the lobby log show
   things like "<name> has joined" / "<name> has left", voice-chat events or typed text? And what is
   the tag (the name before the colon)? A:
4. **10 visible lines** (`Raw<int>(0x18)` = 10 rows; 2 columns at `+0x1C`): do you see ten lines
   in the lobby (style 2) and fewer in the room (style 1)? A:
   *xemu*: dword 0x5540A8 = 10; and count the lines on screen.
5. **Name column**: the tag shows as `name:` only on the first wrapped row of a message; the
   following rows get a blank. Do long messages wrap with the name on their first line only? A:
6. **`m_active` flag** (+0x0A at 0x55409A): is the log drawn only while you are in a lobby (host or
   not), and hidden in the menus? A:
7. **Name column width `Raw<float>(0xA8)`**: it is 16.0 for style 0 and 9.0 for style 1 (the values
   for 2/3 are set at run time). Is it a percentage of the box width? Is the name column visibly
   narrower in the in-room box? A:

## 26. C_vt_003AB5B8: the "CONNECTING" animation (4 blocks lighting up in sequence, then a flash), apparently never opened in the Xbox build

- **Vtable** 0x3AB5B8 · **instance** g_widgetMgr+0x4B00 = 0x554A30, size 0xF0 · **source**
  src/frontend/widgets/C_vt_003AB5B8.cpp · **header** class in include/frontend/widgetmgr.h (`m_data[0xe4]`, opaque; every field is `Raw<>(off)`)
- **Unmatched** 2,553 bytes in all 3 functions: Release 0xC28B0 (NONMATCHING 267), Slot0 0xC24E0
  (83; listed under the name `MaxOutOfLine`), Init 0xC2360 (34).
- **PS2 analogue** `CB3ConnectionAnimationComponent` (medium-high). Sizes, PS2 / Xbox: Construct
  288 / Init 376, Update(float) 996 / Slot0 940, Release 212 / Release 1237. It is the only PS2
  component with this shape of timed colour sequences.
- **Guess**: a small online-connection indicator. It is a frame of 4 elements: two sprites each on
  the lower layer, plus a second group of 4 pairs on the layer above. Their colours step every 0.2 s
  through light and dark greys, staggered so that the light spot travels along the four elements,
  and end in a synchronised flash and a fade of the upper group. (confidence: medium for the shape,
  low for what it looks like on screen)

**Evidence**
- NO code opens it:
  - `Init` is called once, from the loader (0x6086B, `loadscreen.cpp` 1731);
  - no other function references 0x554A30..0x554B10 (searched in every decompiled TU and in the
    disassembly);
  - the TU has no Open/Setup: only Init, Slot0 (`MaxOutOfLine`) and Release, 0xC2360-0xC2D90.

  So its sprites are never allocated. It is either dead code carried over from the PS2
  `CB3ConnectionAnimationComponent`, or it is opened by code not yet identified.
- Init:
  - colour presets of 16 bytes each: +0x70 black alpha 0.5, +0x80 grey 0.6, +0x90 / +0xA0 / +0xB0
    dark grey 0.298 (76/255), +0xC0 grey 0.6, +0xD0 grey 0.6 alpha 0.5;
  - the float at +0xE0 = 0;
  - two int tables, at +0x50 (state) and +0x60 (restart values), both `{0, -1, -2, -3}`.
- Slot0 (only in screen phase 5):
  - the timer at +0xE0 accumulates the time step. Every 0.2 s each of the 4 states at +0x50[i] is
    incremented. When state 0 reaches 5, all four are forced to 5; at 7 a state restarts from
    +0x60[i];
  - `max(0, state)` picks the preset for pair i: 0 = black (and clears the upper group), 1..4 =
    greys, 5 = flash (the upper group light grey), 6 = the upper group fades to transparent;
  - between steps the colours are lerped (`timer * 5`);
  - since the states start at 0, -1, -2, -3, the four elements start 0.2 s apart: a travelling
    wave.
- Release frees 16 sprites: spr[0] (+0x0C) and spr[1..8] on `m_layer`, spr[9..16] on `m_layer + 1`.
- fields (offsets from the widget): +0x0C spr[0], +0x10.. 4 pairs on the lower layer (+0x10/+0x14, +0x18/+0x1C, ...), +0x30.. 4 pairs on the upper layer, +0x50 int state[4], +0x60 int restart[4], +0x70 CVec4 preset[7],
  +0xE0 float timer.

**Methods**
| VA | name | size | status |
|---|---|---|---|
| 0xC28B0 | Release (frees 16 sprites in two layers) | 1237 | NONMATCHING 267 |
| 0xC24E0 | Slot0 (state machine, "MaxOutOfLine") | 940 | NONMATCHING 83 |
| 0xC2360 | Init (presets + state tables) | 376 | NONMATCHING 34 |

**Questions**  (answer after `A:`; `?` = unknown)
1. **[identity / is it ever shown?]** Do you remember a four-block / four-dot / four-arrow
   animation that lights up one element after another (and then flashes) while connecting to Xbox
   Live, signing in, matchmaking or on the "Searching" screens? Or have you never seen one? A:
   *xemu*: watch byte 0x554A3A (the widget's `m_active`) through the whole online flow (sign in, lobby, joining): does it ever become 1? If never, the widget is dead in the Xbox build.
2. **[if it appears]** Where on screen is it, and what are the 4 elements: chevrons ">>>>",
   squares, the 4 corners of a frame? What does the extra upper group do at the flash? A:
3. **[the other busy indicator]** Which widget draws the spinner or dots on the "SIGNING IN..." and
   "RETRIEVING LIST OF GAMES" screens (texts 96, 111)? Our guess is a different one: C_vt_003AB4B8
   at 0x5E20, or a sprite animation in the loader. Do you remember what it looks like (rotating,
   dots, a bar)? A:
4. **[naming]** If question 1 is "never seen": should we name it `CConnectionAnimation`, mark it
   unused, and leave it as the lowest-priority matching target? A:

