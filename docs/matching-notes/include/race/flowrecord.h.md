# Matching notes: include/race/flowrecord.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x15B170 (dst=EAX, src=ECX; camera/C_vt_003A93D0). h1k: the callers set up ECX first, so the source is the LAST
argument (`dst = src` order), not `this`: 0x1662A0, 0x1659A0 and 0x165FA0 need it. Replaces CFlowSnapshot::Apply.
It returns dst (an assignment operator's shape): without the result the body takes dst in ECX and src in EAX.

`void StartShot(CFlowPartState *part, CMatrix *out);`
unused since h3g: 0x1654F0 is FlowStartShot below
