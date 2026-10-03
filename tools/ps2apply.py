"""Apply PS2-prototype name proposals (tools/ps2correlate.py output) to config/symbols.csv.

usage: python tools/ps2apply.py [--level high|medium] [--dry]

Only metadata: source code is not renamed (that is a consolidation step, docs/research/ps2-map.md).
  no row yet        -> new row: name = Class::Method, confidence ps2-<level>, source ps2map,
                       notes = the full demangled signature (argument types are evidence for the decomp)
  row, same method  -> notes gain "ps2sig=<signature>"
  row, other name   -> notes gain "ps2name=<signature>" (our name was invented; the PS2 one is Criterion's)
Rows already carrying a ps2 note are left alone, so reruns are idempotent.
"""
import csv
import os
import sys

LEVELS = {"high": ["high"], "medium": ["high", "medium"]}


def short(sig):
    return sig.split("(", 1)[0]


def main():
    lvl = sys.argv[sys.argv.index("--level") + 1] if "--level" in sys.argv else "high"
    path = "config/symbols.csv"
    with open(path, newline="") as f:
        rd = csv.DictReader(f)
        fields, rows = rd.fieldnames, list(rd)
    for r in rows:                      # unquoted commas in old notes spill into extra columns: fold back
        if None in r:
            r["notes"] = ",".join([r["notes"]] + r.pop(None))
    by = {int(r["address"], 16): r for r in rows if r["address"].startswith("0x")}
    props = [p for p in csv.DictReader(open("build/ps2/func_names.csv")) if p["confidence"] in LEVELS[lvl]]
    added = noted = renamed = 0
    for p in props:
        va, sig = int(p["xbox_va"], 16), p["proposed_name"]
        r = by.get(va)
        if r is None:
            rows.append({k: "" for k in fields} | {
                "address": "0x%08X" % va, "name": short(sig), "kind": "func",
                "confidence": "ps2-" + p["confidence"], "source": "ps2map", "notes": "ps2sig=" + sig})
            added += 1
            continue
        if "ps2" in r.get("notes", ""):
            continue
        same = short(sig).split("::")[-1] == r["name"].split("::")[-1]
        tag = ("ps2sig=" if same else "ps2name=") + sig
        r["notes"] = (r["notes"] + "; " if r["notes"] else "") + tag
        noted += same
        renamed += not same
    print(f"{len(props)} proposals: {added} new rows, {noted} signatures noted, {renamed} differing names noted")
    if "--dry" not in sys.argv:
        with open(path, "w", newline="") as f:
            w = csv.DictWriter(f, fieldnames=fields, lineterminator="\n")
            w.writeheader()
            w.writerows(rows)


if __name__ == "__main__":
    main()
