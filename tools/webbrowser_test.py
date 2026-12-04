"""Scripted run of the browser build in headless Chrome / Edge (batch wb5; docs/research/pc-port-web.md "Browser shell").

usage: python tools/webbrowser_test.py [--site build/web/site] [--browser PATH] [--port 8765] [--wait 90]
                                       [--shots 20,40,60] [--out build/web/shots] [--query "B3_X=1"] [--keep-open]

Starts the site's serve.py on 127.0.0.1 (--log = the page's console), starts the browser headless with WebGPU and a
DevTools port, loads the page, and collects: the console lines, a PNG screenshot at each --shots second (Chrome's
Page.captureScreenshot, over a small stdlib WebSocket client), and the time of the first milestones. Prints a summary.
Only the two processes it starts are stopped. Exit 0 when the game reached a presented frame.
"""
import argparse
import base64
import hashlib
import http.client
import json
import os
import socket
import struct
import subprocess
import sys
import time
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


class WS:
    """A minimal WebSocket client (RFC 6455, text frames, no extensions) for the DevTools protocol."""

    def __init__(self, url):
        assert url.startswith("ws://")
        host, _, path = url[5:].partition("/")
        h, _, p = host.partition(":")
        self.s = socket.create_connection((h, int(p)), timeout=30)
        key = base64.b64encode(os.urandom(16)).decode()
        self.s.sendall((f"GET /{path} HTTP/1.1\r\nHost: {host}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                        f"Sec-WebSocket-Key: {key}\r\nSec-WebSocket-Version: 13\r\n\r\n").encode())
        buf = b""
        while b"\r\n\r\n" not in buf:
            buf += self.s.recv(1)
        assert b" 101 " in buf.split(b"\r\n")[0], buf
        self.id = 0
        self.events = []

    def _send(self, data):
        mask = os.urandom(4)
        n = len(data)
        hdr = bytes([0x81])
        if n < 126:
            hdr += bytes([0x80 | n])
        elif n < 65536:
            hdr += bytes([0x80 | 126]) + struct.pack(">H", n)
        else:
            hdr += bytes([0x80 | 127]) + struct.pack(">Q", n)
        self.s.sendall(hdr + mask + bytes(b ^ mask[i % 4] for i, b in enumerate(data)))

    def _recvn(self, n):
        b = b""
        while len(b) < n:
            c = self.s.recv(n - len(b))
            if not c:
                raise ConnectionError("closed")
            b += c
        return b

    def _frame(self):
        msg = b""
        while True:
            b0, b1 = self._recvn(2)
            n = b1 & 0x7F
            if n == 126:
                n = struct.unpack(">H", self._recvn(2))[0]
            elif n == 127:
                n = struct.unpack(">Q", self._recvn(8))[0]
            data = self._recvn(n)
            op = b0 & 0x0F
            if op == 8:
                raise ConnectionError("closed")
            if op in (9, 10):
                continue
            msg += data
            if b0 & 0x80:
                return msg

    def call(self, method, params=None, timeout=60, session=None):
        self.id += 1
        mid = self.id
        msg = {"id": mid, "method": method, "params": params or {}}
        if session:   # (wb8) a flattened child target (a worker): Target.setAutoAttach(flatten=True)
            msg["sessionId"] = session
        self._send(json.dumps(msg).encode())
        self.s.settimeout(timeout)
        while True:
            m = json.loads(self._frame())
            if m.get("id") == mid:
                return m
            self.events.append(m)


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
    ap.add_argument("--site", default=os.path.join(ROOT, "build", "web", "site"))
    ap.add_argument("--browser")
    ap.add_argument("--port", type=int, default=8765)
    ap.add_argument("--debug-port", type=int, default=9333)
    ap.add_argument("--wait", type=int, default=90)
    ap.add_argument("--shots", default="20,40,60")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "web", "shots"))
    ap.add_argument("--query", default="")
    ap.add_argument("--size", default="1280,960")
    ap.add_argument("--swiftshader", action="store_true")
    ap.add_argument("--keep-open", action="store_true")
    ap.add_argument("--host", default="127.0.0.1", help="the address serve.py binds and the page uses (a LAN IP: briefly)")
    ap.add_argument("--https", action="store_true", help="serve.py --https; the browser ignores the certificate error")
    ap.add_argument("--script", help="a porttest-style script (port/platform/testscript.cpp): copied to the site's "
                    "saves/_test/script.txt (the game loads saves/ at start-up) and run with B3_TESTSCRIPT")
    ap.add_argument("--keys", default="", help="DevTools key presses: <second>:<Key>[:<hold seconds>],.. (Enter, ArrowDown, KeyZ ..)")
    ap.add_argument("--audio", action="store_true", help="(wb6) do not mute the script run (no B3_AUDIO=null): the "
                    "AudioWorklet's output is measured through window.b3AudioStats() (printed every 10 s and at the end)")
    ap.add_argument("--gesture", action="store_true", help="(wb6) leave out --autoplay-policy=no-user-gesture-required: "
                    "the AudioContext starts suspended until a --keys press / --click")
    ap.add_argument("--eval", default="", help="(wb6) <second>:<javascript>;... evaluated in the page, result printed")
    ap.add_argument("--no-saves", action="store_true", help="(wb6) serve.py --no-saves: a plain static host, saves go to OPFS")
    ap.add_argument("--profile", default="", help="(wb6) browser profile folder (default build/web/browser_profile_<exe>)")
    ap.add_argument("--cpuprofile", default="", help="(wb8) T0,T1: the DevTools CPU profiler on every worker (the game "
                    "thread, the render thread, the pool) from second T0 to T1 -> <out>/cpu_<n>.cpuprofile "
                    "(summarise with tools/webprof.py --cpuprofile)")
    ap.add_argument("--cpu-interval", type=int, default=250, help="(wb8) the profiler's sampling interval in microseconds")
    ap.add_argument("--visible", action="store_true", help="(wb9) a real browser window instead of headless (frame "
                    "pacing measurements: the display's vsync)")
    a = ap.parse_args()
    browser = a.browser or find_browser()
    if not browser:
        print("no Chrome / Edge found")
        return 2
    os.makedirs(a.out, exist_ok=True)
    logf = os.path.join(a.out, "console.log")
    open(logf, "w").close()
    srv = subprocess.Popen([sys.executable, os.path.join(a.site, "serve.py"), "--root", a.site, "--port", str(a.port),
                            "--host", a.host, "--log", logf] + (["--https"] if a.https else []) +
                           (["--no-saves"] if a.no_saves else []),
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    profile = a.profile or os.path.join(ROOT, "build", "web", "browser_profile_" +
                                        os.path.splitext(os.path.basename(browser))[0])
    w, h = a.size.split(",")
    flags = ([] if a.visible else ["--headless=new"]) + [
             "--enable-unsafe-webgpu", "--enable-features=Vulkan,WebGPUDeveloperFeatures",
             "--ignore-gpu-blocklist", "--no-first-run", "--user-data-dir=" + profile, f"--window-size={w},{h}",
             f"--remote-debugging-port={a.debug_port}", "--remote-allow-origins=*"]
    if a.visible:   # (wb9) a real window: the display's own vsync (headless Chrome's animation frames come from a timer)
        # occlusion detection would stop the page's animation frames when another window covers this one
        flags += ["--no-default-browser-check", "--disable-background-timer-throttling",
                  "--disable-renderer-backgrounding", "--disable-backgrounding-occluded-windows",
                  "--disable-features=CalculateNativeWinOcclusion"]
    if not a.gesture:
        flags.append("--autoplay-policy=no-user-gesture-required")
    if a.swiftshader:
        flags += ["--use-webgpu-adapter=swiftshader", "--use-angle=swiftshader"]
    query = a.query
    scripted = None
    if a.script:
        import shutil
        # (wb6) on a server without the saves endpoints the page fetches the script itself (?scripturl=, index.html)
        scripted = os.path.join(a.site, "_test" if a.no_saves else "saves/_test")
        os.makedirs(scripted, exist_ok=True)
        shutil.copyfile(a.script, os.path.join(scripted, "script.txt"))
        query += ("&" if query else "") + "B3_TESTSCRIPT=saves/_test/script.txt"
        if a.no_saves:
            query += "&scripturl=_test/script.txt"
        if "B3_CLASSIC_MENU" not in query:
            query += "&B3_CLASSIC_MENU=0"
    if not a.audio and "B3_AUDIO" not in query:   # every run muted unless --audio, scripted or not
        query += ("&" if query else "") + "B3_AUDIO=null"
    url = f"{'https' if a.https else 'http'}://{a.host}:{a.port}/?log=1&autostart=1" + ("&" + query if query else "")
    if a.https:
        flags.append("--ignore-certificate-errors")
    time.sleep(1.0)
    br = subprocess.Popen([browser] + flags + [url], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    t0 = time.time()
    shots = sorted(int(x) for x in a.shots.split(",") if x)
    keys = []
    for k in a.keys.split(","):
        if k:
            f = k.split(":")
            keys.append((float(f[0]), f[1], float(f[2]) if len(f) > 2 else 0.15))
    keys.sort()
    evals = sorted((float(e.split(":", 1)[0]), e.split(":", 1)[1]) for e in a.eval.split(";;") if e.strip())
    next_stats = 10
    taken, ws, result = [], None, 1
    marks = {}
    try:
        for _ in range(60):
            try:
                tabs = json.loads(urllib.request.urlopen(f"http://127.0.0.1:{a.debug_port}/json", timeout=3).read())
                page = next(t for t in tabs if t.get("type") == "page")
                ws = WS(page["webSocketDebuggerUrl"])
                break
            except Exception:
                time.sleep(0.5)
        if ws:
            ws.call("Page.enable")
        prof = None
        if a.cpuprofile and ws:
            p0, p1 = (float(x) for x in a.cpuprofile.split(","))
            prof = {"t0": p0, "t1": p1, "state": 0, "sessions": []}
        seen = 0
        while time.time() - t0 < a.wait:
            time.sleep(0.5)
            text = open(logf, errors="replace").read()
            for key, pat in (("page", "status loading"), ("backend", "graphics backend: webgpu"),
                             ("present", "first present"), ("abort", "ABORT"), ("error", "ERROR ")):
                if key not in marks and pat in text:
                    marks[key] = time.time() - t0
            while keys and time.time() - t0 >= keys[0][0] and ws:
                _t, code, hold = keys.pop(0)
                vk = {"Enter": 13, "Escape": 27, "ArrowUp": 38, "ArrowDown": 40, "ArrowLeft": 37, "ArrowRight": 39,
                      "KeyZ": 90, "KeyX": 88}.get(code, 0)
                key = {"Enter": "Enter", "Escape": "Escape", "KeyZ": "z", "KeyX": "x"}.get(code, code)
                p = {"key": key, "code": code, "windowsVirtualKeyCode": vk, "nativeVirtualKeyCode": vk}
                if len(key) == 1:     # a character key: the DevTools protocol needs `text` for a keydown event
                    ws.call("Input.dispatchKeyEvent", dict(p, type="keyDown", text=key))
                else:
                    ws.call("Input.dispatchKeyEvent", dict(p, type="rawKeyDown"))
                time.sleep(hold)
                ws.call("Input.dispatchKeyEvent", dict(p, type="keyUp"))
                print(f"[{time.time() - t0:5.1f}s] key {code}")
            while evals and time.time() - t0 >= evals[0][0] and ws:
                _t, js = evals.pop(0)
                try:
                    r = ws.call("Runtime.evaluate", {"expression": js, "returnByValue": True, "awaitPromise": True})
                    v = r.get("result", {}).get("result", {})
                    print(f"[{time.time() - t0:5.1f}s] eval {js[:60]!r} -> {v.get('value', v)}")
                except Exception as e:
                    print("eval failed:", e)
            if a.audio and time.time() - t0 >= next_stats and ws:
                next_stats += 10
                try:
                    r = ws.call("Runtime.evaluate", {"expression": "JSON.stringify(window.b3AudioStats && b3AudioStats())",
                                                     "returnByValue": True})
                    print(f"[{time.time() - t0:5.1f}s] audio {r.get('result', {}).get('result', {}).get('value')}")
                except Exception as e:
                    print("audio stats failed:", e)
            while shots and time.time() - t0 >= shots[0] and ws:
                s = shots.pop(0)
                try:
                    r = ws.call("Page.captureScreenshot", {"format": "png"}, timeout=30)
                    png = base64.b64decode(r["result"]["data"])
                    p = os.path.join(a.out, f"shot_{s:03d}s.png")
                    open(p, "wb").write(png)
                    taken.append(p)
                    print(f"[{time.time() - t0:5.1f}s] screenshot {p} ({len(png)} bytes)")
                except Exception as e:
                    print("screenshot failed:", e)
            if prof and prof["state"] == 0 and time.time() - t0 >= prof["t0"]:
                # (wb8) attach to every worker (flattened sessions), start the sampling profiler on each
                prof["state"] = 1
                try:
                    ws.call("Target.setAutoAttach", {"autoAttach": True, "waitForDebuggerOnStart": False, "flatten": True})
                    ws.call("Runtime.evaluate", {"expression": "1"})
                    for ev in ws.events:
                        if ev.get("method") == "Target.attachedToTarget":
                            sid = ev["params"]["sessionId"]
                            info = ev["params"]["targetInfo"]
                            if sid not in [s for s, _ in prof["sessions"]]:
                                prof["sessions"].append((sid, info.get("url", "") + " " + info.get("title", "")))
                    for sid, _ in prof["sessions"]:
                        ws.call("Profiler.enable", session=sid)
                        ws.call("Profiler.setSamplingInterval", {"interval": a.cpu_interval}, session=sid)
                        ws.call("Profiler.start", session=sid)
                    print(f"[{time.time() - t0:5.1f}s] cpu profiler started on {len(prof['sessions'])} worker(s)")
                except Exception as e:
                    print("cpu profiler start failed:", e)
            if prof and prof["state"] == 1 and time.time() - t0 >= prof["t1"]:
                prof["state"] = 2
                for i, (sid, what) in enumerate(prof["sessions"]):
                    try:
                        r = ws.call("Profiler.stop", session=sid, timeout=120)
                        p = os.path.join(a.out, f"cpu_{i}.cpuprofile")
                        with open(p, "w") as f:
                            json.dump(r.get("result", {}).get("profile", {}), f)
                        print(f"[{time.time() - t0:5.1f}s] cpu profile {p} ({what.strip()[:60]})")
                    except Exception as e:
                        print("cpu profile stop failed:", e)
            if "abort" in marks or "error" in marks:
                break
            if br.poll() is not None:
                print("browser exited")
                break
            if not shots and not keys and not evals and (not prof or prof["state"] == 2):
                break
        text = open(logf, errors="replace").read()
        print("---- console (last 60 lines) ----")
        print("\n".join(text.splitlines()[-60:]))
        print("---- marks (seconds) ----", {k: round(v, 1) for k, v in marks.items()})
        result = 0 if "backend" in marks and "abort" not in marks else 1
    finally:
        if not a.keep_open:
            br.terminate()
            try:
                br.wait(10)
            except subprocess.TimeoutExpired:
                br.kill()
            srv.terminate()
        if scripted:
            import shutil
            shutil.rmtree(scripted, ignore_errors=True)
    return result


if __name__ == "__main__":
    sys.exit(main())
