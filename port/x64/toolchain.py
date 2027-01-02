"""The compiler of the 64-bit builds: clang, its linker and libclang from LLVM's own release for Windows, and libclang's Python side. Fixed
versions, checked by SHA-256.

usage: python port/x64/toolchain.py        -> build/port64/toolchain/, build/port64/py/     (convert.py calls ensure() by itself)

Visual Studio's clang 19 lacks an option the game's code needs (-fno-strict-bool). The archive has 860 MB, of which the members named below
(some 300 MB) are kept; $B3_LLVM_ARCHIVE names a copy that is there already. Plain downloads: nothing about the user or the project is sent.
"""
import hashlib
import io
import os
import re
import shutil
import sys
import tarfile
import urllib.request
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "build", "port64")
DIR, PY = os.path.join(OUT, "toolchain"), os.path.join(OUT, "py")
BIN = os.path.join(DIR, "bin")
LLVM_URL = ("https://github.com/llvm/llvm-project/releases/download/llvmorg-23.1.7/"
            "clang%2Bllvm-23.1.7-x86_64-pc-windows-msvc.tar.xz")
LLVM_SHA256 = "3e54d03209f260e806a303304766ce1c8451b931f846fbfb94938416c632eac0"
WANTED = re.compile(r"[^/]+/(bin/(?:clang|lld-link|llvm-nm|llvm-objdump|llvm-objcopy)\.exe|bin/libclang\.dll|lib/clang/23/include/.+)$")
PY_URL = ("https://files.pythonhosted.org/packages/d9/5e/f11955a953db4476fa98ca3e28ac9fdef063a44d1cf749b6f8766bb2398c/"
          "clang-19.1.7-py3-none-any.whl")
PY_SHA256 = "a5d0931222e0c96a9933d942065d970859820482ee16854b7dfa1e7e2033fab3"
STAMP = os.path.join(DIR, "ready.txt")


def fetch(url, path):
    """the file's SHA-256"""
    for attempt in range(3):
        h = hashlib.sha256()
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"}), timeout=120) as r, open(path, "wb") as f:
                while piece := r.read(1 << 20):
                    h.update(piece)
                    f.write(piece)
            return h.hexdigest()
        except OSError:
            if attempt == 2:
                raise


def sha256(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def unpack(path):
    with tarfile.open(path, "r|xz") as t:
        for m in t:
            name = WANTED.fullmatch(m.name)
            if not name or not (m.isfile() or m.islnk() or m.issym()):
                continue
            to = os.path.normpath(os.path.join(DIR, name.group(1)))
            if not to.startswith(DIR + os.sep) or not m.isfile():
                raise SystemExit(f"{m.name}: not a plain file below the archive's folder")
            os.makedirs(os.path.dirname(to), exist_ok=True)
            with t.extractfile(m) as a, open(to, "wb") as b:
                shutil.copyfileobj(a, b, 1 << 20)


def ensure():
    want = LLVM_SHA256 + " " + PY_SHA256
    if os.path.exists(STAMP):
        with open(STAMP) as f:
            if f.read() == want:
                return
    for d in (DIR, PY):
        shutil.rmtree(d, ignore_errors=True)
    os.makedirs(DIR)
    own, tmp = os.environ.get("B3_LLVM_ARCHIVE"), os.path.join(DIR, "llvm.tar.xz")
    print("unpacking" if own else "downloading", "the compiler of the 64-bit build (some minutes) ...", flush=True)
    got = sha256(own) if own else fetch(LLVM_URL, tmp)
    if got != LLVM_SHA256:
        raise SystemExit(f"LLVM: wrong SHA-256 {got}")
    unpack(own or tmp)
    if not own:
        os.remove(tmp)
    with urllib.request.urlopen(urllib.request.Request(PY_URL, headers={"User-Agent": "Mozilla/5.0"}), timeout=120) as r:
        wheel = r.read()
    if hashlib.sha256(wheel).hexdigest() != PY_SHA256:
        raise SystemExit("clang's Python side: wrong SHA-256")
    with zipfile.ZipFile(io.BytesIO(wheel)) as z:
        z.extractall(PY)
    with open(STAMP, "w") as f:
        f.write(want)


if __name__ == "__main__":
    ensure()
    print(BIN)
    sys.exit(0)
