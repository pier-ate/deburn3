# sc2: second reading of the menus' widgets (sb2), and nine files more

| FIXED (5) | OPEN (3) | HOLDS (30) |
|---|---|---|
| menutext, listbar, textsprites, fe3d (.cpp), barsprites.h | carousel, loadingstrip, buddyreadmail (.cpp): misnamed constants (below) | the others of the 38 |

## Corrections

- fe3d.cpp:609, "a part of the picture stands one row off" was false: a region's picture is drawn only at the three fixed turns of the globe (globe.cpp), where all columns of the USA (79-95) and Europe (80-96) are past 64; the first rows allow for it.
- barsprites.h:19, FEPANEL_PLAIN fills with black (panelexdraw.cpp:86), not with "the list colour"; no call sets it.
- listbar.cpp:14, 38 and 17 are the caps of the small bar. menutext.cpp:1, the standard and the options menu use it too. textsprites.cpp:535, whom the wrong width meets and by how much.
- First reading: carpictures.h (two dead names), femisc.h (0x411C18 is the music player's `m_canSkip`), textboxparams.h (`lastLine` -1), fetitle.h, passcode.cpp (the pass code is certain), chatdisplay (.cpp, .h: nobody passes 0).

## sb2's possible mistakes

| Address | Verdict | Does the game get there |
|---|---|---|
| 0xF8480 two fonts | CONFIRMED, but the effect is smaller and another | nearly every menu: only the menu's name at the left (0xC916F) |
| 0xF31E0 columns past 64 | WRONG: the index is so, the pictures were placed with it | yes |
| 0xF31E0 65 strips | CONFIRMED, seen by nobody | yes |
| 0xF0EA0 wrong layer | CONFIRMED (0xF1094); already in original-bugs.md | no: Release clears the labels first |

Rows for `original-bugs.md`:

| Address | Part | What the code does | What a player would see | Readers |
|---|---|---|---|---|
| 0xF8480 | MeasureFontText, the menu's name in the heading | Measures the name in the ordinary font (0xF848B); it is drawn in the font of the headings (0xF8BA1). The width comes out up to 9% too large | The title at the right gets up to 22 of 640 points less room, so a long one is made smaller a little too early | 2 |
| 0xF31E0 | DrawGlobe | Draws 65 strips on 64 columns; the last has no width, and its lowest row reads behind the table | Nothing | 2 |

## Names

AGREE with all of sb2's wishes (0x407880: 1.2 / size is the outline's offset, so `kOutlineOffset`). More:

| Where | Now | Better |
|---|---|---|
| buddyreadmail.cpp | krHintTextCentreLineX, krHintY | krMessageBoxWidth, krMessageBoxHeight |
| loadingstrip.cpp | krTextColumnX, krIconMiddleAxisX | krPictureLastX, krPictureStepX |
| heading.cpp | krArrowX, krLeftArrowX, krArrowSlideDistanceB, krArrowsRowY, krTitleTop | krMedalStartX, krMedalRestX, krMedalWay, krMedalY, krWidePictureX |
| titlescreen, chatdisplay, credits (.cpp) | krPromptsY; krWrapFontScale, krLargeBoxFontScale; SC518Entry, g_c518Table, C518.. | krCopyrightY; krChatTextMargin, krTallChatTextMargin; SCreditLine, g_creditLines, Credits.. |
| rewardtext (.cpp, .h) | CB3AwardTextComponent::Init 0xB95B0 | CB3BackgroundComponent::Init: it is the background's |
| vehiclepick.h, component.h | file names | crasheventpick.h; component.h only includes another header |
| femisc.h, menudesc.h, fetally.h, fetextrecord.h | g_keyboardClosed; SMenuHeader; CFeTallyObj; CFeTextRecord | the member m_canSkip; CFeListPos, CFeTally, CFeStyledCell: doubles of these classes |

These files were read and are not recorded; nor satnav.h (read, not compared). Not read or not finished: satnav.cpp, postevent, recordlist, widgetmgr.h (members not all compared), voptionsselect, profilemessagebox, helpbar, eventsummary, crashtally, carstats, buddydisplay, onscreenkeyboard.
