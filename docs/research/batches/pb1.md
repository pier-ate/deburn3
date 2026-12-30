# pb1: block K of .rdata (named constants) and the library part in front of it (2026-12-30)

Scratch: `build/agent_pb1/`. Measured on relinks of the snapshot `build/links/i87/full` (`kmeasure.py` there compares the block dword by dword with the
game, pointers masked; `pool.py` compares the float pool). No final link was made.

## Result

| K, 0x3830E8-0x3A8300 | before (null relink) | after |
|---|---|---|
| places where a byte too many or too few stands | 34 | 1, which the final link does not have (below) |
| first unbroken stretch from the front | 392 bytes (to 0x383270) | 151,720 bytes (to 0x3A8190) |
| bytes at the distance of the first one | 392 | 151,720 of 152,088 |

The one step left, 0x3A8190, is the 16-byte table `_D3DTEXTUREDIRECTENCODE` of D3D8.h, which nothing reads: relinks keep it (`/OPT:NOREF`), the final link
drops it (it is not in the map of `i87/own`). So K should stand as one piece in a final link. **It is still not at its address there**: the library part in front is short.

## What was wrong, and what changed

| cause | steps | change |
|---|---|---|
| `include/core/vec4.h` defined two constants (1.0 and 2^-32) in every file without header constants. 30 files of ours and 13 generated stand-in files had them; the game has no such pair anywhere | 8 bytes each, 27 of the 34 steps | both are literals there now; `core/normaliseone.h` uses `kVec4OneSS` |
| Four class tables written out by hand were plain constants of K, three of them in the wrong file. The game has them at 0x3B1108-0x3B1264 between the other class tables of world/b3world.cpp, the file with the constructors | +40, +40, +40, +96 | all seven tables in b3world.cpp, defined `selectany`, as a compiler defines a class table (`CLASS_TABLE`, vehicle/cartables.h) |
| `g_k3A2808`, `g_k3A2928`, `g_k3A292C` (ai/aituning.cpp) were a second set of constants; ai/b3aicar.cpp lacked its 100.0 | +12, -4 | b3aicar.cpp has its own `krFarGap`; the three names are `selectany`, which the linker drops |
| `krThrottleClosed` = 0 in audio/enginesoundcfg.cpp: the zero at 0x3A0CC4 is the end of the text "Stagedat.bgd" | +4 (another +4 by alignment) | removed |
| nine names of pool literals in core/gamedata.cpp were objects | +36 at the end | `selectany` |

hud/hudmanager.cpp reads the 22.0 by its name: all code reads 0x388F08 now. frontend/widgets/loadingstrip.cpp, satnav.cpp and render/fe3d.cpp have their constants internal
(no address changed by it; they only lost a macro).
Files deleted: harness/world/b3world.tables.cpp and entitymgr.tables.cpp (stand-ins for the tables that b3world.cpp has itself now).
port/ names none of the moved definitions.

**Rule.** A `const` object written `extern __declspec(selectany) const T x = {..}` whose address is taken stands among the strings and class tables of its file (S), not in K.
That is the form for a class table written by hand. One whose address nobody takes leaves nothing.
Internal linkage alone moved no address: tried for 0.15, 320, 144, 0.875, 0.35, 0.85 and 500 (the last cost 0x16D420 and was taken back).

## Checks

- Last relink (`pb1c`): two functions lost, 0x5F4A0 and 0xBA6A0, none gained. An earlier one (`pb1b`) also lost 0xB4B10. All three are load-order ties of
  `config/ties.csv`, which `tools/tiepads.py` settles in a full build. **That they settle with these changes was not tried.**
- `pb1c` used world/vehiclefire.cpp and world/firesparks.cpp as last committed: the merged file of pa1 does not link against the snapshot's old object of
  fx/effectsmanager.cpp (SpawnFireBurst twice). So the merge and these changes have not been linked together.
- `tools/progress.py`: one full run gave 4252 of 4254, EA 433 of 433. The two were 0x2C0D0 (its driver lacked `core/consts/unitscale.h`, added) and 0x18AB50
  (pa1's merged file, which includes that header now). With both files run again the total is 4254 of 4254.
- `tools/datacheck.py --report`: 159 WRONG and 5 ORDER rows, the same rows as in `build/coord/wa_datacheck.log`.

## Constants of K that are still read from the float pool

The game reads 64 pool values of ours from K; 63 are left. Only the 22.0 followed. Rows: `build/agent_pb1/named1.log`, `named2.tsv`.

- About 34 have no reader in the owner's file in the game: a function that the original linker dropped decided the address. Nothing in the source can show it.
- About 24 are read by name in the owner's file, but a function of another file with the same value is generated first.
- Eight in render/eatrax.cpp have DrawEATrax (0x2DF00) as their only reader, which needs the numbers to match (219 earlier attempts); the 161 at 0x396964 likewise.

Reading them through `extern` names lost 21 functions (final-link.md, q37n).

## The library part, 0x36B7C0-0x3830E0

**The changes to K mended none of its holes**: 22.0 is not a value that a library keeps. One change of its own: `src/renderware/audio/xbox/rwavoice.c` has pi / 4 as a
constant of the file (`angleEighth`, 0x36EAC0; the game code has its own at 0x3B1818). 87 of 87 functions match; its effect on the distances was not measured.
The other causes, from `build/coord/dp_runs_lr.log`:

| game address | cause | what would close it |
|---|---|---|
| 0x36C2B0 (0.8, 2.5), 0x36C2C8 (0.01), 0x36C2F0 (0.65), 0x36C2F8 (0.75), 0x371120 (0.85), 0x372AA0 (160), 0x372ACC (0.0125), 0x372CB4 (96), 0x372CBC (0.999999, 1.25), 0x372CD0 (30, 0.35), 0x3731FC (0.375), 0x372B20 (0.2) | our float pool holds the value, so the linker drops the library's copy. The game's pool does not hold it | no file of ours may put the value into the pool: the 63 rows above. For most there is no evidence in the binary |
| 0x36D6B8 (pi / 2), then 0x36D6BC and 0x36D73C | the same, for RenderWare's balight.c | the same |
| 0x372B18 (1.15) | game code at 0x4A0C3, 0xF12B9 and 0x186FE0 reads the library's copy | unknown |
| 0x36C354, 0x37110C, 0x373224, 0x376CF4, 0x37EFCC | alignment | follow from the steps before them |
| 0x36EDE7-0x37054C, five steps | "unknown", "F", "l*", "DUPL", "CPAT": in the game a game file had the text first (0x3B167C, 0x3AC3EC, 0x3B1454, 0x3B1644, 0x3B1500); ours keeps the copy of EA's library | those texts from the game's files, or the library behind them. Not tried |
| 0x3710D4 (28 bytes), 0x3710F0 (16) | order: hawk2.obj and the two doubles of networkqueue.obj stand in front of nciscmr3200.obj | library_order.txt (pa1) |
| 0x36C17C (16 bytes) | order of dsapi and mcpvoice | library_order.txt (pa1) |
| 0x376CA0-0x37A480 | com_wmsrom.obj, com_wmsapf.obj: the tables have the game's content in reverse order inside one section | a tool step that splits the section by symbol and turns it round |
| 0x37EF94-0x381CE0 | wmsdecrom.obj: the same, all ten tables | the same |
| 0x374ECF (+0x1029), 0x376068 (+0x4E0), 0x37E058 (+0xF3C) | other content: the game was linked with another version of xvoice. `_fcbg_v8k_acb`, `_fcbg_v8k_fcb`, `_pos_table` and `_e4kpulse` of ours are not in the game | nothing from our .lib; these bytes stay copied |

RenderWare's own data has no other step. The table order of xvoiced.lib was not compared.

## For others

- finallink (pa1): `g_k386EF4` and the four pool floats of core/pooldata.cpp stand among the libraries; they belong behind the last library object.
- `g_hudFontTextDraw` (0x3A7B88) is slot 2 of `g_2dTextDrawB`; ours is an object of its own (many readers, not changed).
- final-link.md q37: add the cause in vec4.h and the selectany rule.

## Not checked

No final link. K's stretch to 0x3A8300, the ties and the effect of rwavoice.c are expectations until one is made.
