# Matching notes: src/hud/takedowns.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00059D20 CB3HUDTakedowns::Init

FUNCTION: 0x00059d20  (k1p 18 -> MATCH: `pool + 1` in a local of its own, set next to `pool` (0x4F020); in the link too once g_hudWideBar escapes, config/data_cppescape.csv, else 8. Older: esc616 87 -> 49: bar u/v through `float *uv = &bar->u` (hud/laptimer's esc107 form);
left: player EDI/view EBX swapped (17 regalloc rows), the label pivot/pos stores (the game stores pivot.y before the
pushes and pos.y last; esc590's split member order gives other rows, 49). Older: player/pool web EDI vs view EBX swapped, ours EBX/EDI; bar u store scheduled late and v store after size; tried: Place helper for the bar, u before size, u/v after Place, pool/view order swap, m_progress first, bar pivot local, v before u, view decl after m_progress (98), icons-first (110); suspect: the game computes m_progress (imul edi,player*0x27e0) before the view lea (ebx), but moving the view decl after m_progress scores worse; the old score-56 build used separate g_hudBarColour/g_hudWhite globals, retired (esc130), so it no longer reproduces; compare look-alike hud_010 0x53ED0; best score 73 with the old shared SetText stand-in (this=EBX, ret 0x1c: unfaithful); esc457: score 115 with esc425's faithful SetText (this + 7 on the stack, ret 0x20), the same source; the frame is then 0x28 where the game has 0x18 (16 bytes more locals), the lead to follow; esc507 115 -> 87: the bar's locals and SetText's pivot/pos each in a `{ }` block share the game's slots (frame 0x18); left: player EDI/view EBX swapped, bar u/v stores scheduled after pos/size, view-after-m_progress 112;
f38j (score 18 = 17 regalloc rows, the swap only): every position of the view and pool declarations among the five
member stores (41 orders) 24-55, none below 18 (view after two stores gives player EDI but then view reuses EDI and
pool takes EBX unspilled, 43); a `CB3HUD *hud` local with hud->view.AllocSprite 56-64; the progress pointer or a
CRacer * as a named local, at the top or after pool: 18, same code)

`int frontPool = pool + 1;`
named next to pool, not written at each use (18 -> MATCH)

## 0x0005A010 CB3HUDTakedowns::Refresh

FUNCTION: 0x0005a010  (l1s 12 -> MATCH: the height computed before the literal's copy; the older notes tried that with the harness
still at fault. h16d: 14, the same rows in the link (was 40 / 205). The harness's Utf8ToUnicode ended in asm
clobbers, which hid its reads and writes from this caller; with the real body the old text scored 212 and VC read the
threshold after the call. The end of the copy in a local before FormatInt gives 46, `at` initialised before the height 39;
g_graphicsManager.m_font, g_textBank and g_hudFontTextDraw escaping in the harness, as in the link, 14. Left: a scheduling tie, the first
height product and at[8]'s store one place early (~60 forms, a statement sweep). Older notes, wrong harness: h5h 64 -> 40:m_next re-read into a local for nx (the game's EAX; m_nextCount then gets EBX and
is copied to ESI for the call), the first scale stored through a pointer, height before the literal's copy. Left, all
scheduling: the colour copy one push early in the SetText set-up, the last two float steps of height, the bank's strings load,
g_hudFontTextDraw before the textScale.y store. No gain (60 forms): text + scale helpers, param locals, name / threshold
locals, colour through a pointer / const / second copy. Older: the copy is the plain WStrCopy 0x1B2DF0 (esc41); esc425 221 -> 92: the height constants are .rdata objects g_k3A7F34/g_k3A7950 (game keeps 10.0 in XMM1 and multiplies twice; harness/hud/takedowns.consts.nogl.cpp), each SetupFontText call gets its own zero/pos CVec2 pair in a block (the game re-stores the zero and rebuilds pos with y kept in XMM5), the label's pos.x/size.x read into float locals first, the second x computed before `spr = m_nextCount`, and SetText's stand-in given the game's convention (this + 7 on the stack, takedowns.standins.cpp); left: stack-slot packing of the first block (game: Lerp temp at +0x30, ours +0x50; pos/pivot declared before colour: 195, worse); esc536 (92): game Lerp temp 0x30 reused for pos, colour 0x40, pivot 0x28; colour assigned / at the top (92) / before lx (186), pos+pivot in a nested block (112), a cnt local (92) or no local (153) for m_nextCount; f10b (64 now): the game keeps m_nextCount in EBX (over `this`) and copies it to ESI for the call, with m_next in EAX for nx; ours has it in ESI and m_next in EBX; a separate `count` local used after the second SetupFontText is copy-propagated away (64, no change))

`float height = m_pulse * g_k3A7F34;`
two statements: in one, VC folds 10 * 10 (q19x)
