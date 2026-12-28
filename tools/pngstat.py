"""Mean brightness of PNG screenshots (no PIL): python tools/pngstat.py build/xemurun/0443*.png

Prints `<file> <mean 0-255> <max>` per image, from a coarse sample of rows/columns (the xemu title bar,
the top 40 rows, is skipped). Used by the MVP loop to tell black frames from rendered ones without
opening every screenshot.
"""
import struct, sys, zlib, glob


def decode(path):
    d = open(path, "rb").read()
    assert d[:8] == b"\x89PNG\r\n\x1a\n"
    p, idat, w = 8, b"", None
    while p < len(d):
        n, t = struct.unpack(">I4s", d[p:p + 8])
        c = d[p + 8:p + 8 + n]
        if t == b"IHDR":
            w, h, bd, ct = struct.unpack(">IIBB", c[:10])
        elif t == b"IDAT":
            idat += c
        p += 12 + n
    bpp = {2: 3, 6: 4, 0: 1, 4: 2}[ct]
    raw = zlib.decompress(idat)
    stride = w * bpp
    rows, prev = [], bytearray(stride)
    for y in range(h):
        f = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0
            b = prev[i]
            c2 = prev[i - bpp] if i >= bpp else 0
            if f == 1: line[i] = (line[i] + a) & 255
            elif f == 2: line[i] = (line[i] + b) & 255
            elif f == 3: line[i] = (line[i] + (a + b) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c2), abs(a - c2), abs(a + b - 2 * c2)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c2)) & 255
        rows.append(line)
        prev = line
    return w, h, bpp, rows


def stat(path):
    w, h, bpp, rows = decode(path)
    vals = [sum(rows[y][x * bpp:x * bpp + 3]) // 3 for y in range(40, h, 8) for x in range(0, w, 8)]
    return sum(vals) / max(1, len(vals)), max(vals or [0])


if __name__ == "__main__":
    for a in sys.argv[1:]:
        for f in sorted(glob.glob(a)):
            m, mx = stat(f)
            print(f"{f} {m:.1f} {mx}")
