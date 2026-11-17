w6a: stack frame slot order research. Full report: docs/research/batches/w6a.md

va | size | status | attempts | note
0x185360 | 3267 | NONMATCHING | 1 analysis | 662 unchanged; rule explains nothing alone, U/A tie pair documented
0x1824C0 | 1119 | NONMATCHING | 1 variant (113, reverted) | 51 unchanged
0x5CA10 | - | not-attempted | 0 | see w4d variable-index lead
0x5B670 | - | not-attempted | 0 | same

New matching rules: see "Rules" in docs/research/batches/w6a.md (reference count desc = ascending address; tie = earlier last
use lower; shared slot ranked by max member; dead refs count 0; loops do not weight; names/declaration order never matter).
Split corrections: none. Merge items: add the rules section to ltcg-matching.md and one line to RULES.md (text in the md).
symbols.csv rows: none.
