"""Calling-convention verdict for tools/harness.py --show (and anything else holding a harness build).

For each target and each direct callee of it that has a game address, compare the original's convention with our
harness build's (convprobe.analyse + standinaudit.conv_diff: the same comparison as `standinaudit.py --conv`, here
for one build, without the stand-in name lookup). A callee's game address comes from the aligned instruction
listing: our `call` paired with the game's `call` at the same place (difflib over the mnemonic sequences, as the
harness diff aligns them), so no declaration or comment has to name it.

Lines (none of them starts with an address, so the harness status-line parsers ignore them):
    conv target 0x00119c00 ?Func_119C00@CVehicle@@QAEXXZ: SAME  game regs[eax] ... | ours regs[eax] ...
    conv callee 0x00119b00 ?Foo@@YAXXZ: DIFF(regs)  game ... | ours ...
    conv verdict: conventions differ: fix the driver/stand-in first (0x119b00 Foo)
"""
import difflib
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

UNRES_LO, UNRES_HI = 0x10000000, 0x10001000      # /FORCE:UNRESOLVED references land at the image base


def call_target(ins):
    """Immediate target of a direct call, else None."""
    if ins.mnemonic != "call" or not ins.op_str.startswith("0x"):
        return None
    try:
        return int(ins.op_str, 16)
    except ValueError:
        return None


def paired_calls(orig_ins, new_ins):
    """[(game callee va, our callee va)] for direct calls at aligned positions (first pairing per game callee).
    esc606: when both sides make the same number of direct calls, pair them by order instead: the mnemonic
    alignment can shift a call row by one when pushes move around it (AmbientSlotStartHorn 0x148080 paired the
    game's FindSound 0x1C9E50 with our NextHornSoundId and the CgsSoundParams ctor with our FindSound)."""
    gcalls = [t for t in (call_target(i) for i in orig_ins) if t is not None]
    ncalls = [t for t in (call_target(i) for i in new_ins) if t is not None]
    if gcalls and len(gcalls) == len(ncalls):
        out, seen = [], set()
        for g, n in zip(gcalls, ncalls):
            if g not in seen:
                seen.add(g)
                out.append((g, n))
        return out
    sm = difflib.SequenceMatcher(None, [i.mnemonic for i in orig_ins], [i.mnemonic for i in new_ins], autojunk=False)
    out, seen = [], set()
    for op, a0, a1, b0, b1 in sm.get_opcodes():
        if op not in ("equal", "replace"):
            continue
        for i, j in zip(range(a0, a1), range(b0, b1)):
            g, n = call_target(orig_ins[i]), call_target(new_ins[j])
            if g is not None and n is not None and g not in seen:
                seen.add(g)
                out.append((g, n))
    return out


def in_game(va, regions):
    return any(lo <= va < hi for lo, hi in regions)


def classify(gconv, nconv, conv_diff, convprobe):
    """'SAME', 'DIFF(<parts>)' or 'NOCODE'."""
    if not gconv or not nconv:
        return "NOCODE"
    d = conv_diff(gconv, nconv, convprobe)
    if d == "nocode":
        return "NOCODE"
    return "DIFF(" + d + ")" if d else "SAME"


def verdict(rows, skipped=0):
    """The closing line for rows of (kind, va, name, status, game, ours). DIFF(stack?) alone (a caller-pop
    stand-in reading fewer slots than the game) is weak evidence and does not count."""
    bad = [f"{va:#x} {name}" for kind, va, name, st, _, _ in rows
           if (st.startswith("DIFF") and "stack?" != st[5:-1]) or st == "UNRES-REGS"]
    if bad:
        more = f", +{len(bad) - 8} more" if len(bad) > 8 else ""
        return "conv verdict: conventions differ: fix the driver/stand-in first (" + ", ".join(bad[:8]) + more + ")"
    return "conv verdict: conventions agree: work on the code" + (
        f" ({skipped} differing targets not analysed)" if skipped else "")


class Checker:
    """Holds the XBE image and one harness DLL image; lines() per target."""

    def __init__(self, orig_xbe, orig_starts, dll, mapf):
        import convprobe
        import standinaudit
        import harness as H
        self.cp, self.sa, self.H = convprobe, standinaudit, H
        self.oimg = convprobe.Image(orig_xbe.read_va, orig_starts, {}, 0x11000, 0x2CC200, robust=True)
        if standinaudit._OIMG is None:
            standinaudit._OIMG = self.oimg          # conv_diff follows forwarding chains through it
        self.nimg, syms = convprobe.dll_image(dll, mapf)
        self.spent, self.skipped = 0.0, 0
        self.names = {}
        for s, v in syms.items():
            self.names.setdefault(v, s)

    BUDGET = 1.5        # seconds of analysis per harness run (--show must stay cheap; --only VA for the rest)

    def rows(self, va, sva, orig_ins, new_ins, matched=False):
        """[(kind, game va, our name, status, game conv text, our conv text)] for the target and its callees.
        A MATCH target is not analysed (its call sites match, so do the conventions that shape them); past the
        time budget a target is counted in self.skipped instead."""
        import time
        cp = self.cp
        out = []
        if matched:
            return [("target", va, self.names.get(sva, f"{sva:#x}"), "MATCH", "-", "-")]
        if self.spent > self.BUDGET:
            self.skipped += 1
            return []
        t0 = time.time()
        try:
            return self._rows(va, sva, orig_ins, new_ins, out)
        finally:
            self.spent += time.time() - t0

    def _rows(self, va, sva, orig_ins, new_ins, out):
        cp = self.cp

        def one(kind, g, n):
            try:
                gc, nc = cp.analyse(self.oimg, g), cp.analyse(self.nimg, n)
            except Exception as e:  # noqa: BLE001 - a probe failure must never break --show
                out.append((kind, g, self.names.get(n, f"{n:#x}"), "ERR", str(e)[:40], ""))
                return
            out.append((kind, g, self.names.get(n, f"{n:#x}"), classify(gc, nc, self.sa.conv_diff, cp),
                        cp.fmt_conv(gc), cp.fmt_conv(nc)))
        one("target", va, sva)
        for g, n in paired_calls(orig_ins, new_ins):
            if not in_game(g, self.H.LTCG_REGIONS):
                continue                    # library/RW/CRT callees keep their declared conventions
            if UNRES_LO <= n < UNRES_HI or not self.nimg.lo <= n < self.nimg.hi:
                try:
                    gc = cp.analyse(self.oimg, g)
                except Exception:  # noqa: BLE001
                    gc = None
                # an opaque call is a cdecl call: it differs when the game's callee takes register arguments
                # (tools/unresaudit.py: defining the callee helps only then, or for a leaf)
                st = "UNRES-REGS" if gc and (gc["reg_in"] or gc["xmm_in"]) else "UNRES"
                out.append(("callee", g, "(unresolved)", st, cp.fmt_conv(gc), "opaque cdecl call (/FORCE:UNRESOLVED)"))
                continue
            one("callee", g, n)
        return out


def format_rows(rows, skipped=0):
    out = [f"conv {kind:6} {g:#010x} {name}: {st:12}" + (f" game {gt} | ours {nt}" if st != "MATCH" else "")
           for kind, g, name, st, gt, nt in rows]
    if skipped:
        out.append(f"conv {skipped} differing targets not analysed (time budget {Checker.BUDGET} s; use --only VA)")
    return out
