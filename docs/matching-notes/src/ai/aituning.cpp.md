# Matching notes: src/ai/aituning.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

An int variable: registered by hand (0x1AEDB0 plus the entry set-up), inlined at each use.
TODO(merge): the same helper is in src/input/rumbletuning.cpp; it belongs in core/valuedb.h.
esc230: __forceinline: the harness expands `inline` here, the whole-program link kept it out of line.

## 0x0016AFD0 CAITuning::Init

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`extern const float g_k3A2808 = 500.0f;`
0x003A2808 (q34x: LTCG keeps this one copy for the program)

`extern const float g_k3A2928 = 100.0f;`
0x003A2928 (dp1: from C_vt_003B1204.cpp; it stands between its two neighbours here)
