"""Kernel pool usage by tag (what poolmon shows), and growth between two snapshots. Windows only, no admin.

usage: python tools/pooltags.py [-n 20]                    current top tags by bytes
       python tools/pooltags.py --diff SECONDS [-n 20]     growth over an interval (run a workload meanwhile)
       python tools/pooltags.py --save FILE / --against FILE

Uses NtQuerySystemInformation(SystemPoolTagInformation). Written to find a kernel pool leak that grows with the
permuter's process churn (about 12 GB of paged plus nonpaged pool after a day of runs); look a leaking tag up in
pooltag.txt (Windows Debugging Tools) or with `findstr /m /l <tag> C:\\Windows\\System32\\drivers\\*.sys`.
"""
import argparse
import ctypes
import json
import struct
import time

SystemPoolTagInformation = 22


def snapshot():
    ntdll = ctypes.WinDLL("ntdll")
    size = 1 << 20
    while True:
        buf = ctypes.create_string_buffer(size)
        ret = ctypes.c_ulong()
        st = ntdll.NtQuerySystemInformation(SystemPoolTagInformation, buf, size, ctypes.byref(ret))
        if st & 0xFFFFFFFF == 0xC0000004:       # STATUS_INFO_LENGTH_MISMATCH
            size = max(size * 2, ret.value + 4096)
            continue
        if st != 0:
            raise OSError(f"NtQuerySystemInformation: {st & 0xFFFFFFFF:#x}")
        break
    raw = buf.raw
    count = struct.unpack_from("<I", raw, 0)[0]
    out = {}
    off = 8                                     # ULONG Count, then 8-aligned SYSTEM_POOLTAG[] (40 bytes on x64)
    for _ in range(count):
        tag, pa, pf, pu, na, nf, nu = struct.unpack_from("<4sII4xQIIQ", raw, off)
        out[tag.decode("latin1")] = dict(pa=pa, pf=pf, pu=pu, na=na, nf=nf, nu=nu)
        off += 40
    return out


def show(rows, n, title):
    print(title)
    print(f"  {'tag':6} {'paged MB':>10} {'nonpaged MB':>12} {'p live':>9} {'np live':>9}")
    for t, v in rows[:n]:
        print(f"  {t!r:6} {v['pu'] / 2**20:10.1f} {v['nu'] / 2**20:12.1f} {v['pa'] - v['pf']:9} {v['na'] - v['nf']:9}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-n", type=int, default=20)
    ap.add_argument("--diff", type=float)
    ap.add_argument("--save")
    ap.add_argument("--against")
    a = ap.parse_args()
    s = snapshot()
    if a.save:
        json.dump(s, open(a.save, "w"))
    if a.against or a.diff:
        before = json.load(open(a.against)) if a.against else s
        if a.diff:
            time.sleep(a.diff)
            s = snapshot()
        d = {t: {k: v[k] - before.get(t, {}).get(k, 0) for k in v} for t, v in s.items()}
        rows = sorted(d.items(), key=lambda kv: -(kv[1]["pu"] + kv[1]["nu"]))
        show(rows, a.n, "growth (bytes and live allocations):")
        return
    rows = sorted(s.items(), key=lambda kv: -(kv[1]["pu"] + kv[1]["nu"]))
    print(f"total paged {sum(v['pu'] for v in s.values()) / 2**20:.0f} MB, "
          f"nonpaged {sum(v['nu'] for v in s.values()) / 2**20:.0f} MB")
    show(rows, a.n, "top tags:")


if __name__ == "__main__":
    main()
