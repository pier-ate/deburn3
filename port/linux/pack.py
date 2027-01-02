"""The Linux build's Windows half, second step (make.py calls pack()): names and tables as port/x64/link64.py makes them, every symbol in
Linux' spelling (elf.py spelled()), all in one archive.

build/linux64/objects.tar: the objects, link64.s's among them, and undefined.txt: the names that port/linux/ or a library has to provide.
"""
import concurrent.futures
import io
import os
import subprocess
import tarfile

import build
import convert
import elf
import link64

TAR = os.path.join(convert.OUT, "objects.tar")
SPELLED = os.path.join(convert.OUT, "spelled")      # the objects with Linux' names
# what runs before main or is collected by the linker: sections with names that the linker makes __start_ / __stop_ symbols for
SECTIONS = [".init_array=game_ctors"]


def rewrite(obj, names):
    to = os.path.join(SPELLED, os.path.basename(obj))
    cmd = [os.path.join(convert.toolchain.BIN, "llvm-objcopy.exe"), "--redefine-syms=" + names]
    r = subprocess.run(cmd + [x for s in SECTIONS for x in ("--rename-section", s)] + [obj, to], capture_output=True, text=True, timeout=120)
    if r.returncode:
        raise SystemExit(f"{obj}: {r.stderr[:500]}")
    return to


def pack(objs):
    lines, joins, names, lost, thunks = link64.prepare(objs)
    gen = link64.assemble("link64.s", lines)
    have, need = link64.scan([gen])
    have = set(have) | set(names.have)
    need = {joins.get(n, n) for n in names.need | need}
    every = have | need | set(joins)
    table = os.path.join(link64.GEN, "names.txt")
    with open(table, "w", encoding="latin-1", newline="\n") as f:
        f.write("".join(f"{n} {elf.spelled(joins.get(n, n))}\n" for n in sorted(every) if elf.spelled(joins.get(n, n)) != n))
    os.makedirs(SPELLED, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(16) as ex:
        new = list(ex.map(lambda o: rewrite(o, table), objs + [gen]))
    missing = sorted(elf.spelled(n) for n in need - have)
    with tarfile.open(TAR + ".tmp", "w") as t:
        for p in new:
            t.add(p, os.path.basename(p))
        data = ("\n".join(missing) + "\n").encode("latin-1")
        info = tarfile.TarInfo("undefined.txt")
        info.size = len(data)
        t.addfile(info, io.BytesIO(data))
    os.replace(TAR + ".tmp", TAR)
    print(f"pack: {len(new)} objects, {len(joins)} names joined, {len(names.absolute)} by address, {thunks} thunks, {len(lost)} functions of the code "
          f"table missing, {len(missing)} names for the Linux side")
    with open(os.path.join(link64.GEN, "undefined.txt"), "w", encoding="latin-1", newline="\n") as f:
        f.write("\n".join(missing) + "\n")
    return True
