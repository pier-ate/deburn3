"""The Windows SDK that the PC port's tools build with: the newest complete one.

usage: python tools/winsdk.py     # prints its folder and version, and what else is there

The SDK's folders also hold entries that are no usable version: `wdf`, or a version of which only a part is installed. (GitHub's
build machines have such entries.)
"""
import os
import re

KITS = r"C:\Program Files (x86)\Windows Kits\10"
NEEDED = [r"Include\{v}\ucrt\stddef.h", r"Include\{v}\um\windows.h", r"Include\{v}\shared\winerror.h",
          r"Lib\{v}\ucrt\x86\libucrt.lib", r"Lib\{v}\um\x86\kernel32.lib", r"bin\{v}\x64\mt.exe"]


def missing(version, kits=KITS):
    return [n for n in (p.format(v=version) for p in NEEDED) if not os.path.exists(os.path.join(kits, n))]


def sdk_version(kits=KITS):
    inc = os.path.join(kits, "Include")
    names = [n for n in (os.listdir(inc) if os.path.isdir(inc) else []) if re.fullmatch(r"\d+(\.\d+){3}", n)]
    names.sort(key=lambda n: [int(x) for x in n.split(".")], reverse=True)
    for n in names:
        if not missing(n, kits):
            return n
    raise SystemExit(f"no complete Windows SDK in {kits} (install one with Visual Studio's \"Desktop development with C++\"):\n" +
                     "\n".join(f"  {n}: no {', '.join(missing(n, kits))}" for n in names))


if __name__ == "__main__":
    print(KITS, sdk_version(), "of", sorted(os.listdir(os.path.join(KITS, "Include"))))
