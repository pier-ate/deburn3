Batch p524_mix report

TU counts (python tools/progress.py <tu>): render/water 7/18 before, 7/19 after (FeViewPassB added as NONMATCHING; FeViewDrawPasses 0x42AD0 still MATCH).
frontend/widgets/widgets_002 10/19 before, 10/20 after (TallyStartRow added as NONMATCHING; no regression, AddPoints 0xB6E70 still 0).

va | size | status | attempts | note
0x00041EC0 | 0xc09 | NONMATCHING | 5 | FeViewPassB in src/render/water.cpp, real source (not B3_MVP). Score 914. Frame 0x2d8 vs game 0x2ec; the SSE schedule of the tap set-up differs on ~490 lines (game orders the stores differently and spills more). Structure (ALIGN16 frame, 3 vertex blocks, local c0/c1, per-use (float)w2) agrees. FeViewDrawPasses stays MATCH with it, so no forceinline wrapper was needed. Write both variants (+0x30 byte != 0 = one quad). tried: hw local vs per-use int convert, bool vs byte read, static const vs local PS constants, shared vs separate vertex blocks.
0x000B5D80 | 0xb70 | NONMATCHING | 3 | TallyStartRow in src/frontend/widgets/widgets_002.cpp, 21-case switch written from the disassembly in one pass; score 1541. Never tuned. Known infidelities: case 6 row-1 text slot stores sp[3] in the game (register reuse), here 0; case 17 default arm reads an uninitialised local in the game, here 0; the inlined Alloc/Show* sequences are guesses. Pitfall found: a CVec2 local in the body moved AddPoints 0xB6E70's mode from EDX to the stack (R11), so case 8 uses plain float[2] arrays cast to const CVec2 *.

Files changed
- src/render/water.cpp (SScreenBlurVertex/BlurVertex/BlurTaps/BlurGmInt moved out of the B3_MVP block; new SFeViewBlurRec view; FeViewPassB; <stddef.h>)
- src/render/render_023.cpp (B3_MVP draft of FeViewPassB and Mvp_BlurTaps removed; comment only left)
- harness/render/water.drv.cpp (FeViewPassB stand-in removed; FeViewPassA stand-in kept)
- src/frontend/widgets/widgets_002.cpp (TallyStartRow + includes + helpers)
- include/frontend/fetally.h (CFeTallyObj: m_40[] replaced by m_text[2] + m_parent; m_59[] split to add m_layerW at +0x60; sizes unchanged, struct still 0x6C)
- harness/frontend/widgets/widgets_002.tally.cpp (new: stand-ins + globals for TallyStartRow)
- harness/frontend/widgets/widgets_002.drv.cpp (TallyStartRow declaration and call in HarnessEntry)

New matching rules
- A CVec2 local anywhere in a big switch function (TallyStartRow case 8) re-homes the register-3rd param of same-TU callees (AddPoints mode EDX -> stack). Use float[2] and cast for CVec2 * args (R11, confirmed again).
- A harness MATCH/"differs" listing from tryfn/harness --show can print a function's diff under a neighbouring header when extents are merged; use --score all and --dump for the true state.
- FeViewPassB's two-quad variant needs the one-quad vertex block kept separate (frame +0xD0) and the PS constants as stack locals (+0x20).

Split corrections: none. (0x41480 FeViewPassA still extends to 0x41856 as noted in water.cpp; the pack gave TallyStartRow size 0xc18 but it ends at 0xb68f0 = 0xb70.)

Merge items (header owners)
- include/render/graphicsmgr.h: gm+0x4F8/0x4FC/0x604/0x60C are screen/viewport ints in padding (used via BlurGmInt with a TODO(merge)).
- include/frontend/C_vt_003AB5D8.h CFeSprite: +0x2C state byte, +0x2D flags byte (used through STallySpriteState view in widgets_002.cpp).
- include/fx/fxtypes.h CBreakerState: +0x4FB byte (read as (&m_4fa)[1]); include/game/racers.h CRacer: +0x1754, +0x1768 ints and +0x1984 name string are used by raw offset in TallyStartRow (TODO(merge)).
- C_vt_003AB488 +0xCC/+0xD0 counts, +0xD4/+0xD8 clock, +0xDC row index are accessed through m_a4[] casts (TODO(merge)).
- g_widgetMgr.m_w0D08 (0x550C38) is declared as a separate extern g_feWidget550C38 in widgets_002.cpp (interior alias; replace with the member).
- The prototype of TallyStartRow in src/frontend/screens/C_vt_003AC0A4.cpp (unchanged) now has a real definition; the harness stand-in in harness/frontend/screens/C_vt_003AC0A4.drv.cpp is unchanged and still correct.

Proposed symbols.csv rows (addresses already in file need none; these are new)
0x00395 3C8 not needed. (none: 0x41EC0 and 0xB5D80 already listed; config/symbols.csv:5382 still says mvp_loop41 draft, update source to p524_mix)

Context pack errors/gaps
- TallyStartRow size given as 0xc18 in the task but 0xb70 in the pack/disassembly.
- Pack names the CBreakerState byte at 0x73A15B as "m_4fa +0x1 inside"; it is +0x4FB, unnamed.
- Pack did not list the sfx cue methods (PlayCBreak etc.) as having no stand-in anywhere in this TU's harness; the case needed 20 stand-ins/globals (now in widgets_002.tally.cpp).
- Pack's tryfn output for 0x41EC0 appears under the 0x41480 header (extent merge).
