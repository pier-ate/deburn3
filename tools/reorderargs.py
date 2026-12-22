"""Reorder one function's parameters in every declaration, body and call under include/, src/ and harness/.

    python tools/reorderargs.py FUNC NARGS ORDER [--skip SUBSTR,..] [--apply]

ORDER is a permutation of the current parameter positions as hex digits (071234856: the 8th parameter becomes the
second). Dry run without --apply. Only texts `FUNC(..)` with exactly NARGS top-level arguments change, whatever class
they belong to: check the list for an unrelated function of the same name and argument count. It reports what it
cannot fix: mangled names of FUNC in `// FUNCTION:` annotations, and uses in port/. (h5h: SetText 0xF68E0,
SetPromptText 0x5AA60; ltcg-matching: a callee's parameter order decides when its callers load the arguments.)"""
import argparse
import glob
import os
import re
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def split_args(text, i):
    """The top-level arguments of the bracket at text[i], and the index of its closing bracket."""
    depth, out, start, quote = 0, [], i + 1, ""
    k = i
    while k < len(text):
        ch = text[k]
        if quote:
            if ch == "\\":
                k += 1
            elif ch == quote:
                quote = ""
        elif ch in "\"'":
            quote = ch
        elif ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
            if depth == 0:
                out.append(text[start:k])
                return out, k
        elif ch == "," and depth == 1:
            out.append(text[start:k])
            start = k + 1
        k += 1
    return None, i


def reorder(text, func, order):
    out, pos, n = [], 0, 0
    for m in re.finditer(r"(?<![A-Za-z0-9_])" + re.escape(func) + r"\(", text):
        if m.start() < pos:
            continue
        args, end = split_args(text, m.end() - 1)
        if not args or len(args) != len(order):
            continue
        args = [a.strip() for a in args]
        out.append(text[pos:m.end()] + ", ".join(args[i] for i in order) + ")")
        pos = end + 1
        n += 1
    return "".join(out) + text[pos:], n


def files(base):
    for p in sorted(glob.glob(f"{ROOT}/{base}/**/*", recursive=True)):
        if p.endswith((".h", ".cpp", ".inc")) and "_variant_" not in p:
            yield p, os.path.relpath(p, ROOT).replace("\\", "/")


def read(p):
    with open(p, encoding="utf-8", errors="surrogateescape", newline="") as f:
        return f.read()


def write(p, text):
    """Write with retries: another agent's compiler can hold a header open. A run that still stops half way is finished
    by a second run with --skip for the files already listed as changed (never reorder a file twice)."""
    for attempt in range(40):
        try:
            with open(p, "w", encoding="utf-8", errors="surrogateescape", newline="") as f:
                f.write(text)
            return
        except PermissionError:
            time.sleep(0.25)
    sys.exit(f"STOPPED at {p} (locked): files listed above are changed; re-run with --skip for them")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("func")
    ap.add_argument("nargs_", type=int, metavar="NARGS")
    ap.add_argument("order")
    ap.add_argument("--skip", default="")
    ap.add_argument("--apply", action="store_true")
    a = ap.parse_args()
    order = [int(c, 16) for c in a.order]
    if sorted(order) != list(range(a.nargs_)):
        sys.exit("ORDER is not a permutation of the arguments")
    skip = [s for s in a.skip.split(",") if s]
    for base in ("include", "src", "harness"):
        for p, rel in files(base):
            text = read(p)
            for line in re.findall(r"// (?:FUNCTION|TARGET)[^\n]*\?" + re.escape(a.func) + r"@[^\n]*", text):
                print(f"  ANNOTATION {rel}: {line[:140].rstrip()}")
            new, n = reorder(text, a.func, order)
            if n:
                skipped = any(s in rel for s in skip)
                print(f"{n:3d} {rel}{'  SKIPPED' if skipped else ''}")
                if a.apply and not skipped:
                    write(p, new)
    for p, rel in files("port"):
        if re.search(r"(?<![A-Za-z0-9_])" + re.escape(a.func) + r"\(", read(p)):
            print(f"  PORT {rel} uses {a.func}: check by hand")


if __name__ == "__main__":
    main()
