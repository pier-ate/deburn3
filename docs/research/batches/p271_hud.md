p271_hud report: 0 matched / 4 attempted / 4 assigned (all compile, link and harness-diff; all annotated NONMATCHING)

va | size | status | attempts | note
0x000526C0 | 0x3e6 | NONMATCHING | 5 | CHud::Construct (this=EDI). Widget-attach stores (27 widgets: owner=this,next=0) and the 8-colour palette (byte values * 1/255 via CVec4*float) match instruction for instruction. Differs: game keeps zero in EBX, spills loop counter to [esp+0xc], this in EDI, running ptr ESI, rectMin zero stores from XMM2; ours zero in EAX, this ESI, counter EBX.
0x0004DD00 | 0x3fd | NONMATCHING | 3 | HudLoadSignTextures (bool, returns true). sprintf/Find loops, name table, store targets match. Game's inline dictionary lookups hold &dict->count in a register and spill &dict->entries to a stack slot; ours keeps dict in ESI. buf[20] fixes the frame size (0x1c) but not the slot of buf (game esp+0x1c, ours 0x18).
0x000521F0 | 0x427 | NONMATCHING | 1 | UpdateRaceTimeView(SRaceTimeView*) __stdcall. Draft: countdown mark search/cues, best-time lookup, time formatting, text/icon set-up. Stack slots of the two SetText calls and the SetImage call only approximated (not decoded fully). 484 diff lines.
0x000585B0 | 0x42a | NONMATCHING | 7 | CBarWidget::Refresh. All calls, constants, branch layout and callees match; game frame is 0x2c (CVec4 at esp+0x20, a at esp+0xc, pivot/pos/size reuse 0x18-0x2c) vs ours 0x1c; game loads m_total into EDX before the subtract. Tried: view hoisted vs per call (per call is right for the free path), shared pivot/pos locals, total local.

New matching rules / observations
- Min/Max (0x114E0/0x11510) contain inline asm so they are never inlined: do NOT use #pragma inline_depth(0) to get the out-of-line call (it turns every CVec4 operator= into a call). The pack's "needs inline_depth(0)" note for them is wrong.
- Widget free path in Refresh recomputes `m_owner->players[m_player].view` per call, the allocation path hoists it into one local (edi): write per-call in the free arm, local in the alloc arm.
- 0x526C0 is the CHud constructor-like set-up (called from CB3World::Construct 0x1AA0E0): the .data widgets' first 16 bytes are touched via SHudWidgetHdr (vptr, owner, root, next) globals.
- The palette inside g_hud+0xF0..0x170 overlaps CHud::players[2]: CHudPlayer players[3] (0x150 bytes) in include/hud/hudwidget.h overlaps g_hudBarColour (+0x100), g_hudTextColour (+0x110), g_hudColourHi (+0x120), "g_hudWhite" (+0x130), g_hudColourMid (+0x140), g_hudColourLo (+0x150), +0x160 (0,0,0,0.75). So players[2] is not real; the third slot is the palette. Values: +0xF0 (255,255,220,255)/255; +0x110 (249,249,128,255)/255; +0x120 (240,120,0,255)/255; +0x160 (0,0,0,0.75); +0x100 (1,1,1,1); +0x130 (141,185,255,255)/255 (so "g_hudWhite" is a light blue); +0x140 (194,41,35,255)/255; +0x150 (249,240,40,255)/255.

Split corrections: none.

Merge items (header owners)
- include/hud/hudwidget.h: added `void CHud::Construct();` (0x526C0) and struct SHudWidgetHdr (before `extern CHud g_hud`). Nothing existing changed.
- include/hud/hudwidget.h CHud::players[3] overlaps the palette (see above): consider players[2] + palette fields.
- src/hud/hud_008.cpp declares placeholder externs g_hudWidget<ADDR> (27 widget instances, addresses 0x3FD4A0 .. 0x3FF338) and g_hudViewMem[2] (0x3EAF28), g_hudSmall (0x54F898), g_hudHeight (0x54F8D8): rename/alias to the real widget objects (g_widgetMgr-style) before ltcgfull.
- src/hud/hudsigns.cpp declares placeholder externs g_signFlare 0x460844, g_signHealth 0x460840, g_signCore 0x4607C4, g_signHud 0x460934, g_signBits 0x460938, g_signElement 0x46093C (= g_hudBarTexture), g_signStars 0x460940, g_signNames[17] 0x388560 (.rdata pointer table). g_signTex really spans 0x4607C8..0x460848 (32 words incl. g_signTail); the harness defines g_signTex[32].
- New driver files: harness/hud/hud_008.standins.cpp (new), edits in harness/hud/hud_008.drv.cpp, hud_012.drv.cpp, hudsigns.drv.cpp, new harness/hud/hud_012.standins.cpp (Alloc/Free/SetText copied from hud_standins.h; HudDrawBar stub). Removed the CBarWidget::Refresh stand-in from hud_012.drv.cpp (now the real function in src).

Proposed symbols.csv rows
0x000526C0,CHud::Construct,function,custom(this=EDI),medium,p271_hud,attaches 27 static widgets to the HUD and builds the views and palette; called from CB3World::Construct
0x0004DD00,HudLoadSignTextures,function,cdecl,medium,p271_hud,looks up boostfire*/hud sign textures by name in g_hudTextures
0x000521F0,UpdateRaceTimeView,function,stdcall,low,p271_hud,time widget refresh: countdown cues + best time text/icon (called from ShowRaceTime 0x520D0 side)
0x003EAF28,g_hudViewMem,data,,medium,p271_hud,two sprite-view memory block pointers (0x4621D0 0x460950)
0x00388560,g_signNames,data,,medium,p271_hud,17 sign texture names (.rdata pointer table)

Context pack gaps
- The pack labelled widget fields (e.g. 0x3fd4a4 "g_hudSlideDirs[9]+0x4", 0x3fd554 "g_boostBarWidgets+0x4?") wrongly: they are CHudWidget::m_owner/m_next of static widgets at base-4/base+8.
- 0x526C0 callee InitSpriteView shows convention but not that args are (view,0x12,0x12,mem) with ECX=0x1880, EDX=0x2F.
- 0x521F0: pack lists g_hudSmall 0x54f898 / 0x54f8d8 as "no decl"; needed a placeholder. Racer struct (+0x3c,+0x70,+0x7c) differs from CTimeRacer (+0x2C8): the widget's m_34 is a different type.
- CBarWidget::Refresh stand-in lived in the driver (not listed as "stand-in" in the pack's callee section since it is the target itself).
