"""Compare predict.bss_order with the compiler on random name sets (plain .obj order)."""
import random, string, sys
from objbss import bss_order as compiled
from predict import bss_order as predicted
KW = set("""do if or for int new and not xor try asm auto bool case char else enum goto long this true void
break catch class const false float short union using while delete double extern friend inline public return
signed sizeof static struct switch typeid export typedef default mutable private virtual typename unsigned
volatile register template continue operator namespace protected""".split())
def rname(rng):
    first = string.ascii_letters + "_"
    rest = first + string.digits
    n = rng.choice([1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 16, 20, 31])
    s = rng.choice(first) + "".join(rng.choice(rest) for _ in range(n - 1))
    return s
def run(seed, count, decl):
    rng = random.Random(seed)
    names = []
    while len(names) < count:
        s = rname(rng)
        if s not in names and s not in KW and not s.startswith("__") and not (s[0] == "_" and s[1:2].isupper()):
            names.append(s)
    got = compiled([decl.format(n=n, k=i + 1) for i, n in enumerate(names)])
    got = [g[1:].split("@")[0] if g.startswith("?") else g.lstrip("_") for g in got]
    exp = predicted(names)
    return got == exp, names, got, exp
if __name__ == "__main__":
    ok = 0; tot = 0
    for seed in range(int(sys.argv[1]) if len(sys.argv) > 1 else 20):
        for count, decl in ((50, "int {n}[{k}];"), (400, "int {n};"), (1500, "char {n};")):
            r = run(seed * 1000 + count, count, decl)
            tot += 1; ok += r[0]
            if not r[0]:
                bad = next(i for i, (a, b) in enumerate(zip(r[2], r[3])) if a != b)
                print("MISMATCH", seed, count, bad, r[2][bad - 2:bad + 3], r[3][bad - 2:bad + 3])
    print(f"{ok}/{tot} sets predicted exactly")
