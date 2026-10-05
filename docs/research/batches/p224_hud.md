Batch p224_hud report

va | size | status | attempts | note
0x00052AB0 | 0x22d | NONMATCHING (disabled, #if 0) | 6 | CHud::Setup (this=EBX, returns bool). Code, stack layout and call set-up match; only EDI/ESI homes of loop counter vs zero constant differ. Enabling it regressed 0x53300/0x53420/0x538B0 in the harness (it becomes the real caller of HudInitLayoutWidgetsA/B and ResetView, which shifts the alignment context of their stand-ins), so the body is wrapped in #if 0 at the end of src/hud/hud_009.cpp. Regression cause = that function; after #if 0, progress hud_009 = 11/15 as before.
0x00056300 | 0x245 | NONMATCHING | 8 | StrikeIconSpinIn (stage callback, cdecl). Only EAX/ECX/EDX rotation of CVec2 temporaries and 0.5f/t reload order differ.
0x000568A0 | 0x288 | MATCH | 4 | StrikeIconBurstOut (stage callback)
0x0004DA90 | 0x270 | NONMATCHING | 1 | HudResetSigns draft; global array split guessed, store schedule interleaved in original

New matching rules
- A CVec2 temp-copy slot ([esp+8]) in the game = a named `CVec2 size;` declared at function top and assigned later (0x568A0); inline-declared size gave copy slots at 0x18.
- Several `tex->pos = pos; tex->size = size;` statements reload the tex pointer for each (cast expression each time) as in 0x56B30.
- Source order of `scale = u2*0.25f+1.0f` before `fade = 1.0f-u2` decides which constant is hoisted first (0x568A0 XMM numbering).
- A stand-in for SinCosVec2 (0x486E0) needs a full XMM clobber (XmmBusy8 in strikeout.drv.cpp) so the caller spills/reloads t.
- `pos.y += sc.z` (SinCosVec2 returns sin a, cos a, sin b, cos b; 0x56300 uses x and z).
- tryfn names a target by the first function definition after `// FUNCTION:`: put forward declarations ABOVE the annotation line.

Split corrections: none.

Merge items (include/)
- hud/hudwidget.h: CHud gained `int m_178;` (0x178) and methods `bool Setup();` (0x52AB0), `void PrepareNormalComponents();` (0x52D50, this=EDI). Added after m_174; hudplayer_min.h pad150[0x178] untouched.
- hud/strikeout.h: CStrikeIcon pad024 replaced by `float height` (+0x24), pad038 replaced by `int score` (+0x38) + pad03C (offsets unchanged); added decls StrikeIconSpinIn (0x56300), StrikeIconBurstOut (0x568A0).
- harness: strikeout.drv.cpp got SinCosVec2 stand-in + XmmBusy8; hud_009.standins.cpp got CHud::PrepareNormalComponents stand-in; hudsigns.drv.cpp got g_sign* arrays and CallResetSigns (case 99).
- src/hud/hudsigns.cpp defines `static s_signStyle[3]` (0x54F510) and externs g_signA/g_signTex/g_signTail/g_signMem/g_signB (guessed split of 0x460770-0x460938, defined only in the harness).

symbols.csv rows
0x00052AB0,CHud::Setup,func,thiscall(ebx),likely,src/hud/hud_009.cpp,
0x00052D50,CHud::PrepareNormalComponents,func,thiscall(edi),likely,src/hud/hud_009.cpp,not decompiled
0x00056300,StrikeIconSpinIn,func,cdecl,likely,src/hud/strikeout.cpp,stage callback
0x000568A0,StrikeIconBurstOut,func,cdecl,likely,src/hud/strikeout.cpp,stage callback
0x0004DA90,HudResetSigns,func,cdecl,likely,src/hud/hudsigns.cpp,called from 0x526C0
0x0054F510,s_signStyle,data,,likely,src/hud/hudsigns.cpp,3 x 0x20 entries

Context pack gaps: 0x56300/0x568A0 shown as "no direct callers" but are stage callbacks stored in CStrikeIcon::stage[]; names ps2 "UpdateSpinAnimationIn" unrelated to the C++ struct. Pack did not note that 0x4DA90 is a pure global-reset function with ~60 untyped globals.
