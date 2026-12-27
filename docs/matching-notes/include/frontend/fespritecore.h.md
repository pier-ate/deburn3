# Matching notes: include/frontend/fespritecore.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

CFeSprite: a sprite allocated from a widget's heap layer (only the fields used), and its two 2D-library
set-up members. Split out of frontend/C_vt_003AB5D8.h (esc230) so that hud/hudwidget.h can forward the
HUD's names (CHudSprite::SetImage / SetText) to these functions without the scroll-bar widget's header.

0x1C1930 (2D library, render2d_005): the plain coloured-quad draw callback. One declaration for the front
end and the HUD (esc491: the HUD's `(CHudSprite *, void *)` copy did not resolve in the full link).
