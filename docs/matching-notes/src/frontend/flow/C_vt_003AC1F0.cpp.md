# Matching notes: src/frontend/flow/C_vt_003AC1F0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0006A100 C_vt_003AC1F0::Finish

FUNCTION: 0x0006a100 ?Finish@C_vt_003AC1F0@@QAEXXZ
(esc158: the entry `push esi` comes from the stack-alignment frame: both Start callees are aligned in the
game (alignscan), so Finish keeps one fixed aligned frame and saves ESI at entry; the driver's stand-ins
now carry ALIGN_NEED. Without it c2 shrink-wraps the push into the else arm, score 11.)
