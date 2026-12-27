# Matching notes: src/world/world_r513.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Which way a traffic car goes at a lane's end (0x1A1000).
Part of trafficmodels.cpp until q22x (row 513 of config/xcu/row_functions.csv).

## 0x001A1000 CarCheckLane

FUNCTION: 0x001a1000 ?CarCheckLane@@YG_NPAUCTrafficCar@@HPAE1PBUCLaneEntry@@@Z
f39c 28 -> MATCH, three parts: (1) one `p` reused for the three percentages (XMM0) and a running `sum` that
starts at 0.0f and takes the first with `sum += p` (the game's `movaps xmm2,xmm0` before the branch; a plain
copy `sum = p` gives 12: the copy gets XMM1 ahead of the 0.01 constant and the second sum destroys it);
(2) the speed written through a pointer local declared AFTER the first percentage, as `*speed = *speed * p` in
the first two arms (a register load of m_24 times p; `car->m_24 = car->m_24 * p` folds the load: 29, and the
pointer declared before p: 28); (3) the last arm as `p * *speed` (the folded `mulss xmm0,[ecx+0x24]`).
Older forms (28-33): three p0/p1/p2 variables, `*=`, a speed local, CSE'd expressions without variables (33),
a `float pct` local, helpers, a loop over the columns (133).
The caller 0x1A0B00 passes p4c = &car->m_4c and p48 = &car->m_48 (EBX/EDI, car in ECX).
