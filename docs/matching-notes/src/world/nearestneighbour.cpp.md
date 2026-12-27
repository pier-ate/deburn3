# Matching notes: src/world/nearestneighbour.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

world/nearestneighbour. Part of trafficcars.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

CDistancePath::DistanceAt with the clamp written as one selection (`i` is defined once) instead of the header's
`if (i > count) i = count;`. Same instructions; NearestNeighbour's register homes need this form (f9a).

## 0x0019E430 CTraffic::NearestNeighbour

FUNCTION: 0x0019e430
f9a: MATCH (50 -> 0) with the four distances through ClampedDistanceAt above: with `i` defined once, i / prev
take ESI / EBX and the table's entries / count stay in ECX / EDX, as the game has them.
(history, when NONMATCHING: register allocation only (ahead car in ESI vs EDI, curve table in EBX vs ECX); blocks and instruction order match; tried: ahead computed later (167), local curve copy/ref (50), nearest=ahead single return (57); suspect: DistanceAt inline allocation; best score 50; esc671: game ahead=EDI, i=ESI, prev=EBX, entries=ECX (the curve pointer's own register), count=EDX; ours ahead=ESI, i=EDX, prev=EDI, entries=EBX, count=ECX; a 420 s permuter run (432 variants) stayed at 50)
f9a, on the way: the caller's form does not matter (named float locals, the difference inside the test, negated
test, curve pointer, path->curve at each use: 50; ternary return 57). The inlinee's form does: `int i = (int)t;`
ahead of the count / entries locals 41 (ahead=EDI, prev=EBX; i / entries / count still exchanged), entries
before count 49, no count or entries local 100, a table pointer local 131, entries after the clamp 72, `d` by
if instead of ?: 104.
Caller 0x1A0BC3.
