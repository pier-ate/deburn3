"""Turn an imagebld output into the final retail XBE: our own header, but for a short list of fields no build of ours can make.

usage: python tools/xbe_finalize.py <built.xbe> <out.xbe> [--reference orig/default.xbe]        exit code 0: SHA-1 is the original's, 1: refused, 2: another SHA-1

(q32x) Until 2026-12-27 this put the original's whole header on a body whose section digests were right. Now the built header stays, and

  1. the two addresses that imagebld encodes with the development kit's keys get the retail keys (Microsoft's signing tool does that);
  2. the folder of the PE file is written into the debug path; the fields behind it that follow from its length are worked out, not copied;
  3. the fields of COPIED come from the original, each with its reason, and every one is printed;
  4. everything else has to be equal already, header and body, byte for byte: one other byte, and nothing is written.

The list of libraries, the section headers with their digests, the certificate's title data and the import table's address are therefore the build's
own: tools/finallink.py gives them by linking the same libraries and with imagebld's options (tools/blobrelink.py imagebld_args).

If the SHA-1 is the original's, the file still holds bytes taken from the original: these header fields and, when the body comes from
tools/finallink.py, what provenance() counts in the folder of <built.xbe>. The tool prints both in the same place, always."""
import argparse
import csv
import hashlib
import json
import os
import struct
import sys

from xbe import CERT_FIELDS, HDR_FIELDS, XOR_ENTRY, XOR_THUNK, Xbe
import repo_paths

TARGET_SHA1 = "2b25b18c759f72386917b711291cf2fb79da5d5c"
CERT = 0x184                # the certificate's file offset: right behind the image header
ENTRY, THUNK, HEADERS, PATH, FILE, UFILE, LIBS, LOGO = 0x128, 0x158, 0x108, 0x14C, 0x150, 0x154, 0x164, 0x170

# (file offset, bytes, name, reason)
COPIED = [
    (0x004, 256, "signature", "Microsoft's RSA signature of the header: needs their private key"),
    (0x114, 4, "time stamp of the image", "the second imagebld ran at Criterion"),
    (0x13C, 4, "PE base address", "0x11000 less the size of the PE file's headers (the original's 0x4E0): depends on the sections and on the list of compiler "
                                  "versions in a PE file nobody has; RenderWare's objects are among them"),
    (0x140, 4, "PE image size", "counts the parts of that PE file which imagebld throws away (relocations, start-up code, import names)"),
    (0x148, 4, "time stamp of the PE file", "the second the linker ran at Criterion"),
    (CERT + 0x004, 4, "certificate: time stamp", "when Microsoft made the certificate"),
    (CERT + 0x0D0, 256, "certificate: 16 other signature keys", "written when Microsoft signed the title"),
    (CERT + 0x1D8, 4, "certificate: security flags", "written when Microsoft signed the title"),
    (CERT + 0x1DC, 16, "certificate: code encryption key", "written when Microsoft signed the title"),
]


def field(x, off):
    """a name for a header byte"""
    for o, n in HDR_FIELDS:
        if o <= off < o + 4:
            return n
    if CERT <= off < CERT + 0x1EC:
        near = [n for o, n in CERT_FIELDS if CERT + o <= off < CERT + o + 4]
        return "certificate: " + (near[0] if near else f"+{off - CERT:#x}")
    base = x.base
    a = off + base - x.hdr["section_hdrs_addr"]
    if 0 <= a < 56 * len(x.sections):
        names = ("flags", "va", "vsize", "raw", "rsize", "name address", "reference count", "head reference", "tail reference")
        return f"section {x.sections[a // 56]['name']}: " + (names[a % 56 // 4] if a % 56 < 36 else "digest")
    a = off + base - x.hdr["libs_addr"]
    if 0 <= a < 16 * len(x.libs):
        return f"library {x.libs[a // 16][0]}"
    for k in ("debug_ufile_addr", "debug_path_addr", "logo_addr"):
        if x.hdr[k] - base <= off < x.hdr["size_headers"] and all(x.hdr[q] <= x.hdr[k] or x.hdr[q] - base > off for q in ("debug_path_addr", "logo_addr")):
            return k
    return f"header +{off:#x}"


def layout(first, name, path, logo_size):
    """imagebld's addresses behind the library list: the file name in UTF-16, the path, the logo, each at a multiple of 4; -> the header fields"""
    ufile = first
    p = ufile + 2 * len(name) + 2 + 3 & ~3
    logo = p + len(path) + 1 + 3 & ~3
    return {UFILE: ufile, PATH: p, FILE: p + len(path) - len(name), LOGO: logo, HEADERS: logo + logo_size + 3 & ~3}


def set_path(d, x, path):
    """The header d (a bytearray, of the XBE x) with another debug path. The addresses follow from imagebld's rule, which must give the header's own ones
    for its own path. -> None, or why not"""
    base, own = x.base, x.cstr(x.hdr["debug_path_addr"])
    name, first = own.rsplit("\\", 1)[-1], x.hdr["libs_addr"] + 16 * len(x.libs)
    size = x.hdr["logo_size"]
    now = layout(first, name, own, size)
    if any(struct.unpack_from("<I", d, k)[0] - (0 if k == HEADERS else base) != v - base for k, v in now.items()):
        return "the header's names and logo do not stand as imagebld puts them"
    if path.rsplit("\\", 1)[-1] != name:
        name = path.rsplit("\\", 1)[-1]
    logo = bytes(d[now[LOGO] - base:now[LOGO] - base + size])
    new = layout(first, name, path, size)
    end = min(s["raw"] for s in x.sections)
    if new[HEADERS] - base > end:
        return "the debug path does not fit into the header"
    d[first - base:end] = bytes(end - (first - base))
    for at, b in ((new[UFILE], name.encode("utf-16le")), (new[PATH], path.encode("latin-1")), (new[LOGO], logo)):
        d[at - base:at - base + len(b)] = b
    for k, v in new.items():
        struct.pack_into("<I", d, k, v - (base if k == HEADERS else 0))
    return None


def body_problems(ref, new):
    """the sections: names, addresses, sizes, digests; a digest is the original header's own number for the section's bytes"""
    problems = []
    if len(ref.sections) != len(new.sections):
        problems.append(f"section count {len(new.sections)} != {len(ref.sections)}")
    for s, t in zip(ref.sections, new.sections):
        for k in ("name", "va", "vsize", "raw", "rsize"):
            if s[k] != t[k]:
                problems.append(f"{s['name']}: {k} {t[k]} != {s[k]}")
        body = new.d[t["raw"]:t["raw"] + t["rsize"]]
        if hashlib.sha1(struct.pack("<I", len(body)) + body).hexdigest() != s["digest"]:
            problems.append(f"{s['name']}: digest mismatch")
    if len(new.d) != len(ref.d):
        problems.append(f"file size {len(new.d)} != {len(ref.d)}")
    return problems


def finalize(ref, new):
    """-> (the file's bytes or None, [(offset, bytes, name, reason, was equal)] of what was copied, [what else differs])"""
    problems = body_problems(ref, new)
    d, copied = bytearray(new.d), []
    if new.kind == "debug":
        struct.pack_into("<I", d, ENTRY, new.entry ^ XOR_ENTRY["retail"])
        struct.pack_into("<I", d, THUNK, new.kthunk ^ XOR_THUNK["retail"])
    path, own = (x.cstr(x.hdr["debug_path_addr"]) for x in (ref, new))
    why = set_path(d, new, path)
    if why:
        problems.append(why)
    else:
        same_name = path.rsplit("\\", 1)[-1] == own.rsplit("\\", 1)[-1]
        n = len(path.rsplit("\\", 1)[0]) if same_name else len(path)
        copied.append((ref.hdr["debug_path_addr"] - ref.base, n, "debug path: folder" if same_name else "debug path",
                       "where the PE file lay on Criterion's machine" + ("" if same_name else " (its name too: this build's file has another)"), path == own))
    for off, n, name, reason in COPIED:
        copied.append((off, n, name, reason, d[off:off + n] == ref.d[off:off + n]))
        d[off:off + n] = ref.d[off:off + n]
    first = min(s["raw"] for s in ref.sections)
    for i in range(0, min(first, len(d), len(ref.d))):
        if d[i] != ref.d[i]:
            f = f"header: {field(ref, i)}"
            if f not in problems:
                problems.append(f)
    if not problems and d != ref.d:
        at = next(i for i in range(len(d)) if d[i] != ref.d[i])
        problems.append(f"file offset {at:#x}, between the sections")
    return (None if problems else bytes(d)), copied, problems


def provenance(folder):
    """What the body holds that is not made by us, and what tools/placerun.py had to move, from the files tools/finallink.py leaves in the folder"""
    out = []
    p = os.path.join(folder, "data_places.csv")
    if not os.path.exists(p) or not os.path.exists(os.path.join(folder, "summary.json")):
        return ["  the body: no record of its origin beside the file. tools/blobrelink.py and tools/delink.py take ALL of its code and data from the original"]
    if os.path.exists(p):
        n = {}
        with open(p, newline="") as f:
            for r in csv.DictReader(f):
                n[r["state"]] = n.get(r["state"], 0) + int(r["end"], 16) - int(r["first"], 16)
        out.append(f"  copied from the original: {n.get('copied', 0) + n.get('wrong', 0):,} bytes of data (fonts, library data of other versions, data without an object of ours)")
        moved = n.get("tool", 0) + sum(v for k, v in placed_library(folder).items() if k == "library, moved")
        out.append(f"  ours or a library's, but put at its address by tools/placerun.py and not by the linker: about {moved:,} bytes")
    p = os.path.join(folder, "summary.json")
    if os.path.exists(p):
        with open(p) as f:
            s = json.load(f)
        libs = s.get("libs", [])
        own = s.get("own_rw")           # (rwl) finallink.py --own-rw
        if "b3rw.lib" in libs and own:
            out.append(f"  copied from the original: the rest of RenderWare's code ({233120 - own['code']:,} of 233,120 bytes; {len(own['files'])} files, {own['code']:,} bytes "
                       f"of code and {own['data']:,} of data, are compiled from src/renderware)")
        elif "b3rw.lib" in libs:
            out.append("  copied from the original: RenderWare's code (0x1D7040-0x20F9AE and 0x24D594-0x24DAD2, 233,120 bytes; no source and no library of this build)")
        if s.get("qfe_blobs"):
            q = sum(int(b, 16) - int(a, 16) for ps in s["qfe_blobs"].values() for t in ps if not t.startswith(".bss") for a, b in [t.split()[1].split("-")])
            out.append(f"  copied from the original: {len(s['qfe_blobs'])} library files of another version ({q:,} bytes): " + ", ".join(sorted(s["qfe_blobs"])))
        if "b3xhv.lib" in libs:
            out.append("  copied from the original: the XHV voice wrapper's object code (b3xhv.lib)")
    out.append("  copied from the original: the title pictures ($$XTIMAGE, $$XSIMAGE, 14,336 bytes)")
    return out


def placed_library(folder):
    p = os.path.join(folder, "data_places.json")
    if not os.path.exists(p):
        return {}
    with open(p) as f:
        return json.load(f).get("library", {})


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("built")
    ap.add_argument("out")
    ap.add_argument("--reference", default=repo_paths.orig("default.xbe"))
    a = ap.parse_args()
    ref, new = Xbe(a.reference), Xbe(a.built)
    out, copied, problems = finalize(ref, new)
    print("header fields copied from the original:")
    for off, n, name, reason, equal in sorted(copied):
        print(f"  {off:#05x} {n:4} bytes  {name}: {reason}{' [ours was equal]' if equal else ''}")
    if problems:
        print(f"REFUSED, nothing written; {len(problems)} differences that are not in that list:")
        for p in problems[:50]:
            print("  ", p)
        sys.exit(1)
    with open(a.out, "wb") as f:
        f.write(out)
    sha = hashlib.sha1(out).hexdigest()
    print(f"{a.out}: SHA-1 {sha} {'== the original' if sha == TARGET_SHA1 else '!= the original ' + TARGET_SHA1}")
    print("What this SHA-1 does not say: not every byte of the file is built from our sources.")
    print(f"  copied from the original: {sum(c[1] for c in copied):,} bytes of the header, the fields above")
    for line in provenance(os.path.dirname(os.path.abspath(a.built))):
        print(line)
    sys.exit(0 if sha == TARGET_SHA1 else 2)


if __name__ == "__main__":
    main()
