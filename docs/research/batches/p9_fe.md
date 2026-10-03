Report p9_fe (Sonnet). Files: src/frontend/flow/C_vt_003AC1F0.cpp (new), src/frontend/widgets/C_vt_003AB4D0.cpp (new),
harness/frontend/flow/C_vt_003AC1F0.drv.cpp (new), harness/frontend/widgets/C_vt_003AB4D0.drv.cpp (new).

va | size | status | attempts | note
0x0006A100 | 0x2f | NONMATCHING | 5 | C_vt_003AC1F0::Finish. Game pushes ESI once before the cmp and both arms pop it; ours shrink-wraps the push around the 2nd call. Calls/args match (needed stand-in tricks, see rules).
0x000DF960 | 0x2f (real 0x6fb) | not-attempted | 0 | start list cuts the function at 0xDF990; real extent 0xDF960-0xE005B (see split corrections); too large for this batch (jump table, 3 callees w/o stand-ins).
0x000D84D0 | 0x59 | NONMATCHING | 6 | IndexOfId: game keeps a dead second region-switch skeleton (sub eax,0/je/dec/je/dec) before the loop; ours removes it.
0x000D76D0 | 0x5b | NONMATCHING | 7 | CFeFlashSprite::CopyFrom: game copies +0x20..0x37 via lea edx,[eax+0x20] with ESI the only temp; ours uses a source pointer + EDI.
0x000DB480 | 0x60 | MATCH | 1 | FeBlend(float t, int step): cdecl, ClampF.
0x000D6600 | 0x68 | MATCH | 1 | FeSetPairAlpha(CFeSpritePair*, float) (this EAX, alpha XMM0).
0x000D7730 | 0x6d | NONMATCHING | 5 | CFeFlashSprite::SetPhase: control flow identical; only xmm numbering (t XMM1 in game, XMM2 ours) and constant hoisting.
0x000D7610 | 0xbf | MATCH | 3 | CFeFlashSprite::Init; decl order (anchor, pivot, size, colour, f30, i20, b34, b35, b36) gives size=ECX pivot=ESI anchor=EDI.
0x000E1130 | 0xbf | NONMATCHING | 8 | C_vt_003AB4D0::MovePrev: identical except xmm0/xmm1 swap of the on/off colour copies.
0x000D8400 | 0xc9 | MATCH | 2 | C_vt_003AB4D0::RefreshStatus (this on stack, ret 4); needed the RegionCounts helper with two switches.
0x000E11F0 | 0xdc | MATCH | 4 | C_vt_003AB4D0::MoveNext.
0x000D7E00 | 0xf4 | NONMATCHING | 5 | FeSetPulseRect(spr EAX, size ECX, anchor EDX, t XMM1): t is XMM3 in ours; the game uses ESI/EDI temps.
Counts: 5 matched / 12 assigned (11 attempted).

New rules
- Float param xmm number in LTCG is not the declaration index: a callee with a single call site gets the register the caller happened to hold (xmm2/xmm3 in the driver), the game's callee showed xmm1. Declaration order, an extra leading unused float and `t - g` at the call site did not move it. Unsolved.
- Stand-in for a thiscall `this`=ECX + AL bool + 3 stack args (0x73CE0): `this` and bool both arrive directly in a callee-saved reg / on the stack unless copied: derive a local (`int t = (int)this + g_sink[x]`), use it >=2x after a g_fp() call, and use the bool first (`g_sink[0] = flag;`) so it stays in AL. Pin only the 3 stack args. Inline `__asm xor` on esi/edi/ebx made `this` fall to the stack (ret grew).
- Dead `switch` skeleton (RefreshStatus): two region switches in one __forceinline helper (void RegionCounts(int region,int&count,int&full)) reproduce the original's two back-to-back jump chains when both results are used. A switch whose result is unused vanishes (IndexOfId's game copy keeps it: unexplained).
- CVec4 colour pair: `CVec4 c; c = g_x;` then a reload `p->colour = g_x` for the second sprite makes the compiler load once and copy (MoveNext matched this way); the xmm0/xmm1 naming still depends on which sprite is stored first.
- Callee GetCourseStatus(profile=EBX, region, course on the stack): stand-in with two extra long-lived locals (u,v) used after each g_fp() so the profile takes EBX.
- Loop `int n = Scroll(); if (n > 0) { n--; Scroll() = n; Trail(n) }` matched; `Scroll()--` then reading Scroll() did not.

Split corrections
- config/function_starts_vtable_agent.csv: remove the false start 0x000DF990; the function is 0x000DF960-0x000E005B (size 0x6FB). The batch's "0xDF960 (0x2f)" is that false split.

Merge items (all additive, in shared headers)
- include/frontend/screenmgr.h: added `void Start(bool flag, int a, int b, int c);` to C_vt_003ABEBC (0x73CE0, this ECX, flag AL, ret 0xC) and `void Start(int mode);` to C_vt_003ABF1C (0x8C920, this ESI, mode EAX).
- include/frontend/menuflow.h: added `void Finish();` to C_vt_003AC1F0 (0x6A100, this EAX).
- include/frontend/C_vt_003AB4D0.h: added includes core/vec2.h, core/vec4.h, forward decl CFeSprite; members IndexOfId, RefreshStatus, MovePrev, MoveNext, Rebuild; offset accessors ArrowUp/ArrowDown (+0x220/+0x224), Count (+0x252), Status (+0x2A4), Scroll (+0x9B8), ScrollMax (+0x9BC), ScrollFocus (+0x9B4), ScrollTrail (+0x9C0); new types CFeSpritePair, CFeFlashParams, CFeFlashSprite and prototypes FeSetPairAlpha, FeBlend, FeSetPulseRect. NOTE m_entries[26] still overlaps +0x220/+0x224 (entries 23's slot): the real layout is m_entries[23] then two sprite pointers; owner should split it.
- src/assets/assets_010.cpp: GetCourseStatus(CProfile*, int region, int course) has no header declaration (declared locally in C_vt_003AB4D0.cpp).

Proposed symbols.csv rows
0x0006A100,C_vt_003AC1F0::Finish,func,"this=eax",likely,p9_fe,"NONMATCHING push esi placement; sets m_data[0]=1 then opens screen +0x3304 (mode 3) or +0x2340"
0x00073CE0,C_vt_003ABEBC::Start,func,"this=ecx flag=al 3 stack ret 0xc",likely,p9_fe,"screen at g_screenMgr+0x3304"
0x0008C920,C_vt_003ABF1C::Start,func,"this=esi mode=eax",likely,p9_fe,"screen at g_screenMgr+0x2340"
0x000D6600,FeSetPairAlpha,func,"pair=eax alpha=xmm0",likely,p9_fe,"matched"
0x000D7610,CFeFlashSprite::Init,func,"this=eax size=ecx pivot=esi anchor=edi 6 stack ret 0x18",likely,p9_fe,"matched"
0x000D76D0,CFeFlashSprite::CopyFrom,func,"this=eax src=ecx",likely,p9_fe,"NONMATCHING copy codegen"
0x000D7730,CFeFlashSprite::SetPhase,func,"this=eax t=xmm1",likely,p9_fe,"NONMATCHING regs"
0x000D77A0,FeDrawFlash,func,"callback",guess,p9_fe,"flash sprite draw fn, address stored at sprite+0x3c"
0x000D7E00,FeSetPulseRect,func,"spr=eax size=ecx anchor=edx t=xmm1",likely,p9_fe,"NONMATCHING regs"
0x000D8400,C_vt_003AB4D0::RefreshStatus,func,"this on stack ret 4",likely,p9_fe,"matched"
0x000D84D0,C_vt_003AB4D0::IndexOfId,func,"this=eax id=edi",likely,p9_fe,"NONMATCHING dead switch skeleton"
0x000DB480,FeBlend,func,"cdecl float(float,int)",likely,p9_fe,"matched"
0x000DD250,C_vt_003AB4D0::Rebuild,func,"this on stack ret 4",guess,p9_fe,"not decompiled; refreshes the list after a scroll"
0x000E1130,C_vt_003AB4D0::MovePrev,func,"this=eax",likely,p9_fe,"NONMATCHING xmm swap"
0x000E11F0,C_vt_003AB4D0::MoveNext,func,"this=eax",likely,p9_fe,"matched"
0x00408100,g_feColourFade,data,,guess,p9_fe,"CVec4 1,1,1,0.35"
0x004081A0,g_feColourOn,data,,guess,p9_fe,"CVec4 colour"
0x004081B0,g_feColourOff,data,,guess,p9_fe,"CVec4 colour"
0x00571718,g_feBlendScale,data,,guess,p9_fe,"float scale used by FeBlend"

Context pack gaps
- 0x6A100's callees show "no decl" but the screens are g_screenMgr+0x3304 / +0x2340 (0x55C694-0x559390, 0x55B6D0-0x559390); the pack could map global addresses inside g_screenMgr/g_widgetMgr to the member.
- The pack did not note that GetCourseStatus's profile arrives in EBX with 2 stack args (it said regs[ecx(fwd) ebx]); the "(fwd 0x1E050)" ecx entry misled.
- The pack lists the batch item 0xDF960 with the false-start size 0x2f without saying its true size in the task table (only inside the section).
- harness variants.py cannot take blocks that need a static helper before the function; time-out of 120s with 4 variants (needs background).
