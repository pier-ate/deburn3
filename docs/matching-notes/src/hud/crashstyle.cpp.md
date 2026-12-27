# Matching notes: src/hud/crashstyle.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0004F020 CB3HUDCrashStyle::Init

FUNCTION: 0x0004f020  (k1p 8 -> MATCH: `pool + 1` in a local of its own, set next to `pool`. Older: esc583 22 -> 8: g_hudTextures' address escapes (crashstyle.standins.cpp), which keeps the m_progress/m_localPlayer stores above its load; left: the game stores m_label before reloading m_root for the second AllocSprite (ours loads m_root first); permuter 600 s no gain. esc539 115 -> 22: the bar's size is a named `CVec2 size(width, 27.0f)` used for the pivot product and the size store (the game's extra 0x10 of locals at +0x28, 27*0.6 folded), and the harness's _stricmp is opaque (crashstyle.stricmp.nogl.cpp: the game reloads g_hudTextures after each Find). Left: the game stores m_progress before m_localPlayer and the g_hudTextures load, and reloads m_root after each m_label/m_counter store (ours hoists both); tried esc539: no pool local (worse), m_progress before view/pool (no change), a CTexDict local (no change), a second Init call site with the other widget 0x3FEF88 (no change). Older: pool+1 local, root local per AllocSprite)

`int frontPool = pool + 1;`
named next to pool, not written at each use (8 -> MATCH)

esc66 (esc44 wrapper): called straight from the aligned bodies of SetCount and Update, CrashBreakersLeft
0x17E030's callee BreakerPlayedCount 0x17DEB0 lost EBX in the final link (tools/ebxhunt.py).

## 0x0004F220 CB3HUDCrashStyle::Update

FUNCTION: 0x0004f220
i2p MATCH (14 -> 0): `grow` read through the by-value Get() in the pulse's offset (core/byval.h; named locals 14, a member accessor 30). History: (h17d 14 unchanged, 20 forms of grow / size / pos (sum helpers by reference, component sums, an offset local): 14 at best. esc506 113 -> 14: the closing counter update keeps the scaled size in a local and writes through m_counter at each use (the game reloads it after the size store; one shared `counter` let VC cross-jump the pulse arm's root->pos store into this tail, 113 -> 22), and the driver escapes g_padTime (the game reloads it after the m_size/m_centre stores, 22 -> 14). Left: one instruction: the game adds m_size.x as a memory operand (`movaps xmm1,xmm0; addss xmm1,[edi+0x50]`), ours loads it early; tried esc506: m_size + grow, member-wise sums in all four operand orders (19-28), m_root re-read in the copy arm (18). Older: g_padTime volatile vs plain, per-branch multiply. esc515: the game's x sum is grow.x + [m_size.x] (memory form) and its y sum m_size.y + grow.y; pos temp first (30), a size local, `*&m_size` (14), an off local (25), m_size + grow, a base copy (33): none moved it. Permuter candidate.)

## 0x0004F520 CB3HUDCrashStyle::SetLabel

FUNCTION: 0x0004f520
esc337: the Lerp result is the second colour (the game pushes its copy first, like SetCount's colourHi copy)
and colourLo the first; text id as `bonus ? 0x8A5 : 0x8A4`; pivot declared before pos. esc689: the last
residue (the colour2 copy's store order, 11) was the harness: g_hudManager / g_textBank were not escaped.

esc682 (esc568 wrapper): SetCount holds CVec4 locals; its direct IntToWStr call took the hub's dst=EAX away in
the whole-program link (single-object culprit scan, build/agent_esc682/scan1.py).
