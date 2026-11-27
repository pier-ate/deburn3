#!/usr/bin/env python3
"""(esc681) Final-link losers grouped by the callee whose entry convention differs.

A harness-MATCH function that differs in the whole-program link (tools/ltcgfull.py) often differs only because
one of its callees has another calling convention there (esc680: CGearbox::Select's `this` register explained
three callers, ButtonAPressed's EBX six). tools/fullgap.py prints a `conv` row only for the losers themselves;
this tool probes EVERY annotated function (harness MATCH or not) in the ltcgfull image and in the game, and
then lists, per function whose convention differs (a "root"), the losers that call it directly in the game:

  root      the callee: va, harness state, ltcgfull state, TU, game convention | ours
  losers    harness-MATCH functions that differ in ltcgfull and call the root (game call graph)
  sole      the losers for which this is the ONLY differing callee and whose own convention is the game's:
            fixing the root should be enough for them (the strongest rows)
  self      the root is itself a harness-MATCH loser (its own row counts once)
  basevirt  `slotN k/n`: the game's root takes only ECX and k of its n direct callers are overrides of vtable
            slot N (config/vtable_slots.csv): esc56/esc680's dead base-class virtual. Declare the root as the
            base's own virtual (a real base, or a never-instantiated view class) and call it qualified; no hunt.
            --all-roots lists the candidates no loser calls yet as well.

Roots are ranked by sole, then losers. Losers with no differing callee and the game's own convention are
listed as class `none` in the per-loser table (inline decisions, unresolved CRT/XDK/RW calls, escapes, link
order: see fullgap.py / gap3.py for those). Rows of lowprio TUs (build/lowprio_tus.txt) carry lowprio=1 and are
ranked after the others.

    B3_LTCGFULL_OUT=build/ltcgfull_<name> python tools/convroots.py [--top 40] [--va 0x..] [--all-roots]

Writes build/reports/convroots.tsv (roots) and build/reports/convroots_losers.tsv (per loser: own conv verdict,
score against the game, differing callees). Reads a finished ltcgfull dir and build/progress.json; ~1-2 min,
no compile. A root is a lead, not a verdict: convprobe reads conventions from the callee's body, and a
register it reports can be a late load (esc679 rule 4). Confirm with `dllcmp.py --game --mask` on one loser.
"""
import argparse
import collections
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import convprobe as cp  # noqa: E402
import fullgap  # noqa: E402
import harness  # noqa: E402

ROOT = fullgap.ROOT


def lowprio():
    p = os.path.join(ROOT, "build", "lowprio_tus.txt")
    if not os.path.exists(p):
        return set()
    return {ln.strip().replace("\\", "/") for ln in open(p, encoding="utf-8", errors="replace") if ln.strip()}


def vslots():
    """{function va: set of vtable slot indices} from config/vtable_slots.csv."""
    out = collections.defaultdict(set)
    p = os.path.join(ROOT, "config", "vtable_slots.csv")
    if os.path.exists(p):
        for ln in open(p, encoding="utf-8", errors="replace"):
            c = ln.strip().split(",")
            if len(c) >= 3 and c[0].startswith("0x"):
                out[int(c[2], 16)].add(int(c[1]))
    return out


def base_virtual(game_conv, callers, slots):
    """esc56/esc680 signature of a dead base-class virtual: the game's callee takes only ECX in registers and
    >= 2 of its direct callers are overrides of ONE vtable slot index. Returns e.g. 'slot1 5/5' (callers at that
    slot / all callers) or ''. Pure (tests)."""
    if not game_conv.startswith("regs[ecx]"):
        return ""
    cnt = collections.Counter(s for c in callers for s in slots.get(c, ()))
    if not cnt:
        return ""
    s, n = cnt.most_common(1)[0]
    return f"slot{s} {n}/{len(callers)}" if n >= 2 else ""


def saved_reg_writers(gimg, va, depth=3, _seen=None, src=None):
    """Callee-saved registers (EBX/ESI/EDI/EBP) that a direct callee of the game function `va`, or of the
    functions it calls down to `depth`, leaves changed: __aulldvrm 0x24B1E0 / __alldvrm return the remainder's high
    half in EBX. With `src` (the VAs our source defines) only callees OUTSIDE it count and only source functions are
    followed. In our whole-program link those CRT helpers are unresolved (a call to the image base), so
    convprobe cannot see the write and reads the caller's use of EBX after the call as an EBX parameter (f41b:
    CgsIDToString 0x1AECC0 and its forwarders GetTrackPath 0x1574F0, 0x1513E0, CgsIDToTrimmedString 0x1AED30)."""
    seen = _seen if _seen is not None else set()
    out = set()
    if va in seen or depth < 0:
        return out
    seen.add(va)
    try:
        ins = gimg.func(va)
    except Exception:  # noqa: BLE001
        return out
    for i in ins:
        if i.mnemonic != "call" or not i.operands or i.operands[0].type != cp.x86.X86_OP_IMM:
            continue
        t = i.operands[0].imm
        if not gimg.lo <= t < gimg.hi or t == va:
            continue
        if src is not None and t in src:
            # a function of our source: our link holds its body, convprobe sees its writes there; only follow it
            out |= saved_reg_writers(gimg, t, depth - 1, seen, src)
            continue
        try:
            # not in our link: an unresolved call hides this write. Only a LEAF that never pushes the register
            # counts (__aulldvrm: `mov ebx,[esp+..]`, no save); the CRT's SEH prolog helpers push EBX/EBP for
            # their caller and are no writers
            body = gimg.func(t)
            if not any(x.mnemonic == "call" for x in body):
                out |= (cp.clobbers(gimg, t) & cp.SAVED) - {x.op_str for x in body if x.mnemonic == "push"}
        except Exception:  # noqa: BLE001
            pass
        if src is None:
            out |= saved_reg_writers(gimg, t, depth - 1, seen, src)
    return out


def helper_artefact(g, o, writers):
    """True if our convention `o` differs from the game's `g` only by extra callee-saved GPR inputs that a game
    callee writes (`writers` = saved_reg_writers): the unresolved-CRT-helper artefact, not a real difference.
    Pure (tests)."""
    extra = set(o["reg_in"]) - set(g["reg_in"])
    if not extra or set(g["reg_in"]) - set(o["reg_in"]) or not extra <= set(writers):
        return False
    return cp.same_conv(g, dict(o, reg_in=[r for r in o["reg_in"] if r not in extra]))


def group(diff, losers, callees):
    """Pure core (tests): diff = set of vas whose convention differs, losers = set of loser vas,
    callees = {va: iterable of callee vas}. Returns ({root: set(losers)}, {root: set(sole losers)},
    {loser: sorted roots})."""
    by_root = collections.defaultdict(set)
    sole = collections.defaultdict(set)
    per = {}
    for v in sorted(losers):
        roots = sorted(c for c in set(callees.get(v, ())) if c in diff and c != v)
        per[v] = roots
        for r in roots:
            by_root[r].add(v)
        if len(roots) == 1 and v not in diff:
            sole[roots[0]].add(v)
    return by_root, sole, per


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--json", default=os.path.join(fullgap.D, "ltcgfull.json"))
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "convroots.tsv"))
    ap.add_argument("--top", type=int, default=40)
    ap.add_argument("--va", nargs="+", help="print the losers of these roots")
    ap.add_argument("--all-roots", action="store_true", help="also list differing functions no loser calls")
    a = ap.parse_args(argv)
    ctx = fullgap.Ctx(a.json)
    low = lowprio()
    conv = {}
    artefacts = 0
    srcset = set(ctx.src_va)
    for va, name in ctx.src_va.items():
        try:
            g = cp.analyse(ctx.gimg, va)
            o = cp.analyse(ctx.img, ctx.syms[name])
        except Exception:  # noqa: BLE001
            continue
        if g and o:
            same = cp.same_conv(g, o)
            if not same and set(o["reg_in"]) - set(g["reg_in"]) and \
                    helper_artefact(g, o, saved_reg_writers(ctx.gimg, va, src=srcset)):
                same, artefacts = True, artefacts + 1      # f41d: unresolved __aulldvrm (EBX) and the like
            conv[va] = (same, cp.fmt_conv(g), cp.fmt_conv(o))
    diff = {v for v, c in conv.items() if not c[0]}
    losers = {v for v, (_f, s) in ctx.fst.items() if s == "differs" and ctx.hst.get(v) == "MATCH" and v in ctx.src_va}
    by_root, sole, per = group(diff, losers, ctx.cg)

    def tu(v):
        return ctx.fst.get(v, ("?",))[0]

    def lp(v):
        return int(tu(v).replace("\\", "/") in low)

    def score(v):
        try:
            n = ctx.syms[ctx.src_va[v]]
            i = harness.func_insns(ctx.text[n - ctx.tva:], n, next((s for s in ctx.fstarts if s > n), None))
            oend = next((f for f in ctx.ostarts if f > v), None)
            o = harness.func_insns(harness.orig_code(fullgap._orig(), v, oend), v, oend)
            xb = fullgap._orig()
            return harness.score(o, i, (xb.base, xb.base + xb.hdr["size_image"]), (ctx.base, ctx.base + 0x1000000))
        except Exception:  # noqa: BLE001
            return -1

    roots = set(by_root) | (diff & losers) | (diff if a.all_roots else set())
    order = sorted(roots, key=lambda r: (lp(r), -len(sole[r]), -len(by_root[r]), r))
    slots = vslots()
    bv = {r: base_virtual(conv[r][1].strip(), ctx.callers.get(r, ()), slots) for r in roots}
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("root\tname\ttu\tlowprio\tharness\tltcgfull\tsole\tlosers\tself\tbasevirt\tgame_conv\tours_conv\tloser_vas\n")
        for r in order:
            f.write("\t".join(str(x) for x in (
                hex(r), ctx.src_va[r], tu(r), lp(r), ctx.hst.get(r, "?"), ctx.fst.get(r, ("?", "?"))[1],
                len(sole[r]), len(by_root[r]), int(r in losers), bv[r] or "-", conv[r][1].strip(), conv[r][2].strip(),
                " ".join(("*" if v in sole[r] else "") + hex(v) for v in sorted(by_root[r])))) + "\n")
    lout = a.out.replace(".tsv", "_losers.tsv")
    none = 0
    with open(lout, "w", encoding="utf-8") as f:
        f.write("va\tname\ttu\tlowprio\tscore\town_conv\troots\n")
        for v in sorted(losers, key=lambda v: (lp(v), v)):
            own = "DIFF" if v in diff else ("same" if v in conv else "?")
            if own != "DIFF" and not per[v]:
                none += 1
            f.write("\t".join(str(x) for x in (
                hex(v), ctx.src_va[v], tu(v), lp(v), score(v), own,
                " ".join(hex(r) for r in per[v]) or ("none" if own != "DIFF" else "self"))) + "\n")
    expl = {v for s in by_root.values() for v in s} | (diff & losers)
    print(f"{len(losers)} harness-MATCH losers; {len(diff)} of {len(conv)} probed functions have another convention; "
          f"{len(roots)} roots explain {len(expl)} losers ({sum(len(s) for s in sole.values())} sole), "
          f"{none} have no convention lead -> {a.out}, {lout}")
    if artefacts:
        print(f"{artefacts} functions counted as same: extra callee-saved inputs a game callee writes "
              f"(unresolved CRT helper, e.g. __aulldvrm's EBX)")
    want = {int(v, 16) for v in a.va} if a.va else None
    print("sole losers self lp harness      root")
    for r in order[:a.top] if not want else [r for r in order if r in want]:
        print(f"{len(sole[r]):4} {len(by_root[r]):6} {int(r in losers):4} {lp(r):2} {ctx.hst.get(r, '?'):12} "
              f"{r:#x} {ctx.src_va[r][:50]} ({tu(r)})")
        if bv[r]:
            print(f"       BASE-VIRTUAL? callers are overrides of {bv[r]}: declare it virtual, call it qualified (esc680)")
        print(f"       game {conv[r][1].strip()[:90]}")
        print(f"       ours {conv[r][2].strip()[:90]}")
        if want:
            for v in sorted(by_root[r]):
                print(f"       {'*' if v in sole[r] else ' '} {v:#x} {ctx.src_va[v][:60]} ({tu(v)})")


if __name__ == "__main__":
    main()
