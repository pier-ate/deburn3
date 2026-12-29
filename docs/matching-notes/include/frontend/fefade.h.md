# Matching notes: include/frontend/fefade.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The front end's shared object g_feFade (0x557880, 0x1A00 bytes): the menu colours, the 2D library's sprite pool, the widget list, the
running screen with its fade, and the per-frame text pool. p8x: one object; its 31 parts were globals of their own
(g_feScreen* / g_feColour* / g_feFlag_* and the sprite dictionary). gamemodes/onlinemodeglobals.h had a second view of the class.

0x1C6850: takes a free sprite node from a layer's heap and returns its payload (node+8);
`parent` (in practice m_textureId) is stored at +0x38 of the node (this=ECX, layer=EAX,
parent on the stack, ret 4). Was also declared as `int Find(int id)` (feheap.h),
`FeAllocSprite` (fesprite.h) and hud's CHudView::AllocSprite.
match_m24/m26: the original declares it (parent, layer). Arguments are evaluated right to left, so its
callers compute the layer before they load and push the parent; with (layer, parent) the parent's
load+push came first and took EAX (0xEDC70, 0xEDAF0, 0x96120, 0xED090 MATCH). Call it directly: an
inline (layer, parent) forwarder is not equivalent (it moved ShowCentre 0xB84C0's `parent` to the stack).

The same body inlined: the game inlines FeFree into loops (e.g. 0xD3860) and calls
0x1C68C0 out of line from straight-line code in the same TU, which one definition marked
`inline` can't reproduce (LTCG inlines every site), so the loops use this copy (W4D).
esc678: __forceinline; as a plain in-class inline the whole-program link called an out-of-line copy
five times from 0xD1440 (a harness MATCH).

matching (i4w): VC folds the null test away, but it sets the ECX / EDX order of the push below

+0x14 (0x557A34): the frontend's texture id, the `parent` every widget passes to Alloc. esc70: the
game reads it as a member of this address-taken object, so LTCG keeps its loads in order with
stores through pointers and reloads it after calls. A standalone `g_feTextureId` let LTCG move the
load (Show 0xC6690); esc71 converted every use to this member and removed the global.
