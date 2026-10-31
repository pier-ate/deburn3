dds2 report
va | size | status | attempts | note
0x000EB5E0 | 0x83f | NONMATCHING | 3 | ddc helper expansions (FeListAllocZ/TakeBlock/Text/TextAt/FindTexture/Image, in src) + new stand-in harness/frontend/widgets/widgets_007.eb5e0.cpp (_stricmp, Draw2DTextB, g_fontSmall escape): 1464 -> 238 (ddc 81). g_k3A1A00 for 120.0f tried: no change.
0x000ECB60 | 0x2ff | NONMATCHING | 2 | do-while with if-guard, hoisted white/kx/scale, field-wise arrow vectors: 246 -> 80 (ddc 48)
0x0012FEE0 | 0x81d | NONMATCHING | 5 | CRandom::Int() loop form, shared int i, model->m_a90 -> pairData, m_160[6]+m_178+m_17c stores: 412 -> 77 (ddc 22)
0x000A86D0 | - | NONMATCHING | 1 | unrolled FE_MENU_ROW macro: 407 -> 77 (= ddc 77)
0x001A9C50 | - | NONMATCHING | 1 | ddc statement forms: 342 -> 221 (ddc 64); rest is likely ddc's harness context (CreateVertexBuffer2 inlined)
0x0019E860 | - | NONMATCHING | 2 | whole QueueCars body in ddc's form: 281 -> 47 (= ddc 47)
0x000871D0 | - | NONMATCHING | 3 | ddc forms (FeFaderBegin, st chain, Slot0 case 0): 305 -> 250 (ddc 64); __forceinline FeFaderBegin -> 305 (reverted)
0x000CC080 | - | NONMATCHING | 2 | ddc row/sel pointer forms tried: 259 (worse than 242), reverted; unchanged 242 (ddc 29, ddc harness differs)
0x0015BD10 | - | not-attempted | 0 | ddc body needs Setup's out in EDI (ddc harness); budget
0x00040B90 | - | not-attempted | 0 | not checkable in our harness (needs real d3d8ltcg.lib)
0x0008BD20 | - | not-attempted | 0 | ddc differs in record copies via RawAt and constants D_ (needs port of CFeTextRecord copies); budget
0x000F0EA0 | - | not-attempted | 0 | budget
0x000ECB60 counted above; 0x000ECB60 and 0x000EB5E0 are the two widgets_007 targets.

TU before -> now:
widgets_007: 0xEB5E0 1464 -> 238, 0xECB60 246 -> 80 (4 matching fns unchanged)
physics_002: 0x12FEE0 412 -> 77
online_004: 0xA86D0 407 -> 77
entitymgr: 0x1A9C50 342 -> 221
C_vt_003AC06C: 0x871D0 305 -> 250 (Show still matches)
world_013: 0x19E860 281 -> 47
C_vt_003AB5A0: unchanged 242
Whole-tree progress.py after edits (filters for 6 TUs): 3210 matched / 4249 attempted, same as before. camera/players, render/water, screens_030, C_vt_003AB558 and C_vt_003AB5A0 not re-run through progress.py.

New rules: ddc's unrolled-per-element macros and open-coded statement splits (separate locals for loaded fields) often score better than loops; try them first. Shared `int i` across consecutive loops.
Merge items: none (no header edits). New stand-in file harness/frontend/widgets/widgets_007.eb5e0.cpp (added; must be listed with the TU's stand-ins).
Pack gaps: ctxpack did not say ddc's harness uses a different widgets_007.setup.cpp (real AddChild/SetupFontText bodies, g_2dTextDraw stubs): porting that likely brings 0xE9DA0 (601 -> ddc 240) and 0xEBE20 too.
