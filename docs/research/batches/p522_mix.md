Batch p522_mix report

Table
va         | size  | status      | attempts | note
0x0002C640 | 0xC2E | NONMATCHING | 6        | DrawTrafficDebug2C640 (src/track/track_002.cpp, new TU file + harness/track/track_002.drv.cpp + track_002.vec.cpp). Compiles; prologue, CRGBA::Set x2, BeginDebugDraw, BindShadowTexture and the render-state block agree; 535 diff lines remain. Frame 0x164 vs 0x154 (game puts a/b/c/d at 0x40-0x70, dir 0x80, e/f at 0x20/0x30 sharing the two green vectors' slots), game peels the first loop iteration and expands DrawShadowConst5 (const 4 + draw) in the later copies. Tried: block-scoped colours, colour/vector declaration order, forceinline vertex setter, assignment vs copy-construct of a..d, function-scope dir/e/f.
0x000A1AC0 | 0xB7A | NONMATCHING | 4        | COnlineScreen3ABF34::Func_A1AC0 (src/frontend/online/C_vt_003ABF34.cpp). Real layout code now (was a harness-only stand-in). ~513 of 571 diff lines: the game keeps 310/-1/24/1/10/21/14 in xmm0-xmm6 up front and builds CVec2s through stack temps; ours reloads constants. Tried: rolled vs straight-line width table, int vs char loop counters.

Counts
matched 0 / attempted 2 / assigned 2.
progress.py (TU-name filter): C_vt_003ABF34 before 24/46, after 24/47 (no regression; the new function is the 47th, NONMATCHING). track_002 before: no src file, after 0/1. app_002 4/7, shadow 10/10, physics_003 3/4 after (neighbours that include the touched header; not re-measured before, only re-run after).

Files changed
- NEW src/track/track_002.cpp
- NEW harness/track/track_002.drv.cpp, harness/track/track_002.vec.cpp (includes src/gamemodes/gamemodes_016.cpp for CVec4::NormaliseLength 0x2C0D0)
- src/frontend/online/C_vt_003ABF34.cpp (Func_A1AC0 body + SOnlineCol struct + 3 externs, inserted after Slot1)
- harness/frontend/online/C_vt_003ABF34.open.cpp (removed the Func_A1AC0 stand-in)
- harness/frontend/online/C_vt_003ABF34.drv.cpp (g_feIconUVs[4] -> [9]; added g_feCameraTarget (16-aligned), g_fontSmall, g_fe_464618 definitions)
- include/physics/physicsdebug.h (added declaration DrawShadowConst5(int, int) // 0x43EC0)

New matching rules / findings
- 0x2C640 shape (for the next attempt): walk back along node link 0 (m_seg[0]/m_next[0]) from g_roadSegs[0] to the first segment, node += g_trafficWorld.m_363A4 - first word of the node record; then per node build A,B = road points (-5 on y), C,D = same (+20 on y) and draw a 6-vertex mode-5 strip (stride 0x20, packed colour at +0x18) via DrawShadowConst5; nodes whose (flags&7)==5 draw two fade end caps (NormaliseLength of the y-less A->B / B->A direction, clamped to 5) instead of one ribbon. Colours: CVec4 (0,.5,0,0) and (0,.5,0,.5) through the out-of-line CRGBA::Set, whose two stack slots are [esp+0x14]/[esp+0x1c].
- 0xA1AC0 shape: a row of 7 x 6 column-callback triples (draw, text, ctx) at this+0x11C with stride 0x48 per row (the header's m_rows at +0x188 does not agree: 0x188-0x11C is 1.5 rows; re-derive before using m_rows), icon records of 0x40 bytes from +0x890 (CVec4 fade, CVec2 size, CVec2 half, CFeUVRect, int texture at +0x30), text sprites at +0x750/+0x7A0, six rows of sprite records.
- The first-use CVec2 temporaries whose y the game never writes (this+0x54 per row 0xA10 block, +0x94) are probably CVec2 locals with only .x assigned; left unstored.

Split corrections
- None found. track_002's range (0x2C640-0x2D270) holds only this function (0x2C640-0x2D26E) plus padding; it is not track code (AI road debug draw, called from CAppState::DrawDebug when app+0x25F1 is set). track_001 (0x2C140) is the sibling near-traffic debug draw.

Merge items for header owners
- include/frontend/online/screens_C_vt_003ABF34.h: COnlineScreen3ABF34 m_rows (SOnlineRow x6 at +0x188) conflicts with the 7 rows of 6 columns at +0x11C written by Func_A1AC0; new fields for +0x60..+0x118 (list-widget parameters), +0x340.. (cell sprites), +0x390.. (row sprite records) would replace m_pad04 (add size/offset checks).
- include/physics/physicsdebug.h: DrawShadowConst5 declaration added (src/render/shadow.cpp defines it).
- src/frontend/online/C_vt_003ABF34.cpp: g_fe_464618 (0x464618 = g_carSlots+0x600) and (&g_fe_56EBB8)[9] (0x56EBDC) are interior aliases of existing globals: TODO(merge) into members; g_feCameraTarget (0x557990, declared char[]) is read as a CVec4.

Proposed symbols.csv rows (addresses not yet in the file; names are descriptive, confidence low)
0x0002C640,DrawTrafficDebug2C640,function,cdecl,medium,p522_mix,AI road ribbon debug draw (fade end caps at flag-5 nodes); called from CAppState::DrawDebug
0x00043EC0,DrawShadowConst5,function,cdecl,high,p522_mix,sets vs const 0x70 from g_shadowConst then RwXbDrawWithState(5,count,verts,0x20) (may already exist)

What the context pack got wrong / was missing
- Pack says the A1AC0 harness has "no decl/stand-in" for 0x5576f0.. globals: they are g_feIconUVs[4..8] (16-byte CFeUVRect stride), and the driver's g_feIconUVs[4] had to grow to [9].
- The pack's ctxpack for 0x2C640 lists 0x1d7d50 (RwXbDrawWithState) as "?"; it is the inlined tail of DrawShadowConst5 (0x43EC0) in the later loop copies.
- 0x75D5A0 (listed as "?") is g_rwXbRenderState[0x40]; 0x75DC80 is g_rwXbRenderStateDirty[0x40] (RwXbSetRenderState(0x40, 0) inline).
- tryfn.py for a TU prints every target's diff, not just the requested one; the requested function's block is between its neighbour's MATCH line and its own "differs" line.
