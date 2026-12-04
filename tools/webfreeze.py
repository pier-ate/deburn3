"""Firefox presentation-freeze test for the browser build (batch wb7; docs/research/pc-port-web.md "Firefox freeze").

usage: python tools/webfreeze.py [--site build/web_wb7/site] [--runs 10] [--secs 60] [--interval 1.0] [--stale 4]
           [--query "B3_X=1&.."] [--script file] [--fresh] [--keep-going] [--out build/web_wb7/freeze]
           [--firefox D:/Tools/firefox/firefox.exe] [--port 8772] [--bidi-port 9342] [--moz-log "WebGPU:5"]
           [--browser firefox|chrome]

Starts the site's serve.py and one visible Firefox (headless Firefox on Windows has no WebGPU adapter), then runs the
game page --runs times (a navigation per run, like a reload; --fresh starts a new browser per run). Every --interval
seconds it takes a screenshot (WebDriver BiDi browsingContext.captureScreenshot: what the compositor shows) and reads
the render thread's frame counter (Module._b3_wgpu_frames()). A run FROZE when the picture inside the canvas stayed
pixel-identical for --stale seconds while the counter advanced (the game kept presenting); it is OK when that never
happened in --secs. Prints one line per run and the freeze rate; per run the page log, the frozen screenshot and
build/.../result.json. --keep-going samples to the end after a freeze (does it recover?). Only the processes this
script starts are stopped.
"""
import argparse
import base64
import io
import json
import os
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from webbrowser_test import WS  # noqa: E402
from webfirefox_test import USER_JS  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

FRAMES_JS = "(()=>{try{return (window.Module&&Module._b3_wgpu_frames)?Module._b3_wgpu_frames():-1}catch(e){return -2}})()"


def crop_key(png):
    """A small, exact fingerprint of the canvas area of a screenshot (the tool buttons and status line left out)."""
    from PIL import Image
    im = Image.open(io.BytesIO(png)).convert("RGB")
    w, h = im.size
    box = (int(w * 0.10), int(h * 0.12), int(w * 0.90), int(h * 0.85))
    c = im.crop(box)
    return c.tobytes(), c


class Browser:
    def __init__(self, a, out, idx):
        self.a = a
        self.prof = os.path.join(out, f"profile{idx}")
        shutil.rmtree(self.prof, ignore_errors=True)
        os.makedirs(self.prof, exist_ok=True)
        env = dict(os.environ)
        if a.moz_log:
            env["MOZ_LOG"] = a.moz_log
            env["MOZ_LOG_FILE"] = os.path.join(out, f"mozlog{idx}.txt")
        w, h = a.size.split(",")
        if a.browser == "firefox":
            with open(os.path.join(self.prof, "user.js"), "w") as f:
                f.write(USER_JS + "".join(f'user_pref("{k}", {v});\n' for k, v in
                                          (p.split("=", 1) for p in a.extra_pref)))
            self.p = subprocess.Popen([a.firefox, "--no-remote", "--profile", self.prof,
                                       f"--remote-debugging-port={a.bidi_port}", f"--window-size={w},{h}",
                                       "about:blank"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=env)
            self.ws = None
            for _ in range(60):
                try:
                    self.ws = WS(f"ws://127.0.0.1:{a.bidi_port}/session")
                    break
                except Exception:
                    time.sleep(0.5)
            if not self.ws:
                raise RuntimeError("no WebDriver BiDi connection to Firefox")
            self.ws.call("session.new", {"capabilities": {}})
            self.ws.call("session.subscribe", {"events": ["log.entryAdded"]})
            r = self.ws.call("browsingContext.getTree", {})
            self.ctx = r["result"]["contexts"][0]["context"]
        else:   # Chrome / Edge over the DevTools protocol (the same checks on the browsers that work)
            exe = a.chrome
            self.p = subprocess.Popen([exe, f"--user-data-dir={self.prof}", f"--remote-debugging-port={a.bidi_port}",
                                       "--no-first-run", "--no-default-browser-check", "--enable-unsafe-webgpu",
                                       "--autoplay-policy=no-user-gesture-required", f"--window-size={w},{h}",
                                       "about:blank"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            import urllib.request
            tab = None
            for _ in range(60):
                try:
                    tabs = json.load(urllib.request.urlopen(f"http://127.0.0.1:{a.bidi_port}/json", timeout=2))
                    tab = next(t for t in tabs if t.get("type") == "page")
                    break
                except Exception:
                    time.sleep(0.5)
            if not tab:
                raise RuntimeError("no DevTools connection to Chrome")
            self.ws = WS(tab["webSocketDebuggerUrl"])
            self.ws.call("Page.enable", {})

    def navigate(self, url):
        if self.a.browser == "firefox":
            self.ws.call("browsingContext.navigate", {"context": self.ctx, "url": url, "wait": "none"}, timeout=60)
        else:
            self.ws.call("Page.navigate", {"url": url})

    def evaluate(self, js):
        if self.a.browser == "firefox":
            r = self.ws.call("script.evaluate", {"expression": js, "target": {"context": self.ctx},
                                                 "awaitPromise": True, "resultOwnership": "none"}, timeout=30)
            return r.get("result", {}).get("result", {}).get("value")
        r = self.ws.call("Runtime.evaluate", {"expression": js, "returnByValue": True, "awaitPromise": True}, timeout=30)
        return r.get("result", {}).get("result", {}).get("value")

    def screenshot(self):
        if self.a.browser == "firefox":
            r = self.ws.call("browsingContext.captureScreenshot", {"context": self.ctx}, timeout=60)
        else:
            r = self.ws.call("Page.captureScreenshot", {"format": "png"}, timeout=60)
        d = r.get("result", {}).get("data")
        return base64.b64decode(d) if d else None

    def close(self):
        subprocess.run(["taskkill", "/F", "/T", "/PID", str(self.p.pid)], stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)
        if self.a.browser == "firefox":   # the launcher re-execs: any firefox.exe of the --firefox folder it left
            subprocess.run(["powershell", "-NoProfile", "-Command",
                            "Get-Process firefox -ErrorAction SilentlyContinue | Where-Object { $_.Path -like '"
                            + os.path.dirname(os.path.abspath(self.a.firefox)) + "\\*' } | Stop-Process -Force"],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            self.p.wait(10)
        except subprocess.TimeoutExpired:
            self.p.kill()


SRV_T0 = [0.0]   # when serve.py started (its log's clock)


def one_run(b, a, url, rundir, logf):
    """-> dict(result=OK|FROZE|NOSTART, ...)"""
    os.makedirs(rundir, exist_ok=True)
    log0 = os.path.getsize(logf)
    b.navigate(url)
    t0 = time.time()
    # wait for the first presented frame
    f = -1
    while time.time() - t0 < 40:
        time.sleep(0.5)
        f = b.evaluate(FRAMES_JS)
        if isinstance(f, (int, float)) and f > 0:
            break
    if not (isinstance(f, (int, float)) and f > 0):
        return {"result": "NOSTART", "frames": f}
    tstart = time.time()
    samples = []          # (t, frames, key)
    stale_since = None    # index of the first sample of the identical run
    froze_at = None
    recovered_at = None
    nshot = 0
    while time.time() - tstart < a.secs:
        ts = time.time()
        png = b.screenshot()
        fr = b.evaluate(FRAMES_JS)
        if png is None:
            break
        key, img = crop_key(png)
        t = ts - tstart
        samples.append((t, fr, key))
        if len(samples) >= 2 and key == samples[-2][2]:
            if stale_since is None:
                stale_since = len(samples) - 2
            t_s, f_s, _k = samples[stale_since]
            ext = img.getextrema()
            blank = all(hi - lo < 10 for lo, hi in ext)   # a black / one-colour screen (fades, loading) needs longer
            need = a.stale_blank if blank else a.stale
            if froze_at is None and t - t_s >= need and isinstance(fr, (int, float)) and fr - f_s >= 20 * (t - t_s):
                froze_at = t_s
                with open(os.path.join(rundir, "frozen.png"), "wb") as fo:
                    fo.write(png)
                print(f"    froze at {t_s:.1f} s (page log time {t_s + tstart - SRV_T0[0]:.1f}; frames {f_s} -> {fr} "
                      f"while the picture stayed the same{', blank' if blank else ''})", flush=True)
                if not a.keep_going:
                    break
        else:
            if froze_at is not None and recovered_at is None and stale_since is not None:
                recovered_at = t
                print(f"    picture changed again at {t:.1f} s", flush=True)
            stale_since = None
        if a.save_every and nshot % a.save_every == 0:
            img.save(os.path.join(rundir, f"s{nshot:03d}_{t:05.1f}.png"))
        nshot += 1
        for js_t, js in a.js_at:   # --js-at T:CODE: evaluated once in the page, T seconds after the first frame
            if js_t <= t < js_t + a.interval:
                print(f"    [{t:.1f}s] js -> {str(b.evaluate(js))[:200]}", flush=True)
        dt = a.interval - (time.time() - ts)
        if dt > 0:
            time.sleep(dt)
    with open(logf, "rb") as fi:
        fi.seek(log0)
        text = fi.read().decode("utf-8", "replace")
    with open(os.path.join(rundir, "page.log"), "w", encoding="utf-8") as fo:
        fo.write(text)
    last_f = samples[-1][1] if samples else None
    first_f = samples[0][1] if samples else None
    return {"result": "FROZE" if froze_at is not None else "OK", "froze_at": froze_at, "recovered_at": recovered_at,
            "samples": len(samples), "frames": [first_f, last_f],
            "span": samples[-1][0] if samples else 0}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--site", default=os.path.join(ROOT, "build", "web_wb7", "site"))
    ap.add_argument("--browser", default="firefox", choices=["firefox", "chrome"])
    ap.add_argument("--firefox", default="D:/Tools/firefox/firefox.exe")
    ap.add_argument("--chrome", default="C:/Program Files/Google/Chrome/Application/chrome.exe")
    ap.add_argument("--port", type=int, default=8772)
    ap.add_argument("--bidi-port", type=int, default=9342)
    ap.add_argument("--runs", type=int, default=10)
    ap.add_argument("--secs", type=float, default=60)
    ap.add_argument("--interval", type=float, default=1.0)
    ap.add_argument("--stale", type=float, default=4.0)
    ap.add_argument("--stale-blank", type=float, default=12.0,
                    help="the same for a one-colour picture (the game's own fades and loading screens are black)")
    ap.add_argument("--query", default="")
    ap.add_argument("--script", help="a porttest-style script (B3_TESTSCRIPT), e.g. the race scene's")
    ap.add_argument("--drop-shots", action="store_true", help="leave the script's `shot` lines (read-backs) out")
    ap.add_argument("--fresh", action="store_true", help="a new browser (and profile) per run")
    ap.add_argument("--keep-going", action="store_true")
    ap.add_argument("--save-every", type=int, default=0, help="keep every Nth sample crop (0 = only the frozen shot)")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "web_wb7", "freeze"))
    ap.add_argument("--moz-log", default="", help='MOZ_LOG modules, e.g. "WebGPU:5,wgpu_core:4" (Firefox)')
    ap.add_argument("--extra-pref", action="append", default=[])
    ap.add_argument("--size", default="1280,960")
    ap.add_argument("--audio", action="store_true", help="leave B3_AUDIO alone (default: B3_AUDIO=null)")
    ap.add_argument("--path", default="/", help="the page on the site (a standalone repro page sets "
                    "window.Module._b3_wgpu_frames itself)")
    ap.add_argument("--after-url", default="", help="opened after each run, its text saved (about:support)")
    ap.add_argument("--js-at", action="append", default=[],
                    help="T:CODE: JavaScript evaluated in the page T seconds after the first frame (e.g. a main-thread "
                         "busy loop: 10:(()=>{const t=performance.now();while(performance.now()-t<1000);return 1})())")
    a = ap.parse_args()
    a.js_at = [(float(x.split(":", 1)[0]), x.split(":", 1)[1]) for x in a.js_at]
    out = os.path.abspath(a.out)
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out, exist_ok=True)
    site = os.path.abspath(a.site)
    logf = os.path.join(out, "console.log")
    open(logf, "w").close()
    SRV_T0[0] = time.time()
    srv = subprocess.Popen([sys.executable, os.path.join(site, "serve.py"), "--root", site, "--port", str(a.port),
                            "--host", "127.0.0.1", "--log", logf], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    query = a.query
    scripted = None
    if a.script:
        scripted = os.path.join(site, "saves", "_test")
        os.makedirs(scripted, exist_ok=True)
        lines = open(a.script, encoding="utf-8").read().split("\n")
        if a.drop_shots:   # the script's `shot` lines read the picture back (CMD_READ): a run without them
            lines = [ln for ln in lines if not ln.strip().startswith("shot ")]
        with open(os.path.join(scripted, "script.txt"), "w", encoding="utf-8") as fo:
            fo.write("\n".join(lines))
        query += ("&" if query else "") + "B3_TESTSCRIPT=saves/_test/script.txt"
    if not a.audio:
        query += ("&" if query else "") + "B3_AUDIO=null"
    results = []
    b = None
    try:
        time.sleep(1.0)
        for i in range(a.runs):
            if b is None or a.fresh:
                if b:
                    b.close()
                b = Browser(a, out, i if a.fresh else 0)
            url = f"http://127.0.0.1:{a.port}{a.path}?log=1&autostart=1&run={i}" + ("&" + query if query else "")
            print(f"run {i + 1}/{a.runs}: {url}", flush=True)
            try:
                r = one_run(b, a, url, os.path.join(out, f"run{i:02d}"), logf)
            except Exception as e:   # a dead browser: start a new one for the next run
                r = {"result": "ERROR", "error": str(e)[:300]}
                try:
                    b.close()
                except Exception:
                    pass
                b = None
            r["run"] = i
            results.append(r)
            print(f"  -> {r['result']}  " + json.dumps({k: v for k, v in r.items() if k not in ('result', 'run')}),
                  flush=True)
            with open(os.path.join(out, "result.json"), "w") as fo:
                json.dump(results, fo, indent=1)
            if b and a.after_url:   # e.g. about:support: its text (the graphics failure log) into the run folder
                b.navigate(a.after_url)
                time.sleep(4)
                txt = b.evaluate("document.body ? document.body.innerText : ''") or ""
                with open(os.path.join(out, f"run{i:02d}", "after.txt"), "w", encoding="utf-8") as fo:
                    fo.write(txt)
            # a navigation away from a page with live WebGPU: give the old content process time to wind down
            if b and not a.fresh:
                b.navigate("about:blank")
                time.sleep(1.5)
    finally:
        if b:
            b.close()
        srv.terminate()
        if scripted:
            shutil.rmtree(scripted, ignore_errors=True)
    froze = sum(1 for r in results if r["result"] == "FROZE")
    ok = sum(1 for r in results if r["result"] == "OK")
    other = len(results) - froze - ok
    print(f"SUMMARY: {len(results)} runs, {froze} froze, {ok} ok, {other} other (no start / error); "
          f"freeze times: {[round(r['froze_at'], 1) for r in results if r.get('froze_at') is not None]}")
    print("done", flush=True)
    return 1 if froze else 0


if __name__ == "__main__":
    sys.exit(main())
