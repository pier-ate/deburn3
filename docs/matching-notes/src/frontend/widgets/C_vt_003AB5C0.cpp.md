# Matching notes: src/frontend/widgets/C_vt_003AB5C0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Widget C_vt_003AB5C0 (g_widgetMgr+0xF08) (config/tu_split.csv tu 303, 0xCB5F0-0xCBDE0,
.CRT$XCU segment 288: headers H1 H2 H3 H5 H4 H6). The two CFeListPos helpers at the end
(0xCBDA0, 0xCBDC0) are defined here; of the widget itself only Release is decompiled so far.
(q37x) All code reads this file's copy of the header's 320 (0x00396EB0): its name for the other files.

## 0x000CB5F0 C_vt_003AB5C0::Func_CB5F0

FUNCTION: 0x000cb5f0
(h6w 31 -> MATCH: the harness links the real SetText 0xF68E0, which takes pos on the stack; the source already
matched in the whole-program link. Earlier notes: h5w 62 -> 31:c1 / c2 at function scope and c1 reused for the images (48: every stack slot of the frame right), s_textY through one local set in the text block (33), SetText's stand-in without a pin on pos, as in src (31); left: the text block's schedule (the game pushes FLT_MAX first and stores textPos last) and textY kept in a spill slot, where the game re-reads s_textY into XMM1; tried: one pos vector for text and image 54-173, textPos as a temporary 48, textY re-read in the image block 48, s_textY by reference 87-101; w27a 102 -> 68: the text block's vectors declared size, pivot, anchor like the two bar blocks (the game stores them in that order: 84), and `sp = m_20` read AFTER the vectors, before the flag (68). Left: only the frame packing (game: three shared CVec2 slots +0x18/+0x20/+0x28, c1 and col sharing +0x30, c2 +0x40; ours: third CVec2 slot +0x38, c1 +0x20, col sharing c2's +0x40), the SetText schedule that follows from it (the game pushes FLT_MAX right after the Alloc call and stores textPos among the pushes) and the image constants' XMM numbers (game 80/40/iconX/textY = xmm2/3/4/1, ours 1/2/3/4). w27a tried, no change at all: c2 declared before c1, textPos as an argument temporary `&CVec2(320, s_textY)`, s_textY read directly in both image blocks instead of an iconY local (kept: simpler); worse: c1/c2 as by-value temporaries from a WithAlpha helper (struct return copied through memory). esc399 136 -> 102: the arrow images read s_icon_x/s_textY once into float locals and give EACH SetImage call its own scoped size/pos CVec2s (the game re-stores 80/40 into a fresh slot for the second call and keeps 80/40/iconX/textY in xmm2/3/4/1 across the first: SetImage is a leaf for XMM); left: the frame slot packing (game bar/text anchors at +0x28 and c1/col at +0x30, ours anchors +0x38, c1 +0x20) and the SetText block's FLT_MAX push/320/textY schedule; esc399 tried with no effect at all on the slots: declaration order of size/uv/pos in the second image block, textPos declared before c1, col after the floats; worse: one shared CVec4 for c1 and col (110), unscoped second image block (108), textPos first in the text block (111); score 136 from 207; tried: per-part scoping of the bar/text/image locals (202), `int isText` set by an if (177), a plain if-flag before the SetupText call (147), `CFeSpriteDef *sp = m_20` declared at the text block head (136, kept), sp hoisted to after the Alloc calls (168), flag before the bar vectors (197), one bar block sharing size/pivot (269), image vectors hoisted out of their block (171), two SetupText arms (217); suspect: the game loads m_20 into ECX before the flag test and shares the bar vector slots, and the SetText push order/constants differ; best score 136)
Shows the widget: a root node with two fading bars, a text line, and a mirrored pair of arrow
images (arg == 1 flags the text). Always returns true (mov al,1).

## 0x000CBA80 C_vt_003AB5C0::Slot0

FUNCTION: 0x000cba80 ?Slot0@C_vt_003AB5C0@@UAEXH@Z
esc385 (105 -> MATCH): the step's image swap is written out in BOTH arms (texture, palette 0 through
CFeImageCtx, size from a CVec2 local): the two copies tail-merge, but each counts its palette zero first,
which gives the game's EDX zero register in place of our hoisted 3.
Slot 0 (per frame; `arg` is the float frame time passed as its bits): a four-state fade of the
text line and the two arrow images (0 fade in, 1 hold, 2 fade out, 3 re-arm and step to the
next position, m_31 counts the steps).
