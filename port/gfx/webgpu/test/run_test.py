"""Builds and runs the standalone WebGPU backend test (port/gfx/webgpu/test/wgpu_test.cpp) in a headless Chromium.

usage: python port/gfx/webgpu/test/run_test.py [--build-only] [--nobc] [--browser PATH] [--port N] [--timeout S] [--swiftshader]

Build: emcc (the Emscripten SDK of tools/webbuild.py, $B3_EMSDK / D:/Tools/emsdk) with --use-port=emdawnwebgpu (emcc
downloads the port once into its cache), -pthread -sPROXY_TO_PTHREAD, the canvas transferred to the render thread
(-sOFFSCREENCANVAS_SUPPORT), output build/wb3/web/. Run: a 127.0.0.1 server with the COOP / COEP headers SharedArrayBuffer
needs, the browser pointed at the page; the page POSTs its console to /log; the run ends at "ALL PASS" / "FAILED" or after
--timeout seconds. The browser process it starts is the only one it kills.
"""
import argparse
import http.server
import os
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
OUT = os.path.join(ROOT, "build", "wb3", "web")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import webbuild  # noqa: E402  (read-only use: emcc command and environment)

SOURCES = [
    os.path.join(HERE, "wgpu_test.cpp"),
    os.path.join(ROOT, "port", "gfx", "gfx.cpp"),
    os.path.join(ROOT, "port", "gfx", "headless", "headless.cpp"),
    os.path.join(ROOT, "port", "gfx", "webgpu", "wgpu_backend.cpp"),
    os.path.join(ROOT, "port", "gfx", "webgpu", "wgpu_exec.cpp"),
]


def build():
    os.makedirs(OUT, exist_ok=True)
    cmd = webbuild.emcc_cmd() + ["-O1", "-g1", "-pthread", "-std=c++17", "-DB3_WEBGPU", "--use-port=emdawnwebgpu", "-sDEFAULT_TO_CXX",
                                 "-I", os.path.join(ROOT, "port", "include"),
                                 "-sPROXY_TO_PTHREAD", "-sOFFSCREENCANVAS_SUPPORT", "-sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE=$GL",
                                 "-sPTHREAD_POOL_SIZE=3", "-sINITIAL_MEMORY=268435456", "-sSTACK_SIZE=1048576",
                                 "-sEXPORTED_FUNCTIONS=_main,_b3_wgpu_set_output_size", "-sENVIRONMENT=web,worker",
                                 "-o", os.path.join(OUT, "wgpu_test.js")] + SOURCES
    corpus = os.path.join(ROOT, "build", "wgsl_corpus")   # tools/porttest.py with B3_WGSL_DUMP (pc-port-web.md "Validation")
    if os.path.isdir(corpus):
        cmd += ["--preload-file", corpus + "@/corpus"]
    print("building:", " ".join(os.path.basename(c) for c in SOURCES))
    r = subprocess.run(cmd, env=webbuild.emenv(), cwd=ROOT)
    if r.returncode:
        sys.exit(r.returncode)
    import shutil
    shutil.copy(os.path.join(HERE, "wgpu_test.html"), os.path.join(OUT, "wgpu_test.html"))


LOG = []


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a, **k):
        super().__init__(*a, directory=OUT, **k)

    def end_headers(self):
        self.send_header("Cross-Origin-Opener-Policy", "same-origin")
        self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def do_POST(self):
        n = int(self.headers.get("Content-Length", 0))
        text = self.rfile.read(n).decode("utf-8", "replace")
        LOG.append(text)
        sys.stdout.write("  | " + text)
        sys.stdout.flush()
        self.send_response(204)
        self.end_headers()

    def log_message(self, *a):
        pass


def find_browser():
    for p in [r"C:\Program Files\Google\Chrome\Application\chrome.exe",
              r"C:\Program Files (x86)\Google\Chrome\Application\chrome.exe",
              r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
              r"C:\Program Files\Microsoft\Edge\Application\msedge.exe"]:
        if os.path.exists(p):
            return p
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-only", action="store_true")
    ap.add_argument("--no-build", action="store_true")
    ap.add_argument("--nobc", action="store_true")
    ap.add_argument("--browser")
    ap.add_argument("--port", type=int, default=8765)
    ap.add_argument("--timeout", type=int, default=90)
    ap.add_argument("--swiftshader", action="store_true", help="the software WebGPU adapter (no GPU needed)")
    a = ap.parse_args()
    if not a.no_build:
        build()
    if a.build_only:
        return 0
    browser = a.browser or find_browser()
    if not browser:
        print("no Chrome / Edge found: serve", OUT, "on 127.0.0.1 with COOP/COEP and open wgpu_test.html yourself")
        return 2
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", a.port), Handler)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    url = "http://127.0.0.1:%d/wgpu_test.html%s" % (a.port, "?nobc=1" if a.nobc else "")
    profile = os.path.join(ROOT, "build", "wb3", "browser_profile")
    flags = ["--headless=new", "--enable-unsafe-webgpu", "--enable-features=Vulkan,WebGPUDeveloperFeatures",
             "--ignore-gpu-blocklist", "--no-first-run", "--user-data-dir=" + profile, "--window-size=1280,960"]
    if a.swiftshader:
        flags += ["--use-webgpu-adapter=swiftshader", "--use-angle=swiftshader"]
    print("browser:", browser, "\nurl:", url)
    proc = subprocess.Popen([browser] + flags + [url], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    result = None
    t0 = time.time()
    try:
        while time.time() - t0 < a.timeout:
            text = "".join(LOG)
            if "wgpu_test: ALL PASS" in text:
                time.sleep(3)   # late validation errors of the corpus pipelines
                result = 1 if "webgpu: error" in "".join(LOG) else 0
                break
            if "wgpu_test: FAILED" in text or "ABORT" in text:
                result = 1
                break
            if proc.poll() is not None:
                result = 3
                break
            time.sleep(0.5)
    finally:
        proc.terminate()   # the process this script started
        try:
            proc.wait(10)
        except subprocess.TimeoutExpired:
            proc.kill()
        srv.shutdown()
    if result is None:
        print("timed out after %d s" % a.timeout)
        return 4
    print("result:", {0: "PASS", 1: "FAIL", 3: "browser exited"}.get(result))
    return result


if __name__ == "__main__":
    sys.exit(main())
