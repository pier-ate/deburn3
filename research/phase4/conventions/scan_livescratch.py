"""How often does code keep a value in ECX/EDX live across a direct call (relying on the callee not
clobbering it)? Counts call sites where ECX/EDX is read after the call before being written, within
the same straight-line run. Works on the XBE (default) or a harness DLL build (dll map)."""
import os, sys, collections
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import convprobe as cp
from capstone import x86


def scan(img, funcs, limit_regions=None):
    hits, total = collections.Counter(), 0
    examples = []
    for f in funcs:
        ins = img.func(f)
        for k, i in enumerate(ins):
            if i.mnemonic != "call" or i.operands[0].type != x86.X86_OP_IMM:
                continue
            t = i.operands[0].imm
            if t == f or not (img.lo <= t < img.hi):
                continue
            total += 1
            for j in range(k + 1, min(k + 12, len(ins))):
                x = ins[j]
                if x.mnemonic.startswith("j") or x.mnemonic in ("call", "ret"):
                    break
                rd, wr = cp.regs_rw(x)
                live = [r for r in ("ecx", "edx") if r in rd]
                if live:
                    hits[live[0]] += 1
                    if len(examples) < 12:
                        examples.append((hex(i.address), hex(t), f"{x.mnemonic} {x.op_str}"))
                    break
                if {"ecx", "edx"} <= wr:
                    break
    return total, hits, examples


if __name__ == "__main__":
    img = cp.xbe_image()
    funcs = [v for v in img.starts if 0x11000 <= v < 0x1CF05E]
    total, hits, ex = scan(img, funcs)
    print("game: direct calls", total, "ECX/EDX read after call before write:", dict(hits))
    for e in ex:
        print("  ", e)
