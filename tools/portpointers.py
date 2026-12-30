"""PC port: what the build has to know about the game's program, as lists of addresses, so that it needs no game file.

usage: python tools/portpointers.py             write both lists again from the user's default.xbe
       python tools/portpointers.py --check     only compare them with it
       python tools/portpointers.py --map       also take the pointers' places from build/map/relocs.csv again (a Ghidra export:
                                                tools/ghidra_export.py, then tools/relocs.py)

config/port_pointers.csv: which dwords of the game's data are pointers (tools/portdata.py, tools/portcode.py).
  site_va   the address of the dword
  certain   1 when its value is the start of a function or of something that the game's code refers to, 0 when it may be a
            number that only looks like an address
  code      for a certain pointer to code (outside the .CRT$XCU table) the function's address, else empty
config/port_leaves.csv: the functions among them that are small and call nothing (tools/portcode.py copyable_leaf, leaf_info):
  va, size, flags, and globals: `address:size:randomise` of the data they touch.

There is no game data in them. The program itself is read by the exe, from the user's disc image, at every start.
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
POINTERS = os.path.join(ROOT, "config", "port_pointers.csv")
LEAVES = os.path.join(ROOT, "config", "port_leaves.csv")
XBE_SHA1 = "2b25b18c759f72386917b711291cf2fb79da5d5c"
DATA = (0x2CC000, 0x76C000)     # the Xbox data range that the exe reserves (port/platform/xbedata.cpp)


def sites():
    """[(site address, certain)], sorted."""
    with open(POINTERS, newline="") as fh:
        return [(int(r["site_va"], 16), r["certain"] == "1") for r in csv.DictReader(fh)]


def code_pointers():
    """[(site address, function address)] of the certain pointers to code, sorted."""
    with open(POINTERS, newline="") as fh:
        return [(int(r["site_va"], 16), int(r["code"], 16)) for r in csv.DictReader(fh) if r["code"]]


def leaves():
    """{va: (size, flags, [(address, size, randomise)])}."""
    out = {}
    with open(LEAVES, newline="") as fh:
        for r in csv.DictReader(fh):
            gl = [g.split(":") for g in r["globals"].split()]
            out[int(r["va"], 16)] = (int(r["size"]), int(r["flags"]), [(int(a, 16), int(s), rnd == "1") for a, s, rnd in gl])
    return out


def ensure_program():
    """The path of orig/default.xbe, the game's program. If it is missing it is taken out of the disc image: $B3_ISO, or an
    .iso in the repository's root or in build/port/ (beside deburn3.exe). Without one, stop and say what to do."""
    xbe = repo_paths.orig("default.xbe")
    if not os.path.exists(xbe):
        isos = [os.environ["B3_ISO"]] if os.environ.get("B3_ISO") else [
            p for d in (repo_paths.INPUT_ROOT, os.path.join(ROOT, "build", "port"))
            for p in sorted(glob.glob(os.path.join(glob.escape(d), "*.iso")))]
        if not isos:
            sys.exit("This needs your disc image of Burnout 3: Takedown (Xbox, USA): put the .iso into\n  " + ROOT
                     + "\nand run it again.")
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


def sites_of_map():
    """sites() from build/map/relocs.csv."""
    with open(repo_paths.build_map("relocs.csv"), newline="") as fh:
        rows = [(int(r["site_va"], 16), r["confidence"] == "high") for r in csv.DictReader(fh)
                if r["type"] == "DIR32" and r["kind"] == "data"]
    return sorted(r for r in rows if DATA[0] <= r[0] < DATA[1])


def rows_of_program(places):
    """(rows of port_pointers.csv, rows of port_leaves.csv) for these sites, from the user's default.xbe."""
    import portcode
    ensure_program()
    read = portcode.xbe_reader()
    pointers, targets = [], set()
    for s, certain in places:
        v = struct.unpack("<I", read(s, 4))[0]
        code = (certain and portcode.CODE[0] <= v < portcode.CODE[1]
                and not portcode.XCU_TABLE[0] <= s < portcode.XCU_TABLE[1])
        if code:
            targets.add(v)
        pointers.append([f"{s:#x}", str(int(certain)), f"{v:#x}" if code else ""])
    small = []
    for va in sorted(targets):
        n = portcode.copyable_leaf(read, va)
        if n:
            flags, gl = portcode.leaf_info(read, va, n)
            small.append([f"{va:#x}", str(n), str(flags), " ".join(f"{a:#x}:{s}:{int(rnd)}" for a, s, rnd in gl)])
    return pointers, small


def main():
    pointers, small = rows_of_program(sites_of_map() if "--map" in sys.argv[1:] else sites())
    ok = True
    for path, head, rows in ((POINTERS, ["site_va", "certain", "code"], pointers),
                             (LEAVES, ["va", "size", "flags", "globals"], small)):
        name = os.path.relpath(path, ROOT)
        if "--check" in sys.argv[1:]:
            with open(path, newline="") as fh:
                same = list(csv.reader(fh)) == [head] + rows
            ok = ok and same
            print(f"{name}: {len(rows)} rows, {'the same as' if same else 'DIFFERENT from'} the game's program")
            continue
        with open(path, "w", newline="") as fh:
            w = csv.writer(fh, lineterminator="\n")
            w.writerow(head)
            w.writerows(rows)
        print(f"wrote {len(rows)} rows to {name}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
