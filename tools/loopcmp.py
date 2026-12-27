"""Loop shapes, game vs our harness build: unrotated loops and loop-head padding (esc164, esc166).

c2 rotates every while/for/goto loop (head test copied in front, backward conditional jump at the bottom).
A loop the game leaves UNROTATED (test at the top, unconditional `jmp` back) comes from
`do { ... } while (cond)` where an exit in the body already decides cond (esc164). Where the game has more
unrotated loops than ours, rewrite ours in that form.

c2 also pads a loop head to a 16-byte boundary (nop, mov edi,edi, lea r,[r], or `jmp head` + lea) when few
bytes are needed, counted from the function start (esc166): the game pads ~95% of fall-through heads that
need 1-7 bytes, ~40% at 8, and a falling share at 9-13 (more often in big loops); a lab loop of 16 bytes
pads exactly at need <= 8. Padding in ours that the game lacks (or the reverse) therefore usually means
our code before that loop has a different SIZE, not that the loop has a different shape: fix the code in
front of it.

For every NONMATCHING function in build/progress.json this counts, in the game and in our last harness
build (build/harness/src__<tu>/case.dll + case.map, as progress.py left it):
  unrot  loops with a backward unconditional `jmp` to a head T, no backward conditional jump into
         [T, jmp), a conditional exit inside, and no `ret` / outward `jmp` inside (cross-jumped tails)
  pads   loop heads (targets of a backward branch) preceded by alignment padding
and writes build/reports/loopcmp.tsv (one row per function with a difference) plus a stdout summary.

Usage:
  python tools/loopcmp.py                 all NONMATCHING functions
  python tools/loopcmp.py --tu ai/aiavoidance     only TUs whose path contains the substring
  python tools/loopcmp.py --va 0xBBB90    one function, with every loop head listed (game and ours)
  python tools/loopcmp.py --padrule       check the <= 8 padding rule on every game function (no build needed)
"""
import argparse
import json
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import harness as H  # noqa: E402
import convprobe  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

LEA_PAD = re.compile(r"^(\w+), \[\1\]$")


def target(i):
    """Direct branch target, or None for an indirect one."""
    try:
        return int(i.op_str, 16)
    except ValueError:
        return None


def is_jcc(i):
    return i.mnemonic.startswith("j") and i.mnemonic != "jmp"


def is_pad(i):
    """An alignment filler c2 emits in front of a loop head."""
    if i.mnemonic == "nop":
        return True
    if i.mnemonic == "mov" and i.op_str == "edi, edi":
        return True
    return i.mnemonic == "lea" and bool(LEA_PAD.match(i.op_str))


def unrotated(ins):
    """Heads of unrotated loops: the LAST backward branch to head T is an unconditional `jmp` (a rotated
    loop ends in a conditional one; conditional `continue` edges to T and inner loops are allowed), some
    conditional jump in [T, jmp) leaves the range, and no `ret` / outward `jmp` lies in the range (which
    removes cross-jumped shared tails)."""
    lo = ins[0].address if ins else 0
    last = {}
    for i in ins:
        if i.mnemonic.startswith("j"):
            t = target(i)
            if t is not None and lo <= t <= i.address:
                last[t] = i   # ins is in address order: the last one wins
    cj = [j for j in ins if is_jcc(j) and target(j) is not None]
    heads = []
    for t, i in last.items():
        if i.mnemonic != "jmp":
            continue
        body = [j for j in ins if t <= j.address < i.address]
        if any(j.mnemonic == "ret" or (j.mnemonic == "jmp" and not (t <= (target(j) or -1) <= i.address))
               for j in body):
            continue  # cross-jumped shared tail, not a loop
        if any(t <= j.address < i.address and not (t <= target(j) <= i.address) for j in cj):
            heads.append(t)
    return heads


def loop_heads(ins):
    """Every target of a backward branch inside the function, with the padding in front of it:
    {head: (pad_bytes, need)} where need = bytes from the start of the padding to the next 16-byte
    boundary, relative to the function start (what c2 decides on)."""
    if not ins:
        return {}
    base = ins[0].address
    idx = {i.address: n for n, i in enumerate(ins)}
    out = {}
    for i in ins:
        t = target(i) if i.mnemonic.startswith("j") else None
        if t is None or t > i.address or t < base or t in out or t not in idx:
            continue
        n = idx[t]
        k = n
        while k > 0 and is_pad(ins[k - 1]):
            k -= 1
        if k < n and k > 0 and ins[k - 1].mnemonic == "jmp" and target(ins[k - 1]) == t:
            k -= 1
        start = ins[k].address if k < n else t
        pad = t - start
        dead = k > 0 and (ins[k - 1].mnemonic in ("ret", "jmp") and target(ins[k - 1]) != t)
        out[t] = (pad, (-(start - base)) % 16, dead)
    return out


def our_build(tu):
    """(image, symbols, {va: map-symbol substring}) of the TU's last harness build, or None."""
    outdir = os.path.join(ROOT, "build", "harness",
                          "src__" + os.path.splitext(tu)[0].replace("\\", "__").replace("/", "__"))
    dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
    if not os.path.exists(dll) or not os.path.exists(mapf):
        return None
    try:
        img, syms = convprobe.dll_image(dll, mapf)
        targets = {int(v, 16): sub for v, sub in H.find_targets([os.path.join(ROOT, "src", tu)])}
    except Exception:
        return None
    return img, syms, targets


def our_insns(build, va):
    if not build:
        return None
    img, syms, targets = build
    sub = targets.get(va)
    cand = [s for s in syms if sub and sub in s]
    if len(cand) != 1:
        return None
    try:
        return list(img.func(syms[cand[0]]))
    except Exception:
        return None


def game_insns(orig, va, end):
    return H.func_insns(H.orig_code(orig, va, end), va, end)


def describe(ins, label):
    heads = loop_heads(ins)
    unrot = set(unrotated(ins))
    base = ins[0].address if ins else 0
    print(f"  {label}: {len(ins)} insns, {len(heads)} loop heads, {len(unrot)} unrotated")
    for t, (pad, need, dead) in sorted(heads.items()):
        kind = "unrotated" if t in unrot else "rotated  "
        p = f"pad {pad} bytes" if pad else f"no pad (need {need}{', > 8' if need > 8 else ''})"
        print(f"    +{t - base:#06x} {kind} {p}{' after jmp/ret' if dead else ''}")


def padrule(orig, starts):
    """Check the <= 8 rule on every game function in the LTCG regions."""
    nxt = dict(zip(starts, starts[1:]))
    from collections import Counter
    tab = Counter()   # (reached by fall-through?, need, padded?)
    examples = []
    for va in starts:
        if not any(lo <= va < hi for lo, hi in H.LTCG_REGIONS) or va not in nxt:
            continue
        try:
            ins = game_insns(orig, va, nxt[va])
        except Exception:
            continue
        for t, (pad, need, dead) in loop_heads(ins).items():
            if need == 0 and not pad:
                tab[(dead, 0, False)] += 1
                continue
            tab[(dead, need, bool(pad))] += 1
            odd = (pad and need > 8 and not dead) or (not pad and 0 < need <= 8)
            if odd and len(examples) < 30:
                examples.append(f"{t:#x} in {va:#x}: need {need}, {'padded' if pad else 'not padded'}"
                                f"{', after jmp/ret' if dead else ''}")
    for dead in (False, True):
        print("head reached by fall-through:" if not dead else "head after a jmp/ret (padding never runs):")
        print("  need  padded  not-padded")
        for need in range(16):
            p, u = tab[(dead, need, True)], tab[(dead, need, False)]
            if p or u:
                print(f"  {need:4}  {p:6}  {u:10}")
    print("exceptions to 'pad iff need <= 8, or any need after a jmp/ret':")
    for e in examples:
        print("  " + e)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--tu", default="", help="only TUs whose path contains this substring")
    ap.add_argument("--va", help="one function: list every loop head in the game and in ours")
    ap.add_argument("--padrule", action="store_true", help="check the <= 8 padding rule on the game")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "loopcmp.tsv"))
    a = ap.parse_args()

    starts = H.original_function_starts()
    nxt = dict(zip(starts, starts[1:]))
    orig = Xbe(repo_paths.orig("default.xbe"))
    if a.padrule:
        padrule(orig, starts)
        return
    files = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]

    if a.va:
        va = int(a.va, 16)
        tu = next((t for t, d in files.items() if any(int(v, 16) == va for v in d.get("results", {}))), None)
        print(f"{va:#x} {tu} {files.get(tu, {}).get('results', {}).get(f'{va:#010x}', '?') if tu else ''}")
        describe(game_insns(orig, va, nxt.get(va)), "game")
        ours = our_insns(our_build(tu), va) if tu else None
        if ours is None:
            print("  ours: no harness build / symbol not found")
        else:
            describe(ours, "ours")
        return

    rows, n_fn, n_nobuild = [], 0, 0
    for tu, d in sorted(files.items()):
        if a.tu not in tu:
            continue
        bad = [int(v, 16) for v, r in d.get("results", {}).items() if r != "MATCH"]
        if not bad:
            continue
        build = our_build(tu)
        for va in sorted(bad):
            end = nxt.get(va)
            if not end:
                continue
            n_fn += 1
            g = game_insns(orig, va, end)
            o = our_insns(build, va)
            if o is None:
                n_nobuild += 1
                continue
            gu, ou = len(set(unrotated(g))), len(set(unrotated(o)))
            gh, oh = loop_heads(g), loop_heads(o)
            gp = sum(1 for p, _, _ in gh.values() if p)
            op = sum(1 for p, _, _ in oh.values() if p)
            flags = []
            if gu > ou:
                flags.append("ROT")       # the game has unrotated loops that ours rotates
            if op > gp:
                flags.append("PAD")       # ours pads loop heads the game does not
            if gp > op:
                flags.append("NOPAD")     # the game pads heads ours does not
            if not flags:
                continue
            obase = o[0].address
            opads = ",".join(f"+{t - obase:#x}:{p}" for t, (p, _, _) in sorted(oh.items()) if p)
            gpads = ",".join(f"+{t - va:#x}:{p}" for t, (p, _, _) in sorted(gh.items()) if p)
            rows.append((va, end - va, tu, gu, ou, gp, op, " ".join(flags), gpads or "-", opads or "-"))

    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("va\tsize\ttu\tgame_unrot\tours_unrot\tgame_pads\tours_pads\tflags\tgame_pad_heads\tours_pad_heads\n")
        for r in rows:
            f.write(f"{r[0]:#x}\t{r[1]:#x}\t" + "\t".join(str(x) for x in r[2:]) + "\n")
    rot = [r for r in rows if "ROT" in r[7]]
    pad = [r for r in rows if "PAD" in r[7].split()]
    nopad = [r for r in rows if "NOPAD" in r[7]]
    print(f"{n_fn} NONMATCHING functions scanned ({n_nobuild} without a usable harness build)")
    print(f"ROT   (game has more unrotated loops than ours): {len(rot)}")
    for r in rot:
        print(f"  {r[0]:#x} {r[2]} game={r[3]} ours={r[4]}")
    print(f"PAD   (ours pads loop heads the game does not): {len(pad)}   NOPAD (the reverse): {len(nopad)}")
    print("      padding follows the head's offset in the function (code size in front of the loop), not the "
          "loop's shape: fix the code in front of it (--padrule for the game's statistics)")
    print(f"wrote {os.path.relpath(a.out, ROOT)}")


if __name__ == "__main__":
    main()
