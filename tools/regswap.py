"""Scratch-register (EAX/ECX/EDX) swap triage for NONMATCHING functions, from the last harness builds (no compile).

usage: python tools/regswap.py [tu-substr ..] [--va 0x..] [--show] [--max-score N] [--all] [--out F]

For every NONMATCHING function whose diff has `!r` rows that differ only in EAX/ECX/EDX (and their byte/word
forms), it classifies the rows BEFORE the first such swap (esc642 rule 3, esc643):
  pure    nothing but equal rows before the first swap: the cause is the class of an earlier value
          (single-use vs multi-use / test-only / cross-block, esc642), rarely moved by a source form;
  moved   every missing/extra row before the swap has a register-masked twin on the other side (an instruction
          scheduled elsewhere, e.g. `movzx edx,dx` vs `movzx ecx,dx` one row later): a scheduling tie, not a temp;
  temp    at least one missing/extra row has no twin: a real temp difference (0xC0080: the game's two stack loads
          and `lea ebp,[eax+ecx*8+0x14]` against our `add ebp,4`); fix that expression first;
  other   only operand/stack/moved rows before the swap.
Columns: va, tu, class, n (game insns), rows (differing rows), scr (scratch-only !r rows), first (offset of the first
swap), pre (row kinds before it), temps (the untwinned rows, game `<` / ours `>`).
Skips build/lowprio_tus.txt, hud/crashstyle/hud/crashtimer and esc640's free-list tie sites unless --all.
Writes build/reports/regswap.tsv (or --out).  (Promoted from build/agent_esc642/rscan.py by esc643.)
"""
import collections
import json
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))

SCR = {"eax", "ecx", "edx", "al", "cl", "dl", "ah", "ch", "dh", "ax", "cx", "dx"}
REG = re.compile(r"\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?bp)\b")
TOK = re.compile(r"[a-z0-9_]+")
NUM = re.compile(r"0x[0-9a-f]+|\b\d+\b")
# esc640's ten free-list tie sites (ECX/EDX push ties with no source lever)
ESC640 = {0xB5AE0, 0xBF860, 0xC3620, 0xC5670, 0xD9860, 0xE99A0, 0xEA640, 0xF0910, 0xF1DB0}


def scratch_only(t, u):
    """True when two instruction texts differ and every differing token is a scratch register."""
    d = [(p, q) for p, q in zip(TOK.findall(t), TOK.findall(u)) if p != q]
    return bool(d) and len(TOK.findall(t)) == len(TOK.findall(u)) and all(p in SCR and q in SCR for p, q in d)


def mask(t):
    return NUM.sub("#", REG.sub("R", t))


def classify(rows):
    """(class, first offset, pre kinds, untwinned pre rows) for aligned diff rows [(kind, off, game, ours)]."""
    fi = next((k for k, (m, _, t, u) in enumerate(rows) if m == "r" and scratch_only(t, u)), None)
    if fi is None:
        return None
    pre = [r for r in rows[:fi] if r[0] not in " e"]
    kinds = "".join(r[0] for r in pre)
    if not pre:
        return "pure", rows[fi][1], "-", []
    game = collections.Counter(mask(t) for m, _, t, _ in rows if m in "<x" and t)
    ours = collections.Counter(mask(u) for m, _, _, u in rows if m in ">x" and u)
    twin = game & ours
    temps = []
    for m, off, t, u in pre:
        if m in "<x" and t and not twin[mask(t)]:
            temps.append("<" + t)
        if m in ">x" and u and not twin[mask(u)]:
            temps.append(">" + u)
    if temps:
        return "temp", rows[fi][1], kinds, temps
    if any(m in "<>x" for m, *_ in pre):
        return "moved", rows[fi][1], kinds, []
    return "other", rows[fi][1], kinds, []


def scan(args, want, keep_all, show):
    import datacheck
    import harness
    import repo_paths
    from xbe import Xbe
    low = set()
    lp = os.path.join(ROOT, "build", "lowprio_tus.txt")
    if os.path.exists(lp) and not keep_all:
        low = {l.strip().replace("src/", "").replace("\\", "/") for l in open(lp) if l.strip()}
    led = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    orig = Xbe(repo_paths.orig("default.xbe"))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    starts = harness.original_function_starts()
    out = []
    for rel, entry in sorted(led.items()):
        r2 = rel.replace("\\", "/")
        if not keep_all and (r2 in low or "hud/crashstyle" in r2 or "hud/crashtimer" in r2):
            continue
        if args and not any(a in r2 for a in args):
            continue
        bad = {int(k, 16) for k, v in (entry.get("results") or {}).items() if v == "differs"}
        if not keep_all:
            bad -= ESC640
        if want:
            bad &= want
        if not bad:
            continue
        od = os.path.join(ROOT, "build", "harness",
                          "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__"))
        dll, mapf = os.path.join(od, "case.dll"), os.path.join(od, "case.map")
        if not os.path.exists(dll):
            continue
        try:
            _, targets = datacheck.tu_targets(rel)
        except BaseException:
            continue
        syms = harness.map_symbols(mapf)
        ns = sorted(set(syms.values()))
        _, tva, text = harness.pe_text(dll)
        new_img = (0x10000000, 0x11000000)
        for va_s, name in targets:
            va = int(va_s, 16)
            if va not in bad:
                continue
            cand = [s for s in syms if name in s]
            if len(cand) > 1 and name in syms:
                cand = [name]
            if len(cand) != 1:
                continue
            sva = syms[cand[0]]
            oe = next((f for f in starts if f > va), None)
            o = harness.func_insns(harness.orig_code(orig, va, oe), va, oe)
            n = harness.func_insns(text[sva - tva:], sva, next((v for v in ns if v > sva), None))
            if not o or not n:
                continue
            a = [harness.text(i, o[0].address, o[-1].address + o[-1].size) for i in o]
            b = [harness.text(i, n[0].address, n[-1].address + n[-1].size) for i in n]
            rows = harness.diff_rows(o, n, a, b, orig_img, new_img)
            c = classify(rows)
            if show and va in want:
                print(harness.render_diff(rows, full=True))
            if not c:
                continue
            tot = sum(1 for m, *_ in rows if m != " ")
            scr = sum(1 for m, _, t, u in rows if m == "r" and scratch_only(t, u))
            out.append((va, r2, c[0], len(o), tot, scr, c[1], c[2], c[3]))
    return out


def main(argv):
    args = [a for a in argv if not a.startswith("--")]
    want, out_path, max_score = set(), os.path.join(ROOT, "build", "reports", "regswap.tsv"), None
    for opt in ("--va", "--out", "--max-score"):
        if opt in argv:
            val = argv[argv.index(opt) + 1]
            args.remove(val)
            if opt == "--va":
                want = {int(val, 16)}
            elif opt == "--out":
                out_path = val
            else:
                max_score = int(val)
    res = scan(args, want, "--all" in argv, "--show" in argv)
    if max_score is not None:
        res = [r for r in res if r[4] <= max_score]
    order = {"temp": 0, "pure": 1, "moved": 2, "other": 3}
    res.sort(key=lambda r: (order[r[2]], r[4]))
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, "w") as f:
        f.write("va\ttu\tclass\tn\trows\tscr\tfirst\tpre\ttemps\n")
        for va, tu, cl, n, tot, scr, first, kinds, temps in res:
            line = f"{va:#x}\t{tu}\t{cl}\t{n}\t{tot}\t{scr}\t+{first:x}\t{kinds}\t{' | '.join(temps)}"
            f.write(line + "\n")
            print(line)
    print(f"{len(res)} rows -> {os.path.relpath(out_path, ROOT)}", file=sys.stderr)


if __name__ == "__main__":
    main(sys.argv[1:])
