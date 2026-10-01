"""Split a forward-definition order and a reverse-definition order into hash buckets.
Within a bucket, later-defined names come first, so the bucket's members appear in
reverse order in the other run. Returns a list of buckets (in .bss order), each in fwd order."""
def buckets(fwd, rev):
    pos = {n: i for i, n in enumerate(rev)}
    out = []
    i = 0
    while i < len(fwd):
        j = i + 1
        # extend while the run is reversed in rev, i.e. contiguous decreasing positions
        while j < len(fwd) and pos[fwd[j]] == pos[fwd[j - 1]] - 1:
            j += 1
        out.append(fwd[i:j])
        i = j
    return out

if __name__ == "__main__":
    f = open("fwd2.txt").read().split(); r = open("rev2.txt").read().split()
    b = buckets(f, r)
    print(len(b), "buckets; sizes", sorted({len(x) for x in b}))
    print(b[:60])
