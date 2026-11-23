"""PC-port third-party dependencies: download pinned releases into build/port/deps/ (never committed).

usage: python tools/portdeps.py [--update] [--check]
       (no flag)  fetch whatever is missing, verify every archive against tools/portdeps.lock
       --update   record the SHA-256 of archives the lock does not pin yet (or whose url changed)
       --check    exit 1 unless every dependency is extracted and matches the lock (no downloads)

Each dependency comes from its project's official GitHub release (or tag archive), is verified against the SHA-256
in tools/portdeps.lock (name, version, url, sha256; tab-separated, committed) and extracted to
build/port/deps/<name>/. Nothing about the user or the project is sent: a plain GET with a generic User-Agent.

- vulkan-headers: KhronosGroup/Vulkan-Headers (include/vulkan, include/vk_video)
- volk: zeux/volk (volk.c / volk.h: loads vulkan-1.dll at run time, so the port needs no import library)
- dxc: microsoft/DirectXShaderCompiler (bin/x64/dxc.exe + dxcompiler.dll + dxil.dll, run out of process)
- sdl3: libsdl-org/SDL 3.x VC devel zip (include/SDL3, lib/x86/SDL3.lib + SDL3.dll)

tools/portbuild.py calls ensure() before compiling port/ and uses paths() for include paths, libraries and the
DLLs it copies next to build/port/b3port.exe.
"""
import hashlib
import os
import shutil
import sys
import urllib.request
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEPS = os.path.join(ROOT, "build", "port", "deps")
LOCK = os.path.join(ROOT, "tools", "portdeps.lock")

# name -> (version, url); the lock pins the sha256 of each url
PINS = {
    "vulkan-headers": ("vulkan-sdk-1.4.363.0",
                       "https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/vulkan-sdk-1.4.363.0.zip"),
    "volk": ("vulkan-sdk-1.4.363.0", "https://github.com/zeux/volk/archive/refs/tags/vulkan-sdk-1.4.363.0.zip"),
    "dxc": ("v1.9.2609",
            "https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.9.2609/dxc_2026_09_29.zip"),
    "sdl3": ("3.4.20",
             "https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-devel-3.4.20-VC.zip"),
}


def read_lock():
    out = {}
    if os.path.exists(LOCK):
        for line in open(LOCK, encoding="utf-8"):
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            name, version, url, sha = line.split("\t")
            out[name] = (version, url, sha)
    return out


def write_lock(lock):
    lines = ["# tools/portdeps.py: pinned PC-port dependencies (name, version, url, sha256 of the archive)"]
    for name in sorted(lock):
        lines.append("\t".join((name,) + tuple(lock[name])))
    with open(LOCK, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def download(url, path):
    req = urllib.request.Request(url, headers={"User-Agent": "portdeps/1.0"})
    tmp = path + ".part"
    with urllib.request.urlopen(req, timeout=120) as r, open(tmp, "wb") as f:
        shutil.copyfileobj(r, f)
    os.replace(tmp, path)


def extract(archive, dest):
    """Extract a zip into dest; a single top-level folder (GitHub tag archives, SDL's devel zip) is stripped."""
    if os.path.isdir(dest):
        shutil.rmtree(dest)
    with zipfile.ZipFile(archive) as z:
        names = [n for n in z.namelist() if n and not n.endswith("/")]
        tops = {n.split("/", 1)[0] for n in z.namelist()}
        strip = len(tops) == 1 and all("/" in n for n in names)
        for info in z.infolist():
            name = info.filename
            if strip:
                name = name.split("/", 1)[1] if "/" in name else ""
            if not name or name.endswith("/"):
                continue
            target = os.path.normpath(os.path.join(dest, name))
            if not target.startswith(os.path.normpath(dest) + os.sep):
                raise RuntimeError(f"{archive}: unsafe path {info.filename}")
            os.makedirs(os.path.dirname(target), exist_ok=True)
            with z.open(info) as src, open(target, "wb") as out:
                shutil.copyfileobj(src, out)


def ensure(update=False, check_only=False, quiet=False):
    """Fetch, verify and extract every pinned dependency. Returns True if all are ready."""
    lock = read_lock()
    os.makedirs(DEPS, exist_ok=True)
    ok = True
    changed = False
    for name, (version, url) in PINS.items():
        archive = os.path.join(DEPS, name + "-" + os.path.basename(url))
        dest = os.path.join(DEPS, name)
        stamp = os.path.join(dest, ".portdeps")
        pinned = lock.get(name)
        if pinned and pinned[1] != url:
            pinned = None                       # the url changed: needs --update
        if check_only:
            good = pinned and os.path.exists(stamp) and open(stamp).read().strip() == pinned[2]
            if not good:
                print(f"portdeps: {name} {version} not ready")
                ok = False
            continue
        if pinned and os.path.exists(stamp) and open(stamp).read().strip() == pinned[2]:
            continue
        if not os.path.exists(archive):
            if not quiet:
                print(f"portdeps: downloading {name} {version}")
            download(url, archive)
        digest = sha256(archive)
        if pinned is None:
            if not update:
                print(f"portdeps: {name}: not in tools/portdeps.lock (run with --update to pin {digest})")
                ok = False
                continue
            lock[name] = (version, url, digest)
            changed = True
        elif pinned[2] != digest:
            print(f"portdeps: {name}: SHA-256 mismatch ({digest}, lock {pinned[2]}); archive left at {archive}")
            ok = False
            continue
        extract(archive, dest)
        with open(stamp, "w") as f:
            f.write(digest + "\n")
        if not quiet:
            print(f"portdeps: {name} {version} ready")
    if changed:
        write_lock(lock)
    return ok


def paths():
    """Include dirs, libraries and run-time files (copied next to the exe) of the dependencies."""
    return {
        "include": [os.path.join(DEPS, "vulkan-headers", "include"), os.path.join(DEPS, "volk"),
                    os.path.join(DEPS, "sdl3", "include")],
        "libs": [os.path.join(DEPS, "sdl3", "lib", "x86", "SDL3.lib")],
        "volk_c": os.path.join(DEPS, "volk", "volk.c"),
        "runtime": [os.path.join(DEPS, "sdl3", "lib", "x86", "SDL3.dll")],
        "dxc": [os.path.join(DEPS, "dxc", "bin", "x64", n) for n in ("dxc.exe", "dxcompiler.dll", "dxil.dll")],
    }


def main():
    update = "--update" in sys.argv
    check = "--check" in sys.argv
    ok = ensure(update=update, check_only=check)
    print("portdeps: all ready" if ok else "portdeps: NOT ready")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
