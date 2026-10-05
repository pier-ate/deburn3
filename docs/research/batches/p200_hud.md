Batch p200_hud report

va | size | status | attempts | note
0x0004EDC0 | 0x112 | NONMATCHING | 6 | CHudWidget3AB32C::Init. Everything up to the SetupPanel call matches; the SetPopupBar call differs only because the real SetPopupBar (0x4E3B0, itself NONMATCHING) keeps scale on the stack (ret 8) where the game passes ECX/EDX/ESI/EDI with no push/pop; arg set-up and temp slots shift. Fix SetPopupBar first (then re-run).
0x00053300 | 0xF4 (batch said 0x11b) | MATCH | 3 | HudInitLayoutWidgetsA(CHud*) (eax=hud). Needs ALIGN_PROVIDER helper in driver and ALIGNED stand-ins.
0x00053420 | 0xFD (batch said 0x11f) | MATCH | 3 | HudInitLayoutWidgetsB(CHud*)
0x00053700 | 0x1B0 | NONMATCHING | 6 | CHud::SetViews. Same instructions/branches; store and XMM scheduling differ (game stores rectMin 30/22 before computed halves, shares one load of safe bottom/right; 22 in XMM2). tried: per-field, CVec2 assignments, left/top locals, escaping globals, bottom/right locals. Permuter candidate.

Counts: matched 2 / attempted 4 / assigned 4. hud_009 TU 9/11 -> 11/14; C_vt_003AB32C unchanged 1/5.

New matching rules
- A function-local `static float x = expr;` reproduces the game's `test byte [flags],mask / or flags,mask / movss [x]` init (two statics share one flag dword; 0x75480C: bit1 = 0x754808, bit2 = 0x754804). (0x53700)
- Switch-with-tails functions that call widget Inits (0x53300/0x53420) match when the driver calls them through a noinline helper holding ALIGN_PROVIDER() and the Init stand-ins hold an aligned local (CVec2 = 8, CVec4 = 16). Widget Init stand-in recipes: flags first-used = EAX, anchor = ECX, player = EDX (this on stack); this=ESI/EDI by giving `this` or a local more post-clobber uses (Button this=EDI: a local n used 3x after g_clobber; Countdown this=ESI/player=EDI: this used 3x, player 2x).
- Sub-sub-case: "mov eax,esi" as the first Init arg means player=EAX only when the stand-in uses player first; a stand-in calling Register(player,..) put it in EDX.
- CFeTexDict::Alloc stand-in: use harness/hud/hud_standins.h (include with #define HUD_REAL_WIDGET_BASE); a hand-written leaf with CONV_STACK(parent) got this/layer on the stack.

Split corrections
- 0x53300 ends at 0x533F4 (0xF4 bytes) and 0x53420 at 0x5351D (0xFD): the batch sizes (0x11B/0x11F) include the jump tables / byte tables that follow (0x533F4-0x5340C table, 0x53520.. table). Jump table of 0x53300 is 6 dwords (5 targets + default 0x533F0); byte table 0x5340C (15 entries).

Merge items for header owners
- include/hud/hud3ab32cwidget.h: added `bool Init(int player, int anchor, int flags);` to CHudWidget3AB32C (0x4EDC0). (header added to only.)
- harness/hud/C_vt_003AB32C.standins.cpp now includes hud_standins.h (HUD_REAL_WIDGET_BASE) and defines CHudWidget::Init/SetupPanel stand-ins; harness/hud/hud_009.* gained widget Init stand-ins (Letterbox, Button, CrashBreaker, 3AB32C, Strike, Countdown).
- New globals declared extern in src/hud/hud_009.cpp (defined in driver): g_letterbox 0x3FF2C8, g_popupBarWidget 0x3FF338, g_buttonWidget 0x3FF304, g_crashBreakers[2] 0x3FDF10/0x3FEF88, g_countdownWidget 0x3FDF70, g_strikeWidgets[2] 0x3FE268/0x3FEFE8, g_strikeArgs[2] 0x3FDC00/0x3FED50 (objects of vtable 0x3AB380 passed as CStrikeWidget::Init arg), g_hudViewWidth 0x54FA88, g_hudViewHeight 0x54F8F0. Other drivers that define g_letterbox/g_buttonWidget/g_crashBreaker/g_countdownWidget under another name will need these datadefs reconciled (ltcgfull).
- Name coupling: g_crashBreaker (hud_001 drv) = g_crashBreakers[0]; g_buttonWidget same; g_letterbox same; g_countdownWidget same.

Proposed config/symbols.csv rows
0x00053300,HudInitLayoutWidgetsA,function,,likely,src/hud/hud_009.cpp,creates letterbox/pop-up bar/button/crash-breaker widgets by CHud::m_174
0x00053420,HudInitLayoutWidgetsB,function,,likely,src/hud/hud_009.cpp,creates strike/countdown widgets by CHud::m_174
0x0054FA88,g_hudViewWidth,data,,guess,src/hud/hud_009.cpp,float; half cached for 2-player wide-bar split
0x0054F8F0,g_hudViewHeight,data,,guess,src/hud/hud_009.cpp,float; half cached for 2-player split
0x00754808,s_halfWidth,data,,likely,src/hud/hud_009.cpp,CHud::SetViews function static (init flag bit 1 of 0x75480C)
0x00754804,s_halfHeight,data,,likely,src/hud/hud_009.cpp,CHud::SetViews function static (init flag bit 2 of 0x75480C)
0x0075480C,s_setViewsInitFlags,data,,likely,src/hud/hud_009.cpp,CHud::SetViews static-init flags
0x003FF338,g_popupBarWidget,data,,likely,src/hud/hud_009.cpp,CHudWidget3AB32C instance
0x003FDF10,g_crashBreakers,data,,likely,src/hud/hud_009.cpp,CCrashBreakerWidget[0]; [1] at 0x3FEF88
0x003FE268,g_strikeWidgets,data,,likely,src/hud/hud_009.cpp,CStrikeWidget[0]; [1] at 0x3FEFE8

Pack gaps / errors
- Pack listed 0x4EDC0 callee 0x4E3B0 conventions correctly but not that the real SetPopupBar blocks Init (a NONMATCHING callee): worth flagging "callee NONMATCHING => caller may stay NONMATCHING".
- 0x53300/0x53420 pack sizes (0x11b/0x11f) include the following tables.
- Pack did not give widget instance->class mapping for 0x3FF2C8/0x3FF304/0x3FDF10/0x3FDF70/0x3FE268 (read from vtable dwords + existing drivers).
- Pack did not list the original callees' args as globals' types (0x3FDC00/0x3FED50 passed as int arg to CStrikeWidget::Init).
- Pack did not mention existing harness/hud/hud_standins.h Alloc stand-in (needed instead of a hand-written one).
