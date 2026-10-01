"""Test the .bss name-hash model against the original XBE without knowing any names.

Each TU (config/xcu/xcu_segments.csv) defines its own internal copies of the header constants H1-H7
(config/xcu/xcu_blocks.csv). The model says .bss order inside a TU = (bucket(name) asc, then reverse
insertion). The header constants have the same names in every TU, so the model predicts:
  (1) for any two header constants A, B the relative .bss order is the same in every TU that has both,
      unless A and B share a bucket and their insertion order differs between TUs (only possible when
      the headers were included in a different order);
  (2) TU-local globals interleave with the header ones but never reorder them.
It also turns the observed order into a constraint any guessed set of names must satisfy (see
check_names()).

Needs build/agent_xcu/entries2.pkl (decoded .CRT$XCU table: per entry 'cid' and 'dests'), produced by
the xcu segmentation scratch scripts (docs/research/xcu-segmentation.md).
"""
import csv, os, pickle, sys
from collections import defaultdict
from itertools import combinations

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
BL = {'H1': [5], 'H2': [6, 7], 'H3': [8], 'H4': [10, 11], 'H5': [1, 2, 3, 4, 0, 12, 14, 0, 15, 13, 16],
      'H6': [1, 2, 22, 19, 3, 4, 21, 9, 9, 24, 25, 26, 27, 23, 28, 29, 30, 31, 20, 17, 32, 33, 34, 35, 18, 36],
      'H7': [37, 38]}


def load():
    E = pickle.load(open(os.path.join(ROOT, "build", "agent_xcu", "entries2.pkl"), "rb"))
    segs = list(csv.DictReader(open(os.path.join(ROOT, "config", "xcu", "xcu_segments.csv"))))
    tus = []
    for s in segs:
        a, b = int(s["first_entry_index"]), int(s["last_entry_index"])
        blocks = s["header_blocks"].split()
        ents = E[a:b + 1]
        # tile: header blocks in the listed order, everything else is TU-local
        i = 0
        members = []   # (member id or None, dest)
        for bn in blocks:
            seq = BL[bn]
            while i < len(ents) and [e["cid"] for e in ents[i:i + len(seq)]] != seq:
                members.append((None, ents[i]["dests"])); i += 1
            for k in range(len(seq)):
                members.append((f"{bn}.{k}", ents[i]["dests"])); i += 1
        for e in ents[i:]:
            members.append((None, e["dests"]))
        tus.append(dict(seg=int(s["segment_index"]), blocks=blocks, members=members))
    return relabel_variants(tus) if split_variants else tus


split_variants = True


def relabel_variants(tus):
    """A block whose internal .bss permutation differs between TUs cannot have the same names in
    both (the model allows only bucket-collision flips). Label each internal permutation of a block
    as its own variant: H5 (most common), H5b, H5c ..."""
    for B in BL:
        var = defaultdict(list)
        for t in tus:
            m = sorted((d[0], mid) for mid, d in t["members"] if mid and mid.split(".")[0] == B and len(d) == 1)
            if len(m) >= 2:
                var[tuple(x[1] for x in m)].append(t)
        for rank, (k, ts) in enumerate(sorted(var.items(), key=lambda kv: -len(kv[1]))):
            if rank == 0:
                continue
            suf = "bcdefg"[rank - 1]
            for t in ts:
                t["members"] = [((mid.replace(B + ".", B + suf + ".") if mid and mid.split(".")[0] == B else mid), d)
                                for mid, d in t["members"]]
    return tus


def header_orders(tus):
    """per TU: header member ids in .bss address order (single-dest entries only)."""
    out = []
    for t in tus:
        m = [(d[0], mid) for mid, d in t["members"] if mid and len(d) == 1]
        if len(m) >= 2:
            out.append((t, [mid for _, mid in sorted(m)]))
    return out


def main():
    tus = load()
    ho = header_orders(tus)
    rel = defaultdict(lambda: [0, 0])     # (A,B) with A<B lexically -> [A first, B first]
    where = defaultdict(list)
    for t, order in ho:
        pos = {m: i for i, m in enumerate(order)}
        for a, b in combinations(sorted(pos), 2):
            rel[(a, b)][0 if pos[a] < pos[b] else 1] += 1
            if pos[a] > pos[b]:
                where[(a, b)].append(t["seg"])
    pairs = len(rel)
    incons = {k: v for k, v in rel.items() if v[0] and v[1]}
    obs = sum(v[0] + v[1] for v in rel.values())
    print(f"TUs with >=2 header constants: {len(ho)}; member pairs: {pairs}; pair observations: {obs}")
    print(f"pairs with inconsistent order across TUs: {len(incons)}")
    for k, v in sorted(incons.items()):
        mino = where[k] if v[1] < v[0] else [t["seg"] for t, o in ho if k[0] in o and k[1] in o and t["seg"] not in where[k]]
        print("  ", k, v, "minority segs:", mino)
    # global order (header members sorted by majority pairwise relation)
    mem = sorted({m for _, o in ho for m in o})
    wins = {m: sum(1 for n in mem if n != m and before(rel, m, n)) for m in mem}
    glob = sorted(mem, key=lambda m: -wins[m])
    print("global .bss order of header constants (bucket order):")
    print("  " + " ".join(glob))
    # profile permutations
    perms = defaultdict(set)
    for t, o in ho:
        perms[" ".join(t["blocks"])].add(tuple(o))
    print("distinct header-member permutations per include profile:")
    for p, s in sorted(perms.items(), key=lambda x: -len(x[1])):
        print(f"  {p:28s} {len(s)}")
    return glob


def before(rel, a, b):
    if a < b:
        v = rel.get((a, b)); return bool(v) and v[0] > v[1]
    v = rel.get((b, a)); return bool(v) and v[1] > v[0]


if __name__ == "__main__":
    main()
