# tb3: second reader of ta3's eight files

Read whole, with callers, readers and writers. Only comments changed; `commentcheck.py` shows no file with other code.
**3 HOLDS, 5 FIXED, 0 OPEN.** Evidence: `build/coord/second_tb3.json`.

| File | Verdict |
|---|---|
| `include/cg1/feicondata.h` | FIXED |
| `include/cg1/spriteview.h` | FIXED |
| `include/cg1/twodtext.h` | FIXED |
| `include/cg1/unicode.h` | FIXED |
| `include/cg1/wstring.h` | FIXED |
| `src/cg1/audio/soundvoice.cpp` | HOLDS |
| `src/profile/mergerecords.cpp` | HOLDS |
| `src/profile/recordrow.cpp` | HOLDS |

## Corrections and their proof

- **spriteview.h** "each widget of the HUD and each screen of the menus owns one" was false. `InitSpriteView` has three calls and makes four views:
  the menus' (fefade.cpp:113), the "EA Trax" panel's (gameobj.cpp:548) and one for each player's HUD (timewidget.cpp:365, called in a loop of two at 454).
  Also said now: `root` is a `CGt2dFrame`, though its type is the panel's sprite (spriteview.cpp:282, `CSpriteView::Reset`, casts it).
- **feicondata.h** "pivot is the point that is put at the cell's place": it is a point of the cell too. `DrawFeIcon` (sprites.cpp:1322) places it at
  `pos + cell size * pivot`, and `SetImage` takes off `picture size * pivot`; so 0.5, 0.5 centres. The size is the table's, which the view then scales.
- **unicode.h** "size in characters" was false for `UnicodeToUtf8`, which counts bytes (`size -= bytesToWrite`, unicode.cpp:56).
- **twodtext.h** named five functions as the users; the caption callbacks in sprites.cpp, menutext.cpp and textsprites.cpp use the helpers too. "The same with
  a texture" was misleading: all four draw with a texture, two of them set it first.
- **wstring.h** "arguments arrive in registers": `size`, `minDigits` and `separator` are on the stack (0x1B2E20, 0x1B2EA0, 0x1B2EF0), and `WStrFormat` has
  everything but arg4 there (`convprobe.py` 0x1B2FF0). The 11 functions listed for `WStrCopy` are exactly those that call 0x1B2DF0.

The constants files: start-up functions 0x2CC170, 0x258760 and 0x258820 store 2^-32 (randomfloat.h), and the latter two are followed by 98.5 and 123.7
(frametime.h). Their neighbours fit the rows of `config/tu_split.csv`, which gives the same function ranges.

## Possible mistakes of the original, not in original-bugs.md (only read in the code)

| Address | What the code does | What a player would notice | How sure |
|---|---|---|---|
| 0x1B2C60 Utf8ToUnicode | a text that ends inside a character of several bytes: the end is taken as part of the character, and reading goes on behind it | odd characters behind such a text; no case found | the code is clear |
| 0x1B2C60 Utf8ToUnicode | a byte from 0xF8 up is never stepped over (0x1B2C84), so the rest of dst is filled with one wrong character | nothing: such bytes are not valid UTF-8 | the code is clear |
