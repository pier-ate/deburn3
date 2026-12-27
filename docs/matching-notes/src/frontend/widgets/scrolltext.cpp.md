# Matching notes: src/frontend/widgets/scrolltext.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`CVec2 s_border(16.0f, 16.0f);`
0x407B00 (esc399: external linkage; q33x: constructed, as its place in .data says)

`CVec2 *sz = &n->size;`
esc613: esc612's size pointer keeps the pos zeros first

## 0x000D0150 C_vt_003AB498::Setup

FUNCTION: 0x000d0150 ?Setup@C_vt_003AB498@@QAE_NPBUCVec2f@@0PBGH@Z (esc677 MATCH 64 -> 0: harness with the REAL
SetupTextBox (scrolltext.r2d5.cpp: it writes XMM0-5 only, so the zero stays in XMM7 and the frame is 0x20)
64 -> 36 = the ltcgfull score; `pivot` declared before `anchor` (the game stores the pivot right after Alloc
returns, between the two anchor loads) 36 -> 0. History: esc613 90 -> 64: the AddChild and
FeResetRect stores in the game's order (esc612: size through CVec2*, the block advance after all the block-relative
stores); left: the zero lives in XMM7 for the whole body (ours XMM1, so the later XMM numbers shift) and the
frame is 0x28 (game 0x20); one shared CVec2 zero for pivot/panel 65, s_window.origin memberwise 133; esc567 92 -> 90: the setup stand-in file no longer escapes &g_graphicsManager.m_fontSmall (tools/escprune.py);esc399 138 -> 92: the game re-reads s_border (0x407B00) after every store through m_clip (4 loads), ours kept both floats in XMM2/XMM3: s_border has external linkage and the driver escapes its address (g_w498BorderEscape), so the sprite stores may alias it; making it non-static alone was neutral. Left: the AddChild stores (below) and the zero in XMM7 (ours XMM1) for the whole body. Earlier: convention (this=EDI, pos=EBX direct, size/text/mode stack, ret 0xC), frame and call set-up match; the inlined AddChild stores the parent, then pos/size/colour ascending with xmm7=0 and xmm0=1.0, ours hoists the size/colour stores above the parent store and pos last (same unsolved issue as 0xC4170/0xC9F50); sub esp 0x28 vs 0x20; tried: float zero/one locals, pos/size via CVec2 locals, driver caller with/without aligned frame)
Lays `text` out in a clipped box at `pos` (size `size`): a clip node, the text sprite (scrolled
by the cursor functions below) and a panel frame. this=EDI, pos=EBX, ret 0xC.

## 0x000D0610 C_vt_003AB498::PlaceCursor

`CVec2 size(frame->size.x - s_border.x, krTextSize + krLineGap);`
q28x: the number (0x3897A8), not the start-up constant 0x570FA0 (0xD0667)
