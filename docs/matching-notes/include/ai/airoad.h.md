# Matching notes: include/ai/airoad.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x174050 (ai/aiplanner): node=ECX, this=EDX, ctx on the stack (ret 4); mask of the lane edges the position ctx
is beyond. An LTCG-custom member, never pinned: every game caller sets ECX (node) up before EDX (this),
the order of a member call (`this` last, R9); an explicit __fastcall sets EDX first (esc293).

0x18E2F0 (vehiclemodel): node=ECX, this=EDX, self/flag/outSeg/outNode on the stack (ret 0x10); the
first free node past `node` (link 1 when !flag, link 0 when set). An LTCG-custom member like KeyNodeFlags:
all three game callers set ECX before EDX (esc293). `int node` (esc407): the body indexes with ECX unextended;
an unsigned short param put node on the stack (ret 0x14).

0x178B80 (ai/aiplanner): this=ECX, node=EAX, at=EDX, two stack args (ret 8); copied to EBX/EDI/ESI
(R3 reverse declaration order: at=ESI, node=EDI, this=EBX). esc210: was a free __stdcall
AILaneAfter(node, v, at, unk, out), which could not give the game's this=ECX/node=EAX pair.

`bool AILaneRight2(CAILaneView *v, unsigned short i, CVec4 *out);`
h3g: this order (evaluated right to left) gives 0x15F0A0

0x174050 KeyNodeFlags: CRoadSeg::KeyNodeFlags above (esc293: was a free __fastcall(node, seg, ctx)).

0x173CB0 (ai/aiplanner, CB3AILane::FindClosestDriveableAILaneSegment): four stack args (cdecl). Finds the road
segment/node whose lane centre is nearest `pos`: *outSeg = segment (0 = none), *outNode, *outFlag = 0.
m60x (found by m54x): `side` is in the PS2 signature. The body never reads it, so LTCG passes four; it still counts in the caller 0x176290.
