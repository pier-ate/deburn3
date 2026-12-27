# Matching notes: src/frontend/render/textwidth.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

render/textwidth. Part of textsprites.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x000F67B0 MeasureFeText

FUNCTION: 0x000f67b0 (MATCH h15b 15 -> 0: both arms add into `sum`, the product is returned inside the arm with `return 0.0f`
after it, and the flag is `visible = visible || ..`; any one of the three alone leaves 14-16. Older notes: esc455: had drifted to 52 (lost `and esp,-8`: the driver's HarnessEntry became an alignment provider after esc440/esc453), back to 15 with SetText/MeasureFeText called through pointer-reached driver helpers; esc302 29 -> 15: the first glyph's flag in its own `first` local copied into `visible` (the game's CL -> BL); left: only the tail, ext in XMM0 where the game uses XMM2 and loads ts.x into XMM0 (`mulss xmm0, xmm2`); no better on the new base: result = ts.x; result *= w, (ext + sum) * ts.x, early return 0, ext = 0 init, float w local, a const float & to ts.x, sx local (all 15), CVec2 ts * w (27); earlier: the first visible flag is built in CL and copied to BL (ours BL directly), and the tail loads ts.x into xmm0 then mulss xmm0,(ext+sum in xmm2) where ours adds into xmm0 and mulss with memory; tried: sum before Find in the loop (62->30), if(!visible&&..) visible=true (29), result var vs early return, float r=ts.x; r*=w, CVec2 operator* (93, worse); esc144: tail forms `w = ext + sum; result = ts.x; result = result * w`, `ext += sum`, `size.x = ts.x; size.x *= ..` and an if/else visible all 29 (unchanged), `visible = false` + if 73, a `noOffset` bool local 96, the multiply per arm 68; the game keeps the 0.0f zero in XMM0 as the not-visible result, so ext goes to XMM2; suspect: an inline bool helper `IsVisible(g)` with return true/false for the first flag, tail shape; best score 29)
w20b (twin 0xF8480, score unchanged 15): the tail as the twin's `CVec2(font->texSize).x * (ext + sum)` temporary is neutral (15);
no change with `result = ts.x; result *= ext + sum`, `float result = 0.0f` at the top, the zero compares written against
`result` (folded), ext as a ternary (25, worse). The game keeps the hoisted zero in XMM0 up to the return (ext goes to XMM2,
ts.x is loaded into XMM0 and multiplied by XMM2); ours frees XMM0 after the last compare.
f38l (15, unchanged): f38d's later-defined-local rule does not reach it. 24 tail forms, all 15: `w` / `sx` float
locals in both declaration orders and both operand orders, `ext += sum` / `sum += ext`, `ts.x *= w` in place (with
and without ts.y), a `const float *` to ts.x, a `size.x` temporary, `return sx * w` inside the arm with the zero
return after it; `(ts * w).x` through CVec2::operator* 47 (build/agent_f38l/sf67b0_a.py, sf67b0_b.py).

The offsets of the glow's eight passes, read by the next file (textsprites.cpp). dp1: here by its address, right behind this file's header vectors.
