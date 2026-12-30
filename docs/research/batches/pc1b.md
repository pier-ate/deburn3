# pc1b: the texts and class tables of .rdata (block S) follow from the source files

(`pc1.md` is another agent's older report.) Task: of block S (0x3A8304-0x3B1684) 388 of 1,809 objects did not stand where the linker would have to put them.

## Result

Relink of the snapshot i87 with only the files below replaced (`build/relink/pc1c`), order read from its map with `build/agent_pc1/order.py`:

| Block | in the game's order, before | after | runs of equal distance |
|---|---|---|---|
| S | 1,423 of 1,809 | **1,524** | 390 -> 365 |
| P (measured only) | 492 of 787 | 494 (8 rows changed side) | 326 -> 318 |
| K, A, B, E, F, G | unchanged | unchanged | |

By cause (`build/agent_pc1/causes.py`, list in `build/agent_pc1/causes.tsv`):

| Cause | rows before | still out |
|---|---|---|
| a: class tables of one file in another order | 223 | 222 |
| b, e: a text of another file, or of dropped code | 18 | 18 |
| b, in files pb1 works on | 5 | 5 |
| c: our files and the game's are cut differently | 123 | 23 |
| d: another form (8 car tables of pb1, 2 floats, 9 texts of EA's library) | 19 | 17 |

Nothing was done for the two rows gone from d and the one from a. The first relink, without /OPT:ICF, still had them out; why was not looked into.

No row that was in order is out now. All 4,257 annotated functions match in that link. In the harness 4,254 of 4,254 functions match. Not run: datacheck.py, a full link, the PC build.

## What was wrong: borders between files

Inside a file the compiler lays texts last written first, and the data of A first written first. So the texts show where a file ends (final-link.md "q29x" 5, addition).

| Row | File now | What | Second evidence |
|---|---|---|---|
| 30 | input/padassignment.cpp | has `CInput::OutputRumble` (0x21B40) too; outputrumble.cpp is gone | the row's own constants are the two rumble scales |
| 31 | profile/savejob.cpp (new) | 0x21BE0-0x21CE0 and the profile names, from profiles.cpp | texts in front of the class tables of row 32 |
| 389 | audio/vehicleaudio.cpp | 0x136C50-0x137E20 | |
| 390 | audio/vehicleaudioset.cpp (new) | 0x137F50, 0x13B270 | |
| 391 | audio/tyresounds.cpp | 0x13B480-0x13E4F0; was a file of constants only, tyresoundstop.cpp is gone | |
| 397, 400 | audio/wreckloops.cpp, audio/ambientvoice.cpp | 0x142550-0x142E70; 0x1464D0, 0x146530 | |
| 399 | audio/ambientslots.cpp | 0x145F00-0x146480; which functions belong here is a guess, it has no texts | |
| 398, 401, 402 | soundcurve, trafficaudio, vehiclesoundset | the tuning values each of them registers stand in it, at the top | |
| 408 | audio/enginedsp.cpp | has the functions of dspfilter.cpp (gone) too | row 409 is another file |
| 409 | audio/songplayer.cpp (new) | 0x152E00-0x153AA0 from musicplayer.cpp | the row's constants 1, 0.83, 0, 0.14 are the four levels this code sets |
| 444 | camera/cameraeditor.cpp (new) | 0x161DE0 and the camera editor's names, from cameratuning.cpp; campath.cpp is gone | row 444 or 445, not decided |
| 543 | cg1/online/netpeers.cpp | has 0x1B5EE0-0x1B64E0 from xnetlink.cpp | |

`config/xcu/link_order.csv` follows. `row_functions.csv` and the `src` column of `header_profiles.csv` still name the old files (the tools take link_order.csv).

## Class tables: the source decides, but it cannot be derived

The front end sorts a file's class tables by the address of its own record of each class, modulo 16 KB. Read out of the running compiler, the rule gave every one of
199 neighbours, and 30 in three other files. The address is the sum of the bytes of all declarations in front, so only the original's exact headers give the game's order. No natural
order of declarations fits the game's better than chance. The 223 rows could only be steered (final-link.md "q29x" 5).

## Left, with the way to go

1. **19 rows, ready but in a file pa1 has claimed** (cg1/online/lobbyclient.cpp). rankresults.cpp and lobbyservices.cpp (0x1BD370-0x1BD970) are the end of lobbyclient.cpp, and
   lobbyclient's 0x1BD9D0-0x1BDEF0 are the beginning of buddyclient.cpp: `filemerge.py rankresults.cpp lobbyclient.cpp --try`, the same for lobbyservices.cpp, then
   `filemerge.py --move lobbyclient.cpp buddyclient.cpp 0x1BD9D0 ..`. Not tried. 
2. 18 single texts whose first user in the game is an earlier or later file than ours (`causes.tsv`). They were not looked into one by one; some must come from dropped code.
3. `bstpsl0%i` 0x3AE824 in ambientvoice.cpp: order of the texts inside one function.
4. musicstream.cpp's 0x155720 also sets 1, 0.83, 0, 0.14, the constants of row 411 (shuffle.cpp), so it probably belongs there. No text depends on it.
5. The functions 0x162070-0x163D60 of cameratuning.cpp must belong to rows 444 and 445, too. No text or datum says which.

## For others

- **port/ needs a change:** `port/src/cg1/online/xnetlink.cpp` wraps the socket calls of xnetlink.cpp; they are in netpeers.cpp now, so the file must become
  `port/src/cg1/online/netpeers.cpp`. Until then the PC version's online play would use the Xbox's port without the offset.
- `port/web/f2u_fixes.json`: the entry of `src/audio/vehicleaudio.cpp` line 363 is now `src/audio/tyresounds.cpp`; its line number is new.
- `port/audio/gpfx.cpp` line 25 and `include/game/input.h` line 306 (pb1's) name dspfilter.cpp and outputrumble.cpp in comments.
- `relink.py` on build/links/i87/full links without /OPT:ICF, because that snapshot has no ltcgfull.json: set `B3_LTCGFULL_ICF=1`, otherwise 8 functions seem lost.
