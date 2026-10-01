from objbss import bss_order
def plain(d): return d[1:].split("@")[0]
def order(names):
    return [plain(x) for x in bss_order([f"int {n};" for n in names])]
def collide(a, b):
    """True if a and b share a bucket (their relative order follows definition order)."""
    return order([a, b]) != order([b, a])
if __name__ == "__main__":
    import sys
    for p in sys.argv[1:]:
        a, b = p.split(",")
        print(a, b, collide(a, b))
