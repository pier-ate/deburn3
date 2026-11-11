"""Mechanical rename for same-type address aliases (esc647; tools/aliasscan.py finds them).

usage: python tools/aliasfix.py 0x<addr> [0x<addr> ..] [--keep NAME] [--fence FILE ..] [--apply]
       python tools/aliasfix.py --rename OLD=NEW [OLD=NEW ..] [--apply]   (esc648: plain rename of one name, also in
       config/symbols.csv and the data_*escape.csv lists; refused when NEW exists or OLD is in a git-modified file)

       --own FILE ..   (esc649) take files you changed yourself this session out of the git-modified fence.
Dry run by default: prints, per group, every file and line it would change. With --apply it writes them.
For one group (an address whose src/include declarations all have the same type) with kept name K (aliasscan's
`canonical`, or --keep) and every other src/include name A:
  - an `extern` line declaring only A is deleted when K is already declared or defined in the same file or its
    quoted-include closure, else A is renamed to K on that line (the address comment stays);
  - a harness file-scope definition of A is deleted when the same TU build (the src .cpp and its harness files)
    already defines K, else renamed;
  - every other `\bA\b` token is renamed to K (code, escape arrays, comments); an escape array that then lists K
    twice keeps the first entry only.
Refused (group skipped, reason printed): a group that is not same-type, an alias used in a fenced file (git-modified
files at start plus --fence), or a TU build that would define K twice.
Only for this rename: it never touches other text. Re-run progress.py on the TUs it prints afterwards.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import aliasscan  # noqa: E402
import datadefs  # noqa: E402


def git_modified():
    out = subprocess.run(["git", "status", "--short"], cwd=ROOT, capture_output=True, text=True).stdout
    return {l[3:].strip().replace("\\", "/") for l in out.splitlines() if l[:2].strip() and l[:2] != "??"}


def all_files():
    return sorted(set(os.path.relpath(f, ROOT).replace(os.sep, "/") for f in aliasscan._files("src") + aliasscan._files("harness")))


def read(rel):
    return open(os.path.join(ROOT, rel), encoding="utf-8", errors="replace", newline="").read()


def tok(name):
    return re.compile(r"\b" + re.escape(name) + r"\b")


def declares(text, name, definitions):
    for line in text.split("\n"):
        for ident, *_ in aliasscan.parse_line(line, definitions=definitions):
            if ident == name:
                return True
    return False


def is_def(line, name):
    """A file-scope (non-extern) definition of `name` alone on the line."""
    return not aliasscan.RE_EXTERN.match(line) and single_decl(line, name, True)


def defines(text, name):
    return any(is_def(line, name) for line in text.split("\n"))


def single_decl(line, name, definitions):
    r = aliasscan.parse_line(line, definitions=definitions)
    return len(r) == 1 and r[0][0] == name


def tu_of_harness(rel):
    """harness/<dir>/<tu>.<x>.cpp -> src/<dir>/<tu>.cpp (or None)."""
    if not rel.startswith("harness/") or not rel.endswith(".cpp"):
        return None
    d, b = os.path.split(rel[len("harness/"):])
    return "src/" + (d + "/" if d else "") + b.split(".")[0] + ".cpp"


def plan_group(addr, keep, aliases, files, texts, fence):
    """-> (edits {rel: new_text}, log lines, refusal or None)."""
    log, edits = [], {}
    used = {f for f in files if any(tok(a).search(texts[f]) for a in aliases)}
    bad = sorted(used & fence)
    if bad:
        return {}, [], f"alias used in fenced file(s): {' '.join(bad)}"
    for f in sorted(used):
        text = texts[f]
        closure = datadefs.includes_closure(f)
        k_visible = declares(text, keep, f.startswith("harness/")) or any(
            declares(texts.get(h) or read(h), keep, False) for h in closure if os.path.exists(os.path.join(ROOT, h)))
        k_defined_tu = defines(text, keep)
        tu = tu_of_harness(f)
        if tu:
            for g in aliasscan.tu_files(tu):
                if g != f and os.path.exists(os.path.join(ROOT, g)) and defines(texts.get(g) or read(g), keep):
                    k_defined_tu = True
        out = []
        lines = text.split("\n")
        for n, line in enumerate(lines, 1):
            new = line
            for a in aliases:
                if not tok(a).search(new):
                    continue
                is_ext = single_decl(new, a, False)
                a_def = f.startswith("harness/") and is_def(new, a)
                if (is_ext and k_visible) or (a_def and k_defined_tu):
                    log.append(f"  {f}:{n}: delete  {line.strip()}")
                    new = None
                    break
                new = tok(a).sub(keep, new)
            if new is None:
                continue
            if new != line:
                # an escape array listing K twice keeps the first entry
                dup = re.compile(r"(&\s*" + re.escape(keep) + r"\b)(\s*,\s*&\s*" + re.escape(keep) + r"\b)+")
                new = dup.sub(r"\1", new)
                log.append(f"  {f}:{n}: rename  {line.strip()[:110]}")
                if new.strip() != line.strip():
                    log.append(f"  {' ' * len(f)}     ->      {new.strip()[:110]}")
            out.append(new)
        if out != lines:
            edits[f] = "\n".join(out)
    # refuse a TU build that would define K twice
    for f in edits:
        tu = tu_of_harness(f) or (f if f.startswith("src/") and f.endswith(".cpp") else None)
        if not tu:
            continue
        n_def = 0
        for g in aliasscan.tu_files(tu):
            t = edits.get(g, texts.get(g) or (read(g) if os.path.exists(os.path.join(ROOT, g)) else ""))
            n_def += sum(1 for line in t.split("\n") if not aliasscan.RE_EXTERN.match(line)
                         and [x[0] for x in aliasscan.parse_line(line, definitions=True)].count(keep))
        if n_def > 1:
            return {}, log, f"{tu}: {keep} would be defined {n_def} times"
    return edits, log, None


def touched_tus(paths):
    tus = set()
    srcs = [os.path.relpath(f, ROOT).replace(os.sep, "/") for f in datadefs._real(
        __import__("glob").glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True))]
    for t in srcs:
        fs = set(aliasscan.tu_files(t))
        cl = set()
        for x in fs:
            cl |= datadefs.includes_closure(x)
        if (fs | cl) & set(paths):
            tus.add(t)
    return sorted(tus)


RENAME_EXTRA = ("config/symbols.csv", "config/data_cppescape.csv", "config/data_noescape.csv")


def rename(old, new, apply, fence):
    """--rename OLD NEW (esc648): one name -> a better one everywhere (src, include, harness, the config name lists).
    Refused when NEW is already a token anywhere or OLD occurs in a fenced file."""
    files = all_files() + [f for f in RENAME_EXTRA if os.path.exists(os.path.join(ROOT, f))]
    t_old, t_new = tok(old), tok(new)
    edits, bad, clash = {}, [], []
    for f in files:
        text = read(f)
        if t_new.search(text):
            clash.append(f)
        if not t_old.search(text):
            continue
        if f in fence:
            bad.append(f)
            continue
        out = t_old.sub(new, text)
        edits[f] = out
        for n, (a, b) in enumerate(zip(text.split("\n"), out.split("\n")), 1):
            if a != b:
                print(f"  {f}:{n}: {b.strip()[:150]}")
    why = (f"{new} already used in {' '.join(clash)}" if clash else
           f"{old} used in fenced file(s): {' '.join(bad)}" if bad else "")
    print(f"rename {old} -> {new}" + (f"  REFUSED: {why}" if why else ""))
    if why:
        return set()
    if apply:
        for f, t in edits.items():
            with open(os.path.join(ROOT, f), "w", encoding="utf-8", newline="") as fh:
                fh.write(t)
    return set(edits)


def own_files(args):
    """--own FILE ..: git-modified files the caller changed itself in this session (esc649), taken out of the fence."""
    own = set()
    if "--own" in args:
        j = args.index("--own") + 1
        while j < len(args) and not args[j].startswith("--"):
            own.add(args[j].replace("\\", "/"))
            j += 1
    return own


def main():
    args = sys.argv[1:]
    apply = "--apply" in args
    own = own_files(args)
    if "--rename" in args:
        i = args.index("--rename")
        fence = git_modified() - own
        changed = set()
        for pair in args[i + 1:]:
            if pair.startswith("--"):
                break
            old, _, new = pair.partition("=")
            changed |= rename(old, new, apply, fence)
        print(("applied: " if apply else "dry run (no file written): ") + f"{len(changed)} file(s)")
        for t in touched_tus(changed):
            print("  tu", t)
        return 0
    keep_over = args[args.index("--keep") + 1] if "--keep" in args else None
    fence = git_modified() - own
    i = 0
    vas = []
    while i < len(args):
        a = args[i]
        if a == "--fence":
            i += 1
            while i < len(args) and not args[i].startswith("--"):
                fence.add(args[i].replace("\\", "/"))
                i += 1
            continue
        if a == "--keep":
            i += 2
            continue
        if a.startswith("0x"):
            vas.append(int(a, 16))
        i += 1
    gs = {g["addr"]: g for g in aliasscan.groups()}
    files = all_files()
    texts = {f: read(f) for f in files}
    changed = set()
    for va in vas:
        g = gs.get(va)
        if not g:
            print(f"{va:#x}: no alias group")
            continue
        if g["cls"] != "same-type":
            print(f"{va:#x}: refused: {g['cls']} {g['note']}")
            continue
        keep = keep_over or g["canonical"]
        aliases = [n for n in g["names"] if n != keep]
        edits, log, why = plan_group(va, keep, aliases, files, texts, fence)
        print(f"{va:#010x}: keep {keep} <- {' '.join(aliases)}" + (f"  REFUSED: {why}" if why else ""))
        for l in log:
            print(l)
        if why:
            continue
        for f, t in edits.items():
            texts[f] = t
            changed.add(f)
            if apply:
                with open(os.path.join(ROOT, f), "w", encoding="utf-8", newline="") as fh:
                    fh.write(t)
    print(("applied: " if apply else "dry run (no file written): ") + f"{len(changed)} file(s)")
    for f in sorted(changed):
        print("  file", f)
    for t in touched_tus(changed):
        print("  tu", t)
    return 0


if __name__ == "__main__":
    sys.exit(main())
