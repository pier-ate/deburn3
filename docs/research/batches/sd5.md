# sd5: first reading of the stages, assets, cameras and sounds; second reading of flow.h

19 files recorded in `build/coord/reviews_sd5.json`, 2 as second reader in `build/coord/second_sd5.json`. Only comments changed; `commentcheck.py` shows no CODE row for them.
Eight of the 19 hold little more than constants or one small function.

| Second reading (first: sc1) | Verdict |
|---|---|
| include/frontend/flow.h | FIXED: each training film exists in eight languages, others get the English one (flow/training.cpp:46); what the two English numbers mean |
| include/frontend/flowviews.h | FIXED: first line, g_twoPlayerMode |

## Read, not recorded

| File | What it needs |
|---|---|
| events.cpp (corrected) | the names IsBonusEvent, g_eventPaths below |
| carviewer.cpp and .h, feloadtask.cpp and .h, feloader.h (headers corrected) | the names below; feloadtask against feloader is one class in two names |
| onlinestage.cpp | bare steps 2 to 23 in Prepare (3 to 5 and 7 to 23 are empty) |
| discerror.cpp | RwObjectRelease, RwCameraSetup (rename wishes of sd2, rv8) |
| cartables.h (corrected) | g_carClass, g_carRank (as sa5) |
| carscrape.cpp and .h (header corrected) | CB3SoundScrape is CLayeredLoop (trackaudio.cpp:664 casts one to the other): merge |
| enginedsp.cpp | g_soundEngineTable2 is the filters' outputs and voices |
| b3xboxfx.cpp | CDspImageDesc should be RwaDeviceParams, whose members have names |
| texdict.h | CTexture is CPackedTexture (as rv3) |
| shadowconst.cpp | g_k387C04 and the file need names; the file has to do with the road's debug drawing |
| musicplayer.h, audiogame.h, soundparams.h | read, not every claim compared; the first is a second description of musicplayerdata.h's class |
| src/assets/*.inc, src/camera/*.inc | generated; the generator should write what each table is for |

`src/assets/vehiclelist.cpp` had a review; I corrected its comment on the crash events' "paths" (line 301), so it **needs a new fingerprint** from a reader of the whole file.

## Wishes for names

| Address | Now | Better | Why |
|---|---|---|---|
| 0x41A360 | g_eventPaths | g_locationPaths | one drawing per location of the map |
| 0x1585A0, 0x39E828 | IsBonusEvent, g_bonusEvents | IsBeginnerEvent, g_beginnerEvents | two early races with more hints, no bonus |
| 0x14FB0, 0x151D0, 0x152E0 | LoadMovie, StreamReady, StopMovie | OpenMovieSound, OpenMovieFile, StopMovieSound | what they do |
| 0x11FB0 to 0x126A0 | OnlinePad* | ViewerPad* | the car viewer's reads of player 1's pad |
| carviewer.cpp | SBootState, SBootPadBits, g_boot*, krBoot* | SViewer*, g_viewer*, krViewer* | it is not the start-up |
| files | vehicleids.inc, vehiclepaths.inc | crasheventids.inc, crasheventpaths.inc | what they hold |

## False claims corrected (proof)

- uipaths.h, events.cpp: the curves are lines drawn over the map, not a marker's way, and one per location, not per event (widgets/satnav.cpp:1619, 2230). **Still wrong elsewhere:** satnav.h:276 and the text `tools/` writes into core/uipaths.inc, uipaths_first.inc.
- progressiondata.h: the file is about events, and its car is an id (the disc's PrgData.bin). feloader.h: m_saveFromStart is the YES to saving (screens/autosave.cpp:360). carviewer.h: player 1's pad, not the active player's (carviewer.cpp:65).
- enginedsp.h: only three of the 13 parameters are used (dspfilter.cpp, SetParam). carviewcamerastop.cpp: gives back a tuning slot (0x160710). carscrape.h: time, levelA, levelB are fade, speed, volume (layeredloop.h:19).

## Possible original mistake (read in the code; not in original-bugs.md)

- 0x157CE0 CountCourseEvents: GetEventCourse gives a course's place in its region, but the counter (0x47A088, 0x157E3A) is taken without the region's start, so three regions are added up in the first 8 of 18 entries. Probably meant: start of the region plus course. The player sees nothing: no other code refers to the table directly.

## Not read

cameratuning.cpp and .h, camerarig.h (only its text), audiogame.cpp, vehicleaudiomgr.cpp and .h (in part), musicplayerdata.h, soundmgr.h.
