"""PC port: the packages for players, from a finished 64-bit build (tools/portbuild.py --link --data, then port/x64/build.py).

usage: python tools/portpackage.py [--version 1.2.3] [--iscc PATH] [--no-installer]

Writes to build/port_dist/:
  deburn3-<version>/             the files as they are installed
  deburn3-<version>-win.zip      the same and portable.txt, to unpack anywhere: saves and settings then stay in that folder
  deburn3-<version>-setup.exe    the installer (port/installer/deburn3.iss; needs Inno Setup 7: --iscc, $ISCC or ISCC on PATH)
  deburn3-<version>-map.zip      not for players: names for the addresses in this version's crash reports (port/x64/where.py --map)

Only the files named below go in, so nothing else that lies in build/port64/ (a disc image, saves, settings) can. A missing file
stops it. The .github/workflows/windows.yml build runs this too.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import zipfile

import portdeps

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT = os.path.join(ROOT, "build", "port64")
DIST = os.path.join(ROOT, "build", "port_dist")
DEPS = portdeps.DEPS

# name in the package -> in build/port64/. (dxc32/: where port/gfx/shadercache.cpp looks for the shader compiler; here it is the 64-bit one)
FILES = {"deburn3.exe": "deburn3_x64.exe", **{n: n for n in ("SDL3.dll", "b3wma.dll", "b3xmv.dll", "juice.dll", "dxc32/dxcompiler.dll")}}
# name in licenses/ -> the library's own text
LICENSES = {
    "SDL.txt": "sdl3/LICENSE.txt",
    "FFmpeg-LGPL-2.1.txt": "ffmpeg/COPYING.LGPLv2.1",
    "FFmpeg.txt": "ffmpeg/LICENSE.md",
    "libjuice-MPL-2.0.txt": "libjuice/LICENSE",
    "DirectXShaderCompiler-LLVM.txt": "dxc/LICENSE-LLVM.txt",
    "DirectXShaderCompiler-MIT.txt": "dxc/LICENCE-MIT.txt",
    "DirectXShaderCompiler-Microsoft.txt": "dxc/LICENSE-MS.txt",
    "volk.txt": "volk/LICENSE.md",
    "Vulkan-Headers.txt": "vulkan-headers/LICENSE.md",
}

PORTABLE = ("While this file is here, deburn3 keeps saves, settings, its log and its cache in this folder.\r\n"
            "Without it, a new copy keeps them in your user folder (Saved Games\\deburn3).\r\n")


def sources_text():
    out = ["The libraries in deburn3, their versions and where their source code is:", ""]
    with open(os.path.join(ROOT, "tools", "portdeps.lock"), encoding="utf-8") as fh:
        for line in fh:
            if line.strip() and not line.startswith("#"):
                name, version, url, _sha = line.rstrip("\n").split("\t")
                out += [f"{name} {version}", f"  {url}"]
    out += ["", "b3wma.dll and b3xmv.dll are FFmpeg's WMA v2 and WMV2 decoders, unchanged, with a small interface around them: the folder",
            "port/audio/ffmpeg and the build steps in tools/portdeps.py of deburn3's source code. juice.dll is libjuice, unchanged.", ""]
    return "\n".join(out)


def stage(version):
    folder = os.path.join(DIST, f"deburn3-{version}")
    if os.path.exists(folder):
        shutil.rmtree(folder)               # made by an earlier run of this tool
    jobs = [(os.path.join(PORT, src), f) for f, src in FILES.items()]
    jobs += [(os.path.join(DEPS, src), "licenses/" + name) for name, src in LICENSES.items()]
    jobs.append((os.path.join(ROOT, "port", "installer", "README.txt"), "README.txt"))
    missing = [s for s, _ in jobs if not os.path.exists(s)]
    if missing:
        sys.exit("missing, build first (python tools/portbuild.py --link --data, then python port/x64/build.py):\n  " + "\n  ".join(missing))
    for src, dst in jobs:
        target = os.path.join(folder, dst)
        os.makedirs(os.path.dirname(target), exist_ok=True)
        shutil.copy2(src, target)
    with open(os.path.join(folder, "licenses", "SOURCES.txt"), "w", encoding="utf-8") as fh:
        fh.write(sources_text())
    with open(os.path.join(folder, "version.txt"), "w", encoding="utf-8") as fh:       # for the log and crash reports (port/platform/crash.cpp)
        fh.write(version + "\n")
    return folder


def make_map_zip(folder):
    path = folder + "-map.zip"
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        z.write(os.path.join(PORT, "deburn3_x64.map"), os.path.basename(folder) + ".map")
    return path


def make_zip(folder):
    path = folder + "-win.zip"
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for d, _dirs, names in os.walk(folder):
            for n in sorted(names):
                p = os.path.join(d, n)
                z.write(p, os.path.relpath(p, DIST))
        z.writestr(os.path.basename(folder) + "/portable.txt", PORTABLE)
    return path


def make_installer(iscc, folder, version):
    r = subprocess.run([iscc, "/Qp", f"/DAppVersion={version}", f"/DStage={folder}", f"/O{DIST}",
                        os.path.join(ROOT, "port", "installer", "deburn3.iss")], capture_output=True, text=True, timeout=900)
    if r.returncode:
        sys.exit("the installer was not built:\n" + (r.stdout + r.stderr).strip()[-3000:])
    return os.path.join(DIST, f"deburn3-{version}-setup.exe")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="0.0.0-dev")
    ap.add_argument("--iscc", default=os.environ.get("ISCC") or shutil.which("ISCC"))
    ap.add_argument("--no-installer", action="store_true")
    a = ap.parse_args()
    if not re.fullmatch(r"\d+\.\d+\.\d+(-[0-9A-Za-z.]+)?", a.version):
        sys.exit(f"not a version: {a.version} (like 1.2.3 or 1.2.3-beta1)")
    if not a.no_installer and not a.iscc:
        sys.exit("Inno Setup's ISCC.exe was not found: give --iscc PATH, or --no-installer")
    folder = stage(a.version)
    made = [make_zip(folder), make_map_zip(folder)]
    if not a.no_installer:
        made.append(make_installer(a.iscc, folder, a.version))
    for p in made:
        print(f"{os.path.relpath(p, ROOT)}  {os.path.getsize(p) / 1e6:.1f} MB")
    return 0


if __name__ == "__main__":
    sys.exit(main())
