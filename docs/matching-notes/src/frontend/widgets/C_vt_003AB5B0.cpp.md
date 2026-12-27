# Matching notes: src/frontend/widgets/C_vt_003AB5B0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000CB470 C_vt_003AB5B0::Setup

FUNCTION: 0x000cb470
(esc154: matched by the driver: two call sites with different pointer arguments, as the game has three;
one site let LTCG propagate the constant stack arguments and moved the prologue schedule, score 28.)
Builds `count` icon sprites: icon i is texture g_feIconTextures[ids[i]] placed at a[i] (CVec2)
with pivot b[i], size c[i] and the UV rectangle d[i]..e[i], tinted colours[i] (CVec4).

## 0x000CB560 C_vt_003AB5B0::Release

FUNCTION: 0x000cb560
Slot 1: free the icon sprites. FeFree is expanded in the loop (FreeInline, W4D): with
g_feFade.m_texDict.Free the harness's inline stand-in expanded it, but the final link called 0x1C68C0 (esc227).
