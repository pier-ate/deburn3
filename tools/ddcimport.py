"""Bring work done in the decompdecomp Burnout 3 project back into this repo.

The project (WSL `~/Decomp/burnout-3-burnout3`) was made from this repo by the one-off importer
`build/ddc_import/import_b3.py`: every src TU became `src/auto/b3_<tu>.cpp`, its driver and stand-ins
`harness/b3_<tu>.drv.cpp` / `harness/b3_<tu>.<name>.cpp`, relative `#include`s were rewritten to the new paths
(other relatively-included files went under `harness/_b3/<path>`), and each driver got a `// GLOBAL:` block and,
without a HarnessEntry, an `#if 0` marker appended. This tool undoes that per file.

Inputs are two exports of the project (e.g. `git archive <rev> src/auto harness include config/burnout3/b3_units.json`):
--old at the import commit, --new at the revision to bring back. For each changed file it maps the path back,
reverses the include rewrites and strips the appended blocks. The check that makes it safe: the reversed --old
file must equal this repo's current file (EOLs aside); a file that fails it is reported, never written.

    python tools/ddcimport.py --old D1 --new D2            # report only
    python tools/ddcimport.py --old D1 --new D2 --apply    # write the changed files
    python tools/ddcimport.py --old D1 --old D1b --new D3 --conflict-theirs --apply   # a later round

A later round passes every revision already brought back as another --old: a file equal to one of them is replaced,
a file edited here since (a hand fix) is merged three-way from the closest one (conflicts saved under
build/ddcimport_tmp/, or resolved to the project's side with --conflict-theirs).

The live project is the Windows one (`%USERPROFILE%\\Decomp\\burnout-3-burnout3`; the WSL copy stopped on
2026-10-21). Bring back committed revisions only (`git archive`): its working tree holds agents' unfinished edits.
Then judge per TU with tools/progress.py and keep only TUs with a gain and no loss. The project's harness links with
/FORCE:UNRESOLVED, so its code often names undefined `D_<addr>` globals that never link here.

Ghidra's own units (`src/auto/text_*`, `harness/text_*`) have no counterpart here and are only listed.
"""
from __future__ import annotations

import argparse
import json
import posixpath
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REL_INC = re.compile(r'(#\s*include\s*")([^"]+)(")')
GLOBAL_HEAD = ("\n// b3 import: the original addresses of the globals this unit's code names (burnout3recomp's\n"
               "// declarations and config/symbols.csv), for dll2coff's data check. Keep them when you edit this file.\n")
GLOBAL_LINE = re.compile(r"// GLOBAL: 0x[0-9A-F]{8} [A-Za-z_][A-Za-z0-9_]*\n")
MARKER = ('\n#if 0  // b3 import: burnout3recomp\'s harness.py builds this case without a HarnessEntry here; this marks'
          ' it harness mode\nextern "C" void HarnessEntry(\n#endif\n')
NO_DRIVER = re.compile(r"^// b3 import: burnout3recomp has no driver for src/[^\n]*\n")


class Mapper:
    def __init__(self, units: dict[str, str]):
        self.units = units  # unit -> "src/<tu>.cpp"
        self.by_len = sorted(units, key=len, reverse=True)

    def path(self, p: str) -> str | None:
        """ddc path -> this repo's path, or None for a file with no counterpart."""
        if p.startswith("src/auto/"):
            unit = p[len("src/auto/"):-len(".cpp")] if p.endswith(".cpp") else None
            return self.units.get(unit) if unit else None
        if p.startswith("harness/_b3/"):
            return p[len("harness/_b3/"):]
        if p.startswith("harness/") and "/" not in p[len("harness/"):]:
            name = p[len("harness/"):]
            if name.startswith("b3_"):
                for u in self.by_len:
                    if name.startswith(u + "."):
                        tu = self.units[u][len("src/"):-len(".cpp")]
                        return f"harness/{tu}{name[len(u):]}"
                return None
            if name.startswith("text_"):
                return None
        if p.startswith(("harness/", "include/")):
            return p
        return None


FUNC_ANN = re.compile(r"^[ \t]*//[ \t]*FUNCTION:")
EXTERN_DECL = re.compile(r'^extern[ \t]+"C"[^{}()]*;[ \t]*(//.*)?$')


def hoist_externs(text: str) -> tuple[str, int]:
    """Move one-line `extern "C" ...;` declarations that sit between a `// FUNCTION:` annotation (and the comment
    lines after it) and the definition up above the annotation. The project's tools pair an annotation with whatever
    comes next; ours report "symbol not found" for such a function (15 NONMATCHING functions vanished from
    progress.json in ddc02 until this ran). Plain `extern T x;` lines there are fine here and stay."""
    lines = text.split("\n")
    out, i, moved = [], 0, 0
    while i < len(lines):
        if not FUNC_ANN.match(lines[i]):
            out.append(lines[i])
            i += 1
            continue
        block, ext, j = [lines[i]], [], i + 1
        while j < len(lines) and (lines[j].lstrip().startswith("//") or EXTERN_DECL.match(lines[j])):
            (ext if EXTERN_DECL.match(lines[j]) else block).append(lines[j])
            j += 1
        out += ext + block
        moved += len(ext)
        i = j
    return "\n".join(out), moved


def norm(text: str) -> str:
    return text.replace("\r\n", "\n")


def learn_includes(old_text: str, cur_text: str) -> dict[str, str]:
    """{include as the project spells it: as this repo spells it}, from the import commit's file and ours (same
    includes in the same order). An include often has two spellings that both resolve here (`w4a_align.h` beside
    the file, or `frontend/flow/w4a_align.h` through /Iharness): only the original says which one."""
    a = [m.group(2) for m in REL_INC.finditer(old_text)]
    b = [m.group(2) for m in REL_INC.finditer(cur_text)]
    if len(a) != len(b):
        return {}
    out = {}
    for x, y in zip(a, b):
        if out.setdefault(x, y) != y:
            return {}
    return out


def reverse(text: str, ddc_path: str, our_path: str, mapper: Mapper, exists,
            known: dict[str, str] | None = None, hoist: bool = False) -> tuple[str, list[str]]:
    notes = []

    def fix(m):
        if known and m.group(2) in known:
            return f"{m.group(1)}{known[m.group(2)]}{m.group(3)}"
        target = posixpath.normpath(posixpath.join(posixpath.dirname(ddc_path), m.group(2)))
        if not exists(target):  # found through /I: unchanged
            return m.group(0)
        mapped = mapper.path(target)
        if mapped in (posixpath.normpath("harness/" + m.group(2)), posixpath.normpath("include/" + m.group(2))):
            return m.group(0)  # found through /Iharness or /Iinclude in this repo too: the import left it as is
        if mapped is None:
            notes.append(f"include of unmapped {target}")
            return m.group(0)
        rel = posixpath.relpath(mapped, posixpath.dirname(our_path))
        return f"{m.group(1)}{rel}{m.group(3)}"

    text = REL_INC.sub(fix, norm(text))
    if text.endswith(MARKER):
        text = text[:-len(MARKER)]
    i = text.rfind(GLOBAL_HEAD)
    if i >= 0:
        tail = text[i + len(GLOBAL_HEAD):]
        rest = GLOBAL_LINE.sub("", tail)
        if rest.strip():
            notes.append("text after the GLOBAL block kept")
        text = text[:i] + rest.lstrip("\n") if rest.strip() else text[:i]
    extra = GLOBAL_LINE.findall(text)
    if extra:
        notes.append(f"{len(extra)} GLOBAL line(s) outside the import block kept")
    text = NO_DRIVER.sub("", text)
    if hoist and our_path.startswith("src/"):
        text, moved = hoist_externs(text)
        if moved:
            notes.append(f"{moved} extern line(s) moved above their function's annotation")
    return text, notes


def files(d: Path) -> dict[str, Path]:
    return {p.relative_to(d).as_posix(): p for p in d.rglob("*") if p.is_file()
            and not p.relative_to(d).as_posix().startswith("config/")}


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--old", type=Path, required=True, action="append",
                    help="export of the import commit; repeat for later revisions already brought back (a file "
                         "equal to any of them is replaced, one edited here since is merged three-way)")
    ap.add_argument("--new", type=Path, required=True, help="export of the revision to bring back")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--conflict-theirs", action="store_true",
                    help="resolve three-way conflicts with the project's side (re-apply hand fixes afterwards)")
    ap.add_argument("--only", type=Path, help="file of TUs (one `<tu>` per line, e.g. `ai/aibehaviour`): bring back only "
                    "their src/<tu>.cpp and harness/<tu>.* files, plus include/ when --with-include")
    ap.add_argument("--with-include", action="store_true", help="with --only: also include/ headers")
    ap.add_argument("--include-only", type=Path, help="with --only: just these include/ paths (one per line)")
    ap.add_argument("--report", type=Path, default=ROOT / "build" / "reports" / "ddcimport.json")
    args = ap.parse_args()
    only = None
    inc_only = None
    if args.include_only:
        inc_only = {t.strip() for t in args.include_only.read_text().splitlines() if t.strip()}
    if args.only:
        only = {t.strip().replace("\\", "/").removesuffix(".cpp") for t in args.only.read_text().splitlines() if t.strip()}

    def wanted(ours: str) -> bool:
        if only is None:
            return True
        if ours.startswith("include/"):
            return ours in inc_only if inc_only is not None else args.with_include
        if ours.startswith("src/"):
            return ours[len("src/"):-len(".cpp")] in only
        if ours.startswith("harness/"):
            return any(ours[len("harness/"):].startswith(t + ".") for t in only)
        return False

    units = {u: t for u, t in json.loads((args.new / "config/burnout3/b3_units.json").read_text()).items()}
    mapper = Mapper(units)
    olds = [files(d) for d in args.old]  # the import commit first, then later revisions already brought back
    old = olds[0]
    new = files(args.new)
    exists_old = lambda p: any(p in o for o in olds)  # noqa: E731
    exists_new = lambda p: p in new or exists_old(p)  # noqa: E731
    rep = {"written": [], "merged": [], "added": [], "deleted": [], "unchanged_after_reverse": [],
           "verify_failed": [], "unmapped_changed": [], "notes": {}}
    tmp = ROOT / "build" / "ddcimport_tmp"
    for p in sorted(set().union(*olds) | set(new)):
        vers = [o[p] for o in olds if p in o]
        n = new.get(p)
        if n and vers and all(v.read_bytes() == n.read_bytes() for v in vers):
            continue
        ours = mapper.path(p)
        if ours is None:
            rep["unmapped_changed"].append(p)
            continue
        if not wanted(ours):
            continue
        dst = ROOT / ours
        cur = norm(dst.read_text(encoding="utf-8", errors="replace")) if dst.is_file() else None
        known = None
        bases = []  # this repo's form of each baseline version of the file
        for v in vers:
            otext = norm(v.read_text(encoding="utf-8", errors="replace"))
            k = learn_includes(otext, cur or "")
            known = known or k
            bases.append(reverse(otext, p, ours, mapper, exists_old, k or known)[0])
        # clean: this repo's file is one of the baselines (absent counts, where a baseline lacks the file)
        clean = (cur is None and len(vers) < len(olds)) or (cur is not None and cur in bases) or not vers
        if n is None:
            if clean:
                rep["deleted"].append(ours)
                if args.apply and dst.is_file():
                    dst.unlink()
            else:
                rep["verify_failed"].append(f"{p} -> {ours} (deleted there, edited here)")
            continue
        text, notes = reverse(n.read_text(encoding="utf-8", errors="replace"), p, ours, mapper, exists_new, known,
                              hoist=True)
        if notes:
            rep["notes"][ours] = notes
        if cur == text:
            rep["unchanged_after_reverse"].append(ours)
            continue
        if cur is None and not text.strip():
            continue
        kind = "added" if cur is None else "written"
        if not clean:
            # edited here since a baseline (a hand fix after an earlier bring-back): three-way merge from the
            # baseline closest to this repo's file
            import difflib  # noqa: PLC0415
            mine = (cur or "").splitlines()
            base = max(bases, key=lambda b: difflib.SequenceMatcher(None, b.splitlines(), mine).ratio())
            cur = cur or ""
            tmp.mkdir(parents=True, exist_ok=True)
            fs = []
            for nm, t in (("ours", cur), ("base", base), ("theirs", text)):
                f = tmp / nm
                f.write_bytes(t.encode("utf-8"))
                fs.append(str(f))
            r = subprocess.run(["git", "merge-file", "-p", *(["--theirs"] if args.conflict_theirs else []), *fs],
                               capture_output=True)
            if r.returncode != 0:
                conflict = tmp / (ours.replace("/", "__") + ".merge")
                conflict.write_bytes(r.stdout)
                rep["verify_failed"].append(f"{p} -> {ours} (three-way merge conflicts: {r.returncode}; "
                                            f"{conflict.relative_to(ROOT).as_posix()})")
                continue
            text, kind = r.stdout.decode("utf-8"), "merged"
        rep[kind].append(ours)
        if args.apply:
            crlf = dst.is_file() and b"\r\n" in dst.read_bytes()
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_bytes((text.replace("\n", "\r\n") if crlf else text).encode("utf-8"))
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(rep, indent=1), encoding="utf-8")
    for k, v in rep.items():
        print(f"{k}: {len(v)}")
    for k in ("verify_failed", "unmapped_changed", "deleted", "added"):
        for x in rep[k]:
            print(f"  {k}: {x}")
    for k, v in rep["notes"].items():
        print(f"  note {k}: {'; '.join(v)}")
    if not args.apply:
        print("(report only: --apply writes)")


if __name__ == "__main__":
    sys.exit(main())
