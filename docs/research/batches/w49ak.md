w49ak (Opus escalation)

va | size | status | attempts | note
0x8C670 | 0x2A2 | NONMATCHING 73 -> 73 | ~6 | BoardIconStrip: operand order canonicalised by VC; shift local positions no effect
0x717B0 | 0x340 | NONMATCHING 90 -> 80 | ~6 | OpenCarShow: lo/hi layer locals; left hi in ESI / table load order / m_class load after store
0x16EC70 | 0x389 | NONMATCHING 122 -> 122 | 4 | CheckCrashingTraffic: all variants worse; row-3 load early is the gap
0x3BA10 | 0x59C | NONMATCHING 123 -> 123 | 3 | DrawSkids: early movsx n ranks the named slots (127)

0 matched / 4 attempted / 4 assigned. tuscore --cmp on all four TUs: 0 lost, 0 gained.

New matching rules:
- (w49ak) Layer pair m_layers[layer+2]/[layer+1]: two locals lo = m_layer + 1, hi = m_layer + 2 read from the global before the stores
  (movsx into ECX as the game): 0x717B0 90 -> 80. CVec2 a*b and b*a compile identically (0x8C670).

Split corrections: none. Merge items: none. Proposed symbols.csv rows: none.
Details: docs/research/batches/w49ak.md
