"""XBE parser shared by the tools, plus a CLI.

usage:
  python tools/xbe.py dump <xbe>            all header / cert / section / library fields
  python tools/xbe.py diff <a.xbe> <b.xbe>  field-by-field differences
"""
import datetime
import struct
import sys

XOR_ENTRY = {"retail": 0xA8FC57AB, "debug": 0x94859D4B}
XOR_THUNK = {"retail": 0x5B6D40B6, "debug": 0xEFB1F152}

HDR_FIELDS = [  # (offset, name)
    (0x104, "base"), (0x108, "size_headers"), (0x10C, "size_image"), (0x110, "size_image_header"),
    (0x114, "timestamp"), (0x118, "cert_addr"), (0x11C, "num_sections"), (0x120, "section_hdrs_addr"),
    (0x124, "init_flags"), (0x128, "entry_enc"), (0x12C, "tls_addr"), (0x130, "pe_stack_commit"),
    (0x134, "pe_heap_reserve"), (0x138, "pe_heap_commit"), (0x13C, "pe_base"), (0x140, "pe_size_image"),
    (0x144, "pe_checksum"), (0x148, "pe_timestamp"), (0x14C, "debug_path_addr"), (0x150, "debug_file_addr"),
    (0x154, "debug_ufile_addr"), (0x158, "kthunk_enc"), (0x15C, "nonkernel_import_addr"),
    (0x160, "num_libs"), (0x164, "libs_addr"), (0x168, "kernel_lib_addr"), (0x16C, "xapi_lib_addr"),
    (0x170, "logo_addr"), (0x174, "logo_size"), (0x178, "libfeatures_addr"), (0x17C, "num_libfeatures"),
    (0x180, "debug_info_addr"),
]
CERT_FIELDS = [(0x00, "size"), (0x04, "timestamp"), (0x08, "title_id"), (0x9C, "media_types"),
               (0xA0, "region"), (0xA4, "ratings"), (0xA8, "disk_number"), (0xAC, "version")]


class Xbe:
    def __init__(self, path):
        self.path = path
        self.d = open(path, "rb").read()
        if self.d[:4] != b"XBEH":
            raise ValueError(f"{path}: not an XBE")
        self.base = self.u32(0x104)
        self.hdr = {}
        hsz = self.u32(0x110)
        for off, name in HDR_FIELDS:
            if off < hsz:
                self.hdr[name] = self.u32(off)
        self.kind = self._guess_kind()
        self.entry = self.hdr["entry_enc"] ^ XOR_ENTRY[self.kind]
        self.kthunk = self.hdr["kthunk_enc"] ^ XOR_THUNK[self.kind]
        self.sections = []
        for i in range(self.hdr["num_sections"]):
            o = self.hdr["section_hdrs_addr"] - self.base + i * 56
            fl, va, vsz, raw, rsz, name_a, refc, head_a, tail_a = struct.unpack_from("<9I", self.d, o)
            self.sections.append(dict(name=self.cstr(name_a), flags=fl, va=va, vsize=vsz, raw=raw, rsize=rsz,
                                      name_addr=name_a, refcount=refc, head_ref_addr=head_a,
                                      tail_ref_addr=tail_a, digest=self.d[o + 36:o + 56].hex()))
        self.libs = []
        for i in range(self.hdr["num_libs"]):
            o = self.hdr["libs_addr"] - self.base + i * 16
            mj, mn, bd, fl = struct.unpack_from("<4H", self.d, o + 8)
            self.libs.append((self.d[o:o + 8].rstrip(b"\0").decode(), mj, mn, bd, fl))

    def u32(self, off):
        return struct.unpack_from("<I", self.d, off)[0]

    def cstr(self, va):
        o = va - self.base
        return self.d[o:self.d.index(b"\0", o)].decode("latin1")

    def _guess_kind(self):
        # The retail-decoded entry lands inside a section on retail images; same for debug.
        for kind in ("retail", "debug"):
            ep = self.hdr["entry_enc"] ^ XOR_ENTRY[kind]
            if self.base < ep < self.base + self.hdr["size_image"]:
                return kind
        return "unknown"

    def cert(self):
        c = self.hdr["cert_addr"] - self.base
        out = {name: struct.unpack_from("<I", self.d, c + off)[0] for off, name in CERT_FIELDS}
        out["title_name"] = self.d[c + 0x0C:c + 0x5C].decode("utf-16le").rstrip("\0")
        out["alt_title_ids"] = self.d[c + 0x5C:c + 0x9C].hex()
        out["lan_key"] = self.d[c + 0xB0:c + 0xC0].hex()
        out["sign_key"] = self.d[c + 0xC0:c + 0xD0].hex()
        out["raw_tail"] = self.d[c + 0x1D0:c + out["size"]].hex()
        return out

    def tls(self):
        if not self.hdr["tls_addr"]:
            return None
        o = self.hdr["tls_addr"] - self.base
        names = ("raw_start", "raw_end", "index_addr", "callbacks_addr", "zero_fill", "characteristics")
        return dict(zip(names, struct.unpack_from("<6I", self.d, o)))

    def read_va(self, va, n):
        for s in self.sections:
            if s["va"] <= va < s["va"] + s["rsize"]:
                o = s["raw"] + va - s["va"]
                return self.d[o:o + min(n, s["va"] + s["rsize"] - va)]
        raise ValueError(f"va {va:#x} not in any section")

    def section(self, name):
        return next(s for s in self.sections if s["name"] == name)

    def section_bytes(self, name):
        s = self.section(name)
        return self.d[s["raw"]:s["raw"] + s["rsize"]]


def fmt(v):
    return f"{v:#x}" if isinstance(v, int) else str(v)


def dump(x):
    print(f"{x.path}  kind={x.kind}  entry={x.entry:#x}  kthunk={x.kthunk:#x}")
    for k, v in x.hdr.items():
        extra = ""
        if k == "timestamp" or k == "pe_timestamp":
            extra = "  " + str(datetime.datetime.fromtimestamp(v, datetime.timezone.utc))
        print(f"  {k:22} {fmt(v)}{extra}")
    for k in ("debug_path_addr", "debug_file_addr"):
        print(f"  {k[:-5]:22} {x.cstr(x.hdr[k])!r}")
    print("  cert:")
    for k, v in x.cert().items():
        print(f"    {k:20} {fmt(v)}")
    print("  tls:", {k: fmt(v) for k, v in (x.tls() or {}).items()})
    print("  sections:")
    for s in x.sections:
        print(f"    {s['name']:10} va={s['va']:#010x} vsz={s['vsize']:#9x} raw={s['raw']:#9x} rsz={s['rsize']:#9x}"
              f" flags={s['flags']:#x} refc={s['refcount']}")
    print("  libraries:")
    for n, mj, mn, bd, fl in x.libs:
        print(f"    {n:8} {mj}.{mn}.{bd} flags={fl:#x}")


def diff(a, b):
    print(f"kind: {a.kind} vs {b.kind}")
    for k in a.hdr:
        if a.hdr.get(k) != b.hdr.get(k):
            print(f"  hdr.{k:22} {fmt(a.hdr.get(k)):>14}  {fmt(b.hdr.get(k)):>14}")
    ca, cb = a.cert(), b.cert()
    for k in ca:
        if ca[k] != cb.get(k):
            print(f"  cert.{k:21} {fmt(ca[k])}  |  {fmt(cb.get(k))}")
    na = [s["name"] for s in a.sections]
    nb = [s["name"] for s in b.sections]
    if na != nb:
        print("  section order differs:\n    ", na, "\n    ", nb)
    for s in a.sections:
        t = next((t for t in b.sections if t["name"] == s["name"]), None)
        if not t:
            continue
        for k in ("va", "vsize", "raw", "rsize", "flags", "refcount"):
            if s[k] != t[k]:
                print(f"  sec {s['name']:10} {k:8} {fmt(s[k])} vs {fmt(t[k])}")
        if a.section_bytes(s["name"]) != b.section_bytes(s["name"]):
            print(f"  sec {s['name']:10} contents differ")
    if a.libs != b.libs:
        print("  libraries differ:\n    ", a.libs, "\n    ", b.libs)


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    if sys.argv[1] == "dump":
        dump(Xbe(sys.argv[2]))
    elif sys.argv[1] == "diff":
        diff(Xbe(sys.argv[2]), Xbe(sys.argv[3]))
    else:
        sys.exit(__doc__)
