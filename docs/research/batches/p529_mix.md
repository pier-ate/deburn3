Batch p529_mix report

TU counts (python tools/progress.py <tu>):
  render_023        before 1/2 matched, after 1/3 matched (new function DrawScreenBlur is NONMATCHING)
  C_vt_003AC0F0     before 12/16 matched, after 12/17 matched (new function Func_ACB90 is NONMATCHING; no regression)
  entitymgr         after 23/38 (only checked after the caller edit; not measured before)

va | size | status | attempts | note
0x000461C0 | 0x130d | NONMATCHING | 1 | DrawScreenBlur(const float *p), p in EAX. MVP draft Mvp_DrawScreenBlur_461C0 promoted to real source in src/render/render_023.cpp (draft removed; EntityMgr_Prepare in src/debug/entitymgr.cpp now calls DrawScreenBlur). Clamps now MaxF/MinF (the game's inline-asm helpers: movss [a]; movss xmm0,[a]; maxss xmm0,[b]). Game fully unrolls the four taps through CVec2 temporaries copied via integer registers, pow on x87 (call 0x244E9C), frame 0x184; ours is a rolled loop of plain floats, frame 0x130. Not iterated further (structure differs wholesale).
0x000ACB90 | 0x11c5 | NONMATCHING | 2 | COnlineScreen3AC0F0::Func_ACB90: 11 x 4 table layout (row/column extents, title+caption labels, 10 rows of 2 labels + icon, arrow icon, 11x4 cell callbacks). Real body replaces the driver stand-in. Offsets via RawAt<T>(this, off) with TODO(merge) (record area is padding m_18). Differs in store order / constants hoisting / frame size (0x28 vs 0x38).

Files changed
  src/render/render_023.cpp (DrawScreenBlur added, MVP draft removed, include core/maths.h)
  src/debug/entitymgr.cpp (prototype + call: Mvp_DrawScreenBlur_461C0(void*) -> DrawScreenBlur(const float*))
  src/frontend/online/C_vt_003AC0F0.cpp (Func_ACB90 added at the end; local structs SOnlineAxis3AC0F0 / SOnlineCell3AC0F0, SetAxis helper, extern decls for g_fe_464618, g_46469C, g_fontSmall, g_fe_57C2F0, FeDrawCell, FeDrawCellText, BuddyRosterHasMessage)
  harness/render/render_023.drv.cpp (calls DrawScreenBlur(g_blurParams) before DrawScreenBlur2)
  harness/render/render_023.d3d.cpp (new: includes render/d3d.standins.cpp + D3DResource_Release stand-in)
  harness/frontend/online/C_vt_003AC0F0.drv.cpp (removed the Func_ACB90 stand-in; added globals g_fe_464618, g_46469C, g_feIconUVs, g_fontSmall, g_fe_57C2F0; stand-ins FeDrawCell, FeDrawCellText, DrawFeIcon, FeDrawIconTextAt, BuddyRosterHasMessage; includes cg1/fenode.h, frontend/fedraw.h)

New rules / findings
  - 0x461C0's clamps are MaxF/MinF (stack-spilled maxss/minss), not compares; order max(ax,left) max(ay,top) min(bx,right) min(by,bottom).
  - Func_ACB90 shows the 3AC0F0 screen's record area: SAxis {float a,b; bool flag} (0xC) rows at +0x38 (11), columns at +0xBC (4); cells {draw,drawText,data} (0xC) at +0xEC, 4 per row (0x30); labels 0x50 at +0x320 / +0x690 (10 each) and +0x640 (title), +0x9B0 (caption); icons 0x40 at +0x9E0 (10), arrow icon +0xC60; header +0x18 CVec2(-1,-1), +0x20 rows=11, +0x24 cols=4, +0x28/+0x2C/+0x30 pointers to those arrays.
  - 0x211460 (BuddyRosterHasMessage) and 0x211360 (BuddyRosterIsBlocked ==1) gate the icon callbacks 0x1C4320 / 0x1C4A00 per friend; names table at 0x57C2F0 (16 bytes each, g_buddyClient+0x124).

Split corrections
  - none. Size notes: Func_ACB90 ends at 0xADD54 (ret at 0xADD54), matches the batch size 0x11C5; DrawScreenBlur ends at 0x474CB (ret), 0x130D bytes. The ctxpack disassembly stopped at 0x1000 bytes for both.

Merge items
  - Header owners: add typed fields to COnlineScreen3AC0F0 (screens_C_vt_003AC0F0.h) for the table records above; g_fe_464618 should become a g_carSlots member (already a TODO in C_vt_003ABF34.cpp); declare g_fe_57C2F0 in cg1/buddyclient.h; BuddyRosterHasMessage (0x211460) has two extern "C" declarations (C_vt_003AB560.cpp, C_vt_003AC0F0.cpp): move to buddyclient.h.
  - build/mvp/traps.csv still lists ?Mvp_DrawScreenBlur_461C0@@YAXPAX@Z (0x000461C0, src); the symbol is now ?DrawScreenBlur@@YAXPBM@Z. Regenerate/update before the next mvplink.
  - config/symbols.csv row for 0x461C0 exists (DrawScreenBlur, params=eax).

symbols.csv rows proposed
  0x00057C2F0,g_fe_57C2F0,data,-,low,p529_mix,friends' name table (16 bytes each; g_buddyClient+0x124)

ctxpack gaps
  - Pack listed both functions as 0x1000 bytes (disassembly cut) while the batch gives the real sizes; the callee list for Func_ACB90 was only the shared loop tail 0xADD37 (a jump target inside the function, not a callee); the real callees (0x211580 BuddyApiFind, 0x211360, 0x211460, callbacks 0x1C3750/0x1C4750/0x1C4320/0x1C4A00) were not listed because the pack only scanned the first 0x1000 bytes.
  - No mention that the MVP draft Mvp_DrawScreenBlur_461C0 existed in the same file (found only via the task note).
