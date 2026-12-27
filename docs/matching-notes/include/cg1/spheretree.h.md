# Matching notes: include/cg1/spheretree.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`void RefitNode(SSphereNode *node);`
0x1BF410 (this on the stack, node=EDI, ret 4): refit node around its children (esc262: R9, `lea edi` before `push tree`)

`void Insert(SSphereNode *parent, SListLink *list, SSphereNode *leaf, int level);`
0x1BF130 (this=EDI, list=EAX, parent=ECX; ret 8; esc262: parent first, R9 order at the Update call)
