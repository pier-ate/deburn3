"""Put a rebuilt default.xbe into a copy of the game's XDVDFS image (XISO), for booting in xemu.

usage: python tools/xisopatch.py build/mvp/default.retail.xbe [--src C:/Tools/b3.xiso] [--dst C:/Tools/b3_mvp.xiso]

The source image (the game partition sliced from the user's disc, header "MICROSOFT*XBOX*MEDIA" at 0x10000) is
never modified. The destination is a copy of it (made once; later runs reuse it and truncate it back to the
source size first). The new XBE is appended at the end (2048-byte sector aligned) and the root directory entry of
default.xbe is rewritten in place to point at it (start sector and size; the name and tree links are unchanged).
The result is verified by walking the directory tree again and comparing the file's bytes.

XDVDFS directory entry (docs/research/emulator.md): u16 left, u16 right (subtree offsets in dwords within the
directory extent), u32 start sector, u32 size, u8 attributes (0x10 = directory), u8 name length, name.
Volume descriptor at 0x10000: magic, u32 root directory sector at 0x14, u32 root directory size at 0x18.
Keep the images outside the repo (C:/Tools): they are game data.
"""
import argparse
import os
import shutil
import struct
import sys

SECTOR = 0x800
MAGIC = b"MICROSOFT*XBOX*MEDIA"


def read_at(f, off, n):
    f.seek(off)
    return f.read(n)


def find_entry(f, want):
    """Return (dirent file offset, start sector, size) of a root-directory file (case-insensitive)."""
    hdr = read_at(f, 0x10000, SECTOR)
    if hdr[:20] != MAGIC:
        raise SystemExit("not an XDVDFS image (no MICROSOFT*XBOX*MEDIA at 0x10000)")
    root_sec, root_size = struct.unpack_from("<II", hdr, 0x14)
    data = read_at(f, root_sec * SECTOR, root_size)
    stack, seen = [0], set()
    while stack:
        o = stack.pop()
        if o in seen or o * 4 + 14 > len(data):
            continue
        seen.add(o)
        left, right, sec, size, attr, nl = struct.unpack_from("<HHIIBB", data, o * 4)
        if left == 0xFFFF:
            continue
        name = data[o * 4 + 14:o * 4 + 14 + nl].decode("latin1")
        if name.lower() == want.lower() and not attr & 0x10:
            return root_sec * SECTOR + o * 4, sec, size
        if left:
            stack.append(left)
        if right:
            stack.append(right)
    raise SystemExit(f"{want} not found in the root directory")


def patch(xbe, src, dst, name="default.xbe"):
    body = open(xbe, "rb").read()
    src_size = os.path.getsize(src)
    if src_size % SECTOR:
        raise SystemExit("source image size is not sector aligned")
    if not os.path.exists(dst) or os.path.getsize(dst) < src_size:
        print(f"copying {src} -> {dst} ({src_size:,} bytes) ...", flush=True)
        shutil.copyfile(src, dst)
    with open(dst, "r+b") as f:
        f.truncate(src_size)                     # drop the XBE appended by an earlier run
        off, old_sec, old_size = find_entry(f, name)
        new_sec = src_size // SECTOR
        f.seek(src_size)
        f.write(body + b"\0" * (-len(body) % SECTOR))
        f.seek(off + 4)
        f.write(struct.pack("<II", new_sec, len(body)))
    with open(dst, "rb") as f:               # verify through the directory tree
        _, sec, size = find_entry(f, name)
        back = read_at(f, sec * SECTOR, size)
    if sec != new_sec or back != body:
        raise SystemExit("verification failed")
    print(f"{dst}: /{name} sector {old_sec:#x} size {old_size:,} -> sector {new_sec:#x} size {len(body):,} (verified)")
    return dst


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("xbe")
    ap.add_argument("--src", default="C:/Tools/b3.xiso")
    ap.add_argument("--dst", default="C:/Tools/b3_mvp.xiso")
    a = ap.parse_args()
    if os.path.abspath(a.src) == os.path.abspath(a.dst):
        raise SystemExit("refusing to patch the source image")
    patch(a.xbe, a.src, a.dst)


if __name__ == "__main__":
    sys.exit(main())
