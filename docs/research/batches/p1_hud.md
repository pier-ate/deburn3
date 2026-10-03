REPORT p1_hud  (8 of 12 matching in harness; 4 NONMATCHING; all files compile)

va | size | status | attempts | note
0x000535E0 | 0x31 | MATCH | 1 | CHud::Update(float dt), this=EBX
0x00053620 | 0x33 | MATCH | 2 | HudSetAllStates(CHud*) __stdcall free fn; needs CONV_STACK(hud)
0x000536C0 | 0x3f | MATCH | 2 | CHud::Render; callee CHudView::Render stand-in needs the CViewTouch/PIN_METHOD recipe + aligned frame
0x00053660 | 0x57 | MATCH | 2 | CHud::Shutdown (this=EBX); write as member using `layoutMode` and `CHudPlayer *p = &players[i]` (using a CHud *hud alias moved `this` to the stack)
0x0004EEE0 | 0x69 | MATCH | 1 | CHudWidget3AB32C::Update (virtual slot 0)
0x00052CE0 | 0x69 | MATCH | 3 | HudInitModeWidgets(CHud*) __stdcall
0x00053B70 | 0x69 | MATCH | 1 | CHudPlayer::FreeSprites (this=EDI); inlined FeFreeRootSprite body written out
0x0004ED40 | 0x74 | NONMATCHING | 6 | convention matches (index=EAX, buf=ECX, size+msg on stack); string-copy loops differ (original: one IV + src-dst in ECX)
0x00053A10 | 0x8a | NONMATCHING | 5 | CHudPlayer::SetWidgetsFade; original spills prev-state mask (sub esp,8) and widens `on` via xor/test/setne into EBX
0x00053970 | 0x98 | MATCH | 2 | CHudPlayer::Update(float), this=EAX; needs `if (pending != 6) SetState(pending); else fade = -1.0f;` (that branch order)
0x0004E3B0 | 0x99 | NONMATCHING | 5 | CHudSprite::SetPopupBar: original regs ecx,edx,esi,edi + this on stack (no saves); mine puts scale on the stack and uses ESI as temp
0x00053540 | 0x9d | MATCH | 3 | HudInitMessageWidgets(CHud*): switch(m_174){case 2: case 8:}, Init(1,player,1,1,5,8), stores in order racer, info, timer, sprite

NEW RULES
- A caller's `push ecx ... pop ecx` around calls to widget Init stand-ins = alignment mode: every Init stand-in (CHudWidget::Init, CDistanceWidget::Init, CTimerWidget::Init, the 0x58AD0 widget Init) needs `CVec2 v(1,2); g_aligned = &v;` as its LAST statement (first statement changes the param registers, see CTimerWidget::Init: use flags, anchor, player first so they land in EAX/ECX/EDX).
- Callee clobber set matters for XMM: the real CHudWidget::Init only touches XMM0, so a caller keeps a float in xmm1 across it; the shared hud_standins.h Init uses xmm0-2 (caller picks xmm3). Fix in harness/hud/hud_009.standins.cpp: define HUD_REAL_WIDGET_BASE, own Init with no CVec/CVec4 temporaries (nPools shifted `g_initI <<= nPools` first -> ECX, then the Register stand-in call).
- CSpriteView::Render stand-in: reuse the eatrax recipe (CViewTouch::Touch pinned thiscall gives this=ECX, first=EAX).
- CHudPlayer::SetState stand-in for loop callers (this=EDI, state=EAX): `int t = g_sink + newState; g_clobber(); state=t; prevState=t+1; ...` (the extra local takes ESI, this stays EDI).
- GetScoreMessageText stand-in (msg=ESI, dst on stack): use dst ONCE after the call, msg twice (stand-in at harness/hud/C_vt_003AB32C.standins.cpp).
- A member function with a visible single caller and `this` first-used after an alias (`CHud *hud = this`) drifted to the stack; use the members directly.

SPLIT CORRECTIONS
- None found. 0x53660 is CHud::Shutdown (this=EBX, writes layoutMode=0, m_174=0, [+0x178]=0x18): the pack's name for 0x53970 ("CHud::Update") should be CHudPlayer::Update (this=EAX); 0x53a10 = CHudPlayer::SetWidgetsFade; 0x53b70 = CHudPlayer::FreeSprites.

MERGE ITEMS (header owners)
- include/hud/hudwidget.h (additions only, already applied): CHudPlayer::Update/SetWidgetsFade/FreeSprites decls; CHudView::Render(int,int) decl (0x1C67D0, = CSpriteView::Render); CHud::Shutdown decl; CHudSprite::SetPopupBar decl (0x4E3B0).
- include/hud/hudwidget.h: CHudPlayer `char pad44[0x48-0x44]` was renamed to `int viewNumPools; // 0x44` (= CSpriteView +0x30, numPools). Same size/offsets. Please keep (needed by CHud::Render).
- CHud is really 0x17C bytes: [+0x178] = int set to 0x18 by Shutdown (no field yet; written via cast). hudplayer_min.h's CHud says 0x178.
- New headers: include/hud/hud013widget.h (CHudWidget3AB3C8, vtable 0x3AB3C8, instance 0x3FDFF0, Init 0x58AD0 this=ESI), include/hud/hud3ab32cwidget.h (CHudWidget3AB32C, CPopupBarCtx, FormatScoreLine, HudDrawPopupBar).
- g_graphicsManager+0x63 (byte, read by CHud::Render) is not a named field of CGraphicsManager (inside _pad0); read via cast.
- Message widgets: m_info for racer i is racerPool[i]+0x16D0 (a CMessageInfo inside CRaceProgress at progress+0x600).
- 0x73B340 = g_raceState.racerPool[0].progress.finished (read by HudInitModeWidgets to choose the distance vs timer widget).

SYMBOLS.CSV ROWS
0x00052CE0,HudInitModeWidgets,func,"stdcall (hud on stack, ret 4)",matched,src/hud/hud_009.cpp,"sets up 3AB3C8 widget, then distance or timer widget for layout 9"
0x00053540,HudInitMessageWidgets,func,"cdecl-like (hud=EAX)",matched,src/hud/hud_009.cpp,"layouts 2 and 8: two CMessageWidget at 0x3FE4B8/0x3FF190"
0x000535E0,CHud::Update,func,"this=ebx dt on stack ret 4",matched,src/hud/hud_009.cpp,
0x00053620,HudSetAllStates,func,"stdcall (hud on stack, ret 4)",matched,src/hud/hud_009.cpp,"SetState(1) on every view"
0x00053660,CHud::Shutdown,func,"this=ebx",matched,src/hud/hud_009.cpp,
0x000536C0,CHud::Render,func,"this=ebx",matched,src/hud/hud_009.cpp,
0x00053970,CHudPlayer::Update,func,"this=eax dt on stack ret 4",matched,src/hud/hud_009.cpp,
0x00053A10,CHudPlayer::SetWidgetsFade,func,"this=edi t on stack ret 4",nonmatching,src/hud/hud_009.cpp,
0x00053B70,CHudPlayer::FreeSprites,func,"this=edi",matched,src/hud/hud_009.cpp,
0x0004E3B0,CHudSprite::SetPopupBar,func,"this on stack; ecx=extent edx=scale esi=origin edi=ctx; ret 4",nonmatching,src/hud/C_vt_003AB32C.cpp,
0x0004ED40,FormatScoreLine,func,"eax=index ecx=buf stack=size,msg (caller-pop)",nonmatching,src/hud/C_vt_003AB32C.cpp,"builds ""[+ ]<msg> """
0x0004EEE0,CHudWidget3AB32C::Update,func,"thiscall this=ecx ret 4 (virtual)",matched,src/hud/C_vt_003AB32C.cpp,
0x00058AD0,CHudWidget3AB3C8::Init,func,"this=esi",unknown,src/hud/hud_013.cpp,"not decompiled; declared in include/hud/hud013widget.h"
0x0004E450,HudDrawPopupBar,func,"cdecl (draw callback)",unknown,src/hud/C_vt_003AB32C.cpp,"not decompiled; address taken by SetPopupBar"

PACK ISSUES
- 0x53970/0x53A10/0x53B70 were unnamed or called "CHud::Update"; callee names for them should come from the TU's own batch.
- Pack did not say that 0x4E3B0 is a CHudSprite method (this on stack = sprite +0x20 context) nor that 0x4ED40's stack slot +4 (0x40) is an unused buffer size; found from the caller 0x4E774.
- Pack listed the HUD widgets' globals (0x3FDFF0, 0x3FE4B8, 0x3FF190) as "no decl"; they are CHudWidget3AB3C8 / CMessageWidget (include/hud/messagewidget.h) objects.
- Pack's CHud type (hudplayer_min.h) cannot be used with hudwidget.h; hud_009 uses hudwidget.h (works).
