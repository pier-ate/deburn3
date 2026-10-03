REPORT p25_hud (Sonnet 5.5). Assigned 9, attempted 9, MATCH 4, NONMATCHING 5.

va | size | status | attempts | note
0x00052620 | 0x96 | NONMATCHING | 8 | FormatRaceTime(float t /xmm0, UTF16 *dst) stdcall. if/else zero-branch, args, stand-ins all match; the game converts (int)(t*(1/60)) TWICE (mins in ESI, no CSE, 1/60 held in XMM1) and we fold to one. Tried: nested casts, secs-first, float temps, inline helper with out pointers, separate k/a/b temps.
0x00051FE0 | 0xE6 | NONMATCHING | 1 (shares 0x52620's variants) | CTimeWidget::Update (vtable 0x3AB398 slot 0). Layout, tail jmp to 0x520D0, early-out compares match; same un-CSE'd t/60 conversion differs (constants live in XMM3/XMM4 in the game).
0x000584F0 | 0xB1 | MATCH | 4 | SetBarSlot, __fastcall(idx, value, CBarWidget *w): declared (idx, value) gives the game's ecx=value/edx=idx; widget on the stack with CONV_STACK(w) (ret 4); local accumulator stored each iteration; `t = (c-p)*10; pos = t*0.1f + k` split so VC does not fold 10*0.1.
0x000583B0 | 0x137 | MATCH | 5 | PlaceBarGauge(CBarGauge *g /eax, CBarWidget *w /ecx). Needed: named CVec2 locals pos/size assigned member-wise (pos.x=..; pos.y=..), a separate statement `float d=(c-p)*5; x=d*k+..` (else VC swaps the literal and the global), uninitialised x in the last branch (game reads [ebp-4]); ALIGN_PROVIDER directly in HarnessEntry.
0x00056CF0 | 0xBC | MATCH | 4 | StrikeIconFadeOut (stage callback, cdecl). Self-copy of colour only survives as explicit _mm_load_ps/_mm_store_ps (plain `colour = colour` hoists the load above the stores); `CVec4 c; c = x` for movaps; `if (t>=1) return false; return true;`.
0x00054630 | 0xCC | NONMATCHING | 6 | CStrikeWidget::Init(player=EDX, anchor=ECX, flags=EAX, arg stack, this=ESI). Prologue/call set-up/CHudWidget::Init+SetPoolLayers calls match; the game's store order (0x2C,0x38,0x30,0x34, icon zeroes, 0x48, 0x18C, 0x40, 0x44; view address computed late) differs. Best variant kept (22 diff lines).
0x00054CB0 | 0xD4 | NONMATCHING | 8 | CStrikePip::Setup(origin=ESI, count=ECX, a, b on stack, this=EAX). Frame, locals and operand copies match (`CVec2 half; CVec2 h2 = half; pos = *origin - h2;`); the game stores count (0x28) before the count>0 test and holds the callback in ECX; we use EDX.
0x00056200 | 0xF6 | NONMATCHING | 8 | CStrikeIcon::CreateScoreObject (ps2 CB3HUDPrimaryMessageHandler::CreateScoreObject, score=EAX, this on stack via CONV_STACK_THIS). Digit loop, Alloc (this=ECX layer=EAX, parent stack) and SetupFontText (this=ESI font=EAX height=XMM2) call set-up match; the game loads tex0 early but derefs ->parent late, zero reg XMM4 vs our XMM3 (stand-in clobbers fewer XMMs).
0x00056B30 | 0x1B9 | MATCH | 8 | StrikeIconSlideIn (stage callback, cdecl, and esp,-16). Key: `CVec2 size = icon->extent * scale;` (operator*(float)), `CVec2 half = size*0.5f; CVec2 pos = center - half;`, ONE function-scope `CVec4 c` reused in both parts (else slots overlap, frame 0x18 vs 0x28), `(a/b)*t` parenthesised, `slope = -0.5f/(..)` in its own statement, tail `if (t>=k) return false; return true;`.

Totals: MATCH 4 (0x584F0, 0x583B0, 0x56CF0, 0x56B30), NONMATCHING 5. progress.py: hud_008 0/2, hud_012 4/5 (Update 0x58380 still NONMATCHING, not mine), strikeout 10/14 (was 8/10, FindAward 0x54BF0 still NONMATCHING), fx_001 (includes strikeout.h) 8/10 still compiles.

NEW MATCHING RULES
- `CVec2 v = a * s` (CVec2::operator*(float), vec2.h) reproduces the game's "operand built in memory and copied" sequence; `CVec2(x*s, y*s)` built by hand does not (0x56B30: 94 -> 44 diff lines). Likewise `pos = *origin - h2` with a named `half` and a copied `h2` gives the game's [esp+8] -> [esp+0x10] copy (0x54CB0).
- A CVec4 local declared once at function scope and used in two blocks keeps its own frame slot; declaring it in each block lets VC overlap it with the CVec2 temporaries (frame 0x18 instead of 0x28).
- A float chain `(c - x) * 5.0f * k + b` gets re-associated (literal and global swap); split into `float d = (c - x) * 5.0f; x2 = d * k + b;` (0x583B0). `-0.5f / (a - b) * (t - b) + 1.5f` becomes `1.5f - ...` unless the slope is its own statement; `1.5f / k * t` must be `(1.5f / k) * t` (0x56B30).
- `if (t >= k) return false; return true;` after the last store gives the game's `comiss; ...; jb -> mov al,1` shape; `return t < k;`, `return !(t >= k)` and a stored bool do not (0x56B30 variants).
- Self-copy of a CVec4 field (`spr->colour = spr->colour`) is only kept in place with explicit `_mm_load_ps/_mm_store_ps` (include <xmmintrin.h>); the plain assignment hoists its load above earlier stores (0x56CF0).
- Stand-in for CHudWidget::Init: a byte-width `m_player = player` forces player into DL; to get player=EAX forward it to a noinline sink that uses it first (RegSink in harness/hud/strikeout.drv.cpp).
- CFeTexDict::Alloc stand-in: `g_sink = layer << (int)this; return (..)(layer*4+parent)` with CONV_STACK(parent) gives this=ECX, layer=EAX (recipe-3 shift trick); `layer*4+parent+(int)this` put this on the stack.
- `__fastcall` free function declared (idx, value, w): once CONV_STACK(w) is present you get ECX/EDX + stack arg with `ret 4`; LTCG assigns ECX/EDX by first use, so swap the declaration order to swap the registers (0x584F0).
- 0x1C1B20 is the same function as CHudSprite::SetFontText and CFeSpriteDef::SetupFontText; calling it as `((CFeSpriteDef *)spr)->SetupFontText(...)` lets a render2d_005-style stand-in be reused (CHudSprite's own decl needs the hud CFont, which clashes with render/eatrax.h).
- TU-local float statics (31 in hud_012, 9 in strikeout; values and derivation chains from `xbedata.py --xcu N`, segments 100 and 99 of build/map/xcu_segments.csv) are non-const `static float`s in source order after the H1-H5 blocks; both TUs define them now.

SPLIT CORRECTIONS
- None needed. Notes: 0x520D0 (ShowRaceTime, stdcall with this on the stack + XMM0, aligned frame) is an undecompiled function inside hud_008's range that the callers of 0x52620/0x51FE0 depend on (stand-in written in harness/hud/hud_008.drv.cpp). 0x584F0 is called from 0x54960 (strikeout.cpp range): cross-TU call. 0x583B0's only caller is 0x57FA0 (hud_012).

MERGE ITEMS (shared headers: additions only)
- include/hud/barwidget.h: added members to CBarWidget (m_slot[2] @0xDC, m_total @0xE4, m_pos @0x110, m_on @0x13E, padding), new struct CBarGauge, declarations SetBarSlot (__fastcall) and PlaceBarGauge. (CBarWidget previously had no data members.)
- include/hud/strikeout.h: new CStrikeSprite, CStrikeText, CStrikePip; CStrikeIcon gained base/width/center/extent/text[8] (replacing pad018), CreateScoreObject; decls StrikeScoreDraw/StrikeSpriteDraw/StrikePipDrawNear/StrikePipDrawFar/StrikeIconFadeOut/StrikeIconSlideIn; CStrikeWidget gained Init and m_arg/m_2c/m_30 (replacing m_pad28).
- include/hud/timewidget.h (new): CTimeRacer, CTimeWidget (vtable 0x3AB398), FormatRaceTime decl.
- New files: src/hud/hud_008.cpp, harness/hud/hud_008.drv.cpp, include/hud/timewidget.h. No separate stand-in .cpp files (stand-ins live in the drivers).
- CHudSprite::SetFontText (hudwidget.h) and CFeSpriteDef::SetupFontText (feicons.h) are the same function at 0x1C1B20.
- CFont is defined twice (hudwidget.h and render/eatrax.h): a TU including both fails with C2011 (header consolidation item).

PROPOSED config/symbols.csv ROWS (addresses not already in the file)
0x00052620,FormatRaceTime,func,stdcall time=xmm0 dst=stack ret 4,medium,p25_hud,formats seconds as MM:SS:CC via _snprintf + Utf8ToUnicode (NONMATCHING)
0x00051FE0,CTimeWidget::Update,func,thiscall ret 4,medium,p25_hud,vtable 0x3AB398 slot 0; rounds the racer time to 0.01 and calls 0x520D0 (NONMATCHING)
0x000520D0,ShowRaceTime,func,stdcall this=stack time=xmm0 ret 4,low,p25_hud,not decompiled; stores time at +0x38 and formats into +0x40 via 0x52620
0x000584F0,SetBarSlot,func,fastcall idx=ecx value=edx w=stack ret 4,matched,p25_hud,CBarWidget slot value + slide position
0x000583B0,PlaceBarGauge,func,gauge=eax widget=ecx,matched,p25_hud,moves the gauge sprite to its slide position; aligned frame
0x00056CF0,StrikeIconFadeOut,func,cdecl,matched,p25_hud,CStrikeIcon stage callback (fade out)
0x00056B30,StrikeIconSlideIn,func,cdecl,matched,p25_hud,CStrikeIcon stage callback (pop and slide in)
0x00054630,CStrikeWidget::Init,func,this=esi player=edx anchor=ecx flags=eax arg=stack ret 4,medium,p25_hud,NONMATCHING store order
0x00054CB0,CStrikePip::Setup,func,this=eax count=ecx origin=esi ret 8,medium,p25_hud,72x72 white marker sprite; NONMATCHING
0x00055150,StrikePipDrawNear,func,cdecl,low,p25_hud,draw callback chosen when count>0 (address only; not decompiled)
0x00054D90,StrikePipDrawFar,func,cdecl,low,p25_hud,draw callback chosen when count<=0 (address only; not decompiled)
0x0005C380,StrikeSpriteDraw,func,cdecl,low,p25_hud,draw callback of the faded award sprite (address only)
0x00055400,StrikeScoreDraw,func,cdecl,low,p25_hud,draw callback of the score text sprite (address only)
(0x56200 and 0x56300 are already present as CB3HUDPrimaryMessageHandler::CreateScoreObject / UpdateSpinAnimationIn: that class is the CStrikeIcon at CStrikeWidget+0x40.)

CONTEXT PACK GAPS / ERRORS
- hud_008 pack: no decl or stand-in for the callee 0x520D0 (same TU, undecompiled), which both 0x51FE0 and 0x52620 hinge on; had to infer stdcall(this on stack, XMM0).
- 0x583B0 alignment advice (provider in a noinline helper) did not give an aligned entry; it needs a NAMED CVec2 local in the target (ltcg-conventions "Harness recipe" item 2) and ALIGN_PROVIDER in HarnessEntry itself. An aligned CVec2 local in HarnessEntry regressed FormatInt/FormatIntUnit.
- The pack does not say that CFont is defined twice (hudwidget.h / render/eatrax.h), which blocks reusing the eatrax-based SetupFontText stand-ins from a HUD driver.
- Field offsets are listed per function; merging the offsets of all functions of one TU that take the same object (here CStrikeIcon seen from 0x56200/0x56B30/0x56CF0) would propose the struct fields directly.
- 0x54CB0: origin arrives in ESI without any push/pop of ESI; a plain member declaration (origin, count, a, b) reproduced it, no pin needed (pack's "ESI" note was correct).
