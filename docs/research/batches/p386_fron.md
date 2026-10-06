Batch p386_fron report

va | size | status | attempts | note
0x0007D8B0 | 0x2D5 (pack said 0x318) | MATCH | 2 | FeProfileMenuSetup in screens_017.cpp. Needed __declspec(noinline) (same-TU callers FeProfileMenuKey would otherwise inline it; the game has 10 callers). Per-arm call + merged tail, case order 1,6,10,7,0,3,4,5(+12 fallthrough),8,9,14,15.
0x000DD9C0 | 0x324 | not-attempted | 0 | TU C_vt_003AB4D0.cpp is in build/esc/claimed.txt (esc35)
0x00084570 | 0x325 | NONMATCHING | 9 | Func_84570 in C_vt_003ABED4.cpp, harness score 371 -> 166. Frame/structure match; EDI/EBX homes of song/line1 swapped, IntToWStr stand-in takes value in EDX (not ECX), separator strcat expansion differs.
0x000DA910 | 0x354 | not-attempted | 0 | TU C_vt_003AB4D0.cpp claimed (esc35)

Counts: matched 1 / attempted 2 / assigned 4. progress.py: screens_017 5/6 (was 4/5; FeProfileMenuKey still the known NONMATCHING), C_vt_003ABED4 3/10 (unchanged).
Side effect: 0x7DEE0 FeProfileNameEntered now reports MATCH in the harness (annotation still says NONMATCHING; coordinator may re-check and clear it).

New matching rules
- A same-TU out-of-line target with several same-TU callers gets inlined into them in the harness: __declspec(noinline) on the definition (note in annotation). Pull of the function into src also needs the stand-in removed from the driver.
- tools/tryfn.py printed the diff of the wrong function for 0x84570 (it showed Activate/NextSoundtrack text under the Func_84570 label); harness.py --score <va> and --dump <sym> were reliable. Possibly tryfn pairs sections positionally.
- A `// FUNCTION:` line followed by a #define or static helper before the definition makes harness.py take the helper's name as the target symbol (FUNC_RE takes the first line with "(" after the comment block); put helpers above the annotation.
- Making a matched function `inline` to let a caller expand it removes its out-of-line symbol (DRIFT: symbol not found). Use a static __forceinline copy in the caller instead (SongChoiceInline).
- IntToWStr stand-in: a real-body loop with a local digit array puts dst on the stack; a body that only writes through dst and returns dst gives dst=EAX, value=ECX (CONV_STACK on minDigits/separator).

Split corrections: none. Pack said 0x7D8B0 size 0x318; the disassembly ends at 0x7DB85 (0x2D5).

Merge items (header owners)
- WStrCat (0x1B2E60) is probably a header inline in the game: 0x84570 expands it at the separator sites and calls it for text-bank strings. Declaring it `inline` in include/cg1/wstring.h was not tried (not allowed here); a harness-only inline definition turned it into cdecl.
- include/frontend/screens_017.h: FeProfileMenuSetup(int mode, C_vt_003ABEF4*) is now defined in src/frontend/screens/screens_017.cpp (comment still says "not decompiled").
- New externs declared only in src/frontend/screens/C_vt_003ABED4.cpp: g_songChoiceTextIds[4] (0x391840), g_lineBreak[2] (0x3EAFE0); CMusicEntry fields: albumId at +0x10, flags +0x14 used by 0x84570.

Harness changes: screens_017.drv.cpp (removed FeProfileMenuSetup stand-in, added HideHintWidget stand-in, g_menuFlow alternatename storage, call in HarnessEntry); C_vt_003ABED4.drv.cpp (g_songChoiceTextIds, g_lineBreak, Func_84570 call as 0x837F0 does); C_vt_003ABED4.widgets.cpp (Func_84570 stand-in removed; WStrCat and IntToWStr stand-ins added).

Proposed symbols.csv rows (addresses not yet in the file)
0x00391840,g_songChoiceTextIds,data,int[4],likely,p386_fron,text ids by song choice (0x1c1..0x1c4) used by 0x84570
0x003EAFE0,g_lineBreak,data,UTF16[2],likely,p386_fron,L"\n" separator used by 0x84570

Pack gaps
- Pack gave 0x7D8B0 size 0x318 but real end is 0x7DB85.
- Pack listed no stand-in for IntToWStr/WStrCat/HideHintWidget in the two TUs and no g_menuFlow storage recipe for screens_017 driver; searched harness/app/C_vt_003A939C.drv.cpp for it.
- CMusicEntry field names in the pack (albumId/flags offsets) were needed to read GetSong results; derive from include/audio/musicpreset.h.
