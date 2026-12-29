# sd2: second reading of sc2's nine files, and ten files more

| HOLDS (5) | FIXED (3) | OPEN (1) |
|---|---|---|
| carpictures.h, freeroot.h, fetitle.h, fetextfit.h, chatdisplay.h | textboxparams.h, passcode.cpp, scrollvselect.cpp | feview.h |

- textboxparams.h: `firstLine` -1 shows all lines only with the shadow (0x1C2D90); the plain box goes by `lastLine` (0x1C2BC0). The offset is the outline's too (0x1C3020).
- scrollvselect.cpp: seven rows are the usual number; friendslist.cpp and nameentry.cpp set `m_rows` to 5. passcode.cpp: the text has a shadow (g_2dTextDrawB[1]).
- feview.h: `RwObjectRelease` 0x1D9280 is RenderWare's `RwCameraEndUpdate` (src/renderware/src/bacamera.c:362). Comment corrected; it needs the rename, also in gameobj.cpp, discerror.cpp and feendview.cpp.

## First reading: 10 files recorded

voptionsselect.h, helpbar (.h, .cpp), eventsummary.h, buddydisplay (.h, .cpp), carview.h, carstats.cpp, crashtally.h, postevent.h.

False or stale comments corrected: helpbar.cpp (SetHelp keeps an array of texts; amounts pulse only in a crash event's aftermath), buddydisplay.h (`m_textEnd`), postevent.h (a member that no longer exists; where the bars end), recordlist.cpp (a record nobody holds shows no car: the icon's colour 0x4084F0 has alpha 0; the strip belongs to the three tables), onscreenkeyboard.cpp (`pointsLeft` means what it says).

Read whole, not recorded, because the reading depends on a rename:

| File | Now | Better |
|---|---|---|
| recordlist.cpp | krTrackBoxWidth, krVehicleNameExtentPixels, krLapGoalSizeY, krTrackLabelDistance, kLapFrameDimensionsPixels | krNameColumnWidth, krSecondColumnWidth, krPageRowPitch, krCategoryPitch, kPagePanelSize |
| recordlist.cpp | krOutWindow, krHoldTime, krGlowTime, krLapInDuration, krTrackFadeDone | named for the wait (0.3) and pulse (1.2) of the target, the period and first growth of the page, the start of the target's pulse |
| voptionsselect.cpp | krItemTextCentreX, krStartItemCentre (both left edges); C4C8SlideValue .. | krValueColumnX, krValueStartX; SlideValue .. |
| eventsummary.cpp | krNameX 0x5705B8, krRowsX 0x570604; the bare 38, 19, 32 in SetSplitBar | krMedalCentreX, krMedalNameRightX; words for the three numbers |
| crashtally.cpp | helpers TallyLayer (returns a node), ShowPrompt | TallyRoot, ShowBanner |
| profilemessagebox.cpp | krBoxStatGap, krOpenWindow, krSlideRateInPixels, krBoxBarBoxHeightPixels | krBoxInnerMargin, krAnswerSlideShare, krAnswerSlideRate, krBarGapExtra |
| onscreenkeyboard (.h, .cpp) | CFeIdPair::type, index; SelectShift .. (they press the key); krInputBarTopY, krBarWidth .. (the whole table) | row, column; PressShift ..; krKeyTableY, krKeyTableWidth .. |
| postevent.cpp | krIconRate, krIconZoom, krBeatSpeed, krRowStartInPixels, krScoreColumnX, krRowEndIndent and the others its head calls misleading; PostEventCue1421A0 .. | names after that comment and after the sound |

Smaller wishes: carstats.cpp holds CB3CarViewComponent, so carview.cpp; helpbar.cpp krHelpSlideDuration is half a pulse, krIconScaleX a slant. Constants decide the order in memory: a rename needs the final link.

## Possible mistakes of the original game (read in the code)

| Address | What happens |
|---|---|
| 0xB6BB0 FeTallyAwardRows | The number of player 2's icon is made from player 1's bonus (0xB6BD2 takes ESI again, not EBX). With two players on one console the number that rises from player 2's icon is player 1's, or none when he has no bonus |
| 0xF0372 options list | With nothing selected (-1) it reads the entry in front of two arrays; only nine rows would make that a pointer, and no screen has them |
| 0xC5A20 FeSplitTitleText | A title without any space: the second line begins behind the end of the text. No title of the game is so |

## Not read

satnav.cpp after line 420 (not recordable yet: its own comments name many misleading constants, and CPickSlot's spr0 to spr2 need names); satnav.h was read but not compared. widgetmgr.h, crashtallysprites.cpp, carstatbars.h. Files of sc2 that only wait for a name were left.
