p67_rend report
va | size | status | attempts | note
0x001C18A0 | 0x86 | MATCH | 1 | CFeSpriteDef::SetupRect; natural body (pos = *anchor - pivot*size; copies; draw = Draw2DSprite)
0x001C0F50 | 0x8e | MATCH | 1 | HudFontTextWidth; the driver's stand-in body moved into src
0x001C07F0 | 0x93 | MATCH | 5 | DrawUiItem; needs SUiItem 8-aligned (CVec2 member) for the EBP frame, and locals declared `second, first`
0x001C4950 | 0xa6 | NONMATCHING | 5 | FeTextCellSize: only schedule differs (cmp before zero stores in original)
0x001C1480 | 0xab | MATCH | 2 | FontEqualiseDigits (digit glyph advance equaliser); needs `if (!(0.0f > widest))`
0x001C17F0 | 0xab | NONMATCHING | 8 | InitPoolView2D: ours takes view=ECX/layers=EDX (orig layers=ECX, view=EDX), EDI pushed at entry

New rules
- A recursive function with an EBP frame (no `and esp`) and 2 local items needs the item type to hold a CVec2 (8-aligned); a plain char[] struct gives esp-relative locals.
- Locals with two out-buffers: the stack arg of the callee is the LOWER-declared one; swap declaration order (`second, first`) to swap the slots.
- `if (x >= 0.0f)` gives `comiss x,k; jb`; the original `xorps; comiss 0,x; ja` is `if (!(0.0f > x))`.
- Stand-in for a `this`=ESI callee with stack args: store each stack arg to its own volatile slot; summing them (a + b + ...) uses ESI as a temp and forces `this` to arrive in EAX.
- Stand-in with EDI-only callee-saved param (DrawLeaf a=EDI): add a local `t = g_ret` with many uses after the call so it takes ESI.

Split corrections: none.

Merge items
- include/cg1/uilist.h: SUiItem changed from char[0x28] to {CVec2 m_pos; char m_pad[0x20]} (same size, now 8-aligned); added UiItemIsLeaf (0x1C0890), UiItemDrawLeaf (0x1C0BD0), UiItemSplit (0x1C09E0) placeholder decls; added include core/vec2.h.
- include/cg1/fenode.h: added FontEqualiseDigits(CFont*) 0x1C1480 and FeTextCellSize + fwd struct CFeTextCell 0x1C4950.
- InitPoolView2D (0x1C17F0) is now defined in src/cg1/render2d/render2d_005.cpp as `int InitPoolView2D(int size, int layers, CSpriteView *view)` (returns end of pool memory, `size` is really the root node address). render2d_006.cpp (line 81) and its stand-in still declare it `void`; the mangled names agree, but the 006 stand-in should return int and the declaration be fixed when 006 is next touched. Its first arg is a pointer to the root node and `view` is really the CPool-bearing struct (pool at +0, root pointer at +0x14), not the CSpriteView at +0 (006 passes view+0x18 as the call site shows `mov edx,ebp`).
- harness render2d_004.drv.cpp: old DrawUiItem stand-in removed (now in src); render2d_005.drv.cpp: HudFontTextWidth stand-in removed; CPool::Init and SetupTextBox stand-ins added; HarnessEntry split into unaligned entry + noinline EntryAligned (R7d).

Proposed symbols.csv rows (only new addresses)
0x001C0890,UiItemIsLeaf,func,"item=eax c=stack",low,p67_rend,DrawUiItem callee; not decompiled
0x001C0BD0,UiItemDrawLeaf,func,"item=eax view=ecx a=edi state,sub,d=stack",low,p67_rend,DrawUiItem callee; not decompiled
0x001C09E0,UiItemSplit,func,"item=esi out1=edi out2=stack",low,p67_rend,DrawUiItem callee; not decompiled
0x001C1480,FontEqualiseDigits,func,font=edi,likely,p67_rend,digits 0-9 equal advance
0x001C4950,FeTextCellSize,func,cdecl out/unused/cell,likely,p67_rend,text-box callback; callback address only
0x001C0F50,HudFontTextWidth,func,font=edi text=edx xmm0 result,likely,p67_rend,matched
(0x001C18A0 SetupRect, 0x001C07F0 DrawUiItem, 0x001C17F0 InitPoolView2D already present or declared in headers; check symbols.csv)

Pack problems
- Pack gave InitPoolView2D as (size,layers,view) from 006 without noting size is a pointer and the return value (end pointer) is live (caller 006 stand-in void).
- Pack marked 0x1C4950's callee stand-ins list but none was in the 005 driver; had to copy SetupTextBox/CPool::Init stand-ins.
- UpdateUiList (0x1C0790) now has the real DrawUiItem in-TU; still NONMATCHING (not retried).
