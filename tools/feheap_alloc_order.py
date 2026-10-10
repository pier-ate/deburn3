"""One-off bulk rewrite (match_m24): CFeTexDict::Alloc 0x1C6850 is declared (parent, layer) in the original.

The original's callers compute the layer (EAX) before they load and push the parent, which only the
argument order (parent, layer) produces (C++ evaluates the arguments right to left). The out-of-line
function is now CFeTexDict::AllocNode(int parent, int layer); CFeTexDict::Alloc(layer, parent) stays as an
inline forwarder in include/frontend/feheap.h so the call sites don't change.

This script renames every out-of-line definition (src/ and the harness stand-ins) and swaps its
parameter list. It saves each original under --backup (default build/agent_m24/allocdefs/) and is
idempotent. Usage: python tools/feheap_alloc_order.py [--dry] [--restore]
"""
import argparse
import os
import shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAIRS = [
    ("CFeTexDict::Alloc(int layer, int parent)", "CFeTexDict::AllocNode(int parent, int layer)"),
    ("CFeTexDict::Alloc(int pool, int parentId)", "CFeTexDict::AllocNode(int parentId, int pool)"),
]


def files():
    for top in ("src", "harness"):
        for dp, _, fns in os.walk(os.path.join(ROOT, top)):
            for fn in fns:
                if fn.endswith((".cpp", ".h")):
                    yield os.path.join(dp, fn)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--restore", action="store_true")
    ap.add_argument("--backup", default=os.path.join(ROOT, "build", "agent_m24", "allocdefs"))
    a = ap.parse_args()
    n = 0
    for path in files():
        rel = os.path.relpath(path, ROOT)
        bak = os.path.join(a.backup, rel.replace(os.sep, "__"))
        if a.restore:
            if os.path.exists(bak):
                shutil.copyfile(bak, path)
                print("restored", rel)
            continue
        with open(path, encoding="latin-1", newline="") as f:
            text = f.read()
        new = text
        for old, rep in PAIRS:
            new = new.replace(old, rep)
        if new == text:
            continue
        n += 1
        print(("would rewrite " if a.dry else "rewrote ") + rel)
        if a.dry:
            continue
        os.makedirs(a.backup, exist_ok=True)
        if not os.path.exists(bak):
            shutil.copyfile(path, bak)
        with open(path, "w", encoding="latin-1", newline="") as f:
            f.write(new)
    print(n, "files")


if __name__ == "__main__":
    main()
