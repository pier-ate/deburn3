# rv9: reviews of world, render and audio

51 files recorded in `build/coord/reviews_rv9.json`: 18 of the world, 14 of the drawing, 19 of the sound. Only comments changed, but for four flag and view numbers and one local's name in `src/render/blursetup.cpp` (3 of 3 functions still match).

**Read but not recorded** (first the rename or merge each waits for):
- worldstream.*, b3world.cpp: `m_open`, `m_busy`, `m_lightSection`; eventdata.*, eventmarkers.h: `m_crashEvent`, `m_kind`; roadnet.h, roadnetwork.cpp: `CJunction`; texanim.*, staticworld.*: double types.
- laneend.cpp, sparks.*, radialblur.cpp, radialblur2d.cpp, engineslew.cpp, countsounds.cpp: the file's name; environment.*, skydome.cpp: `g_sunTex*`; shadow.cpp: the "debug" names.
- listener.*, enginesoundcfg.cpp, engineaudio.h, soundmgrshutdown.cpp: see the table. blurview.h, viewsetup.cpp, dspimage.h: unknown members.
- Not read to the end: vehiclefire.cpp, entitymgr.cpp, musicplayer.cpp, vehicleaudio.cpp, vehiclesoundset.cpp, trackaudio.cpp, trafficaudio.cpp, dspfilter.*, soundcurve.cpp (is `Eval`'s speed m/s or mph?).

| Where | Old | New | Why |
|---|---|---|---|
| 0x739B64, CWorldStream +0x19 | `m_open`, `m_busy` | `m_moved` | the player changed section |
| CWorldStream +0x4C | `m_lightSection` | `m_lightSlot` | a slot; so are the results of WorldSectionAt 0x1AD4A0, RacerSection 0x18CAF0 |
| CEventMarkers +0x558, +0x57C | `m_crashEvent`, `m_kind` | `m_eventId`, `m_rivalClass` | what is stored |
| CSoundListener +0x68 | `m_gain`, `SetLevel`, `SetListenerLevel` | `m_dopplerFactor`, `SetDopplerFactor` | RwaPhysListener.dopplerFactor |
| SListenerObj +0x64 (cg1/audioengine.h) | `m_gain` | `m_rolloffFactor` | the same object |
| CListenerSet +0x10 | `m_mixer` | `m_physListener` | the same object |
| CEngineAudioSource +0x19BC | `m_player` | `m_slot` | rivals have one too |
| 0x1CA5A0 | `IsIdle` | `ReleaseSlots` | frees banks and voices, always true |
| texanim.h | `TEXANIM_TIMED` | `TEXANIM_SCROLLS` | it scrolls; merge CTexAnim/CStaticInstance, CTexAnimSet/CStaticWorld |
| roadnet.h | `CJunction` | `CTrafficPath` | a path, not a junction |
| 0x43DF0, 0x43EF0, 0x43920 | `DrawDebugTriStrip`, `DrawDebugLines`, `BeginDebugDraw` | without `Debug` | the finished game draws markers with them |
| skydome.cpp, environment.cpp | `g_sunTexA`..`C` | `g_skyTexA`..`C` | sky textures |
| radialblur.cpp | `g_blurSlot*`, `g_blurStageTex` | `g_carMesh*` | it draws car meshes; file: carmeshdraw.cpp |
| files | laneend, sparks, radialblur2d, countsounds | laneturn, scrapes, feendview, takedownrows | contents |

**False claims corrected** (most telling): the listener's "volume" is the Doppler factor, 0 in crash events; EA Trax does not play through CMusicStream; `g_musicRandom` shuffles nothing; ShuffleBytes orders the DJ's pieces; car alarms start on wrecks at rest, not at hits; the 2% on the engine speed is per racer, rivals too; PushRenderTarget has nothing to do with the blur; the table shared by rivals and traffic; the pitch of the whoosh; skid mark types and owner.

**Possible mistakes of the original**
- 0x155FD0: in split screen both players share the whoosh's memory: one under a roof, one in the open, both boosting: it repeats every half second. Its pitch is 1.2 to 1.6, the constants say 0.8 to 1.2.
- 0x151EC0 / 0x1520D0: an alarm that got no voice is kept as a null pointer and updated all the same (not seen happen).
- 0x19E160 ParamAt: uses the length of the segment before after walking down, and the word before the table for the second.
- 0x44170 sparks: drift by dt²/2 in x and z; fade by the world's z, not the distance; 300 of 400 blocks have no start time and show at the world's origin if the player crashes in the first seconds.
- 0x3C390: all debris of a pool has the first particle's colour. The pools hold 400, the settings say 300 and 900.
- Split screen: both streams start at the first player's section (0x739C58). CB3GameData::Update: one nearest distance for all racers but the first.
- 0x19B890: the junction reads the empty m_lane3Car. 0x32020: the sky dome's lower half is built, never drawn.
- 0x135740: with the effects option at 0 the effects still play at a tenth (perhaps meant).
