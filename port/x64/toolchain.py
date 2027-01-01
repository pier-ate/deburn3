"""The compiler of the 64-bit build: clang 24 as the emsdk of Emscripten ships it, and libclang's Python side. Fixed versions, checked by SHA-256.

usage: python port/x64/toolchain.py        -> build/port64/toolchain/, build/port64/py/     (convert.py calls ensure() by itself)

Visual Studio's clang 19 lacks an option the game's code needs (-fno-strict-bool). The emsdk's archive has 700 MB; only the members named
below are read from it, by HTTP ranges. Plain downloads: nothing about the user or the project is sent.
"""
import hashlib
import io
import os
import re
import shutil
import sys
import urllib.request
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "build", "port64")
DIR, PY = os.path.join(OUT, "toolchain"), os.path.join(OUT, "py")
BIN = os.path.join(DIR, "bin")
CLANG_URL = ("https://storage.googleapis.com/webassembly/emscripten-releases-builds/win/9146b21a8350e85c9934cf570f7a6ceb7470623b/"
             "wasm-binaries.zip")
WANTED = re.compile(r"(?:[^/]+/)?(bin/(?:clang|llvm-nm|llvm-objdump)\.exe|lib/clang/24/include/.+[^/])$")
CLANG_SHA256 = "5fad8ff14c2b6136a6612c28c439e78fdae752c9a8e95820c610ee7bfe75ce7f"          # digest() of the files
PY_URL = ("https://files.pythonhosted.org/packages/d9/5e/f11955a953db4476fa98ca3e28ac9fdef063a44d1cf749b6f8766bb2398c/"
          "clang-19.1.7-py3-none-any.whl")
PY_SHA256 = "a5d0931222e0c96a9933d942065d970859820482ee16854b7dfa1e7e2033fab3"
STAMP = os.path.join(DIR, "ready.txt")
CHUNK = 8 << 20


def get(url, first=None, last=None):
    head = {"User-Agent": "Mozilla/5.0"}
    if first is not None:
        head["Range"] = f"bytes={first}-{last}"
    for attempt in range(3):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=head), timeout=120) as r:
                if first is not None and r.status != 206:
                    raise SystemExit(f"{url}: the server sends no parts of the file")
                return r.read()
        except OSError:
            if attempt == 2:
                raise


class Remote(io.RawIOBase):
    """a file on a web server, read in parts"""
    def __init__(self, url):
        self.url, self.at, self.parts = url, 0, {}
        with urllib.request.urlopen(urllib.request.Request(url, method="HEAD", headers={"User-Agent": "Mozilla/5.0"}), timeout=60) as r:
            self.size = int(r.headers["Content-Length"])

    def seekable(self):
        return True

    def readable(self):
        return True

    def tell(self):
        return self.at

    def seek(self, n, whence=0):
        self.at = n + (0, self.at, self.size)[whence]
        return self.at

    def read(self, n=-1):
        end = self.size if n < 0 else min(self.size, self.at + n)
        out = []
        while self.at < end:
            i = self.at // CHUNK
            if i not in self.parts:
                if len(self.parts) > 3:
                    self.parts.pop(next(iter(self.parts)))
                self.parts[i] = get(self.url, i * CHUNK, min(self.size, (i + 1) * CHUNK) - 1)
            piece = self.parts[i][self.at - i * CHUNK:end - i * CHUNK]
            if not piece:
                raise OSError("the download ended early")
            out.append(piece)
            self.at += len(piece)
        return b"".join(out)


def digest(folder):
    """one SHA-256 over the names and contents of the files that WANTED names"""
    names = []
    for d, _, files in os.walk(folder):
        names += [os.path.relpath(os.path.join(d, f), folder).replace("\\", "/") for f in files]
    h = hashlib.sha256()
    for n in sorted(n for n in names if WANTED.fullmatch(n)):
        with open(os.path.join(folder, n), "rb") as f:
            h.update(f"{n} {hashlib.sha256(f.read()).hexdigest()}\n".encode())
    return h.hexdigest()


def ensure():
    want = CLANG_SHA256 + " " + PY_SHA256
    if os.path.exists(STAMP):
        with open(STAMP) as f:
            if f.read() == want:
                return
    print("downloading the compiler of the 64-bit build ...", flush=True)
    for d in (DIR, PY):
        shutil.rmtree(d, ignore_errors=True)
    with zipfile.ZipFile(Remote(CLANG_URL)) as z:
        for m in sorted(z.infolist(), key=lambda m: m.header_offset):
            name = WANTED.fullmatch(m.filename)
            if name:
                to = os.path.join(DIR, name.group(1))
                os.makedirs(os.path.dirname(to), exist_ok=True)
                with z.open(m) as a, open(to, "wb") as b:
                    shutil.copyfileobj(a, b, 1 << 20)
    got = digest(DIR)
    if got != CLANG_SHA256:
        raise SystemExit(f"clang: wrong SHA-256 {got}")
    wheel = get(PY_URL)
    if hashlib.sha256(wheel).hexdigest() != PY_SHA256:
        raise SystemExit("clang's Python side: wrong SHA-256")
    with zipfile.ZipFile(io.BytesIO(wheel)) as z:
        z.extractall(PY)
    with open(STAMP, "w") as f:
        f.write(want)


if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--digest":     # of an unpacked emsdk (its folder upstream/)
        print(digest(sys.argv[2]))
    else:
        ensure()
        print(BIN)
