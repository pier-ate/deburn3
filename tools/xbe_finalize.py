"""Turn an imagebld output into the final retail XBE by applying the original header.

usage: python tools/xbe_finalize.py <built.xbe> <out.xbe> [--reference orig/default.xbe]

The XBE header contains things our build cannot regenerate: Microsoft's RSA
signature, the certification timestamp and certificate tail, the retail XOR
keys, Criterion's debug path and link timestamps, and PE header facts about
sections imagebld discarded. Everything else in the header is derived from
the section data, and the header carries a SHA-1 digest of every section.

So: refuse unless every section in the build has the same name, address,
sizes and file offset as the reference AND hashes to the reference header's
digest. Then the reference header bytes are provably the right header for
this body, and are applied. Prints the final SHA-1.
"""
import argparse
import hashlib
import struct
import sys

from xbe import Xbe
import repo_paths

TARGET_SHA1 = "2b25b18c759f72386917b711291cf2fb79da5d5c"


def check(ref, new):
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


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("built")
    ap.add_argument("out")
    ap.add_argument("--reference", default=repo_paths.orig("default.xbe"))
    a = ap.parse_args()
    ref, new = Xbe(a.reference), Xbe(a.built)
    problems = check(ref, new)
    if problems:
        print("NOT finalizing; body differs from reference:")
        for p in problems[:50]:
            print("  ", p)
        sys.exit(1)
    first_raw = min(s["raw"] for s in ref.sections)
    out = ref.d[:first_raw] + new.d[first_raw:]
    open(a.out, "wb").write(out)
    sha = hashlib.sha1(out).hexdigest()
    print(f"{a.out}: sha1 {sha} {'== TARGET (byte-identical)' if sha == TARGET_SHA1 else '!= target'}")
    sys.exit(0 if sha == TARGET_SHA1 else 2)


if __name__ == "__main__":
    main()
