"""Predict the in-module .bss order of globals under MSVC 7.1 (13.10.3077), see docs/research/bss-order.md.

A module's .bss block = [zero-initialised globals/statics] then [dynamically initialised globals]
(under /GL+/LTCG: globals whose .CRT$XCU initialiser was not promoted to static data).

Zero-initialised part (bss_order):
  * h      = front-end identifier hash of the *undecorated* name (C1/C1xx: Jenkins one-at-a-time
             variant, seed 0xB170A1BF, dword-at-a-time then signed bytes, LCG finaliser)
  * key16  = (h ^ (h >> 16)) & 0xFFFF   (the 16-bit hash stored in the identifier record)
  * bucket = key16 & 0x3FF              (1024-bucket table)
  * .bss order = buckets ascending; inside a bucket, the most recently inserted name first
    (insertion = definition order in the TU, see the doc for what counts).

Dynamically initialised part, LTCG only (dyn_order):
  * each initialiser k (1-based, module definition order) is the .CRT$XCU entry symbol $S<n>,
    n = 2k + c (one number for $E<n-1>, one for $S<n>; +1 more if the initialiser registers a
    destructor with atexit; c = numbers consumed earlier in the module, 0 in a plain test module)
  * eff = min(bucket(name), bucket("$S<n>"))
  * order = eff descending, ties by k ascending.

usage: python predict.py [--dyn [--offset C]] name1 name2 ...   (names in definition order)
"""
import sys

M32 = 0xFFFFFFFF


def ident_hash(name):
    b = name.encode("latin1")
    h = 0xB170A1BF
    i = 0
    while len(b) - i >= 4:
        h = ((h + int.from_bytes(b[i:i + 4], "little")) * 0x401) & M32
        h ^= h >> 6
        i += 4
    while i < len(b):
        c = b[i] - 256 if b[i] > 127 else b[i]   # movsx: signed char
        h = ((h + c) * 0x401) & M32
        h ^= h >> 6
        i += 1
    return (h * 0x19660D + 0x3C6EF35F) & M32


def key16(name):
    h = ident_hash(name)
    return (h ^ (h >> 16)) & 0xFFFF


def bucket(name):
    return key16(name) & 0x3FF


def bss_order(names):
    """names: undecorated identifiers in definition (insertion) order -> predicted .bss order."""
    idx = {n: i for i, n in enumerate(names)}
    return sorted(names, key=lambda n: (bucket(n), -idx[n]))


def s_number(k, offset=0):
    """$S number of the k-th (1-based) initialiser of a module without destructor registrations."""
    return 2 * k + offset


def dyn_order(names, s_numbers=None, offset=0):
    """names: dynamically initialised globals in initialiser order; s_numbers: their $S numbers
    (default 2k + offset). Returns the predicted .bss order (LTCG)."""
    if s_numbers is None:
        s_numbers = [s_number(k + 1, offset) for k in range(len(names))]
    eff = {n: min(bucket(n), bucket(f"$S{s}")) for n, s in zip(names, s_numbers)}
    k = {n: i for i, n in enumerate(names)}
    return sorted(names, key=lambda n: (-eff[n], k[n]))


def module_order(zero_names, dyn_names, offset=0):
    """Whole .bss block of one /GL module: zero-initialised part, then dynamic part."""
    return bss_order(zero_names) + dyn_order(dyn_names, offset=offset)


if __name__ == "__main__":
    args = sys.argv[1:]
    if args and args[0] == "--dyn":
        args = args[1:]; off = 0
        if args[:1] == ["--offset"]:
            off = int(args[1]); args = args[2:]
        for i, n in enumerate(dyn_order(args, offset=off)):
            k = args.index(n) + 1
            sn = s_number(k, off)
            print(f"{bucket(n):4d}  $S{sn}:{bucket(f'$S{sn}'):4d}  eff {min(bucket(n), bucket(f'$S{sn}')):4d}  {n}")
    else:
        for n in bss_order(args):
            print(f"{bucket(n):4d}  {key16(n):04x}  {n}")
