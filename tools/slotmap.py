"""Summarise game->ours stack-slot correspondences from a harness --show listing (esc46).

Usage: python tools/harness.py <files> --show --full --only 0x<va> > out.txt; python tools/slotmap.py out.txt
Reads every mismatch row (harness.render_diff: marker '!<kind>', offset, game text '| ' ours); for pairs that differ
only in [esp/ebp +- X] operands, counts each game->ours slot pair. A clean permutation (each game slot -> one ours
slot) = a pure slot-layout problem: see docs/research/ltcg-matching.md "esc46" (variable structure, not declaration
order or names). Without --full the listing stops after 80 rows."""
import re, sys, collections
pat = re.compile(r'\[(esp|ebp) ([+-]) (0x[0-9a-f]+|\d+)\]')
cnt = collections.Counter(); other = 0
for line in open(sys.argv[1]):
    if not line.startswith('    !') or '| ' not in line: continue
    a, b = (s.strip() for s in line[6:].rstrip('\n').split('| ', 1))
    a = re.sub(r'^\+[0-9a-f]+\s+', '', a)     # the game offset column
    if not a or not b or pat.sub('S', a) != pat.sub('S', b): other += 1; continue
    for x, y in zip(pat.findall(a), pat.findall(b)):
        cnt[(x[0] + x[1] + x[2], y[0] + y[1] + y[2])] += 1
for (g, o), n in sorted(cnt.items(), key=lambda t: t[0]):
    print(f'  game {g:>10} -> ours {o:<10} x{n}')
print(f'  non-slot diff lines: {other}')
