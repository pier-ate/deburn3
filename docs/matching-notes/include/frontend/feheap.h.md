# Matching notes: include/frontend/feheap.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Front-end widget base (wave 1, widgets C_vt_003AB528 / C_vt_003AB548). The block heap and CFeTexDict are in frontend/fefade.h (p8x).

Widgets allocate from per-layer heaps. Each widget owns two layer numbers (m_layer and
m_layer + 1), handed out 5 at a time from g_feFade.m_nextLayer as widgets register. Blocks carry an
8-byte header {next, prev} in front of the memory; the layer keeps the list of blocks in use,
its heap keeps the free list. Freeing is CFeTexDict::Free (FeFree).

g_feHeapLayers (0x557A4C) was also fecommon.h's g_feLayers (CFeLayer {mode, pad[3]}), and
CFeWidget was widgetmgr.h's CWidget (header consolidation). Names are placeholders.
