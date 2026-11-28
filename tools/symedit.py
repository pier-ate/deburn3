"""Append or correct config/symbols.csv rows, keeping the file's line endings and row order (ea6c).

    python tools/symedit.py --append ROWS.txt [--apply]
    python tools/symedit.py --set 0x213C50 name=TagFieldSetDate source=ea6c [--set ...] [--apply]
    python tools/symedit.py --edits EDITS.txt [--apply]      # one `0xVA field=value ..` per line (# comments)

--append adds the rows of ROWS.txt (symbols.csv format, no header) whose address has no row yet; rows whose
address is already present are listed and skipped. --set changes fields of the existing row(s) of an address;
fields: name kind convention confidence source notes. Values with spaces: quote the whole `field=value` for the
shell, or use --edits (the rest of the line after `notes=` is the note). Without --apply: dry run.
"""
import argparse
import csv
import io
import shlex
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CSV = ROOT / "config" / "symbols.csv"
FIELDS = ["address", "name", "kind", "convention", "confidence", "source", "notes"]


def fmt(row):
    buf = io.StringIO()
    csv.writer(buf, lineterminator="").writerow(row)
    return buf.getvalue()


def parse_edit(tokens):
    va = int(tokens[0], 16)
    changes = {}
    rest = tokens[1:]
    for i, t in enumerate(rest):
        k, _, v = t.partition("=")
        if k not in FIELDS[1:]:
            sys.exit(f"unknown field {k!r}")
        if k == "notes":
            changes[k] = " ".join([v] + rest[i + 1:])
            break
        changes[k] = v
    return va, changes


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--append")
    ap.add_argument("--set", nargs="+", action="append", default=[])
    ap.add_argument("--edits")
    ap.add_argument("--apply", action="store_true")
    a = ap.parse_args()
    raw = CSV.read_bytes().decode("utf-8")
    eol = "\r\n" if "\r\n" in raw else "\n"
    lines = raw.split(eol)
    if lines and lines[-1] == "":
        lines.pop()
    index = {}
    for i, line in enumerate(lines):
        if line.startswith("0x"):
            index.setdefault(int(line.split(",", 1)[0], 16), []).append(i)
    edits = [parse_edit(s) for s in a.set]
    if a.edits:
        for line in Path(a.edits).read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if line and not line.startswith("#"):
                edits.append(parse_edit(line.split(" ", 1)[:1] + shlex.split(line.split(" ", 1)[1], posix=True)))
    for va, changes in edits:
        if va not in index:
            print(f"SET-MISSING 0x{va:08X}: no row")
            continue
        for i in index[va]:
            row = next(csv.reader([lines[i]]))
            row += [""] * (7 - len(row))
            old = fmt(row)
            for k, v in changes.items():
                row[FIELDS.index(k)] = v
            lines[i] = fmt(row)
            print(f"SET {old}\n -> {lines[i]}")
    added = 0
    if a.append:
        for line in Path(a.append).read_text(encoding="utf-8").splitlines():
            if not line.startswith("0x"):
                continue
            row = next(csv.reader([line]))
            va = int(row[0], 16)
            if va in index:
                print(f"SKIP-PRESENT {line}")
                continue
            lines.append(fmt(row + [""] * (7 - len(row))))
            index[va] = [len(lines) - 1]
            added += 1
    print(f"{len(edits)} edits, {added} rows appended{'' if a.apply else ' (dry run)'}")
    if a.apply:
        CSV.write_bytes((eol.join(lines) + eol).encode("utf-8"))


if __name__ == "__main__":
    main()
