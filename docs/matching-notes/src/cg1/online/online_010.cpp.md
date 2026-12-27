# Matching notes: src/cg1/online/online_010.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001BF0B0 CSphereTree::Update

FUNCTION: 0x001bf0b0
(esc257: the chained `link->m_next = link->m_prev = NULL` gives the game's +4-then-+0 store order; esc262: R9 on
both calls: Insert declared (parent, list, ...) since the game sets list EAX before parent ECX, and the refit is
the tree's member RefitNode(node) since the game sets node EDI before pushing the tree.)
Inserts the pending leaves (while free nodes last) and refits the dirty nodes.

## 0x001BF410 CSphereTree::RefitNode

NONMATCHING 0x001bf410: frame slots and regalloc differ. The game keeps centre at [esp+0x10] and the scale temp at [esp+0xc] (shared with the Sqrt result); ours uses 0x14/0x20. Tried: scale in block scope (kept), sphere copy removed with centre.w = radius before SphereClassify (129), 1/(float)n inline (130), zero __m128 sum (111). Suspect: scope/packing of centre, sphere and the sqrt temp. The 1.0f literal is read from 0x10002010, not .rdata 0x3B168C. Best score 92.
FUNCTION: 0x001bf410 ?RefitNode@CSphereTree@@
(esc262: a CSphereTree member taking the node in EDI with the tree pushed: Update sets up `lea edi` before
`push tree`, R9's "this last"; was SSphereNode::Recompute(tree).)
