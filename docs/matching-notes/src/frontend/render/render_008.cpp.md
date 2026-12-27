# Matching notes: src/frontend/render/render_008.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000F96F0 DrawFeQuad

FUNCTION: 0x000f96f0
The resolved rectangle (pos, size, colour at +0x10) as a 4-point strip with the uv rectangle of ctx
(uv0, uv1) and a vertical alpha ramp: the top edge's alpha is scaled by ctx a0, the bottom's by a1.
esc60: the corners are CVec2 copies (pts[0] = pos, pts[3] = size + pos, the other two member-wise from
those), as the game's GPR dword copies show. Written as float scalars (x0, y0, x1, y1) the body needs no
integer temporaries and LTCG gives quad=ECX / ctx=EAX, the reverse of the game, costing the two callers
above their MATCH. The scale vectors are block-scoped temporaries sharing one slot (game: [esp]).

The tab panel's data (esc220; only DrawFeTabPanel reads them, placeholder names). Separate CVec2
globals in definition order: the zero ones are in .bss (0x4A35E0..), the others in .data (0x409300..).
Per size: the texture size, then the uv corners of the left cap (top-left, bottom-right), the middle
(bottom, top: only .x of the bottom one is used as u) and the right cap (bottom, top).

## 0x000F9850 FeDrawListBar

FUNCTION: 0x000f9850 (j1b 6 -> 0: both arms of the tint test set edge and centre; VC moves the shared product above the branch
and loads the global first. Older notes: h10d 40 -> 6: the middle's width is written out in both sums, no `mid` local. esc220: frame, flow, uv/colour/texture code match; differs in the x-column
registers (left in XMM2 not XMM3; x3 computed in x2's register so pts[4].x/[5].x are stored early, the game
computes x3 in mid's register and stores pts[6].x/[7].x early) and the wide colour/sprite colour load order;
tried: x1..x4 locals (108), pts fields (69), running x, x2/x3 locals, commuted adds, top/bottom/x/y locals,
mid declared early, ternary centre, colour local/reference, *= forms, left/right ternaries; found: the uv
columns as one forceinline helper with an if on flags&1 (185 -> 108) and Set2DTexture in both arms of an
if/else instead of a ternary argument (cmov -> the game's branch, 69 -> 40); best score 40)
f9d: 13 more forms, none below 40: `pts[4].x + mid` in either or both sums, `mid + pts[5].x`, `mid +=` running
forms, left/right declared or assigned in the other order, a `bottom` local, mid as four statements (all 40);
pts[6].x before pts[5] (56), mid before pts[2] (65), all x then all y (86), `q->colour * wide` (56), `edge *=`
(114). The x6 add direction (game: mid's register is the destination) does not follow the source operand order.
The list widget's row bar (the sprite draw callback C_vt_003AB520::Select 0xEAA10 and 0xC5E55 store at
+0x3C) as one 10-vertex strip: a left cap, a middle stretched over two columns, a right cap.
ctx flags: 4 = the large size (caps 49/22 wide, other texture and uvs), 2 = the middle columns get the
g_feFade.m_panelA tint (else the edge tint), 1 = draw the right cap (else the middle's uvs continue).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

(p9x) one start-up part each; the order fits both blocks, 0x409308.. (a part that is not 0) and 0x4A35E0.. (the constant part is 0)
==== end of data ====
