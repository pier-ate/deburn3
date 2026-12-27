# Matching notes: include/world/roadnet.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

0x1A6070 (this=EDI, link=EBX, pos=EAX, point=EDX, four stack arguments, ret 0x10): spawns the traffic of one link. A member (m63x):
with a free (link, node, ..) function its caller StepLaneSpan 0x1A3470 had EBX and EDI exchanged (52).

0x1A6A30 (p136_world): fire every remaining event of the link's schedule; this and link on the stack, ret 8.
A member (esc565): as a free (node, link) function the m_110 store's SIB came out [node+link].
