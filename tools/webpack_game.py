"""Pack step of the browser build (docs/research/pc-port-web-assets.md): the user's disc into the web site folder.

usage: python tools/webpack_game.py <Redump .iso | XISO | extracted disc folder> [--out build/web/site/game] [--link]
                                    [--keep PATTERN ..] [--force]

Writes (only under --out, default build/web/site/game/, never into the repository tree):
  deburn3-assets.xiso   a trimmed XISO: only the files the game reads (dashupdate.xbe and update.xbe left out)
  manifest.json         XBE SHA-1, sizes, file count, tool version (serve.py reads it)
--link: no copy; the manifest points at the user's existing image (a Redump .iso or an XISO) and serve.py serves it
        under the same URL (game/deburn3-assets.xiso). The image must stay where it is. A folder cannot be linked.

default.xbe must be the USA retail build (SHA-1 2b25b18c759f72386917b711291cf2fb79da5d5c); anything else is refused.
The game's own reader (port/platform/disc.cpp) and tools/xdvdfs.py (B3_ISO=<xiso>) read the output as it is.
Game data is never committed: build/ is untracked.
"""
import argparse
import datetime
import hashlib
import json
import os
import struct
import sys

TOOL_VERSION = 1
XBE_SHA1 = "2b25b18c759f72386917b711291cf2fb79da5d5c"
SECTOR = 2048
SKIP = {"dashupdate.xbe", "update.xbe"}          # root files the game never opens
BASES = (0x18300000, 0, 0xFD90000, 0x2080000)     # partition offsets: Redump, XISO, two other known layouts
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


class Image:
    """A game partition in an image file: {path (lower case, '/'): (offset in the file, size)}."""

    def __init__(self, path):
        self.path = path
        self.f = open(path, "rb")
        self.base = None
        for b in BASES:
            self.f.seek(b + 32 * SECTOR)
            if self.f.read(20) == b"MICROSOFT*XBOX*MEDIA":
                self.base = b
                break
        if self.base is None:
            raise SystemExit(f"{path}: not an Xbox disc image (no MICROSOFT*XBOX*MEDIA at sector 32)")
        self.f.seek(self.base + 32 * SECTOR)
        hdr = self.f.read(0x20)
        root_sec, root_size = struct.unpack_from("<II", hdr, 0x14)
        self.files = {}      # lower-case path -> (path as on the disc, offset, size)
        self._walk(root_sec, root_size, "")

    def _walk(self, sector, size, prefix):
        if not size:
            return
        self.f.seek(self.base + sector * SECTOR)
        d = self.f.read(size)
        stack, seen = [0], set()
        while stack:
            o = stack.pop()
            if o in seen or o * 4 + 14 > len(d):
                continue
            seen.add(o)
            l, r, s, sz, attr, nl = struct.unpack_from("<HHIIBB", d, o * 4)
            if l == 0xFFFF:
                continue
            name = d[o * 4 + 14:o * 4 + 14 + nl].decode("latin1")
            p = prefix + "/" + name if prefix else name
            if attr & 0x10:
                self._walk(s, sz, p)
            else:
                self.files[p.lower()] = (p, self.base + s * SECTOR, sz)
            if l:
                stack.append(l)
            if r:
                stack.append(r)

    def entries(self):
        return [(p, sz) for p, _o, sz in self.files.values()]

    def read(self, path, off, n):
        _p, o, sz = self.files[path.lower()]
        self.f.seek(o + off)
        return self.f.read(min(n, sz - off))


class Folder:
    def __init__(self, path):
        self.path = path
        self.files = {}
        for dp, _dn, fn in os.walk(path):
            for n in fn:
                full = os.path.join(dp, n)
                rel = os.path.relpath(full, path).replace("\\", "/")
                self.files[rel.lower()] = (rel, full, os.path.getsize(full))

    def entries(self):
        return [(p, sz) for p, _f, sz in self.files.values()]

    def read(self, path, off, n):
        with open(self.files[path.lower()][1], "rb") as f:
            f.seek(off)
            return f.read(n)


def open_source(path):
    return Folder(path) if os.path.isdir(path) else Image(path)


def stream(src, path, size, chunk=1 << 22):
    off = 0
    while off < size:
        b = src.read(path, off, min(chunk, size - off))
        if not b:
            raise SystemExit(f"short read of {path} at {off}")
        yield b
        off += len(b)


# ---- XISO writer ----

def build_dirs(files):
    """files: [(path, size)] -> tree {name: ('d', subtree) | ('f', path, size)} (names keep their disc case)."""
    root = {}
    for p, sz in files:
        parts = p.split("/")
        d = root
        for part in parts[:-1]:
            d = d.setdefault(part, ("d", {}))[1]
        d[parts[-1]] = ("f", p, sz)
    return root


def sort_key(name):
    return name.upper().encode("latin1")


def encode_dir(entries, sector_of):
    """entries: [(name, is_dir, sector, size)] sorted; returns the directory table bytes. The tree is balanced and laid
    out root first (the reader starts at offset 0); an entry never straddles a sector."""
    n = len(entries)
    if not n:
        return b""
    order = []                  # preorder: (index, left index, right index)

    def rec(lo, hi):
        if lo > hi:
            return None
        mid = (lo + hi) // 2
        slot = len(order)
        order.append([mid, None, None])
        order[slot][1] = rec(lo, mid - 1)
        order[slot][2] = rec(mid + 1, hi)
        return slot
    rec(0, n - 1)
    out = bytearray()
    offs = {}
    for slot, (idx, _l, _r) in enumerate(order):
        name = entries[idx][0].encode("latin1")
        size = (14 + len(name) + 3) & ~3
        if len(out) % SECTOR + size > SECTOR:
            out += b"\xff" * (SECTOR - len(out) % SECTOR)
        offs[slot] = len(out)
        out += b"\0" * size
    for slot, (idx, l, r) in enumerate(order):
        name, is_dir, sector, sz = entries[idx]
        o = offs[slot]
        lo = offs[l] // 4 if l is not None else 0
        ro = offs[r] // 4 if r is not None else 0
        struct.pack_into("<HHIIBB", out, o, lo, ro, sector, sz, 0x10 if is_dir else 0x20, len(name))
        out[o + 14:o + 14 + len(name)] = name.encode("latin1")
        pad_from = o + 14 + len(name)
        end = offs[slot] + ((14 + len(name) + 3) & ~3)
        out[pad_from:end] = b"\xff" * (end - pad_from)
    if len(out) % SECTOR:
        out += b"\xff" * (SECTOR - len(out) % SECTOR)
    return bytes(out)


def write_xiso(src, files, out_path, progress=True):
    tree = build_dirs(files)
    # pass 1: directory sizes and sectors (directories first, root at sector 33), then files
    dirs = []                   # [(tree, sector)] in allocation order

    def dir_size(t):
        entries = [(n, 0, 0, 0) for n in t]
        return len(encode_dir(sorted(entries, key=lambda e: sort_key(e[0])), None)) if entries else 0

    sector = 33
    layout = {}                 # id(tree) -> sector

    def alloc(t):
        nonlocal sector
        layout[id(t)] = sector if t else 0
        sector += dir_size(t) // SECTOR
        for n in sorted(t, key=sort_key):
            if t[n][0] == "d":
                alloc(t[n][1])
    alloc(tree)
    filesec = {}

    def place(t):
        nonlocal sector
        for n in sorted(t, key=sort_key):
            if t[n][0] == "d":
                place(t[n][1])
            else:
                filesec[t[n][1]] = sector
                sector += (t[n][2] + SECTOR - 1) // SECTOR
    place(tree)
    total = sector * SECTOR

    def table(t):
        es = []
        for n in sorted(t, key=sort_key):
            if t[n][0] == "d":
                sub = t[n][1]
                es.append((n, True, layout[id(sub)], dir_size(sub)))
            else:
                es.append((n, False, filesec[t[n][1]], t[n][2]))
        return encode_dir(es, None)

    tmp = out_path + ".tmp"
    done = 0
    with open(tmp, "wb") as o:
        o.write(b"\0" * (32 * SECTOR))
        vd = bytearray(SECTOR)
        vd[0:20] = b"MICROSOFT*XBOX*MEDIA"
        struct.pack_into("<II", vd, 0x14, layout[id(tree)], dir_size(tree))
        ft = int((datetime.datetime(2026, 12, 2) - datetime.datetime(1601, 1, 1)).total_seconds() * 10_000_000)
        struct.pack_into("<Q", vd, 0x1C, ft)
        vd[0x7EC:0x7EC + 20] = b"MICROSOFT*XBOX*MEDIA"
        o.write(vd)

        def emit_dirs(t):
            o.write(table(t))
            for n in sorted(t, key=sort_key):
                if t[n][0] == "d" and t[n][1]:
                    emit_dirs(t[n][1])
        emit_dirs(tree)

        def emit_files(t):
            nonlocal done
            for n in sorted(t, key=sort_key):
                if t[n][0] == "d":
                    emit_files(t[n][1])
                    continue
                _k, p, sz = t[n]
                assert o.tell() == filesec[p] * SECTOR, (p, o.tell(), filesec[p] * SECTOR)
                for b in stream(src, p, sz):
                    o.write(b)
                    done += len(b)
                if sz % SECTOR:
                    o.write(b"\0" * (SECTOR - sz % SECTOR))
                if progress:
                    print(f"\r  {done / 1e6:8.0f} MB written", end="", flush=True)
        emit_files(tree)
        if progress:
            print()
        assert o.tell() == total
    os.replace(tmp, out_path)
    return total


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("source", help="Redump .iso, XISO or extracted disc folder")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "web", "site", "game"))
    ap.add_argument("--link", action="store_true", help="reference the image instead of copying it")
    ap.add_argument("--force", action="store_true", help="overwrite an existing deburn3-assets.xiso")
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    img_out = os.path.join(out, "deburn3-assets.xiso")
    if a.link and os.path.exists(img_out) and os.path.isfile(a.source) and os.path.samefile(a.source, img_out):
        # (wb7) --link with the output's own image as the source would delete the image it links to
        raise SystemExit(f"{a.source} is the image in --out itself: nothing to link (serve that folder as it is, or "
                         f"give another --out)")
    repo = os.path.normcase(ROOT) + os.sep
    if os.path.normcase(out + os.sep).startswith(repo) and not os.path.normcase(out + os.sep).startswith(
            os.path.normcase(os.path.join(ROOT, "build")) + os.sep):
        raise SystemExit(f"refusing to write game data into the repository tree ({out}); use a folder under build/")
    src = open_source(a.source)
    xbe = src.files.get("default.xbe")
    if not xbe:
        raise SystemExit(f"{a.source}: no default.xbe at the root of the disc")
    h = hashlib.sha1()
    for b in stream(src, "default.xbe", xbe[2] if isinstance(src, Image) else xbe[2]):
        h.update(b)
    if h.hexdigest() != XBE_SHA1:
        raise SystemExit(f"default.xbe is not the USA retail build of Burnout 3: Takedown (SHA-1 {h.hexdigest()}, "
                         f"expected {XBE_SHA1}). Only the USA retail disc is supported.")
    files = [(p, sz) for p, sz in src.entries() if p.lower() not in SKIP]
    skipped = [p for p, _sz in src.entries() if p.lower() in SKIP]
    used = sum(sz for _p, sz in files)
    print(f"{a.source}: default.xbe OK ({XBE_SHA1[:8]}...), {len(files)} files, {used / 1e6:.0f} MB used"
          f" (left out: {', '.join(skipped) or 'nothing'})")
    os.makedirs(out, exist_ok=True)
    manifest = {"format": 1, "tool": f"webpack_game.py {TOOL_VERSION}", "xbeSha1": XBE_SHA1, "image": "deburn3-assets.xiso",
                "files": len(files), "usedBytes": used}
    img = os.path.join(out, "deburn3-assets.xiso")
    if a.link:
        if os.path.isdir(a.source):
            raise SystemExit("--link needs an image file, not a folder")
        manifest["link"] = os.path.abspath(a.source)
        manifest["imageSize"] = os.path.getsize(a.source)
        manifest["partitionBase"] = src.base
        if os.path.exists(img):
            os.remove(img)
    else:
        if os.path.exists(img) and not a.force:
            raise SystemExit(f"{img} exists; --force to rewrite it")
        print(f"writing {img}")
        manifest["imageSize"] = write_xiso(src, files, img)
        manifest["partitionBase"] = 0
    with open(os.path.join(out, "manifest.json"), "w") as f:
        json.dump(manifest, f, indent=1)
    print(f"manifest.json written ({'linked to ' + manifest['link'] if a.link else str(manifest['imageSize']) + ' bytes'})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
