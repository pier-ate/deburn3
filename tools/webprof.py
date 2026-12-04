"""(wb8) Frame-time summary of a web build run with $B3_WEB_PROF=1 (docs/research/pc-port-web.md "Performance (wb8)").

    python tools/webprof.py <console.log> [--from MARK|SECONDS] [--to MARK|SECONDS] [--label TEXT]

Reads a page console log (tools/webbrowser_test.py / webfirefox_test.py write `[seconds] text` lines) and summarises
the window between two script marks (`script mark <name>`) or times:
- from the render thread's "prof iv" lines (every present interval of the window, 0.1 ms units, divided by the frame's
  vertical blanks: the game's own 30 Hz scenes, crash cameras and the like, count as 60 Hz when on time; "presents/s
  (wall)" is the undivided rate): frames, average fps,
  the 1st-percentile and 0.1st-percentile fps (from the 99th / 99.9th percentile interval), the minimum fps (the longest
  interval), the share of intervals longer than 17.5 ms (a missed 60 Hz animation frame) and the longest run of them;
- the averages of the "prof rt" (render thread) and "prof gt" (game thread) fields over the window, and their maxima
  where the field is a max.
Defaults: from `race_hud` to `bench_end` (else `race_resumed`, else the end of the log).
"""
import argparse
import re
import sys

LINE_RE = re.compile(r"^\[\s*([0-9.]+)\]\s?(.*)$")
NUM_RE = re.compile(r"([a-zA-Z][a-zA-Z0-9 ]*?)\s+(-?[0-9]+(?:\.[0-9]+)?)")


def parse(path):
    rows = []
    with open(path, encoding="utf-8", errors="replace") as f:
        for ln in f:
            m = LINE_RE.match(ln.rstrip("\n"))
            if m:
                rows.append((float(m.group(1)), m.group(2)))
    return rows


def bound(rows, spec, default):
    if spec is None:
        return default
    try:
        return float(spec)
    except ValueError:
        pass
    for t, s in rows:
        if f"script mark {spec} " in s + " ":
            return t
    sys.exit(f"webprof: no mark {spec!r} in the log")


def mark_time(rows, name):
    for t, s in rows:
        if f"script mark {name} " in s + " ":
            return t
    return None


def fields(text):
    """'prof rt: fps 59.9 p1 55.1 | exec ms avg 3.1 ...' -> {'rt fps': 59.9, ...} keyed by section words + field."""
    out = {}
    body = text.split(":", 1)[1] if ":" in text else text
    for part in body.split("|"):
        part = part.strip()
        # "exec ms avg 3.1 p99 4 max 5" -> exec ms avg, exec ms p99, exec ms max
        toks = part.replace("(", " ").replace(")", " ").replace(",", " ").split()
        prefix, i = [], 0
        while i < len(toks):
            tok = toks[i]
            try:
                v = float(tok)
            except ValueError:
                v = None
            if v is None:
                if prefix and prefix[-1] in ("avg", "p99", "max", "p1", "min"):
                    pass
                prefix.append(tok)
            else:
                key = " ".join(prefix) if prefix else "?"
                out[key] = v
                # keep the section's first word(s) for the next number of the same section
                head = [w for w in prefix if w not in ("avg", "p99", "max", "p1", "min", "KB", "ms", "xhr")][:2]
                prefix = head
            i += 1
    return out


def cpuprofile(path, top):
    """Self and inclusive time per function of a DevTools .cpuprofile (tools/webbrowser_test.py --cpuprofile)."""
    import json
    import collections
    p = json.load(open(path))
    nodes = {n["id"]: n for n in p.get("nodes", [])}
    if not nodes:
        print(f"{path}: empty")
        return
    parent = {}
    for n in nodes.values():
        for c in n.get("children", []):
            parent[c] = n["id"]
    selfms = collections.Counter()
    incl = collections.Counter()
    total = 0.0
    for sid, dt in zip(p.get("samples", []), p.get("timeDeltas", [])):
        ms = dt / 1000.0
        total += ms
        n = nodes.get(sid)
        if not n:
            continue
        name = n["callFrame"]["functionName"] or "(anonymous " + n["callFrame"].get("url", "")[-30:] + ")"
        selfms[name] += ms
        seen = set()
        k = sid
        while k in nodes:
            nm = nodes[k]["callFrame"]["functionName"] or "(anon)"
            if nm not in seen:
                incl[nm] += ms
                seen.add(nm)
            k = parent.get(k)
    idle = selfms.get("(idle)", 0) + selfms.get("(program)", 0) + selfms.get("(garbage collector)", 0)
    busy = total - selfms.get("(idle)", 0)
    print(f"{path}: {total:.0f} ms sampled, {busy:.0f} ms not idle ({100 * busy / max(total, 1):.0f} %)")
    print("  self:")
    for name, ms in selfms.most_common(top):
        print(f"    {ms:8.1f} ms {100 * ms / max(total, 1):5.1f} %  {name[:110]}")
    print("  inclusive:")
    for name, ms in incl.most_common(top):
        print(f"    {ms:8.1f} ms {100 * ms / max(total, 1):5.1f} %  {name[:110]}")


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "--cpuprofile":
        top = 40
        for f in sys.argv[2:]:
            cpuprofile(f, top)
        return
    ap = argparse.ArgumentParser()
    ap.add_argument("log")
    ap.add_argument("--from", dest="frm")
    ap.add_argument("--to")
    ap.add_argument("--label", default="")
    ap.add_argument("--fields", action="store_true", help="print every averaged field")
    a = ap.parse_args()
    rows = parse(a.log)
    if not rows:
        sys.exit("webprof: no timed lines")
    end_default = mark_time(rows, "bench_end") or mark_time(rows, "race_resumed") or rows[-1][0]
    t0 = bound(rows, a.frm, mark_time(rows, "race_hud") or rows[0][0])
    t1 = bound(rows, a.to, end_default)
    iv, dl, rt, gt, dv, hitches = [], [], [], [], [], []
    for t, s in rows:
        if "prof hitch:" in s and t >= t0 - 60 and t <= t1:
            hitches.append((t, s[s.index("prof hitch:") + 12:]))
        if not (t0 <= t <= t1):
            continue
        if "prof iv:" in s:
            iv += [int(x) / 10.0 for x in s.split("prof iv:", 1)[1].split()]
        elif "prof dl:" in s:
            dl += [int(x) / 10.0 for x in s.split("prof dl:", 1)[1].split()]
        elif "prof rt:" in s:
            rt.append(fields(s[s.index("prof rt:"):]))
        elif "prof dv:" in s:
            dv.append(fields(s[s.index("prof dv:"):]))
        elif "prof gt:" in s:
            gt.append(fields(s[s.index("prof gt:"):]))
    if not iv:
        sys.exit(f"webprof: no 'prof iv' lines between {t0} and {t1} s (run with ?B3_WEB_PROF=1)")

    def dist(name, ivs):
        s = sorted(ivs)
        n = len(s)
        pct = lambda q: s[min(n - 1, int(n * q))]
        over = [x > 17.5 for x in ivs]
        run = best = 0
        for o in over:
            run = run + 1 if o else 0
            best = max(best, run)
        print(f"{name}: frames {n}  fps avg {1000.0 * n / sum(ivs):.1f}  p1 {1000.0 / pct(0.99):.1f}  "
              f"p0.1 {1000.0 / pct(0.999):.1f}  min {1000.0 / s[-1]:.1f}  >17.5ms {100.0 * sum(over) / n:.2f}%  "
              f">25ms {sum(x > 25.0 for x in ivs)}  longest run {best}")
        # (wb9) the interval histogram (ms per 60 Hz blank)
        edges = [0, 12, 15.5, 16.2, 16.9, 17.5, 20, 23, 25, 34, 1e9]
        cnt = [0] * (len(edges) - 1)
        for x in ivs:
            for i in range(len(edges) - 1):
                if edges[i] <= x < edges[i + 1]:
                    cnt[i] += 1
                    break
        lab = ["<12", "12-15.5", "15.5-16.2", "16.2-16.9", "16.9-17.5", "17.5-20", "20-23", "23-25", "25-34", ">34"]
        print("    histogram (ms): " + "  ".join(f"{l} {c}" for l, c in zip(lab, cnt) if c))

    print(f"window {t0:.1f}..{t1:.1f} s {a.label}  presents/s (wall) {len(iv) / max(t1 - t0, 0.001):.1f}")
    dist("work done (iv)", iv)
    if dl:
        dist("delivered (dv)", dl)
    if hitches:
        print(f"hitches over 25 ms (from 60 s before the window): {len(hitches)}")
        for t, h in hitches[:12]:
            print(f"    [{t:7.1f}] {h}")

    def avg(rowsx, key, mode="avg"):
        v = [r[key] for r in rowsx if key in r]
        if not v:
            return None
        return max(v) if mode == "max" else sum(v) / len(v)

    keys_rt = sorted({k for r in rt for k in r})
    keys_gt = sorted({k for r in gt for k in r})
    if a.fields:
        for name, rr, keys in (("rt", rt, keys_rt), ("gt", gt, keys_gt)):
            for k in keys:
                mode = "max" if k.endswith("max") else "avg"
                print(f"  {name} {k}: {avg(rr, k, mode):.2f} ({mode})")
    else:
        def g(rr, k, mode="avg"):
            v = avg(rr, k, mode)
            return "-" if v is None else f"{v:.2f}"
        print(f"render thread: exec ms/frame {g(rt, 'exec ms avg')} (p99 {g(rt, 'exec p99')}, max {g(rt, 'exec max', 'max')}), "
              f"draw ms {g(rt, 'draw ms')}, draws {g(rt, 'draws')}, writes {g(rt, 'draws writes')}, "
              f"gpu lat {g(rt, 'gpu lat avg')} (max {g(rt, 'gpu lat max', 'max')}), skip inflight/window "
              f"{g(rt, 'skip inflight')}, starved {g(rt, 'skip starved')}, raf {g(rt, 'raf avg')}")
        print(f"game thread: frame ms {g(gt, 'frame ms avg')} (p99 {g(gt, 'frame p99')}, max {g(gt, 'frame max', 'max')}), "
              f"busy ms {g(gt, 'busy ms avg')} (p99 {g(gt, 'busy p99')}, max {g(gt, 'busy max', 'max')}), "
              f"record ms {g(gt, 'record ms avg')}, ring wait {g(gt, 'ring wait avg')}, disc ms {g(gt, 'disc ms avg')} "
              f"(max {g(gt, 'disc max', 'max')}), pace wait {g(gt, 'pace wait avg')}")
        if dv:
            print(f"present tick: ms {g(dv, 'ptick ms avg')} (p99 {g(dv, 'ptick p99')}, max {g(dv, 'ptick max', 'max')}), "
                  f"early exec ms/frame {g(dv, 'early ms')}, pipes async/window {g(dv, 'pipes async')} not ready "
                  f"{g(dv, 'pipes not ready')} warm {g(dv, 'pipes warm')}, pokes/window {g(dv, 'pokes')}")


if __name__ == "__main__":
    main()
