# sb2: first reading of the menus' widgets and their drawing

38 files recorded in `build/coord/reviews_sb2.json`. Only comments changed, but for four local names in boxsprite.cpp (`progress.py`: 2 of 2).

## Read, not recorded

| File | What it needs |
|---|---|
| boxsprite.cpp, feicons.h | SetupText and DrawFeTextSprite draw a box, no text |
| textwidth.cpp | five constants named after something else (below) |
| arrowbox.cpp, globe.cpp, vselect.cpp | the names below ("flag box" is sa3's wish too) |
| scrolltext.cpp, scrolltext.h | CFeTextWindow is a second CFeTextBoxParams; its `scale` is the gap between lines |
| carstatbars.cpp | helpers "Cursor.." have nothing to do with a cursor |
| totalwins.cpp, fedraw.h | kTextStretch, 38, 19 and 32 in SetSplitBar; `b` is the address of a CFeIconXform |
| textboxparams.h, fetextrecord.h, fetextfit.h, fetitle.h, component.h, femisc.h, feview.h, carstatbars.h, carview.h | read, claims not all compared with the code |

## Wishes for names

| Address | Now | Better | Why |
|---|---|---|---|
| 0xF9C00, 0xF9CE0 | SetupText, DrawFeTextSprite | SetupBox, DrawFeBoxSprite | a box with edges and shadow |
| 0xF24A0 | SetupFlagBox | SetupDirectionPad | its texture is "dpad" |
| textwidth.cpp | krTextGlowAlpha 0.3, krTextShadowOffset 1.2, krTextGlowOffset 2.5 | krItalicLean, krTextOutlineOffset, krTextShadowOffset | what textsprites.cpp does with the numbers |
| textwidth.cpp | krItalicKerning, krTextGlowStep | krNarrowKerning, krTextGlowStrength | the same |
| globe.cpp | kGlobeCamA, kGlobeCamB | kGlobePlace, kGlobeNearPlace | where the globe stands |
| vselect.cpp | C558SlideOut, C558PlaceTitle | SlideLinesOut, PlaceNewLabel | |
| 0x407880 | kTextStretch | kOutlineOffset | how far the outline stands out |
| carousel.cpp | krSecondCaptionY, krIconHelpFontHeightPixels | krCarsVisibleHeight, krCarNameTextSize | the names decide the order in memory: final link |

## False claims corrected

- textwidth.cpp, feicons.h: 0x20 makes the letters stand closer; italic is 0x10.
- panelsprite.cpp: the end cap stands above the strip, not below it.
- vehicleicon.cpp: "the copy all code reads": only SetItem 0xEF600 reads it. barsprite.cpp: "bar size" is the size of a pixel.
- textsprite.h named flarevertices.cpp; fe3d.h called the globe's sprite a part of an owner; feheap.h gave every widget two or five layers (1 to 6).
- widgetmgr.h: the globe's total is not three times too high, it is counted anew for each region. carview.h: m_phys[1] is the top speed in boost.

## Possible mistakes of the original (none in original-bugs.md; all only read in the code)

| Address | What the code does | Probably meant | What a player would see | How sure |
|---|---|---|---|---|
| 0xF8480 | measures the title in m_font; 0xF8B90 draws it in m_fontTitle ("HeadFont") | one font | titles a little off their place, or squeezed too much or too little | the two fonts: certain (0xF848B, 0xF8BA1); effect not seen |
| 0xF31E0 | the pictures of Europe and the USA use columns past 64, which are the next row's | wrap the column | a part of the region's picture one row too far north | the index: certain; depends on the globe's angle |
| 0xF31E0 | draws 65 strips on 64 columns | 64 | nothing | certain |
| 0xF0EA0 | frees an old "NEW" label in the wrong layer and keeps the pointer | layer + 3, pointer 0 | nothing known: Release clears them first | the code: certain |

## Not read

vselect's relatives scrollvselect and voptionsselect, profilemessagebox, heading, helpbar, recordlist, eventsummary, crashtally (both files), carstats, buddydisplay, chatdisplay, credits, onscreenkeyboard, passcode, rewardtext, titlescreen, postevent, satnav (.cpp and .h), the whole of widgetmgr.h, fetally.h, carpictures.h, vehiclepick.h, freeroot.h, menudesc.h, menutextids.inc. prompts.cpp waits for sa3's rename.
