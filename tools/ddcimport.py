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

Ghidra's own units (`src/auto/text_*`, `harness/text_*`) have no counterpart here and are only listed.
"""
from __future__ import annotations

import argparse
import json
import posixpath
import re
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
            known: dict[str, str] | None = None) -> tuple[str, list[str]]:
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
    return text, notes


def files(d: Path) -> dict[str, Path]:
    return {p.relative_to(d).as_posix(): p for p in d.rglob("*") if p.is_file()
            and not p.relative_to(d).as_posix().startswith("config/")}


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--old", type=Path, required=True, help="export of the import commit")
    ap.add_argument("--new", type=Path, required=True, help="export of the revision to bring back")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--only", type=Path, help="file of TUs (one `<tu>` per line, e.g. `ai/ai_003`): bring back only "
                    "their src/<tu>.cpp and harness/<tu>.* files, plus include/ when --with-include")
    ap.add_argument("--with-include", action="store_true", help="with --only: also include/ headers")
    ap.add_argument("--report", type=Path, default=ROOT / "build" / "reports" / "ddcimport.json")
    args = ap.parse_args()
    only = None
    if args.only:
        only = {t.strip().replace("\\", "/").removesuffix(".cpp") for t in args.only.read_text().splitlines() if t.strip()}

    def wanted(ours: str) -> bool:
        if only is None:
            return True
        if ours.startswith("include/"):
            return args.with_include
        if ours.startswith("src/"):
            return ours[len("src/"):-len(".cpp")] in only
        if ours.startswith("harness/"):
            return any(ours[len("harness/"):].startswith(t + ".") for t in only)
        return False

    units = {u: t for u, t in json.loads((args.new / "config/burnout3/b3_units.json").read_text()).items()}
    mapper = Mapper(units)
    old, new = files(args.old), files(args.new)
    exists_old = lambda p: p in old  # noqa: E731
    exists_new = lambda p: p in new or p in old  # noqa: E731
    rep = {"written": [], "added": [], "deleted": [], "unchanged_after_reverse": [], "verify_failed": [],
           "unmapped_changed": [], "notes": {}}
    for p in sorted(set(old) | set(new)):
        o, n = old.get(p), new.get(p)
        if o and n and o.read_bytes() == n.read_bytes():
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
        if o:
            otext = norm(o.read_text(encoding="utf-8", errors="replace"))
            known = learn_includes(otext, cur or "")
            want_old, _ = reverse(otext, p, ours, mapper, exists_old, known)
            if (cur if cur is not None else "") != want_old:
                rep["verify_failed"].append(f"{p} -> {ours}")
                continue
        if n is None:
            rep["deleted"].append(ours)
            if args.apply and dst.is_file():
                dst.unlink()
            continue
        text, notes = reverse(n.read_text(encoding="utf-8", errors="replace"), p, ours, mapper, exists_new, known)
        if notes:
            rep["notes"][ours] = notes
        if cur == text:
            rep["unchanged_after_reverse"].append(ours)
            continue
        if cur is None and not text.strip():
            continue
        rep["added" if cur is None else "written"].append(ours)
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
