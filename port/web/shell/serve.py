"""deburn3 web build: the local server (docs/research/pc-port-web.md "Browser shell", pc-port-web-assets.md).

usage: python serve.py [--root DIR] [--host 127.0.0.1] [--port 8000] [--log FILE]

Python standard library only. Serves the site folder (index.html, deburn3.js / .wasm, game/) with:
  - Cross-Origin-Opener-Policy: same-origin + Cross-Origin-Embedder-Policy: require-corp (SharedArrayBuffer: threads);
  - the right MIME types (.wasm application/wasm, .js / .mjs text/javascript);
  - HTTP range requests (206, suffix ranges, 416), which the game uses to read game/deburn3-assets.xiso;
  - game/manifest.json "link": a packed site made with `webpack_game.py --link` has no copy of the image, the
    manifest names the user's own image file and it is served under the same URL (game/deburn3-assets.xiso);
  - the save endpoints: GET / PUT / DELETE /saves/<path> and /deburn3.ini, stored in <root>/saves/ and
    <root>/deburn3.ini (the native build's layout, so saves can be copied between the two); GET /saves/ lists every
    file as JSON [{"path": "..", "size": N}] (the game loads them into its in-memory file system at start-up).
    Paths are normalised and confined to the folder (no .., no absolute paths, no drive letters, no backslashes);
  - POST /log: appends the body to --log (the scripted browser test uses it for the page's console).
Binds to 127.0.0.1 only unless --host says otherwise. Nothing leaves the machine.
"""
import argparse
import http.server
import json
import mimetypes
import os
import re
import shutil
import sys
import threading
import time

START = time.time()
MAX_PUT = 256 * 1024 * 1024
CHUNK = 1 << 20
MIME = {".wasm": "application/wasm", ".js": "text/javascript", ".mjs": "text/javascript", ".html": "text/html",
        ".json": "application/json", ".css": "text/css", ".png": "image/png", ".xiso": "application/octet-stream",
        ".ini": "text/plain", ".map": "application/json"}
RANGE_RE = re.compile(r"^bytes=(\d*)-(\d*)$")


class Site:
    def __init__(self, root, log):
        self.root = os.path.realpath(root)
        self.saves = os.path.join(self.root, "saves")
        self.ini = os.path.join(self.root, "deburn3.ini")
        self.log = log
        self.lock = threading.Lock()
        self._link = None
        self._link_mtime = None

    def linked_image(self):
        """The image file game/deburn3-assets.xiso stands for when the pack was made with --link."""
        m = os.path.join(self.root, "game", "manifest.json")
        try:
            t = os.path.getmtime(m)
            if t != self._link_mtime:
                self._link_mtime = t
                self._link = json.load(open(m)).get("link")
        except (OSError, ValueError):
            self._link = None
        return self._link

    def resolve(self, urlpath):
        """URL path -> file path inside the root (None if it would leave it)."""
        p = urlpath.split("?", 1)[0].split("#", 1)[0]
        from urllib.parse import unquote
        p = unquote(p)
        if "\\" in p or "\0" in p or ":" in p:
            return None
        parts = [s for s in p.split("/") if s and s != "."]
        if any(s == ".." for s in parts):
            return None
        full = os.path.realpath(os.path.join(self.root, *parts))
        if full != self.root and not full.startswith(self.root + os.sep):
            return None
        return full

    def save_path(self, urlpath):
        """The file a /saves/... or /deburn3.ini URL names (None: not a save path / unsafe)."""
        p = urlpath.split("?", 1)[0]
        if p == "/deburn3.ini":
            return self.ini
        if not p.startswith("/saves/"):
            return None
        full = self.resolve(p)
        if full is None or not (full + os.sep).startswith(self.saves + os.sep) or full == self.saves:
            return None
        return full


def make_handler(site):
    class Handler(http.server.BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"
        server_version = "deburn3-serve"

        def log_message(self, *a):
            pass

        def _headers(self, code, length, ctype, extra=None):
            self.send_response(code)
            self.send_header("Cross-Origin-Opener-Policy", "same-origin")
            self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
            self.send_header("Cross-Origin-Resource-Policy", "same-origin")
            self.send_header("Accept-Ranges", "bytes")
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(length))
            self.send_header("Cache-Control", "no-store")
            for k, v in (extra or {}).items():
                self.send_header(k, v)
            self.end_headers()

        def _text(self, code, text, ctype="text/plain; charset=utf-8"):
            b = text.encode()
            self._headers(code, len(b), ctype)
            if self.command != "HEAD":
                self.wfile.write(b)

        def _file(self, path):
            try:
                size = os.path.getsize(path)
                f = open(path, "rb")
            except OSError:
                return self._text(404, "not found")
            with f:
                ext = os.path.splitext(path)[1].lower()
                ctype = MIME.get(ext) or mimetypes.guess_type(path)[0] or "application/octet-stream"
                lo, hi, code = 0, size - 1, 200
                extra = {}
                rng = self.headers.get("Range")
                if rng:
                    m = RANGE_RE.match(rng.strip())
                    if not m or (not m.group(1) and not m.group(2)):
                        return self._headers(416, 0, ctype, {"Content-Range": f"bytes */{size}"})
                    if m.group(1):
                        lo = int(m.group(1))
                        hi = int(m.group(2)) if m.group(2) else size - 1
                    else:                                  # suffix: the last N bytes
                        lo = max(0, size - int(m.group(2)))
                    hi = min(hi, size - 1)
                    if lo >= size or lo > hi:
                        return self._headers(416, 0, ctype, {"Content-Range": f"bytes */{size}"})
                    code = 206
                    extra["Content-Range"] = f"bytes {lo}-{hi}/{size}"
                n = hi - lo + 1
                self._headers(code, n, ctype, extra)
                if self.command == "HEAD":
                    return
                f.seek(lo)
                try:
                    while n > 0:
                        b = f.read(min(CHUNK, n))
                        if not b:
                            break
                        self.wfile.write(b)
                        n -= len(b)
                except (ConnectionError, OSError):
                    self.close_connection = True

        def _static(self):
            p = self.path.split("?", 1)[0]
            if p == "/game/deburn3-assets.xiso":
                link = site.linked_image()
                if link:
                    return self._file(link)
            if p.endswith("/"):
                p += "index.html"
            full = site.resolve(p)
            if full is None or not os.path.isfile(full):
                return self._text(404, "not found")
            rel = os.path.relpath(full, site.root).replace("\\", "/")
            if rel == "serve.py":
                return self._text(404, "not found")
            return self._file(full)

        def _list_saves(self):
            out = []
            for dp, _dn, fn in os.walk(site.saves):
                for n in fn:
                    full = os.path.join(dp, n)
                    out.append({"path": os.path.relpath(full, site.root).replace("\\", "/"),
                                "size": os.path.getsize(full)})
            if os.path.isfile(site.ini):
                out.append({"path": "deburn3.ini", "size": os.path.getsize(site.ini)})
            self._text(200, json.dumps(out), "application/json")

        def do_HEAD(self):
            self.do_GET()

        def do_GET(self):
            p = self.path.split("?", 1)[0]
            if getattr(site, "no_saves", False) and (p.startswith("/saves/") or p == "/deburn3.ini"):
                return self._text(404, "no save endpoints (--no-saves: a plain static host)")
            if p == "/saves/":
                return self._list_saves()
            sp = site.save_path(p)
            if sp is not None or p.startswith("/saves/") or p == "/deburn3.ini":
                if sp is None or not os.path.isfile(sp):
                    return self._text(404, "no such save file")
                return self._file(sp)
            self._static()

        def do_PUT(self):
            if getattr(site, "no_saves", False):
                return self._text(405, "no save endpoints (--no-saves)")
            sp = site.save_path(self.path)
            if sp is None:
                return self._text(403, "not a save path")
            n = int(self.headers.get("Content-Length", 0) or 0)
            if n > MAX_PUT:
                return self._text(413, "too large")
            body = self.rfile.read(n)
            with site.lock:
                os.makedirs(os.path.dirname(sp), exist_ok=True)
                tmp = sp + ".part"
                with open(tmp, "wb") as f:
                    f.write(body)
                os.replace(tmp, sp)
            self._text(204 if False else 200, "ok")

        def do_DELETE(self):
            if getattr(site, "no_saves", False):
                return self._text(405, "no save endpoints (--no-saves)")
            sp = site.save_path(self.path)
            if sp is None:
                return self._text(403, "not a save path")
            try:
                os.remove(sp)
            except FileNotFoundError:
                pass
            self._text(200, "ok")

        def do_POST(self):
            n = int(self.headers.get("Content-Length", 0) or 0)
            body = self.rfile.read(min(n, 1 << 20))
            if self.path.split("?", 1)[0] == "/log" and site.log:
                line = b"[%7.2f] " % (time.time() - START) + body.rstrip(b"\n") + b"\n"   # seconds since the server started
                with site.lock, open(site.log, "ab") as f:
                    f.write(line)
                return self._text(200, "ok")
            self._text(404, "not found")

    return Handler


def lan_ips():
    """This machine's IPv4 addresses (for the certificate's subjectAltName and the URLs printed)."""
    import socket
    ips = set()
    try:
        for r in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET):
            ips.add(r[4][0])
    except OSError:
        pass
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("10.255.255.255", 1))      # no packet is sent: only picks the outgoing interface
        ips.add(s.getsockname()[0])
        s.close()
    except OSError:
        pass
    return sorted(i for i in ips if not i.startswith("127."))


def find_openssl():
    import shutil
    for p in (shutil.which("openssl"), "/usr/bin/openssl", r"C:\Program Files\Git\usr\bin\openssl.exe",
              r"C:\Program Files\Git\mingw64\bin\openssl.exe"):
        if p and os.path.exists(p):
            return p
    return None


def make_cert(cert_dir, ips):
    """A self-signed certificate (key + cert in cert_dir, made once; made again when the machine's IPs changed)."""
    import subprocess
    cert, key, stamp = (os.path.join(cert_dir, n) for n in ("cert.pem", "key.pem", "ips.txt"))
    want = ",".join(ips)
    if os.path.exists(cert) and os.path.exists(key) and os.path.exists(stamp) and open(stamp).read() == want:
        return cert, key
    ossl = find_openssl()
    if not ossl:
        raise SystemExit("--https needs openssl (Git for Windows ships one in usr/bin) to make a self-signed certificate")
    os.makedirs(cert_dir, exist_ok=True)
    san = ",".join(["DNS:localhost", "IP:127.0.0.1"] + ["IP:" + i for i in ips])
    r = subprocess.run([ossl, "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-keyout", key, "-out", cert, "-days", "825",
                        "-subj", "/CN=deburn3 local", "-addext", "subjectAltName=" + san],
                       capture_output=True, text=True)
    if r.returncode != 0:
        raise SystemExit("openssl failed:\n" + r.stdout + r.stderr)
    open(stamp, "w").write(want)
    print(f"deburn3: made a self-signed certificate in {cert_dir} ({san})", flush=True)
    return cert, key


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root", default=os.path.dirname(os.path.abspath(__file__)))
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=8000)
    ap.add_argument("--log", help="file the page's POSTs to /log are appended to")
    ap.add_argument("--https", action="store_true",
                    help="TLS with a self-signed certificate (made in <root>/cert/ on first use): a page opened over "
                    "http://<lan-ip> is not a secure context, so there is no SharedArrayBuffer and no WebGPU")
    ap.add_argument("--no-saves", action="store_true",
                    help="no /saves/ and /deburn3.ini endpoints (404 / 405), as a plain static host: the page then keeps "
                    "saves in the browser's OPFS (tests the fallback)")
    a = ap.parse_args()
    site = Site(a.root, a.log)
    site.no_saves = a.no_saves
    srv = http.server.ThreadingHTTPServer((a.host, a.port), make_handler(site))
    srv.daemon_threads = True
    scheme = "http"
    if a.https:
        import ssl
        cert, key = make_cert(os.path.join(site.root, "cert"), lan_ips())
        ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        ctx.load_cert_chain(cert, key)
        srv.socket = ctx.wrap_socket(srv.socket, server_side=True)
        scheme = "https"
    print(f"deburn3: serving {site.root} on {scheme}://{a.host}:{a.port}/ (saves in {site.saves})", flush=True)
    if a.host in ("0.0.0.0", "::"):
        print("deburn3: listening on every interface: the disc image and the saves endpoints are open to the network",
              flush=True)
        for ip in ["127.0.0.1"] + lan_ips():
            print(f"deburn3:   open {scheme}://{ip}:{a.port}/", flush=True)
    if a.https:
        print("deburn3: self-signed certificate: the first visit shows a warning. Chrome / Edge: Advanced > Proceed to "
              "<address> (unsafe). Firefox: Advanced > Accept the Risk and Continue. Once per browser and address.",
              flush=True)
    elif a.host not in ("127.0.0.1", "localhost"):
        print("deburn3: plain http on another address is not a secure context: no SharedArrayBuffer, no WebGPU. "
              "Use --https for other computers.", flush=True)
    if not os.path.isdir(os.path.join(site.root, "game")):
        print("deburn3: no game/ folder yet: run  python tools/webpack_game.py <your Burnout 3 .iso>", flush=True)
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
    return 0


if __name__ == "__main__":
    sys.exit(main())
