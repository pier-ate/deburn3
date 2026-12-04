"""Scripted run of the browser build in headless Firefox (batch wb6; docs/research/pc-port-web.md "Firefox").

usage: python tools/webfirefox_test.py [--site build/web_wb6/site] [--firefox D:/Tools/firefox/firefox.exe]
           [--port 8767] [--bidi-port 9335] [--wait 60] [--shots 10,30] [--out build/web_wb6/ff] [--query "B3_X=1"]
           [--script file] [--eval "<second>:<js>;;..."]

Like tools/webbrowser_test.py but for Firefox: starts the site's serve.py and Firefox (--headless, a throw-away
profile under --out with user.js), speaks WebDriver BiDi over the remote agent's WebSocket (browsingContext.navigate,
captureScreenshot, script.evaluate), prints the page's console (serve.py --log) and the evaluated values. Only the
two processes it starts are stopped.
"""
import argparse
import base64
import json
import os
import subprocess
import sys
import time
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from webbrowser_test import WS  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
USER_JS = """user_pref("dom.webgpu.enabled", true);
user_pref("gfx.webgpu.ignore-blocklist", true);
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("datareporting.policy.dataSubmissionEnabled", false);
user_pref("toolkit.telemetry.reportingpolicy.firstRun", false);
user_pref("app.update.auto", false);
user_pref("app.update.enabled", false);
user_pref("media.autoplay.default", 0);
user_pref("media.autoplay.blocking_policy", 0);
user_pref("network.proxy.type", 0);
user_pref("remote.log.level", "Warn");
"""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--site", default=os.path.join(ROOT, "build", "web_wb6", "site"))
    ap.add_argument("--firefox", default="D:/Tools/firefox/firefox.exe")
    ap.add_argument("--port", type=int, default=8767)
    ap.add_argument("--bidi-port", type=int, default=9335)
    ap.add_argument("--wait", type=int, default=60)
    ap.add_argument("--shots", default="10,30")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "web_wb6", "ff"))
    ap.add_argument("--query", default="")
    ap.add_argument("--script", help="a porttest-style script (as webbrowser_test.py)")
    ap.add_argument("--eval", default="")
    ap.add_argument("--audio", action="store_true")
    ap.add_argument("--no-saves", action="store_true", help="serve.py --no-saves (a plain static host: OPFS saves)")
    ap.add_argument("--url", default="", help="a path on the site to open instead of the game page (e.g. /saves/)")
    ap.add_argument("--wgsl-file", default="", help="text substituted for __WGSL__ in --eval-file")
    ap.add_argument("--eval-file", default="", help="a JavaScript file evaluated in the page (awaited) 3 s after load")
    ap.add_argument("--fs-save", default="", help="<second>:<path in the game's file system>,..: fetched into --out "
                    "(the game's own shot_<name>.png from a script `shot`)")
    ap.add_argument("--visible", action="store_true", help="a real window (headless Firefox on Windows finds no WebGPU adapter)")
    ap.add_argument("--size", default="1280,960")
    ap.add_argument("--extra-pref", action="append", default=[], help='e.g. dom.webgpu.enabled=false')
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    site = os.path.abspath(a.site)
    logf = os.path.join(out, "console.log")
    open(logf, "w").close()
    prof = os.path.join(out, "profile")
    os.makedirs(prof, exist_ok=True)
    extra = ""
    for p in a.extra_pref:
        k, v = p.split("=", 1)
        extra += f'user_pref("{k}", {v});\n'
    with open(os.path.join(prof, "user.js"), "w") as f:
        f.write(USER_JS + extra)
    srv = subprocess.Popen([sys.executable, os.path.join(site, "serve.py"), "--root", site, "--port", str(a.port),
                            "--host", "127.0.0.1", "--log", logf] + (["--no-saves"] if a.no_saves else []),
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    query = a.query
    scripted = None
    if a.script:
        import shutil
        scripted = os.path.join(site, "saves", "_test")
        os.makedirs(scripted, exist_ok=True)
        shutil.copyfile(a.script, os.path.join(scripted, "script.txt"))
        query += ("&" if query else "") + "B3_TESTSCRIPT=saves/_test/script.txt"
    if not a.audio and "B3_AUDIO" not in query:   # every run muted unless --audio, scripted or not
        query += ("&" if query else "") + "B3_AUDIO=null"
    url =f"http://127.0.0.1:{a.port}/?log=1&autostart=1" + ("&" + query if query else "")
    if a.url:
        url = f"http://127.0.0.1:{a.port}" + a.url   # a path on the site (a secure page that does not start the game)
    evals_extra = []
    if a.eval_file:
        js_src = open(a.eval_file, encoding="utf-8").read()
        if a.wgsl_file:   # __WGSL__ in the script becomes this file's text as a JavaScript string literal
            js_src = js_src.replace("__WGSL__", json.dumps(open(a.wgsl_file, encoding="utf-8").read()))
        evals_extra.append("3:" + js_src)
    time.sleep(1.0)
    w, h = a.size.split(",")
    ff = subprocess.Popen([a.firefox] + ([] if a.visible else ["--headless"]) + ["--no-remote", "--profile", prof,
                           f"--remote-debugging-port={a.bidi_port}", f"--window-size={w},{h}", "about:blank"],
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    t0 = time.time()
    shots = sorted(int(x) for x in a.shots.split(",") if x)
    evals = sorted((float(e.split(":", 1)[0]), e.split(":", 1)[1]) for e in a.eval.split(";;") if e.strip()) + \
        [(3.0, e.split(":", 1)[1]) for e in evals_extra]
    fsave = sorted((float(e.split(":", 1)[0]), e.split(":", 1)[1]) for e in a.fs_save.split(",") if e.strip())
    ws = None
    try:
        for _ in range(60):
            try:
                ws = WS(f"ws://127.0.0.1:{a.bidi_port}/session")
                break
            except Exception:
                time.sleep(0.5)
        if not ws:
            print("could not connect to Firefox's remote agent")
            return 2
        r = ws.call("session.new", {"capabilities": {}})
        print("session:", json.dumps(r.get("result", r))[:200])
        ws.call("session.subscribe", {"events": ["log.entryAdded"]})
        r = ws.call("browsingContext.getTree", {})
        ctx = r["result"]["contexts"][0]["context"]
        t0 = time.time()
        r = ws.call("browsingContext.navigate", {"context": ctx, "url": url, "wait": "none"}, timeout=60)
        print("navigate:", json.dumps(r)[:200])
        while time.time() - t0 < a.wait:
            time.sleep(0.5)
            while evals and time.time() - t0 >= evals[0][0]:
                _t, js = evals.pop(0)
                r = ws.call("script.evaluate", {"expression": js, "target": {"context": ctx}, "awaitPromise": True,
                                                "resultOwnership": "none"})
                res = r.get("result", r)
                val = res.get("result", {}).get("value") if isinstance(res.get("result"), dict) else None
                if isinstance(val, str) and len(val) > 200:
                    print(f"[{time.time() - t0:5.1f}s] eval {js[:40]!r} ->\n{val[:8000]}")
                else:
                    print(f"[{time.time() - t0:5.1f}s] eval {js[:60]!r} -> {json.dumps(res)[:600]}")
            while fsave and time.time() - t0 >= fsave[0][0]:   # a file of the game's in-memory file system -> --out
                _t, fp = fsave.pop(0)
                js = ("(()=>{try{const b=Module.FS.readFile('%s');let s='';for(let i=0;i<b.length;i+=8192)"
                      "s+=String.fromCharCode.apply(null,b.subarray(i,i+8192));return btoa(s)}catch(e){return 'ERR '+e}})()" % fp)
                r = ws.call("script.evaluate", {"expression": js, "target": {"context": ctx}, "awaitPromise": True})
                v = r.get("result", {}).get("result", {}).get("value", "")
                if v and not v.startswith("ERR"):
                    p = os.path.join(out, os.path.basename(fp))
                    with open(p, "wb") as f:
                        f.write(base64.b64decode(v))
                    print(f"[{time.time() - t0:5.1f}s] fetched {fp} -> {p}")
                else:
                    print(f"fetch {fp} failed: {v or r}")
            while shots and time.time() - t0 >= shots[0]:
                s = shots.pop(0)
                r = ws.call("browsingContext.captureScreenshot", {"context": ctx}, timeout=60)
                if "result" in r:
                    p = os.path.join(out, f"shot_{s:03d}s.png")
                    with open(p, "wb") as f:
                        f.write(base64.b64decode(r["result"]["data"]))
                    print(f"[{time.time() - t0:5.1f}s] screenshot {p}")
                else:
                    print("screenshot failed:", json.dumps(r)[:300])
            if not shots and not evals and not fsave:
                break
        ents = [m["params"] for m in ws.events if m.get("method") == "log.entryAdded"]
        seen = set()
        print(f"---- browser log entries: {len(ents)} (warnings / errors, distinct) ----")
        for e in ents:
            t = (e.get("level", "") + " " + str(e.get("text", "")))[:400]
            if "deburn3:" not in t and t not in seen and len(seen) < 60:
                seen.add(t)
                print(t)
        text = open(logf, errors="replace").read()
        print("---- console (last 70 lines) ----")
        print("\n".join(text.splitlines()[-70:]))
        return 0
    finally:
        subprocess.run(["taskkill", "/F", "/T", "/PID", str(ff.pid)], stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)   # the process tree this script started (the launcher re-execs)
        subprocess.run(["powershell", "-NoProfile", "-Command",   # and any firefox.exe of the --firefox folder it left
                        "Get-Process firefox -ErrorAction SilentlyContinue | Where-Object { $_.Path -like '"
                        + os.path.dirname(os.path.abspath(a.firefox)) + "\\*' } | Stop-Process -Force"],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            ff.wait(10)
        except subprocess.TimeoutExpired:
            ff.kill()
        srv.terminate()
        if scripted:
            import shutil
            shutil.rmtree(scripted, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
