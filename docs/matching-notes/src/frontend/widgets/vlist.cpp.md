# Matching notes: src/frontend/widgets/vlist.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const float g_k398CC0 = 240.0f;`
0x00398CC0 (q37x: the copy all code reads; from tracksetup.cpp)

## 0x000EEFD0 C_vt_003AB528::Release

FUNCTION: 0x000eefd0  (h13w 14 -> 0 with FreeInLoop, f38n's body, which f38n had not applied; the notes below are older. w21d: twin 0xCB560 (MATCH, FreeInline with m_layer read inside the loop, nothing hoisted, `lea esi,[edx+esi+4]`) and its sibling 0xCD560 both differ from this one only in that the game hoists layer<<4; porting the twin's per-iteration m_layer read gives the 35 row below; nothing to port: with FeFree as the inline CFeTexDict::Free as the inline CFeTexDict::Free (harness/frontend/widgets/feheap.standins.h) only the per-iteration `lea esi,[esi+edx+4]` (&layer.blocks) differs: here the block list is addressed from &layer; tried: FreeInline/w3b_feheap list-shaped Free (16: (layer<<4)+4 hoisted whole, game hoists only layer<<4 and adds +4 in the lea), m_layer read in the loop (35: nothing hoisted), short local (35); suspect: LICM/reassociation of the +4 depends on something outside the body; best score 14; esc377: the list
as `(CFeBlockList *)((char *)&m_layers->blocks + layer * 16)` in the feheap.standins.h Free (base+4 grouped first)
still hoists (layer<<4)+4 (16); the same family as 0xE3980/0xF0910/0xEE490)
f38n (still 14; docs/research/batches/f38n.md): with a two-pointer Free in the driver (`slot = &m_layers[layer];
list = &slot->blocks;`, the used-list store through list, the heap accesses through slot->blocks.heap) this scores 0
(build/agent_f38n/x_b.py); not applied: the same body breaks the straight-line expansions (0x1C68C0 0 -> 45), so it
is not the original's one body. See 0xCD560's note.
Slot 1: free every block.
