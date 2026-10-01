"""Find hash-bucket collisions: define the same name set in forward and reverse order and
report pairs whose relative .bss order flips (names that share a bucket keep insertion order)."""
import itertools, string, sys
from objbss import bss_order

def names_2():
    a = string.ascii_lowercase
    return [x + y for x in a for y in a if x + y not in ("do", "if", "or", "ex")]

if __name__ == "__main__":
    names = names_2()
    fwd = [n[1:].split("@")[0] for n in bss_order([f"int {n};" for n in names])]
    rev = [n[1:].split("@")[0] for n in bss_order([f"int {n};" for n in reversed(names)])]
    print("same:", fwd == rev, len(fwd))
    open("fwd2.txt", "w").write(" ".join(fwd))
    open("rev2.txt", "w").write(" ".join(rev))
