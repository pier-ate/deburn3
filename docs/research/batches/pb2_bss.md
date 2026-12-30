# pb2: `.bss` placed by the linker

Scratch: `build/agent_pb2/`. Rules: `final-link.md` "pb2". Private links: f1 (library order only), g1 (everything up to the 2D library's data),
g2 (the end of the work; result at the end of this file). None of them was made with `fullbuild.py`: **the SHA-1 of a full build is not checked**.

## Result

| block | in place, i88 | f1 | g1 | g2 | rows only a name could mend |
|---|---|---|---|---|---|
| library .bss | 13 of 82 (10 runs) | 77 of 77, one run | 77 of 77 | **77 of 77, 25,280 bytes, one run** | 0 |
| D plain | 186 objects, 158 runs | 1 | 4 of 202 | **22 of 202, 141,085 bytes** (161 runs) | 58 in the plan of i87; about 12 of them by PS2 names |
| E `= 0` | 101 objects, 11 runs | 0 | 0 of 110 | 0 of 110 (7 runs) | 0 |
| F constructor, zeros | 34 objects, 13 runs | 0 | 0 of 34 | 1 of 34, 352 bytes (13 runs) | 0 |
| G start-up | 604 objects, 504 runs | 0 | 0 of 604 | 0 of 601 (501 runs) | not counted |
| H in functions | 24 objects | 0 | 0 of 24 | 0 of 24 | order of the functions |
| I COMMON | 84 objects, 45 runs | 0 | 0 of 85 | 0 of 85 (45 runs) | order of the library's symbol tables |

(The number of objects changes because objects were split, joined and added.) **Only the library block is done.** In D the size steps between the files are mended nearly
everywhere, so the distance is small over long stretches, but the order inside a file still depends on names, and a distance that is not 0 at the front keeps everything behind it out of place.

## Library .bss (tools/finallink.py, libplace.py, config/library_order.txt)

x86.obj of dsound had 4 bytes at 0x41AA30 (b3rw.lib's part starts at 0x41AA34); two `__int64` of the queue times at 0x41D248 (now in `vecdtor_object()`); winsig.obj,
asctime.obj (0x41D4C8), xonp.obj and xnp.obj have a row in `BY_HAND`. The order is steering by a list, read from the game. 0x42060C-0x420630 and 0x41D28C-0x41D29C
stay copies of zeros whose owner is not known.

## Definitions in another file

| object | from | to | evidence |
|---|---|---|---|
| g_cpuMonitors | game/gameobj | app/cpumonitors | address between that file's |
| g_499E48, g_appCallback | core/zerodata | cg1/valuedb/valuedb | address; PS2 `CGtPerfMon::mfpDisplayCallback` |
| g_threads | (zerodata) | core/pool, header core/threadhandle.h | address |
| g_skyBackdropTex, CubeTex, ViewTex; g_skyDome indices, g_45D124 | world/environment, entitymgr | render/skydome | address |
| g_trailRng | | render/trails | PS2 B3TrailSystem.cpp `gRandom` |
| g_fxListParticles, now `CGlowSprite[270]` | | render/glowsprites | address and size |
| g_trailMemory | render/streaks | fx/effectsmanager | PS2 `_gaEffectsMemoryBlock` |
| g_debugVertexShader | | render/debugvertexformat | address |
| g_2dBatchCount; g_2dScratch, g_2dTexture | render/hudboostbar; zerodata | cg1/render2d/state2d; batch2d | address |
| g_tuningBank, g_vehicleStats | vehicle/entitytable | physics/vehicletuning, vehiclephysics | address |

One object instead of two: g_carMeshTex is `g_graphicsManager.m_cubeProbe.cube` (class now 0xAB0 bytes, up to the next object); g_reflectionTune is the end (+0x350) of
g_modelDrawState, which has its type SModelDrawState and an empty constructor now. CB3CameraEditor has 0x5C bytes, as on the PS2.

New: the map-and-port packets of net/netpeers (0x3000 bytes at 0x49C148; the PS2 class GtNATDataManager has the same three members), `_gnMaxSortCount` and `_gnSortCount` of entitytable,
and `g_unknown<address>` for bytes that the game has and nothing of ours reads (list: grep `g_unknown4` in src/; each has a comment). These are padding, honestly named, not finds.

`TWOD_PLAIN_SCRATCH` (cg1/twod.h): batch2d.cpp sees g_2dScratch as plain floats, everybody else as CVec2, as core/zerodata.cpp did before. With CVec2 the object goes to G;
with floats for everybody 0x5C380 loses its match in the harness (two loads change places, no number of names mends it).

**Tools.** The stand-ins of `datadefs.py` and the pads of `linkpad.py` stand in sections of their own (`.bss$x..`, `.bss$zpad`) behind the game's data. Second copies such as g_snapshot,
g_slotCars, g_textBank or g_feSharedIconTextures are still in the program; they only take no room among the game's objects any more. That is steering, not a repair.

## PS2 names that fit the hash (not renamed)

The order in D is ascending bucket of the name (1,024 buckets). With the PS2 map's spelling these come out in the game's order:

| file | names, by address (bucket) |
|---|---|
| audio/vehicleaudio, 10 of 10 | 479EC0 `_grBoostLoopVol` (10), 479EC4 `_grBoostOutVol` (200), 479EC8 `_gRaceCarAttributes` (240), 47A018 `_grAIBoostLoopVol` (467), 47A01C `_grBoostReadyVol` (489), 47A020 `_grAIBoostOutVol` (569), 47A024 `_grBoostVol` (598), 47A028 `_grBoostChainVol` (644), 47A02C `_grAIBoostInVol` (821), 47A030 `_grBoostInVol` (984) |
| vehicle/aicarphysics, 5 of 5 | 478934 `_grPatternDelay` (155), 478950 `_grSpikeGen` (179), 4789F8 `_gnRepeatCount` (276), 478A10 `_gRandom` (609), 478A18 `_gnPatternIndex` (917) |
| net, 4 of 4 | 468924 `_grYOffset` (255), 468928 `_gacNetReliableMsgBuffer` (349), 470928 `_gacNetAdapterMessageBuffer` (651), 478928 `_grXOffset` (753) |
| audio/soundcurve, 3 of 3 (statics of CB3SoundDoppler) | 47A034 `garPointScalar` (144), 47A044 `garBasePitch` (543), 47A054 `garPointDistances` (944) |
| world/trafficsystem, 2 of 2 | 494F00 `gau8NextTrafficParam` (576), 498D80 `gauTrafficSegmentLock8` (948) |

Ten names in order by chance: 1 in 3.6 million; five: 1 in 120; so the first row is strong evidence, the last two rows alone are weak. Which PS2 name belongs to which address was
taken from sizes and use; for equal floats in vehicleaudio it was partly the order itself, so there the count is less strong than it looks. They would mend about 12 of the 58 rows.
Not in one ascending run: the static members of the HUD components, of B3SunRenderer and of the camera manager. How the hash counts a class's statics is open.
Profile: `gCalculatedData` (746) and `gDefaultData` (782) are in order, but 0x44CFC8 does not fit with the names of ours beside it.

## What is left

- **E**: 0xC bytes at 0x4A1EDC-0x4A1EE8 (`int[3] = {0}` between g_memHookOwner and g_channelSerial, cg1/audio/audioengine.cpp, pa3's file).
- **D**: 0x18 bytes at 0x467748 (groupboard / fefade), 8 at 0x4A1C68.
- **F**, distance changes (ours less the game's): -8 at 4A2580 letterbox; +0x98 before 4A2C60 (18 zero vectors of hudscore.cpp, 144 bytes); +0x30 before 4A2D20 rewardsmenu; +0x10 before 4A2E10
  recordsselect, 4A3050 gamebrowser; -0x10 before 4A3140, 4A3210, 4A3250; +0x90 before 4A3830 (iconwindows to carbody); -0x70 before 4A38F0 partfit; -0x80 before 4A4240 intersection; -0x40 before 4A42C0 sprites.
  All are zero vectors of a file too many or too few. hudscore's 18 were written to use up compiler numbers; the game does not have them.
- **G**: list in `build/agent_pb2/g_g.txt`. g_breakerRandScale 0x54F46C and g_feBackgroundWidth 0x56FD58 (core/pooldata) stand at the wrong end of .bss, g_2dVerts in core/zerodata.
- **H** (measured only): the order in which the functions are generated decides.
- **I** (measured only): library by library in link order; in a library the modules in reverse load order, in a module the symbol table backwards (fits xonline, libcmt, xapilib). Ours come from
  one b3rw.lib; the game's order shows several RenderWare libraries (core, world, audio). Splitting b3rw.lib would give the coarse order; rwaxboxwave, rwastream and rwawavedict have another symbol order, too.

## Checks

- Harness: every file touched matches in full (last run of each by `build/agent_pb2/fixh.py`); EA 433 of 433. **`progress.py` over the whole tree was run once, before the last changes, not after them.**
- g1 and g2: 4,256 of 4,257 in the whole-program link, none lost against i88; 0x000B4B10 gained.
- The final link of f1, g1 and g2 ends with "REFUSED": the digest of .text is not the original's (f1 has it too, with the objects of i88: the symbol pads are not searched there). **So none of them
  has the original's SHA-1**; which bytes of .text differ in g2 was not looked at.
- **A step back in .data, not from here:** block B was one run in f1 and is five in g1 and g2 (0x41A55C-0x41A7B0; 244 of 248 in place). `g_reflectedSunLift` (0x41A55C), a static in a function of
  world/environment.cpp, now stands 0x234 bytes too far back, and what follows is 4 or 8 bytes too early. That file took in vehiclefire.cpp between the two links (pa3), the likely cause; not traced further.
- G got nothing in place: everything before it must have the right length first. E and F are short, and stand behind D.
- `datacheck.py --report`: the same rows as `dp_datacheck.log` and three new ones, 0x5AC20, 0x5B670, 0x5C380 reading 0x3FFA60 as "g_2dVSProgram+0x110". The source reads its own static
  `kInfoColourLeft` there, which is 0x3FFA60; a static has no name in the map, so the tool names the object in front of it. Nothing is wrong in the source. The harness's `g_strikeColours`
  and the row in symbols.csv are an old name of the same constant.
- Tests OK: test_finallink, test_linkpad, test_datadefs, test_libtables, test_tiepads.
- PC version: not built. port/render/interp.cpp names 0x45D4C0 (g_fxListParticles, "SFxParticle[], 0x30 each") and 0x45D1A0 (g_trailRng) by address; the addresses are the same. No other moved name is in port/.
- `tools/harnessrepair.py` drops the other names of a line that declares several; I corrected those places by hand.
