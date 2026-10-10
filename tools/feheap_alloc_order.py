"""One-off bulk rewrite (match_m24): CFeTexDict::Alloc 0x1C6850 is declared (parent, layer) in the original.

The original's callers compute the layer (EAX) before they load and push the parent, which only the
argument order (parent, layer) produces (C++ evaluates the arguments right to left). The out-of-line
function is now CFeTexDict::AllocNode(int parent, int layer); CFeTexDict::Alloc(layer, parent) stays as an
inline forwarder in include/frontend/feheap.h so the call sites don't change.

This script renames every out-of-line definition (src/ and the harness stand-ins) and swaps its
parameter list. It saves each original under --backup (default build/agent_m24/allocdefs/) and is
idempotent. Usage: python tools/feheap_alloc_order.py [--dry] [--restore]

match_m26 (applied): the forwarder is not equivalent to a direct call, so the final form has no forwarder.
Steps used: (1) default mode (definitions -> AllocNode(parent, layer)); (2) --calls [--dry] (every CFeTexDict
call site X.Alloc(a, b) -> X.AllocNode(b, a)); (3) delete the forwarder from feheap.h by hand; (4) --rename
(AllocNode -> Alloc everywhere). The tree now declares CFeTexDict::Alloc(int parent, int layer); the script is
kept as the record of the rewrite, re-running it is a no-op apart from --rename's backups.
"""
import argparse
import os
import re
import shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAIRS = [
    ("CFeTexDict::Alloc(int layer, int parent)", "CFeTexDict::AllocNode(int parent, int layer)"),
    ("CFeTexDict::Alloc(int pool, int parentId)", "CFeTexDict::AllocNode(int parentId, int pool)"),
]


def files(include=False):
    for top in ("src", "harness") + (("include",) if include else ()):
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


# --- match_m26: call-site mode -------------------------------------------------------------------------
# The inline forwarder Alloc(layer, parent) -> AllocNode(parent, layer) is not equivalent to a direct
# (parent, layer) call in every caller (0xB84C0 ShowCentre: the forwarder put the incoming `parent` on the
# stack, the direct call matches). --calls rewrites every CFeTexDict call `X.Alloc(a, b)` / `X->Alloc(a, b)`
# to `X.AllocNode(b, a)`. Receivers that are not a CFeTexDict are skipped by NOT_DICT (dry-run lists all).
CALL_RE = re.compile(r"(\.|->)\s*Alloc\s*\(")
NOT_DICT = ("CVoiceSlotPool", "g_pool", "mgr", "a")
NOT_DICT_FILES = ("vehiclemodel.cpp",)  # CStreamArena a.Alloc(size, align)


def receiver(text, i):
    """The receiver expression ending just before index i (the '.' or '->')."""
    j = i
    while j > 0:
        c = text[j - 1]
        if c.isalnum() or c in "_:":
            j -= 1
        elif c in ")]":
            depth, k = 0, j - 1
            while k >= 0:
                if text[k] in ")]":
                    depth += 1
                elif text[k] in "([":
                    depth -= 1
                    if depth == 0:
                        break
                k -= 1
            j = k
        elif c == "." or (c == ">" and j >= 2 and text[j - 2] == "-"):
            j -= 1 if c == "." else 2
        else:
            break
    return text[j:i]


def split_args(text, start):
    """start = index after '('. Returns (end index of ')', [args])."""
    depth, k, args, cur0 = 0, start, [], start
    while k < len(text):
        c = text[k]
        if c in "\"'":
            q = c
            k += 1
            while k < len(text) and text[k] != q:
                k += 2 if text[k] == "\\" else 1
        elif c in "([{":
            depth += 1
        elif c in ")]}":
            if depth == 0:
                args.append(text[cur0:k])
                return k, args
            depth -= 1
        elif c == "," and depth == 0:
            args.append(text[cur0:k])
            cur0 = k + 1
        k += 1
    raise ValueError("unbalanced call")


def rewrite_calls(text):
    out, pos, hits = [], 0, []
    for m in CALL_RE.finditer(text):
        if m.start() < pos:
            continue
        recv = receiver(text, m.start())
        base = recv.split("->")[0].split(".")[0].strip("()*& ")
        if any(recv == x or base == x or x in recv for x in NOT_DICT if len(x) > 1) or base == "a":
            hits.append(("skip", recv))
            continue
        end, args = split_args(text, m.end())
        if len(args) != 2:
            hits.append(("skip-args", recv))
            continue
        a0, a1 = args[0].strip(), args[1].strip()
        out.append(text[pos:m.start()])
        out.append(m.group(1) + "AllocNode(" + a1 + ", " + a0 + ")")
        pos = end + 1
        hits.append(("rewrite", recv))
    out.append(text[pos:])
    return "".join(out), hits


def main_calls(a):
    with open(os.path.join(ROOT, "include", "frontend", "feheap.h"), encoding="latin-1") as f:
        if "Alloc(int parent, int layer);" in f.read():
            raise SystemExit("feheap.h already declares Alloc(int parent, int layer): --calls would swap back")
    n = 0
    for path in files(include=True):
        rel = os.path.relpath(path, ROOT)
        if os.path.basename(path) in NOT_DICT_FILES:
            continue
        with open(path, encoding="latin-1", newline="") as f:
            text = f.read()
        new, hits = rewrite_calls(text)
        for kind, recv in hits:
            if a.dry or kind != "rewrite":
                print(kind, rel, recv)
        if new == text:
            continue
        n += 1
        if a.dry:
            continue
        bak = os.path.join(a.backup, "calls", rel.replace(os.sep, "__"))
        os.makedirs(os.path.dirname(bak), exist_ok=True)
        if not os.path.exists(bak):
            shutil.copyfile(path, bak)
        with open(path, "w", encoding="latin-1", newline="") as f:
            f.write(new)
    print(n, "files with rewritten calls")


def main_rename(a):
    """--rename: the final spelling, AllocNode -> Alloc everywhere (run after --calls, forwarder removed)."""
    n = 0
    for path in files(include=True):
        rel = os.path.relpath(path, ROOT)
        with open(path, encoding="latin-1", newline="") as f:
            text = f.read()
        new = re.sub(r"\bAllocNode\b", "Alloc", text)
        if new == text:
            continue
        n += 1
        bak = os.path.join(a.backup, "rename", rel.replace(os.sep, "__"))
        os.makedirs(os.path.dirname(bak), exist_ok=True)
        if not os.path.exists(bak):
            shutil.copyfile(path, bak)
        with open(path, "w", encoding="latin-1", newline="") as f:
            f.write(new)
    print(n, "files renamed")


if __name__ == "__main__":
    import sys
    if "--rename" in sys.argv:
        ap = argparse.ArgumentParser()
        ap.add_argument("--rename", action="store_true")
        ap.add_argument("--backup", default=os.path.join(ROOT, "build", "agent_m26", "allocdefs"))
        main_rename(ap.parse_args())
    elif "--calls" in sys.argv:
        ap = argparse.ArgumentParser()
        ap.add_argument("--calls", action="store_true")
        ap.add_argument("--dry", action="store_true")
        ap.add_argument("--backup", default=os.path.join(ROOT, "build", "agent_m26", "allocdefs"))
        main_calls(ap.parse_args())
    else:
        main()
