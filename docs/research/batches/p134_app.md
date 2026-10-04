p134_app report
va | size | status | attempts | note
0x0001A590 | 0x103 | MATCH | 4 | DrawWorldTime (worldtime.cpp). Needs a dead `CVec4 aligned16;` local for the `and esp,-16` frame (CONV_ALIGN_NEED / ALIGN_NEED in stand-ins gave no `and esp`); colour is float[4]; font in EDI via HudFontTextWidth stand-in that uses the real body.
0x00014470 | 0x266 | NONMATCHING | 5 | AppCallback14470 (app_002.cpp). Frame 0x230, buffers (char buf[32], wchar_t[256]), call sequence, bar loop and tail match in shape; differs: colour set-up block: game keeps the two flag arms separate (xorps xmm1 arm + jmp to the Utf8ToUnicode setup), ours tail-merges the arm stores into the call setup. Tried: if/else, ternary, init-then-override, split ifs, negated test, struct, pointer.
0x000141D0 | 0x291 | NONMATCHING | 8 | CText3D::Draw (app_002.cpp). Convention/prologue/glyph selection/Y,X products match; differs: endpoint add chain: game copies cursor into a fresh reg (movaps xmm1,xmm7; addps xmm1,X; addps xmm1,Y) and keeps xmm7, ours adds in place; 6 bytes shorter. Tried nested _mm_add_ps, operand swap, Vec4Add, stepwise adds.
0x000214B0 | 0x2d4 (0x2af real) | not-attempted | 0 | discerror.cpp, budget spent on the others
0x0001A930 | 0x2f4 (0x2be real) | NONMATCHING | 2 | CNetRaceTask::Start (worldtime.cpp). Body complete; differs: switch is a 24-entry byte table (cmp 0x17) and ours folds 7..0x18 into default (cmp 5); this in ESI vs EBX; delay-return block order (same as CRaceTask::Start 0x1A000); case-1 flag store order. TU worldtime now 11/16 (was 10/14), app_002 4/5 (was 4/4).

New matching rules
- A function that is `and esp,-16` with no aligned local of its own but W callees (sprintf/DrawFontString) is reproduced by a dead `CVec4` local (deleted, adds no frame bytes); CONV_ALIGN_NEED/ALIGN_NEED in stand-ins did not produce it (0x1A590).
- An unused leading stack param is dropped by LTCG and shifts every later param into registers; CONV_STACK on font AND text, view, colour (all of them) keeps the game's 5 stack params (0x141D0).
- Passing float x/y to DrawFontString (0x1C1250): the params are floats (x, y, size) and a colour pointer; the old int a,b decl was the same bits. New float overload added in include/cg1/fenode.h.

Split corrections
- 0x1A930 ends at 0x1ABEE (0x2BE bytes), 0x214B0 ends at 0x2175F (0x2AF bytes), per the pack's notes.

Merge items (header owners)
- include/cg1/fenode.h: added `void __stdcall DrawFontString(CFont*, const wchar_t*, float x, float y, float size, const float *colour)` (0x1C1250).
- include/app/appstate.h: CHANGED (needed) AppCallback typedef and AppCallback14470 prototype to (const char *text, float a, float b, float c, bool flag); no other users in src/include. harness/app/app_002.drv.cpp stand-in removed; DrawDebugString (0x14170, src/app/app_002.cpp) now takes float a,b.
- worldtime.cpp declares CNetRaceCar g_netRaceCars[] (0x74A7C0, stride 0x1AB0, +0x1A98 back link) locally; owner could move it to racers.h. Uses casts for CNetRaceTask+0x1C8, g_menuFlow+0x6B1 (no named fields).
- app_002.cpp declares the stroke-font tables g_glyphPunct 0x3C7F70, g_glyphDigits 0x3C8018, g_glyphLetters 0x3C8108 (CGlyph3D, 24 bytes) as externs.

Proposed config/symbols.csv rows
0x00014470,AppCallback14470,function,cdecl,medium,p134_app,debug text readout: label + three floats + bar; (text; a; b; c; flag)
0x000141D0,CText3D::Draw,function,custom(this=EAX; ret 0x14),medium,p134_app,draws a string as 3D stroke-font line segments
0x003C7F70,g_glyphPunct,data,,medium,p134_app,CGlyph3D[] stroke font ':'..'@' (indexed from '!')
0x003C8018,g_glyphDigits,data,,medium,p134_app,CGlyph3D[10] 24 bytes each
0x003C8108,g_glyphLetters,data,,medium,p134_app,CGlyph3D[26] 24 bytes each
0x0074A7C0,g_netRaceCars,data,,low,p134_app,racer/car objects 0x1AB0 apart linked to net players by CNetRaceTask::Start

Context pack problems
- Pack named 0x214B0 `__declspec` and 0x141D0 with no name; 0x141D0 is CText3D::Draw already declared in include/assets/skeldebug.h (pack's "already declared" missed it).
- The pack said DrawFontString had `no decl` but a placeholder int-typed decl existed only in app_002.cpp and its harness.
- tryfn needs the full mangled symbol in FUNCTION lines for functions whose map symbol is odd (AppCallback14470 showed `?)(@@`).
