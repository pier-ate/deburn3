# Matching notes: src/audio/vehicleaudiomgr.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The file's own values (q37x: in front of the code, as their texts stand behind those of the functions in the game).

## 0x00134FE0 __declspec

---- soundmgr.cpp before the merge (tools/filemerge.py) ----

## 0x00135350 CSoundMgr::ApplyOptions

FUNCTION: 0x00135350 ?ApplyOptions@CSoundMgr@@QAEXPBUCGameOptions@@@Z
g_sfxScaleB is read through a const alias (g_sfxScaleBc, ddc matched with an extern const object): with the MATCH_VOLATILE
volume stores a non-const global would be reloaded after them. (formerly NONMATCHING score 3: only the g_sfxScaleB load comes after the two volume stores, game loads it right after the levelA store; tried: store orders, scaleB local, `float levelB = g_sfxScaleB * volume;` before the volume stores (sibling 0x153DBF shape: load right, mulss hoisted, score 7), volume2 = mix->volume, unescaping g_sfxScaleB in the driver puts the load right but hoists the mulss too; suspect: aliasing/escape of g_sfxScaleB or the volume fields being a real CMusicPlayer member; esc185 (all 3 with the
escaped driver, all 7 with g_sfxScaleA/B unescaped and written by a noinline loader as 0x153B80 does, which the game's
four plain references allow): levelB from mix->volume / mix->volume2, volume * scaleB, chained volume stores,
levelB local before the volume stores, scaleB local after levelA, v2 local, levelB from volume/volume2 reload, scaleB*volume after the stores as two statements: all 7, the mulss is hoisted above the 0x62D8 store; best score 3)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CSoundMgr g_soundMgr;`
0x0040B310 (q33x: with the next one from core/objdata.cpp, the data of row 385)
