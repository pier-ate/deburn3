p404_phys report
va | size | status | attempts | note
0x0010C550 | 0x17 | MATCH | 1 | CrashKindIsLow: *k==2||*k==0||*k==1
0x0010C570 | 0x17 | MATCH | 1 | CrashPairBytesSet: x[0x19] && x[0x18]
0x0010C590 | 0x17 | MATCH | 1 | CrashPairPtrsSet: x[3] && x[5]
0x0010DD20 | ~0x600 | not-attempted | 0 | large (aligned frame, 12 calls, stand-ins in two harness files); skipped

TU check: tryfn run shows 13/18 matched in crashprops (10 prior + 3 new); no regressions seen. progress.py not run.
New rules: none.
Split corrections: none.
Merge items: none (declarations already in include/physics/carphyscallees.h; src now includes it). Driver got HarnessEntry9.
symbols.csv rows: none new (names already proposed by esc42).
Pack gaps: none.
