Report p252_hud (assigned 4; attempted 3; matched 0)

va | size | status | attempts | note
0x00054D90 | 0x3b5 | NONMATCHING | 5 | StrikePipDrawFar in src/hud/strikeout.cpp. Instructions, constants and branch layout match in order; the ~106 differing lines are scheduling: the game does `lea eax,corners` before `lea ecx,colour` (ours reversed; same in 0x55150), loads the static side offset before the *2.0 chain (ours reassociates to size.x first), stores t after the uv zeros. Tried: float loop counter (`i < 7.0f` is right: cvtsi2ss+comiss), component uv/corner stores (fixes the temp round-trips), (1.5f/k)*time, ka/kb locals, u/w/col declaration orders.
0x00057FA0 | 0x3a5 (pack says 0x3d4; disassembly ends 0x58345) | not-attempted | 0 | too many callees with exotic conventions (8-stack-arg SetText 0xF68E0, SetPromptText 0x5AA60, SetupTextBox 0x1C2790 float in XMM6) for the remaining budget; decode notes below.
0x0004E960 | 0x3dd | NONMATCHING | 4 | LayoutSlantedText(scale=EAX, offset=ECX, text, spr) in src/hud/C_vt_003AB32C.cpp; semantics reproduced (glyph quads slanted to spr->pos.y+size.y, 5 vertices + 1 connector per glyph into g_2dCorners/g_2dUVs, returns the count), but ours keeps ~12 induction pointers and a 0x94 frame vs the game's 10 pointers and 0x68 frame; the game compares n unsigned (ja).
0x00054700 | 0x3cb (pack 0x420) | NONMATCHING | 3 | CStrikeWidget::Refresh. Full decompile (switch kind->mode table, anchor/pivot branches, SetBarSlot, StrikeIconStart, sfx, combo clear). Diff: game has `and esp,-8`, this=EDI, hp=EBX, row spilled; ours this=EDI, hp spilled, row=EBX, no and esp. Update 0x54B20 MATCHes against the real Refresh.

TU status after: strikeout 11/21 (was 11/19 before, +2 new NONMATCHING), C_vt_003AB32C 1/6 (was 1/5), hud_012 unchanged.

New rules / observations
- 0x57FA0 decode (for a later attempt): this=EBX (CBarWidget text slot: text copy buffer +8, +0x88 y, +0x8C timer, +0x90 font ptr, +0x98 layer short), EAX=text, stack (player obj, state code 1..24, dt float, flag byte), ret 0x10. switch (code-1): code 1 -> Lerp(g_hudColourLo,g_hudColourHi,0.25) + SetText(...0x11, 28.0, 1.25...); code 9 -> FormatTitleText(0x463A50,0x50,0)+SetPromptText(4,2,32.0..); codes 10-12 -> same with (1,2); code 24 -> inline wcslen compare then a function-local static CVec2/params block at 0x754C48..0x754C5E (guard bit 0 at 0x754C60) + SetupTextBox(XMM6=560.0); other codes skip. Table: byte idx 0x5835C, targets 0x58348 {0x5806E,0x580E4,0x5810F,0x5817D,0x582C1}. Tail: if sprite [ebx]: flag ? (timer=kBar_c20) : timer -= dt, free sprite when timer<0; then PlaceBarGauge(this=EAX=ebx, ecx=player).
- A matched static inline with function-local `static float` initialised from a constant needs the StaticInit identity inline (already in strikeout.cpp) to get the guard bits.
- 0x54FB8C is kStrike_8c = 0.525f; 0x54F5AC (popup TU) is a 0.6f copy from .rdata 0x3B16EC (XCU initialiser 0x2655C0).
- `for (int i = 0; i < 7.0f; i++)` reproduces `inc esi; cvtsi2ss; comiss 7.0; ja` (float compare of the counter).
- A real definition of a former stand-in (Refresh) changes callers' clobber sets: Update only matched once Refresh's this arrived in EDI (named copy locals of m_owner->players[m_player] flipped this/hp between EBX and EDI).
- include/render/eatrax.h CFont clashes with the placeholder CFont of include/hud/hudwidget.h (both define struct CFont); worked around with a TU-local SPopFont/SPopGlyph view in C_vt_003AB32C.cpp.

Split corrections
- none needed for the addresses; extents: 0x54700 ends 0x54ACB (0x3cb), 0x57FA0 ends 0x58345 (0x3a5), per the context pack.

Merge items (header owners)
- include/hud/strikeout.h: added `bool flag; // +0x0C` to CStrikePipCtx (0x54D90 reads ctx+0xC); added decl `void __stdcall StrikeIconStart(int mode, CStrikeIcon*, const CVec2*, CHudSprite*, const unsigned short*, int slot, int extra, bool flagB, int zero, bool flagA)` (0x55C90, ret 0x24, mode=EAX, not decompiled).
- include/audio/sfxplayer.h: added `void CSfxPlayer::PlayAward(int kind, int award, int extra); // 0x001407B0 (this=EAX, ret 0xC)`.
- include/hud/hud3ab32cwidget.h: added `int LayoutSlantedText(const CVec2 *scale, const CVec2 *offset, const UTF16 *text, const CHudSprite *spr); // 0x4E960`.
- harness/hud/strikeout.drv.cpp: removed the old CStrikeWidget::Refresh and StrikePipDrawFar stand-ins (now defined in src); added stand-ins AnchorPos/PivotPos (real bodies), SetBarSlot, StrikeIconStart, CSfxPlayer::PlayAward, g_sfx, g_textBank, g_hudTextures + _stricmp + real CTexDict::Find include. Any other harness that compiles src/hud/strikeout.cpp as a callee now needs stand-ins for those externals plus SetBarSlot (grep harness for "src/hud/strikeout.cpp").
- harness/hud/C_vt_003AB32C.drv.cpp: added g_2dCorners/g_2dUVs and a CallLayout helper.
- CHud: the byte at CHud+0xE0 read by Refresh (inside players[2] in the current header layout) needs a name.
- CStrikeProgress/CRaceProgress: +0x8 int (busy), +0xC float (timer), +0x260 int (extra counter) are read via raw casts in Refresh.

Proposed config/symbols.csv rows
0x00054D90,StrikePipDrawFar,function,cdecl,high,p252_hud,marker draw callback count==0 (ghost trail + HUD_Strikeout icon); NONMATCHING
0x00054700,CStrikeWidget::Refresh,function,thiscall-edi,high,p252_hud,posts award icon from combo row; NONMATCHING
0x0004E960,LayoutSlantedText,function,custom eax=scale ecx=offset,high,p252_hud,slanted glyph quad layout into g_2dCorners/g_2dUVs; returns vertex count; NONMATCHING
0x00055C90,StrikeIconStart,function,stdcall eax=mode,medium,p252_hud,starts award icon animation (9 stack args ret 0x24)
0x001407B0,CSfxPlayer::PlayAward,function,thiscall-eax,medium,p252_hud,plays the award cue (kind;award;extra) ret 0xC
0x0054FB8C,kStrike_8c,data,float,high,p252_hud,0.525f TU-local .data float (strikeout)
0x0054F5AC,kPop_5ac,data,float,high,p252_hud,0.6f TU-local .data float (popup bar TU; XCU 0x2655C0)

Context pack gaps / errors
- 0x57FA0 and 0x54700 sizes in the batch list differ from the pack's disassembly extents (0x3a5 / 0x3cb).
- Pack listed the old harness stand-in (strikeout.drv.cpp:240) as the callee stand-in for 0x55C90; it was actually CallPip; no stand-in for 0x55C90 existed.
- Pack did not mention that harness/hud/strikeout.drv.cpp already held stand-ins for Refresh and StrikePipDrawFar (they must be removed when the real function lands).
- Callee 0x1407B0 had no declaration anywhere; 0x54FB8C/0x54F5AC values needed an XCU-initialiser lookup (grep of the dword in the XBE bytes then the preceding instruction).
- Pack's struct match for 0x4E960 args (eax/ecx CVec2) did not show that the 4th arg is the CHudSprite (pos.y+size.y at +4/+0xC).
