# Matching notes: include/hud/hudwidget.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Placement as a header inline (the HUD twin of CFeSprite::Place in frontend/C_vt_003AB5D8.h):
pos = anchor - size * pivot. Expanded in 0x585B0 CB3HUDScore::Refresh (esc51): the by-reference
arguments live across the expanded body, which gives the game's extra temporary slots.

Show part of a texture in this sprite: CFeSprite::SetImage 0x001C19A0 (frontend/fespritecore.h;
ret 0x18, size in ECX, pivot in EDI, uv1 in EDX). esc230: a __forceinline view, not a second
function: an out-of-line HUD name had no body outside B3_MVP, so the final link called a trap.
Harness stand-ins define CFeSprite::SetImage. The view is not neutral for every caller: where it cost
a MATCH (0x4F880, 0x4F630, 0x51650, 0x51970, 0x59BD0, 0x5A3F0) the caller calls
((CFeSprite *)spr)->SetImage/SetText directly, which keeps the old out-of-line call's code.

Lay out a text string in this sprite: CFeSprite::SetText 0x000F68E0 (`this` and seven more on
the stack, ret 0x20; text in EAX, pivot in ECX). esc230: a __forceinline view (see SetImage).

(esc68) No SetFontText view here: call ((CFeSpriteDef *)spr)->SetupFontText (frontend/feicons.h).
A second name for 0x1C1B20 became an /ALTERNATENAME alias in the final link, and an alias target
keeps its declared convention (this=ECX, all on the stack) instead of the game's ESI/EAX/XMM2.

CGt2dFrame::AddChildAt 0x001C15A0 (cg1/fenode.h): this=EDX, pos=EDI, scale=ESI, colour on the stack
(ret 4). esc230: a __forceinline view (the HUD name had no body outside B3_MVP).

0x001C67D0 (first=EAX, this=ECX, count on the stack, ret 4) is CSpriteView::Render
(cg1/spriteview.h). esc230: a __forceinline view (the HUD name had no body outside B3_MVP).

0x001C66F0 (this=EAX): CSpriteView::Reset (cg1/spriteview.h); forwarder, no final-link alias (esc54).

The HUD palette, filled by Construct (0x526C0). The widgets read it by absolute address
(push 0x54FA30 = &g_hudManager.white); as members of g_hudManager, not separate globals (esc130).
Values as Construct sets them (RGBA / 255); the names come from the users, not the colours.

Flush the 2D queue in a blend mode (0x001C82E0: mode=ESI). The polygon 0x001C7710 (was HudDrawPoly here)
is Draw2DTexturedStrip (cg1/twod.h, the game's order; esc100). esc230: the HUD's name for Set2DMode
(cg1/twod.h), a __forceinline view; harness stand-ins define Set2DMode.

0x4D990 as the game compiled it: cdecl, hidden return slot first (the caller pushes the static's address),
topLeft on the stack, texSize=ECX, size=EDX.
esc656 (tools/paramswap.py): the names follow the definition (C_vt_003AB368.cpp); they were (texSize, size,
topLeft) here, the same types in another order, which links and passes each argument for the other role.
