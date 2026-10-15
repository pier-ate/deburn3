p610_close: 0 matched of 20 assigned (about 12 examined, 4 edited and tried). No TU count dropped (whole tree 2632 matched before/after my runs).

va | status | note
0x9FE30 | NONMATCHING (unchanged) | one load schedule (g_fe_56EB58 before list stores); not retried, notes already list tries
0xD4080 | NONMATCHING (unchanged) | xmm numbering only; prior tries cover my ideas
0x991F0 | NONMATCHING (unchanged) | tried fmt local before the COnlineName temporary: fixes the load/add order but regalloc worsens (12 regalloc rows vs 4 moved); reverted
0xA3000 | NONMATCHING (unchanged) | dead `push ecx` + last Release not tail-jumped (a local whose address escapes blocks the tail call; not tried successfully)
0xAB850 | NONMATCHING (unchanged) | count store cx vs ax; not retried
0xB6BB0 | NONMATCHING (unchanged) | depends on callee 0xB6D00 convention
0xB8A10 / 0xCAEF0 | NONMATCHING (unchanged) | same prologue pattern in both (orig stores m_active=bl before loading the first pointer field, ours hoists the load); a rule to find would fix both (+ the "4 moved" in 0xCAE70-style Release functions)
0xBC3E0 | NONMATCHING (same diff) | frame slots of pivot/anchor swapped; reordering the declarations (anchor/pivot/size/sizeTmp, any order) does not change the slots; source now declares them up front (equivalent)
0xF9240 / 0xF9320 | NONMATCHING (unchanged) | draw store scheduling: tried constant `one` local with draw before/after it; the scheduler still places the draw store just before the invSize stores; reverted
others (0xA4BC0 0xB2350 0xB4350 0x714A0 0x739F0 0xB15A0 0xC8BF0 0xE2780 0x7C060) | not attempted beyond reading notes | budget spent on tool-output confusion; notes unchanged

Tool note: tools/tryfn.py prints each function's diff BEFORE its "0x... name: differs" header line (the header closes the block), so the first unlabeled block belongs to the first header; easy to misread as after.
Race note: concurrent _variant_*.cpp files under src/ make harness datacheck crash (FileNotFoundError); --no-datacheck or retry works.

Files changed:
src/frontend/widgets/C_vt_003AB560.cpp
(src/frontend/online/password.cpp and src/frontend/render/render_007.cpp were edited and restored to original text)

No new symbols, no merge items, no split corrections.
