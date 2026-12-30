"""Name the keys of the game's tuning database (/Data/vdb.xml) by brute force.

A key is ValueDBCrc(name + group [+ "/"] + cfg) (ValueDBMakeKey 0x1AEEB0, ValueDBCrc 0x1AF250: CRC-32 table,
state starts at -1 and is shifted with its sign, no final xor). Names, groups and cfg paths are string literals in the XBE's data sections.

Speed trick: the CRC is affine, so crc(S, suffix) = M_len(S) ^ K_suffix, where M_len is a linear map of the
state S reached after the name and K_suffix = crc(0, suffix). For every (suffix, key) we invert M_len to get the
state the name must have produced and look it up in a dict of name states: no name x suffix product.

Some 450 of the names are chance hits (so many combinations against 32-bit keys): a name counts only when group and
path fit it, or when config/subsystems/vdb_entries.csv has it too.

usage:
  python tools/vdbnames.py [--vdb build/ext_b3pc/vdb.xml] [--out build/reports/vdbnames.tsv]
  (re-extract the file first: MSYS_NO_PATHCONV=1 python tools/xdvdfs.py extract /Data/vdb.xml build/ext_b3pc/vdb.xml)

The TSV (build/reports/, untracked: it holds game data) has: key, value, cfg, group, name, record (the 16-byte
record index for vector values, which store a byte offset into the image).
"""
import argparse
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
M32 = 0xFFFFFFFF

TABLE = []
for _n in range(256):
    _c = _n
    for _ in range(8):
        _c = (_c >> 1) ^ 0xEDB88320 if _c & 1 else _c >> 1
    TABLE.append(_c)
TOPINV = {t >> 24: i for i, t in enumerate(TABLE)}   # top byte of TABLE[i] -> i (a permutation)


def sar8(c):           # the game's accumulator is signed: 0x1AF274 is `sar eax, 8`, not `shr`
    return (c >> 8) | (0xFF000000 if c & 0x80000000 else 0)


def crc_from(state, data):
    for b in data:
        state = sar8(state) ^ TABLE[(state ^ b) & 0xFF]
    return state


def step0(c):          # one zero byte
    return sar8(c) ^ TABLE[c & 0xFF]


def unstep0(c):
    """The state before step0. The sign fills the top byte with 0x00 or 0xFF, so there are two low bytes to try."""
    for sign in (0, 0xFF):
        lo = TOPINV[(c >> 24) ^ sign]
        before = (((c ^ TABLE[lo]) << 8) | lo) & M32
        if step0(before) == c:
            return before
    raise ValueError("no state leads to 0x%08X" % c)


def byte_tables(f, n):
    """4 byte-split tables of the linear map f^n."""
    out = []
    for j in range(4):
        tab = []
        for b in range(256):
            v = b << (8 * j)
            for _ in range(n):
                v = f(v)
            tab.append(v)
        out.append(tab)
    return out


def apply4(t, v):
    return t[0][v & 0xFF] ^ t[1][(v >> 8) & 0xFF] ^ t[2][(v >> 16) & 0xFF] ^ t[3][v >> 24]


def strings(x, minlen=2, maxlen=80):
    out = set()
    for s in x.sections:
        if s["name"] in (".text",) or s["name"].startswith(("D3D", "DSOUND", "XNET", "XONLINE", "WMADEC",
                                                           "XMV", "XGRPH", "XPP", "DOLBY")):
            continue
        raw = x.d[s["raw"]:s["raw"] + s["rsize"]]
        for m in re.finditer(rb"[\x20-\x7e]{%d,%d}(?=\x00)" % (minlen, maxlen), raw):
            out.add(m.group().decode("ascii"))
    return out


def call_site_triples():
    """(name, groupvar-or-literal, cfgvar-or-literal) from src/ Register* calls: shows which group/cfg
    symbols are used; literal strings are added to the candidate sets."""
    lits = set()
    rx = re.compile(r'Register\w*\(\s*"((?:[^"\\]|\\.)*)"')
    lit = re.compile(r'"((?:[^"\\]|\\.)*)"')
    for dp, _, fs in os.walk(os.path.join(ROOT, "src")):
        for f in fs:
            if f.endswith(".cpp"):
                try:
                    t = open(os.path.join(dp, f), encoding="utf-8", errors="replace").read()
                except OSError:
                    continue
                for m in rx.finditer(t):
                    line = t[m.start():t.find(";", m.start())]
                    lits.update(lit.findall(line))
    return lits


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--vdb", default=os.path.join(ROOT, "build", "ext_b3pc", "vdb.xml"))
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "vdbnames.tsv"))
    a = ap.parse_args()

    d = open(a.vdb, "rb").read()
    nmain, _nrec, ntag = struct.unpack_from("<3I", d, 0x0C)[0:3] if False else (7525, 452, 348)
    main_keys = {}
    for i in range(nmain):
        v, k = struct.unpack_from("<Ii", d, 20 + 8 * i)     # FindValue 0x1AEFE0: the key is the second word (+4)
        main_keys[k & M32] = v
    tag_keys = {struct.unpack_from("<I", d, 0x1091C + 8 * i)[0] for i in range(ntag)}
    rec_base = 20 + 8 * nmain
    targets = set(main_keys) | tag_keys

    x = Xbe(repo_paths.orig("default.xbe"))
    strs = strings(x)
    strs |= {s for s in call_site_triples() if 1 <= len(s) <= 80}
    # the game hashes the cfg literal as written ("%s" templates are hashed unexpanded), so tag keys
    # (ValueDBCrc(cfg), CValueRegistry::IsFileEnabled 0x1AF180) are matched against the literals directly
    cfgs = sorted(s for s in strs if s.endswith(".cfg") or s == "cfg")
    tag_cfgs = {}
    for c in cfgs:
        k = crc_from(M32, c.encode("ascii"))
        if k in tag_keys:
            tag_cfgs[k] = c
    # directory prefixes ("../export/ValueDB/TrackBloom/") are completed at run time as prefix + file + ".cfg"
    prefixes = {s[s.index(".."):] for s in strs if s.endswith("/") and "ValueDB" in s and ".." in s}
    subs = {t for s in strs if re.fullmatch(r"[A-Za-z0-9_ ]{1,40}", s)
            for t in (s, s.lower(), s.upper(), s.capitalize(), s.replace(" ", ""), s.replace(" ", "_"))}
    for p in prefixes:
        for s in subs:
            c = p + s + ".cfg"
            k = crc_from(M32, c.encode("ascii"))
            if k in tag_keys:
                tag_cfgs[k] = c
    cfgs = sorted(set(cfgs) | set(tag_cfgs.values()))
    print(f"{len(tag_cfgs)} tag keys are cfg paths", flush=True)
    groups = sorted(s for s in strs if (("/" in s and re.match(r"^[A-Za-z]", s)) or re.fullmatch(r"[A-Z][A-Za-z ]{1,30}", s))
                    and not s.endswith(".cfg"))
    names = sorted(strs)
    print(f"{len(names)} names, {len(groups)} groups, {len(cfgs)} cfgs; {len(targets)} target keys", flush=True)

    nstate = {}
    for n in names:
        nstate.setdefault(crc_from(M32, n.encode("ascii")), []).append(n)

    # suffix = group + ("/" unless group ends with "/") + cfg, grouped by length
    bylen = {}
    for g in groups:
        gs = g if g.endswith("/") else g + "/"
        for c in cfgs:
            suf = (gs + c).encode("ascii")
            bylen.setdefault(len(suf), []).append((g, c, crc_from(0, suf)))
    found = {}      # key -> (cfg, group, name)
    tl = list(targets)
    for L, sufs in sorted(bylen.items()):
        inv = byte_tables(unstep0, L)
        for g, c, K in sufs:
            for k in tl:
                s = apply4(inv, k ^ K)
                hit = nstate.get(s)
                if hit:
                    for n in hit:
                        found.setdefault(k, (c, g, n))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("key\tvalue\tcfg\tgroup\tname\trecord\n")
        for k in sorted(found, key=lambda k: (k ^ 0x80000000)):
            c, g, n = found[k]
            kind = "tag" if k in tag_keys and k not in main_keys else ""
            v = main_keys.get(k)
            rec = ""
            if v is not None:
                if rec_base <= v < rec_base + 452 * 16 and (v - rec_base) % 16 == 0:
                    rec = str((v - rec_base) // 16)
                vs = f"{struct.unpack('<f', struct.pack('<I', v))[0]:.9g}" if not rec else f"rec"
            else:
                vs = "tag"
            f.write(f"{k - (1 << 32) if k >> 31 else k}\t{vs}\t{c}\t{g}\t{n}\t{rec}\n")
    with open(a.out, "a", encoding="utf-8") as f:
        for k, p in sorted(tag_cfgs.items()):
            f.write(f"{k - (1 << 32) if k >> 31 else k}\ttag\t{p}\t\t\t\n")
    nm = sum(1 for k in found if k in main_keys)
    nt = len(tag_cfgs)
    print(f"named {nm}/{nmain} main keys, {nt}/{ntag} tag keys -> {a.out}")


if __name__ == "__main__":
    main()
