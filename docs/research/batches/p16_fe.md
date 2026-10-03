REPORT p16_fe (7 assigned, 7 attempted, 5 MATCH, 2 NONMATCHING)

va | size | status | attempts | note
0x00067E50 | 0x56 | MATCH | 1 | C_vt_003AC104::OnMessage, src/frontend/flow/flow_007.cpp (new + drv + flow_007.state.cpp copy of flow_006's)
0x000EA950 | 0x57 | MATCH | 5 | C_vt_003AB520::SelectPrev (widgets_007); VERTICAL cue hand-inlined; stand-in of 0xEAA10 needs this=EDI (see rules)
0x000EA9B0 | 0x5b | MATCH | (same) | C_vt_003AB520::SelectNext
0x000806D0 | 0x58 | MATCH | 3 | C_vt_003ABF44::Func_806D0 (this on stack, ret 4); new src + drv
0x000C2D90 | 0x5a | MATCH | 1 | C_vt_003AB4B8::Init; filed in src/frontend/widgets/C_vt_003AB4B8.cpp (not C_vt_003AB5B8.cpp: see split correction)
0x000ED090 | 0xad | NONMATCHING | 9+ | C_vt_003AB4A8::Func_ED090; only diff: g_feTextureId load placed before the two byte stores (orig after) so inc eax/push esi swap
0x000EC920 | 0xf6 | NONMATCHING | 8 | FeFitText; only diff: trim loop `addss xmm0,xmm2` vs orig `movaps xmm1,xmm2; addss xmm1,xmm0`

Files: src/frontend/flow/flow_007.cpp, src/frontend/widgets/widgets_007.cpp, src/frontend/screens/C_vt_003ABF44.cpp,
 (edited) src/frontend/widgets/C_vt_003AB4B8.cpp; harness/frontend/flow/flow_007.{drv,state}.cpp, harness/frontend/widgets/widgets_007.drv.cpp,
 harness/frontend/screens/C_vt_003ABF44.drv.cpp, (edited) harness/frontend/widgets/C_vt_003AB4B8.drv.cpp; new header include/frontend/fetextfit.h.
progress.py after: flow_007 1/1, widgets_007 2/4, C_vt_003ABF44 1/1, C_vt_003AB4B8 1/5 (the 4 others were already NONMATCHING). TUs including the
 touched headers still compile with plausible counts: hud_009 8/9, render2d_005 12/12, render2d_006 7/12, C_vt_003AB518 3/5, widgets_009 3/3,
 C_vt_003AB5D0 4/5, C_vt_003ABE7C 7/7, C_vt_003ABF34 20/30 (no before-numbers taken; no compile errors).

NEW RULES
- A dead named CVec2 local (`CVec2 pad(1,2);`) in a source function reproduces the original's `push ebp; mov ebp,esp; push ecx` frame (0xED090) without `and esp`;
  with it the stack params are [ebp+x] loads. Needed together with 2 aligned noinline driver callers (BoxCaller1/2) and an aligned local in the 0x1C32C0 stand-in.
- A stand-in whose `this` must arrive in EDI (0xEAA10 Select): ONE local with the most uses (ESI), `this` with middle uses (EDI), a second local with the fewest (EBX); with
  two equal locals `this` took ESI (use count beats declaration order).
- Stand-in with size=EAX, pivot=ECX (0x1C32C0): use both pointers (store pointer values, no loads) before the aligned local; using size->x first put size in ECX and
  pivot on the stack.
- Virtual Release called directly with this=ECX (0xD5AD0): `((CSsPinned *)this)->Touch()` in the stand-in (the SS_D5AD0 macro version puts this on the stack, since this is used once after the call).
- Float ternary `narrow ? A : B` loads B first; `limit = A; if (narrow) limit = B;` gives the original load-A, test, je, load-B order (0xEC920).
- Compute the width before selecting the limit (select after the call) so the narrow flag stays on the stack/EBP across the call (0xEC920).
- Two full calls `if (c) f(x, a); else f(x, b);` instead of a selected pointer argument keep the right EBX-cached params (0xED090: pivot in EBX, size reloaded).
- Stack-param roles from caller pushes: the first stack param is the one pushed last (FeFitText(row, table, narrow, text): text pushed first, flag last).

SPLIT CORRECTIONS
- 0xC2D90 belongs to C_vt_003AB4B8 (g_widgetMgr+0x5E20 Init, registers 2 layers, class size 0x258), not C_vt_003AB5B8: config/tu_split.csv row 292 should end at 0x0C2D90 and row 293 (C_vt_003AB4B8)
  start at 0x0C2D90 (currently 0x0C2DF0). src/frontend/widgets/C_vt_003AB4B8.cpp's own header already says 0xC2D90.
- 0x806D0 (C_vt_003ABF44::Func_806D0) is in 0x80290-0x80730 as listed; 0x67E50 in flow_007 as listed.

MERGE ITEMS (header additions only)
- include/frontend/screenmgr.h: C_vt_003ABE24::Activate() [0x7B730, this on stack, ret 4]; C_vt_003ABF44::Func_806D0() [0x806D0].
- include/frontend/widgetmgr.h: C_vt_003AB520::{Select(int) 0xEAA10 this=EDI ret 4, SelectPrev 0xEA950, SelectNext 0xEA9B0}; C_vt_003AB4A8::Func_ED090(bool,const CVec2*x3,const void*,bool) [0xED090, this=EDI, bool=CL, 5 stack, ret 0x14].
  (m_0c/m_10 of C_vt_003AB4A8 are typed void*/int though they hold CFeSpriteDef*: casts used; could be retyped.)
- include/frontend/feicons.h: CFeSpriteDef::SetupAnchoredRect(size, pivot, data, anchor, colour) [0x1C32C0 render2d_005, placeholder; this stack, size=EAX, pivot=ECX, ret 0x10]; sets +0x30=data, +0x34=[+0x38], +0x20/+0x28 = anchor/pivot, pos, size, colour, draw=0x1C35B0, calls 0x1C4A60.
- include/cg1/fenode.h: float HudFontTextWidth(const CFont*, const unsigned short*) [0x1C0F50 font=EDI text=EDX]. (harness/hud/hud_text_standins.h has a static of the same name with other param types; compiles fine.)
- include/frontend/C_vt_003AB4B8.h: Init() [0xC2D90, this=EAX].
- new include/frontend/fetextfit.h: FeFitText [0xEC920] + g_feTextLimit (0x571BC8), g_feTextLimitNarrow (0x571B6C). The two floats need real definitions in the TU owning them.
- 0x557980 is g_feBackdropColour (already extern in headdu.cpp); widgets_007.cpp declares it extern locally too.

SYMBOLS.CSV ROWS (not already present)
0x00067E50,C_vt_003AC104::OnMessage,func,thiscall,likely,p16_fe,virtual slot 0 flow state g_menuFlow+0x2B0; ENTER activates g_screenMgr+0xFF0 via 0x7B730
0x0007B730,C_vt_003ABE24::Activate,func,this=stack ret 4,likely,p16_fe,screen at g_screenMgr+0xFF0; sets g_feCurrentScreen
0x000806D0,C_vt_003ABF44::Func_806D0,func,this=stack ret 4,likely,p16_fe,reopens prompt widget g_widgetMgr+0xD80 for cursor word at +8
0x000C2D90,C_vt_003AB4B8::Init,func,this=eax,likely,p16_fe,registers widget (2 layers) at g_widgetMgr+0x5E20; belongs to C_vt_003AB4B8 not AB5B8
0x000EA950,C_vt_003AB520::SelectPrev,func,this=eax,likely,p16_fe,list at g_widgetMgr+0x5B58: sel-1 via 0xEAA10 + VERTICAL cue
0x000EA9B0,C_vt_003AB520::SelectNext,func,this=eax,likely,p16_fe,sel+1 via 0xEAA10 + VERTICAL cue
0x000EAA10,C_vt_003AB520::Select,func,this=edi index=stack ret 4,likely,p16_fe,clamps index to [0 count-1] and highlights; not decompiled
0x000EC920,FeFitText,func,stdcall row=eax table=edx narrow+text stack ret 8,likely,p16_fe,copies text to 9-wchar slot 2*row+narrow+15 and trims with "& "; NONMATCHING loop add reg
0x000ED090,C_vt_003AB4A8::Func_ED090,func,this=edi panel=cl 5 stack ret 0x14,likely,p16_fe,builds text sprite (+0xC) and optional backing panel (+0x10) at g_widgetMgr+0x49D0
0x001C0F50,HudFontTextWidth,func,font=edi text=edx result xmm0,likely,p16_fe,summed glyph width scaled by font texSize; leaf keeps xmm2
0x001C32C0,CFeSpriteDef::SetupAnchoredRect,func,this=stack size=eax pivot=ecx ret 0x10,likely,p16_fe,render2d_005; colour rect keeping anchor/pivot; draw 0x1C35B0
0x00571BC8,g_feTextLimit,data,,likely,p16_fe,float box width limit for FeFitText
0x00571B6C,g_feTextLimitNarrow,data,,likely,p16_fe,float box width limit (narrow) for FeFitText

CONTEXT PACK GAPS
- 0xEC920 stack-param roles: pack shows only "stack[+4,+8]"; narrow-first/text-second had to be inferred from the callers' push order.
- 0x55A380 was listed as an unnamed global; it is g_screenMgr+0xFF0 (0x559390+0xFF0). The pack maps only g_widgetMgr offsets, not g_screenMgr.
- 0x7B730, 0x806D0, 0x1C32C0 are members with `this` on the stack; the pack called them free/`?`. 0x1C32C0 had no decl although SetupRect/SetupScaledRect siblings exist.
- 0xFAD30 SetupPanelEx's decl (anchor,pivot,size,a,b): `this` is the sprite pushed as the first stack arg; confusing against the call site.
- 0xC2D90 was assigned to the wrong TU (see split correction); the pack's template was for the wrong class.
- The harness symbol finder yields `?short@@` when a `// FUNCTION:` line is followed by a signature starting with `const unsigned short *`; a mangled symbol on the FUNCTION line is needed.
