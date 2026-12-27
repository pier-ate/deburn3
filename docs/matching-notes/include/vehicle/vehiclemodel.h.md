# Matching notes: include/vehicle/vehiclemodel.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`virtual bool Slot7();`
0x18C6F0: claims a player or AI voice, returns its Init result (esc204: was void)

0x18D0E0 (the .bgv loader) is CModelBase::Slot0 (vehicle/modelbase.h, esc680): call it qualified through a cast.

0x18E2F0 (node=ECX, seg=EDX, self/flag/outSeg/outNode on the stack, ret 0x10): follows the road links from
`node` of `seg` (link 1 when `flag` is false, link 0 when set) to the first node that is not blocked and not
occupied by another racer; stores it in *outSeg / *outNode. Callers 0x1709F0, 0x18C940.
Declared as the member CRoadSeg::FindFreeRoadNode(node, self, flag, outSeg, outNode) in ai/airoad.h (esc293:
node=ECX, this=EDX; a free __fastcall(node, seg, ..) set EDX up first at the calls, the game ECX).
