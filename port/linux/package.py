"""The Linux version's package for players, from a finished build (link.py). Runs on Linux, as the archive keeps who may execute what.

usage: python3 port/linux/package.py OUT DEPS [--version 1.2.3] [--cache FOLDER]      (OUT, DEPS, FOLDER: as for link.py)
    -> OUT/deburn3-<version>-linux-x86_64.tar.gz

Only the files named below go in, so nothing else that lies in OUT/deburn3-linux (a disc image, saves) can. A missing file stops it.
"""
import glob
import io
import os
import re
import sys
import tarfile

import link

HERE, ROOT = link.HERE, link.ROOT
PROGRAMS = ("deburn3", "libSDL3.so.0", "libdxcompiler.so", "libb3wma.so", "libb3xmv.so", "libjuice.so")


def sources_text():
    rows = []
    with open(os.path.join(ROOT, "tools", "portdeps.lock"), encoding="utf-8") as f:
        for line in f:
            if line.strip() and not line.startswith("#"):
                name, version, url, _sha = line.rstrip("\n").split("\t")
                if name not in link.PINS:           # the Windows version's SDL and shader compiler
                    rows.append((f"{name} {version}", url))
    rows += [(name, url) for name, (url, _sha) in link.PINS.items()]
    out = ["The libraries in deburn3, their versions and where their source code is:", ""]
    for name, url in rows:
        out += [name, "  " + url]
    return "\n".join(out + ["", "libb3wma.so and libb3xmv.so are FFmpeg's WMA v2 and WMV2 decoders, unchanged, with a small interface around them: the folder",
                            "port/audio/ffmpeg and the build steps in port/linux/link.py of deburn3's source code. libjuice.so and libSDL3.so.0 are",
                            "libjuice and SDL, unchanged. libdxcompiler.so is Microsoft's own build of the DirectX Shader Compiler.", ""])


def main():
    args, version, cache = sys.argv[1:], "0.0.0-dev", os.path.expanduser("~/.cache/deburn3-build")
    if "--version" in args:
        i = args.index("--version")
        version = args[i + 1]
        del args[i:i + 2]
    if "--cache" in args:
        i = args.index("--cache")
        cache = args[i + 1]
        del args[i:i + 2]
    out, deps = args
    if not re.fullmatch(r"\d+\.\d+\.\d+(-[0-9A-Za-z.]+)?", version):
        sys.exit(f"not a version: {version} (like 1.2.3 or 1.2.3-beta1)")
    dxc = link.fetch("dxc", cache)
    sdl = glob.glob(os.path.join(link.fetch("sdl3", cache), "SDL3-*"))[0]
    files = {name: os.path.join(out, "deburn3-linux", name) for name in PROGRAMS}
    files["README.txt"] = os.path.join(HERE, "README.txt")
    files.update({"licenses/" + name: path for name, path in {
        "SDL.txt": os.path.join(sdl, "LICENSE.txt"),
        "FFmpeg-LGPL-2.1.txt": os.path.join(deps, "ffmpeg", "COPYING.LGPLv2.1"),
        "FFmpeg.txt": os.path.join(deps, "ffmpeg", "LICENSE.md"),
        "libjuice-MPL-2.0.txt": os.path.join(deps, "libjuice", "LICENSE"),
        "DirectXShaderCompiler-LLVM.txt": os.path.join(dxc, "LICENSE-LLVM.txt"),
        "DirectXShaderCompiler-Microsoft.txt": os.path.join(dxc, "LICENSE-MS.txt"),
        "volk.txt": os.path.join(deps, "volk", "LICENSE.md"),
        "Vulkan-Headers.txt": os.path.join(deps, "vulkan-headers", "LICENSE.md")}.items()})
    missing = [p for p in files.values() if not os.path.exists(p)]
    if missing:
        sys.exit("missing, build first (python port/linux/make.py):\n  " + "\n  ".join(missing))
    # version.txt: for the log and crash reports (crash.c)
    texts = {"version.txt": version + "\n", "licenses/SOURCES.txt": sources_text()}
    path = os.path.join(out, f"deburn3-{version}-linux-x86_64.tar.gz")
    with tarfile.open(path, "w:gz", compresslevel=9) as t:
        for name in sorted([*files, *texts]):
            info = tarfile.TarInfo(f"deburn3-{version}/{name}")
            info.mode = 0o755 if name == "deburn3" else 0o644
            if name in texts:
                data = texts[name].encode()
            else:
                info.mtime = int(os.path.getmtime(files[name]))
                with open(files[name], "rb") as f:
                    data = f.read()
            info.size = len(data)
            t.addfile(info, io.BytesIO(data))
    print(f"{path}  {os.path.getsize(path) / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
