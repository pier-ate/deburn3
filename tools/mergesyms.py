"""Append proposed symbols.csv rows from agent reports, skipping addresses already present.

usage: python tools/mergesyms.py docs/research/wave4-*.md ...

A proposed row is any line of the form `0x%08X,name,kind,...` (the symbols.csv format). First proposal
wins when several reports name the same address.
"""
import csv
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SYMS = os.path.join(ROOT, "config", "symbols.csv")

have = {int(r["address"], 16) for r in csv.DictReader(open(SYMS, encoding="utf-8"))}
added = 0
with open(SYMS, "a", encoding="utf-8", newline="") as out:
    for doc in sys.argv[1:]:
        n = 0
        for line in open(doc, encoding="utf-8"):
            if not re.match(r"^0x[0-9A-Fa-f]{8},", line):
                continue
            a = int(line.split(",")[0], 16)
            if a in have:
                continue
            have.add(a)
            out.write(line.rstrip("\n") + "\n")
            n += 1
        print(f"{doc}: {n} added")
        added += n
print(f"total {added} added")
