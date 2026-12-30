"""PC port: which dwords of the XBE's data are pointers (config/port_pointers.csv).

usage: python tools/portpointers.py [--check]      write the list again from build/map/relocs.csv (--check: only compare)

The port build needs to know where the game's data holds pointers (tools/portdata.py, tools/portcode.py). Finding them
takes a Ghidra analysis of the game (tools/ghidra_export.py, then tools/relocs.py), so the result is kept in git: somebody who
only builds the port needs their disc image and no Ghidra.

Columns: site_va, the address of the dword; certain, 1 when its value is the start of a function or of something that the game's
code refers to, 0 when it may be a number that only looks like an address. The values are not in the list: they are read from
the user's default.xbe.
"""
import csv
import glob
import hashlib
import os
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
LIST = os.path.join(ROOT, "config", "port_pointers.csv")
XBE_SHA1 = "2b25b18c759f72386917b711291cf2fb79da5d5c"
DATA = (0x2CC000,0x76C000)     # the Xbox data range that the exe reserves (port/platform/xbedata.cpp)


def ensure_program():
    """The path of orig/default.xbe, the game's program. If it is missing it is taken out of the disc image: $B3_ISO, or an
    .iso in the repository's root or in build/port/ (beside deburn3.exe). Without one, stop and say what to do."""
    xbe = repo_paths.orig("default.xbe")
    if not os.path.exists(xbe):
        isos = [os.environ["B3_ISO"]] if os.environ.get("B3_ISO") else [
            p for d in (repo_paths.INPUT_ROOT, os.path.join(ROOT, "build", "port"))
            for p in sorted(glob.glob(os.path.join(glob.escape(d), "*.iso")))]
        if not isos:
            sys.exit("The build needs your disc image of Burnout 3: Takedown (Xbox, USA): put the .iso into\n  " + ROOT
                     + "\nand run this again.")
        os.makedirs(os.path.dirname(xbe), exist_ok=True)
        r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "xdvdfs.py"), "extract", "/default.xbe", xbe],
                           env=dict(os.environ, B3_ISO=isos[0]), capture_output=True, text=True, timeout=300)
        if r.returncode != 0 or not os.path.exists(xbe):
            sys.exit(f"No default.xbe could be read from {isos[0]}:\n{(r.stdout + r.stderr).strip()[-500:]}")
        print(f"took default.xbe out of {isos[0]}")
    with open(xbe, "rb") as fh:
        sha = hashlib.sha1(fh.read()).hexdigest()
    if sha != XBE_SHA1:
        sys.exit(f"{xbe} is not the USA retail version of the game (SHA-1 {sha}, expected {XBE_SHA1}).\n"
                 "Delete it and use the .iso of that version.")
    return xbe


def sites():
    """[(site address, certain)], sorted."""
    with open(LIST, newline="") as fh:
        return [(int(r["site_va"], 16), r["certain"] == "1") for r in csv.DictReader(fh)]


def pointers():
    """[(site address, value in the user's default.xbe, certain)], sorted."""
    from xbe import Xbe
    x = Xbe(ensure_program())
    return [(s, struct.unpack("<I", x.read_va(s, 4))[0], c) for s, c in sites()]


def from_relocs():
    """[(site address, value, certain)] of build/map/relocs.csv."""
    with open(repo_paths.build_map("relocs.csv"), newline="") as fh:
        rows = [(int(r["site_va"], 16), int(r["target_va"], 16), r["confidence"] == "high") for r in csv.DictReader(fh)
                if r["type"] == "DIR32" and r["kind"] == "data"]
    return sorted(r for r in rows if DATA[0] <= r[0] < DATA[1])


def main():
    rows = from_relocs()
    if "--check" in sys.argv[1:]:
        same = pointers() == rows
        print(f"port_pointers.csv: {len(rows)} pointers, {'the same as' if same else 'DIFFERENT from'} build/map/relocs.csv")
        return 0 if same else 1
    with open(LIST, "w", newline="") as fh:
        w = csv.writer(fh, lineterminator="\n")
        w.writerow(["site_va", "certain"])
        w.writerows((f"{s:#x}", int(c)) for s, _v, c in rows)
    print(f"wrote {len(rows)} pointers to {os.path.relpath(LIST, ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
