"""Test: the PC version's lobby client keeps to its arrays whatever number of players a server sends (port/src/eaonline/lobbyapi.cpp).

    python tools/test_lobbylimits.py                    # compiles the two files, builds and runs port/lobbyserver/limits_test.cpp
    python tools/test_lobbylimits.py --lobbyapi X.obj   # with another lobbyapi.obj (one without the limit must fail)

It opens no connection. Exit code 0: all cases hold. Also checks that a room's COUNT, which may be over 8, is not limited.
"""
import argparse
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import portbuild  # noqa: E402

OUT = os.path.join(portbuild.ROOT, "build", "port", "tests")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--lobbyapi")
    a = ap.parse_args()
    env, cl, _clang = portbuild.find_vs()
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(portbuild.OBJ, exist_ok=True)
    objs = []
    for rel in ("eaonline/lobbyapi.cpp", "eaonline/tagfield.cpp"):
        if a.lobbyapi and "lobbyapi" in rel:
            objs.append(os.path.abspath(a.lobbyapi))
            continue
        _rel, status, errors = portbuild.compile_one(rel, env, cl)
        if not status.startswith("ok"):
            sys.exit(f"{rel} does not compile: {errors[:3]}")
        objs.append(os.path.join(portbuild.OBJ, rel[:-4].replace("/", "__") + ".obj"))

    # COUNT must be read directly behind SYSFLAGS in a game's record and nowhere else: that is how the limit knows a game's
    with open(os.path.join(portbuild.ROOT, "src", "eaonline", "lobbyapi.cpp"), encoding="utf-8") as f:
        fields = re.findall(r'TagFieldFind\(\w+, "(\w+)"\)', f.read())
    before = [fields[i - 1] for i, name in enumerate(fields) if name == "COUNT"]
    if sorted(before) != ["IDENT", "SYSFLAGS"]:
        sys.exit(f"COUNT is read after {before}: look at PortLobbyNumber")

    vc = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(cl))))
    kits = r"C:\Program Files (x86)\Windows Kits\10\Lib"
    version = portbuild.winsdk.sdk_version()
    env["LIB"] = ";".join([os.path.join(vc, "lib", "x86"), *(os.path.join(kits, version, d, "x86") for d in ("ucrt", "um"))])
    exe = os.path.join(OUT, "limits_test.exe")
    if os.path.exists(exe):
        os.remove(exe)
    # the rest of the library is not linked: nothing that the test calls reaches it
    r = subprocess.run([cl, "/nologo", "/std:c++14", "/EHsc", "/W3", "/D_CRT_SECURE_NO_WARNINGS",
                        os.path.join(portbuild.ROOT, "port", "lobbyserver", "limits_test.cpp"), *objs, f"/Fo{OUT}\\", f"/Fe{exe}",
                        "/link", "/FORCE:UNRESOLVED", "/SAFESEH:NO", "/INCREMENTAL:NO"], env=env, cwd=OUT, capture_output=True, text=True, timeout=120)
    if not os.path.exists(exe):
        sys.exit("the test does not link:\n" + r.stdout[-2000:])
    r = subprocess.run([exe], capture_output=True, text=True, timeout=30)
    print(r.stdout + r.stderr, end="")
    print("test_lobbylimits:", "ok" if r.returncode == 0 else f"FAILED ({r.returncode})")
    return 0 if r.returncode == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
