p538_const: all 12 candidates checked with tools/tryfn.py (outputs in build/agent_p538_const/); none is the esc48 constant-placement cause. No files changed; TU counts unchanged (no edits made, progress.py not needed).

va | result | reason
0x22F60 | skipped | V00 diff is the order of the field-store groups and lea/store interleave; constants (ebx/edi/ebp) are already loaded at the top in both builds
0x2EF90 | skipped | large structural diff (matrix copies, call args, loop tail), not a constant load
0x4A470 | skipped | diff is the order of the global-load / call sequence (different register/schedule), not a constant
0x4DA90 | skipped | float scheduling in the mulss/addss chain (xmm register choice), not a constant load
0x50A70 | skipped | 273 differing lines, structural
0x51650 | skipped | 19 diff lines: a word-store / load order and a late mulss+store block moved; no shared constant register
0x56DB0 | skipped | 137 differing lines in the target, structural
0x5E6C0 | skipped | 89 differing lines, structural (not inspected beyond size)
0x5FD30 | skipped | SetupOnlineRace: a global load (0x4d3004) placed before vs after two field copies, and a switch-case jmp layout; not a constant. SetupMultiRace untouched
0x6DD70 | skipped | ApplyResult: push ebx position, edx vs ecx register choice, load/store interleave
0x769F0 | skipped | 144 differing lines, structural
0x79880 | skipped | same jle-diamond vs setle diff already documented in the source note
0x79A00 | skipped | game loads movss xmm1 (float 240.0) at the top and uses setle for the bool; source note already attributes it to the jle diamond vs setle, a different cause

Counts: matched 0 / attempted 0 edits / assigned 12 (all diagnosed and skipped).
