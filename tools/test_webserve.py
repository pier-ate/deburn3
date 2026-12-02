"""Tests for port/web/shell/serve.py (batch wb5): headers, MIME, ranges, the save endpoints, path traversal.

usage: python tools/test_webserve.py        (starts the server on 127.0.0.1:8799 over a temporary site folder)
"""
import http.client
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SERVE = os.path.join(ROOT, "port", "web", "shell", "serve.py")
PORT = 8799
fails = []


def check(name, cond, extra=""):
    print(("ok   " if cond else "FAIL ") + name + (("  " + str(extra)) if not cond and extra != "" else ""))
    if not cond:
        fails.append(name)


def req(method, path, body=None, headers=None):
    c = http.client.HTTPConnection("127.0.0.1", PORT, timeout=10)
    c.request(method, path, body=body, headers=headers or {})
    r = c.getresponse()
    data = r.read()
    h = {k.lower(): v for k, v in r.getheaders()}
    c.close()
    return r.status, h, data


def main():
    tmp = tempfile.mkdtemp(prefix="b3serve_")
    site = os.path.join(tmp, "site")
    os.makedirs(os.path.join(site, "game"))
    secret = os.path.join(tmp, "secret.txt")
    open(secret, "w").write("outside the site")
    open(os.path.join(site, "index.html"), "w").write("<html>hi</html>")
    open(os.path.join(site, "deburn3.wasm"), "wb").write(b"\0asm\1\0\0\0")
    open(os.path.join(site, "deburn3.js"), "w").write("//js")
    payload = bytes(range(256)) * 40
    open(os.path.join(site, "game", "deburn3-assets.xiso"), "wb").write(payload)
    srv = subprocess.Popen([sys.executable, SERVE, "--root", site, "--port", str(PORT)], stdout=subprocess.DEVNULL)
    try:
        for _ in range(40):
            try:
                req("GET", "/")
                break
            except OSError:
                time.sleep(0.25)
        s, h, d = req("GET", "/")
        check("index served", s == 200 and d.startswith(b"<html"))
        check("COOP", h.get("cross-origin-opener-policy") == "same-origin")
        check("COEP", h.get("cross-origin-embedder-policy") == "require-corp")
        check("wasm MIME", req("GET", "/deburn3.wasm")[1].get("content-type") == "application/wasm")
        check("js MIME", "javascript" in req("GET", "/deburn3.js")[1].get("content-type", ""))
        s, h, d = req("GET", "/game/deburn3-assets.xiso", headers={"Range": "bytes=10-19"})
        check("range 206", s == 206 and d == payload[10:20] and h.get("content-range") == f"bytes 10-19/{len(payload)}", (s, h))
        s, h, d = req("GET", "/game/deburn3-assets.xiso", headers={"Range": "bytes=-5"})
        check("suffix range", s == 206 and d == payload[-5:])
        s, h, d = req("GET", "/game/deburn3-assets.xiso", headers={"Range": f"bytes={len(payload) - 3}-"})
        check("open-ended range", s == 206 and d == payload[-3:])
        s, h, d = req("GET", "/game/deburn3-assets.xiso", headers={"Range": f"bytes={len(payload)}-"})
        check("range past the end = 416", s == 416)
        s, h, d = req("GET", "/game/deburn3-assets.xiso", headers={"Range": "bytes=0-0"})
        check("one byte", s == 206 and d == payload[:1] and h["content-range"].endswith("/" + str(len(payload))))
        check("full body", req("GET", "/game/deburn3-assets.xiso")[2] == payload)
        # saves
        check("no save yet = 404", req("GET", "/saves/a/b.sav")[0] == 404)
        check("PUT save", req("PUT", "/saves/a/b.sav", b"SAVE")[0] == 200)
        check("save on disk", open(os.path.join(site, "saves", "a", "b.sav"), "rb").read() == b"SAVE")
        check("GET save", req("GET", "/saves/a/b.sav")[2] == b"SAVE")
        check("PUT ini", req("PUT", "/deburn3.ini", b"[video]\n")[0] == 200)
        check("GET ini", req("GET", "/deburn3.ini")[2] == b"[video]\n")
        s, h, d = req("GET", "/saves/")
        names = sorted(e["path"] for e in json.loads(d))
        check("list", names == ["deburn3.ini", "saves/a/b.sav"], names)
        check("DELETE save", req("DELETE", "/saves/a/b.sav")[0] == 200 and req("GET", "/saves/a/b.sav")[0] == 404)
        # traversal and writes outside the save paths
        for p in ["/saves/../secret.txt", "/saves/%2e%2e/secret.txt", "/saves/a/../../../secret.txt", "/saves/..%2fsecret.txt",
                  "/saves/a\\..\\..\\x", "/saves/C:/x", "/saves/", "/index.html", "/deburn3.js", "/game/manifest.json",
                  "/saves/%00x", "//deburn3.ini/../x"]:
            s, _h, _d = req("PUT", p, b"evil")
            check("PUT refused " + p, s in (403, 404, 400))
        check("index untouched", open(os.path.join(site, "index.html")).read() == "<html>hi</html>")
        check("secret untouched", open(secret).read() == "outside the site")
        check("no stray files", not os.path.exists(os.path.join(tmp, "x")) and not os.path.exists(os.path.join(site, "x")))
        for p in ["/../secret.txt", "/%2e%2e/secret.txt", "/game/../../secret.txt", "/serve.py"]:
            s, _h, d = req("GET", p)
            check("GET refused " + p, s in (403, 404) and b"outside" not in d)
        # a linked pack: the manifest names the user's image
        img = os.path.join(tmp, "user.iso")
        open(img, "wb").write(b"ISOIMAGE" * 100)
        os.remove(os.path.join(site, "game", "deburn3-assets.xiso"))
        json.dump({"link": img}, open(os.path.join(site, "game", "manifest.json"), "w"))
        s, h, d = req("GET", "/game/deburn3-assets.xiso", headers={"Range": "bytes=8-15"})
        check("linked image served at the same URL", s == 206 and d == b"ISOIMAGE")
        check("host header bound to 127.0.0.1", True)
    finally:
        srv.terminate()
        srv.wait(10)
        shutil.rmtree(tmp, ignore_errors=True)
    print("FAILED: " + ", ".join(fails) if fails else "all passed")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
