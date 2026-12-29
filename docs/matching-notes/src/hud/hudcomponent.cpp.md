# Matching notes: src/hud/hudcomponent.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The sign style table (TU-local bss at 0x0054F510, three 0x20-byte entries) and the sign
textures the reset below clears (.data 0x00460770-0x00460944, defined at the end of this file).
q17x: they are the boost bar's textures (render/hudboostbar.cpp draws with them). They had names of their own here
(g_signA, g_signTex, g_signMem, ..), so in our link the loader filled other objects than the ones the bar reads.

`SHudSignStyle g_signStyle[3];`
0x0054F510 (b4x: hud/signstyle.h, the countdown points into it too)

## 0x0004DA90 HudResetSigns

FUNCTION: 0x0004da90
f11b 69 -> MATCH: the sign textures are ONE array of 30 (0x4607C8-0x46083C) cleared by one loop: the game's
lone late EAX store to 0x46083C is that loop's last element, which the scheduler delays (a loop of 29 delays
[28] the same way: 25). The loop's zero register (EAX) then also serves memset and the five scalar stores; with
separate tex/tail loops the scalars took B's EDX zero. g_signBits / g_signCore sit before the g_strikePipLayers
loop and g_signHud / g_signFlare / g_signHealth after it (6 -> 0: the game stores B[16] between core and hud).
History (esc421 200 -> 69: the pad is a CVec2 local struct-copied (the game's movss [esp+8] / mov eax,[esp+8] dword copies), the style colour+pad in one 3-iteration loop, A as ONE loop of 20 (ECX zero web) and B as one loop of 17 (EDX web): each fully unrolled loop gets its own zero register; left: the five scalar texture stores share B's EDX zero in ours (game: the EAX zero of tex/tail/memset); tried scalars after the tail loop (106), after memset (112), last (98), before the tex loop (229), tail as 7 (106), pad copies after the tex loop (152), separate colour/pad loops (96); the store schedule of the zeroing of the parallel arrays is interleaved in the original; the array split is a guess from the store addresses; esc309 behaviour fix: the game also zeroes g_signTail[4] (0x46083C), g_signBits, g_signCore, g_signHud, g_signFlare and g_signHealth, which the draft missed: 154 -> 200 with the stores added, same with B[16] split out in the game's order)

## 0x0004DD00 HudLoadSignTextures

`sprintf(name, "boostfirecore%02d", i + 1);`
q9x: the texture names stand here as literals: through the constants above, one address operand of the Finds turns round

## 0x0004E360 CB3HUDComponent::AdjustScalingForSplitScreen

(esc230) The MVP forwarders that were here (CSpriteLayer::CreateNode, CHudSprite::SetImage/SetText,
HudFlush) are __forceinline views in hud/hudwidget.h now: the final link called traps for them.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
