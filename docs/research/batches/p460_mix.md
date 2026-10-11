Batch p460_mix report

va | size | status | attempts | note
0x001020A0 | 0x3b5 (ends 0x102455) | NONMATCHING | 5 compile-and-compare runs | CNetPlayer::Func_1020A0 written as real source (src/net/C_vt_003AC6E8.cpp, end of file). Structure, calls, jump table (ReplayType switch), the PackFull tail (SPoseTailPack), the out-of-line CVec4::operator= copies (inline_depth(0)) and the PushRec loop agree. Left (~215 diff lines): registers (game this=EDI, slot car=EBX, msg=ESI loaded late; ours this=EBX, car=EDI), frame 0xC4 vs 0xB4 (the game keeps pos/rec/pos2/rec2 and separate GetRec temporaries per scope), tail-store schedule, PushRec argument set-up order. tried: operator= vs .v copies for the CVec4 pos, template accessor vs macro (a __forceinline template accessor is NOT expanded under inline_depth(0): use a macro), inline_depth(0) vs none (none inlines operator= and FindFreeSlot).
0x00057FA0 | 0x3a5 (ends 0x58345) | NONMATCHING | 4 compile-and-compare runs | Real source ShowBarEntry (src/hud/hud_012.cpp, free __stdcall function, was a dead stand-in comment in the driver). Calls, switch (types 1, 9, 10-12, 24, default), SetText/SetPromptText/SetupTextBox arguments, tail (PlaceBarGauge / Free) agree. Left (~218 diff lines): register homes (game: entry=EBX direct and unsaved, text EAX->ESI; ours text=EBX, entry=ESI), frame 0x48 vs 0x38, zero kept in xmm7 in the game. tried: member vs free function, parameter order both ways, per-case sprite locals, comparison direction.

Counts: matched 0 / attempted 2 / assigned 2.
Progress after: hud_012 5/7 (Refresh 0x585B0 was already NONMATCHING, new Show is the 7th), C_vt_003AC6E8 34/58 (was 34 matching of 57). No regressions.

Files changed
- src/net/C_vt_003AC6E8.cpp: include audio/sound3d.h; NRAW macro; CNetPlayer::Func_1020A0 (end of file, inside #pragma inline_depth(0)).
- harness/net/C_vt_003AC6E8.drv.cpp: HarnessEntry calls p->Func_1020A0() last.
- harness/net/C_vt_003AC6E8.send.cpp (new): real bodies of CNetSession::FindFreeSlot (0x1B7E40) and CNetPlayer::Func_1B73F0 (0x1B73F0), g_slotCars[8] (0x64B380). It replaces the old netsession.drv.cpp-style sink only in this TU. (harness/net/netsession.drv.cpp:38 still has its own Func_1020A0 sink for the netsession TU: unchanged.)
- src/hud/hud_012.cpp: include frontend/feicons.h; SBarBoxParams; ShowBarEntry (0x57FA0); extern g_font, g_barTitleBuf, FormatTitleText decl.
- include/hud/barwidget.h (ADD only): struct CBarEntry : CBarGauge and `void __stdcall ShowBarEntry(const unsigned short *text, CBarEntry *e, class CBarWidget *owner, int type, float dt, bool fresh);`
- harness/hud/hud_012.drv.cpp: g_barEntry, call of ShowBarEntry at the end of HarnessEntry.
- harness/hud/hud_012.show.cpp (new): FormatTitleText, CHudSprite::SetPromptText, CFeSpriteDef::SetupTextBox stand-ins, g_font, g_hudColourHi, g_barTitleBuf (CHudSprite::SetText, Alloc, Free were already in hud_012.standins.cpp).

New matching rules / findings
- Under #pragma inline_depth(0) a __forceinline TEMPLATE accessor (NetRaw<T>(p, off)) is emitted as a call per use (6+ calls in the first build). Use a macro for raw-offset access in a function that needs inline_depth(0) to keep a header-inline copy (CVec4::operator= 0x116A0, Lerp 0x340E0) out of line.
- 0x1020A0 slot-car CVec4 copy: the game copies the velocity with movaps (`pos.v = car->velocity.v`) but calls 0x116A0 for the GetRec result (`rec = *(CVec4 *)&recSrc`): operator= out of line only for the second.
- 0x57FA0 pos/pivot are (0,0)/(0.5,0) for every text arm; in the type-24 text-box arm a static SBarBoxParams {1.5,1.5,30,-5,g_font,0,-1} with a guard bit at 0x754C60 bit 0 is built once (0x754C48..0x754C5F, same layout as CFeTextBoxParams).
- 0x57FA0 entry layout (CBarEntry, EBX): +0 text CHudSprite* (alloc'd from owner->m_owner->players[owner->m_player].view with layer short +0x98, parent = entry+4), +4 root CHudSprite* (reset to pos 0, size 1, colour 1 each call), +8 UTF16[64], +0x88 y, +0x8C slide time, +0x90 copy of the text sprite's first word.

Split corrections: none.

Merge items for header owners
- include/hud/barwidget.h: added CBarEntry and ShowBarEntry (nothing changed or removed).

Proposed config/symbols.csv rows (only addresses not already in the file)
0x00057FA0,ShowBarEntry,func,custom,medium,p460_mix,text bar entry set-up/refresh (entry=EBX text=EAX owner type dt fresh on stack ret 0x10); caller 0x57C40
0x001020A0,CNetPlayer::Func_1020A0,func,stdcall,medium,p460_mix,builds the local car pose message at +0x6F8 (PackFull) and queues PushRec records for flow cars; caller 0xFC990
0x00463A50,g_barTitleBuf,data,,medium,p460_mix,wide scratch buffer FormatTitleText writes for the HUD bar prompt text
0x00754C48,s_barBoxParams,data,,medium,p460_mix,function-local static in ShowBarEntry (text box params 0x18 bytes); guard bit 0 at 0x754C60

Context pack gaps
- The pack called entry+4 a "CFeTexDict*" and the Alloc `this` unclear; the real Alloc `this` is ECX = owner->m_owner->players[m_player].view (+0x14 + idx*0x70) and entry+4 is the parent (root CHudSprite*).
- It did not list the three zero stores in each arm's pos/pivot as the (0,0)/(0.5,0) pair; reading them needs the push count at every `lea [esp+N]`.
- CPoseMatrixFull::PackFull and SPoseTailPack are defined late in src/net/C_vt_003AC6E8.cpp; the pack does not say the new function must come after them.
- tryfn prints every differing function of the TU, not just the target (hundreds of lines); the target's section is the last one.
