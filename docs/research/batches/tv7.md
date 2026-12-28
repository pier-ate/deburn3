# tv7: do the names say the truth? audio, assets, feloadtask, the two carviewer files (second wave)

**Read:** in full every file of `src/audio` and `src/assets` (with its tables), `src/app/feloadtask.cpp`, `src/app/carviewer.cpp`, `src/frontend/screens/carviewer.cpp` and their headers, old text and new. All ids of soundids.h and the example ids in comments were decoded with `numbernames.py`. Nothing was left out.

**Checked** (numbers are estimates, kept by hand): about 1,360 claims, about 320 false.

| | comments | locals, parameters | enum | members | globals | functions, classes, files | constants |
|---|---|---|---|---|---|---|---|
| false | 106 | 73 | 4 | 73 | 12 | 26 | 26 |

New since 1e592264c: 27 of the 865 lines that this round took out or changed; the rest is old text.

**The worst**
- CSkeleton is no skeleton but a car's collision hull (CHull); its "bones" are vertices. CEngineLayers is the skid sound, CEngineDecel the turbo.
- SEmitterPlace, the block that every 3D sound passes, had volL = volume, volR = frequency, minDist = pan, refDist = the greatest and maxDist = the least distance. m_priority of the sound parameters is the sound group.
- The car viewer's "debris piece" is a hit that dents the car. CEventText::title is what opens a locked event. CompletedCount gave a medal.
- The loops' fade and bend settings (CTrackAudio, layeredloop) are pitch and volume by speed; their "cross-fade" is the change between driving and crashing. CMusicPlayer::IsIdle asks for a new song. MUSICF_LOOP does not loop.
- Constants named for another use: krCueRepeatTime (an impulse), krAlarmRange (a speed), krJitterPeriod (a gain), krBootMinHeight (a distance).

**shaderdata.inc:** the generator was out of date, not the file: SHADER_NAMES in `tools/gentables.py` lacked two names (vsUnused, psUnused). `--check` says ok for all; in the .inc only spacing changed.

**Checks:** progress.py over the whole tree at the end: 4254 of 4254, EA 433 of 433, no ERROR or DRIFT; no datacheck, no full link, which renamed locals want (tv3). Beware: tuscore.py shows the scores of the last good build if a file no longer compiles.

**`build/names2/tv7.csv`:** 114 rows, all sure. The rows for `kr` constants change the order of data: final link.

**Probably mistakes of the game** (not in original-bugs.md yet)
- PlayCarCrash 0x14F690 divides by 2^32 twice; UpdateRoadNoise 0x136610 reads the slip of the left front and the left last wheel for the right and left front ones; all traffic uses the first player's boost level (0x145F60).
- The horn loop (0x137E20) starts at volume 0 and never gets one: probably silent. CVehicleSoundBank::Start 0x149B30 sets filters by entry number, Update by filter number.
- CB3SoundCrashedTraffic::Update 0x142690 never frees a slot: after 16 sliding wrecks no more get a sound until the next Init.
- The speed part of the whoosh (0x146530) is always 1, as the closing speed is always negative there.

**Unclear, or likely only (no row)**
- krPropMix* and krNearMix* seem exchanged. CEngineDecel: CTurboDumpValve? CLayeredLoop::m_value: the speed? CAmbientSlots::IsAnyAudible: IsWhooshBegun?
- The two bytes at g_game+0x7BE9 (g_rumbleStop, feloadtask.cpp) have no known reader; the name is not proven.
