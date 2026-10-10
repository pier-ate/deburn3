p432_small report

va | size | status | attempts | note
0x00080270 | 0x14 | MATCH | 1 | HideHintWidget in src/frontend/screens/screens_019.cpp; `if (g_widgetMgr.m_w0D80.m_active) m_w0D80.Release();` (tail jmp). TU 13 -> 14/17.
0x00080BB0 | 0x14 | MATCH | 1 | C_vt_003ABFB4::Slot1 (virtual slot 1) in src/frontend/screens/C_vt_003ABFB4.cpp; same shape with m_w5B58. TU 2/3.
0x0006C700 | 0x15 | MATCH | 1 | flow_018.cpp, named NameEntryActivateFlow (free __stdcall, CFlowSel1D4*): calls NameEntryActivate(&g_screenMgr.m_s3194) (0x7A4F0), then self->m_18 = 0. TU 8/11 (+1; 0x6C410 was and remains NONMATCHING).
bonus GenerateTarget 0x16C4B0 | NONMATCHING | 2 compile-and-compare + 2 score runs | out-of-line FreeSpaceAt/CoverValueAt after the min scan (macro rename, 18 call sites = game's 18) made the harness score WORSE (909 -> 1087); frame 0x48 vs game 0x68. Reverted; note left above the FUNCTION line. Only the 2 inline min-scan uses (lo + loop) are inline in the game; the 18 sites start at 0x16C76F.  ai_014 stays 8/20.

New matching rules: none. Observation: the ctxpack and symbols.csv call 0x6C700 "NameEntryActivate", the same name as 0x7A4F0 (screens_013.cpp); 0x6C700 is the flow-side wrapper, now NameEntryActivateFlow.

Split corrections: none.

Changes to existing declarations (stand-ins updated):
- flow_018.cpp: line-30 declaration comment corrected (NameEntryActivate(void*) is 0x7A4F0); added NameEntryActivateFlow decl; OnMessage 0x6C410 now calls NameEntryActivateFlow(self) instead of NameEntryActivate(this). Driver harness/frontend/flow/flow_018.drv.cpp still stands in NameEntryActivate (now the real callee of the wrapper) - unchanged.
- harness/frontend/screens/screens_019.drv.cpp: removed the HideHintWidget stand-in (now real), HarnessEntry calls it.
- harness/frontend/screens/C_vt_003ABFB4.drv.cpp: removed the C_vt_003ABFB4::Slot1 stub (now real). harness/frontend/screenmgr.drv.cpp:125 keeps its own stub (does not include the src).

Merge items: none (no include/ changes).

Proposed symbols.csv rows (0x6C700 exists as NameEntryActivate; suggest rename to avoid the clash with 0x7A4F0):
0x00080270,HideHintWidget,function,cdecl,high,p432_small,tail-jumps to C_vt_003AB5D0::Release when g_widgetMgr+0xd8a active
0x00080BB0,?Slot1@C_vt_003ABFB4@@UAEXXZ,function,thiscall,high,p432_small,virtual slot 1; releases the list widget g_widgetMgr+0x5b58 if active

ctxpack issues: it named 0x6C700 NameEntryActivate (clashes with 0x7A4F0, so callers' declaration comment was wrong); 0x80270 listed with a blank name for 0x80BB0 (no symbol).
