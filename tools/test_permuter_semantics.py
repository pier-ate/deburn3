"""Tests for the permuter's semantic guard (esc587, tools/permuter_core/semantics.py) and the --gen mix fallback.

python -m pytest tools/test_permuter_semantics.py, or run directly. The functions are hand-assembled x86 at 0x500;
symbols A (0x1000), B (0x2000), groups (0x3000, 8-byte entries), g_screen (0x4000).
"""
import os
import random
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import capstone  # noqa: E402

from permuter_core import semantics  # noqa: E402
from permuter_core.search import Options, Search, Adapter, BuildFailed  # noqa: E402

VA = 0x500
SYMS = {"A": 0x1000, "B": 0x2000, "groups": 0x3000, "g_screen": 0x4000, "f": VA}
LO, HI = 0x100, 0x10000
_md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_md.detail = True


class Asm:
    """A tiny assembler for the shapes the tests need (rel32 calls/jumps resolved against labels)."""

    def __init__(self):
        self.parts, self.labels, self.fix = [], {}, []

    def here(self):
        return VA + sum(len(p) for p in self.parts)

    def raw(self, b):
        self.parts.append(bytes(b))
        return self

    def call(self, target):
        rel = SYMS[target] - (self.here() + 5)
        return self.raw(b"\xE8" + struct.pack("<i", rel))

    def jcc(self, cc, label):           # 0F 8x rel32
        self.fix.append((len(self.parts), label, 6))
        return self.raw(bytes([0x0F, cc, 0, 0, 0, 0]))

    def jmp(self, label):
        self.fix.append((len(self.parts), label, 5))
        return self.raw(b"\xE9\0\0\0\0")

    def label(self, name):
        self.labels[name] = self.here()
        return self

    def ret(self):
        return self.raw(b"\xC3")

    def insns(self):
        for k, label, n in self.fix:
            at = VA + sum(len(p) for p in self.parts[:k])
            rel = self.labels[label] - (at + n)
            p = self.parts[k]
            self.parts[k] = p[:n - 4] + struct.pack("<i", rel)
        code = b"".join(self.parts)
        return list(_md.disasm(code, VA))


def sig(asm, warnings=None):
    return semantics.signature(asm.insns(), semantics.resolver(SYMS), LO, HI, warnings)


def test_call_swap_rejected():
    """esc585 0x154800: the permuter's raw best called Func_1543B0 before Func_154460 (call targets are masked)."""
    base = sig(Asm().call("A").call("B").ret())
    swapped = sig(Asm().call("B").call("A").ret())
    v = semantics.compare(base, swapped)
    assert v and v[0] == "reject" and v[1] == "call-order", v
    assert semantics.compare(base, sig(Asm().call("A").call("B").ret())) is None


def test_branch_layout_flip_is_not_a_reorder():
    """`if (x) A(); else B();` laid out either way: the calls are on exclusive paths, so no order relation."""
    a_first = Asm().raw(b"\x85\xC0").jcc(0x84, "else").call("A").jmp("end").label("else").call("B").label("end").ret()
    b_first = Asm().raw(b"\x85\xC0").jcc(0x85, "else").call("B").jmp("end").label("else").call("A").label("end").ret()
    assert semantics.compare(sig(a_first), sig(b_first)) is None


def test_dropped_high_word_rejected():
    """esc582 0xE2780: `id = groups[id][0] & 0xFFFFFFFF` dropped the high word's load (groups+4)."""
    # mov eax, [ecx*8+0x3000]; mov edx, [ecx*8+0x3004]; push edx; push eax; call A; ret
    base = sig(Asm().raw(b"\x8B\x04\xCD\x00\x30\x00\x00").raw(b"\x8B\x14\xCD\x04\x30\x00\x00")
               .raw(b"\x52\x50").call("A").ret())
    # mov eax, [ecx*8+0x3000]; xor edx, edx; push edx; push eax; call A; ret
    dropped = sig(Asm().raw(b"\x8B\x04\xCD\x00\x30\x00\x00").raw(b"\x31\xD2").raw(b"\x52\x50").call("A").ret())
    v = semantics.compare(base, dropped)
    assert v and v[0] == "reject" and v[1] == "data-offset", v


def test_new_global_test_rejected():
    """esc585 0x89DC0: the variant added a `g_feCurrentScreen` test."""
    base = sig(Asm().call("A").ret())
    # cmp dword [0x4000], 0; je end; call A; end: ret
    added = sig(Asm().raw(b"\x83\x3D\x00\x40\x00\x00\x00").jcc(0x84, "end").call("A").label("end").ret())
    v = semantics.compare(base, added)
    assert v and v[0] == "reject" and v[1] == "new-data", v


def test_new_read_of_a_stored_global_rejected():
    """0x89DC0's base stores g_feCurrentScreen; the variant also tested it: same symbol and offset, a new read."""
    store = b"\xC7\x05\x00\x40\x00\x00\x01\x00\x00\x00"           # mov dword [0x4000], 1
    base = sig(Asm().raw(store).call("A").ret())
    tested = sig(Asm().raw(store).call("A").raw(b"\x83\x3D\x00\x40\x00\x00\x00").jcc(0x84, "end").call("B")
                 .label("end").ret())
    v = semantics.compare(base, tested)
    # (B is a new callee too, so it is the flip rule's flag; without the call the read is rejected)
    assert v and v[0] == "flag", v
    tested = sig(Asm().raw(store).call("A").raw(b"\x83\x3D\x00\x40\x00\x00\x00").ret())
    v = semantics.compare(base, tested)
    assert v and v[0] == "reject" and v[1] == "data-read", v
    v = semantics.compare(base, sig(Asm().call("A").raw(b"\xA1\x00\x40\x00\x00").ret()))   # mov eax, [0x4000]
    assert v and v[0] == "reject" and v[1] == "data-store", v


def test_inline_flip_only_flagged():
    """A call replaced by an inlined body (new data with it) is not provably wrong: flagged, not rejected."""
    base = sig(Asm().call("A").call("B").ret())
    inlined = sig(Asm().raw(b"\x83\x3D\x00\x40\x00\x00\x00").call("B").ret())
    v = semantics.compare(base, inlined)
    assert v and v[0] == "flag" and v[1] == "callee-set", v


def test_uninitialised_read_rejected():
    log = ("x.cpp\nGenerating code\nC:\\w\\w0\\musicplayer.cpp(41) : warning C4701: local variable 'car' may be used "
           "without having been initialized\nC:\\w\\w0\\musicplayer.cpp(400) : warning C4700: local 'q'\n"
           "C:\\inc\\other.h(41) : warning C4701: local variable 'z'\nFinished generating code\n")
    w = semantics.uninit_warnings(log, "musicplayer.cpp", 30, 60)
    assert w == {"C4701": 1}, w
    base = sig(Asm().call("A").ret())
    v = semantics.compare(base, sig(Asm().call("A").ret(), w))
    assert v and v[0] == "reject" and v[1] == "uninit", v


# ---- esc614: access widths ----------------------------------------------------------------------------------

def test_pointer_member_read_as_byte_rejected():
    """esc611 0x26C20: `((char *)session)[0x1BC]` read the mode pointer as a byte (6 against the start body's 7)."""
    # mov edx, [g_screen]; mov ecx, [edx+0x1BC]; mov eax, [ecx]; call A; ret
    base = sig(Asm().raw(b"\x8B\x15\x00\x40\x00\x00").raw(b"\x8B\x8A\xBC\x01\x00\x00").raw(b"\x8B\x01")
               .call("A").ret())
    # mov eax, [g_screen]; movsx ecx, byte [eax+0x1BC]; mov eax, [ecx]; call A; ret
    byte = sig(Asm().raw(b"\xA1\x00\x40\x00\x00").raw(b"\x0F\xBE\x88\xBC\x01\x00\x00").raw(b"\x8B\x01")
               .call("A").ret())
    v = semantics.compare(base, byte)
    assert v and v[0] == "reject" and v[1] == "width", v
    # the same read as another register (register allocation only) passes
    other_reg = sig(Asm().raw(b"\xA1\x00\x40\x00\x00").raw(b"\x8B\x88\xBC\x01\x00\x00").raw(b"\x8B\x01")
                    .call("A").ret())
    assert semantics.compare(base, other_reg) is None


def test_signedness_flip_rejected():
    """movsx -> movzx of one byte field: `char` became `unsigned char`."""
    base = sig(Asm().raw(b"\x0F\xBE\x88\xBC\x01\x00\x00").call("A").ret())     # movsx ecx, byte [eax+0x1BC]
    flip = sig(Asm().raw(b"\x0F\xB6\x88\xBC\x01\x00\x00").call("A").ret())     # movzx ecx, byte [eax+0x1BC]
    v = semantics.compare(base, flip)
    assert v and v[0] == "reject" and v[1] == "width-type", v
    plain = sig(Asm().raw(b"\x8A\x88\xBC\x01\x00\x00").call("A").ret())        # mov cl, [eax+0x1BC]: neutral
    assert semantics.compare(base, plain) is None


def test_store_truncation_rejected():
    """A `(char)` added on a stored field: a dword store became a byte store at the same displacement."""
    base = sig(Asm().raw(b"\x89\x50\x14").call("A").ret())                     # mov [eax+0x14], edx
    trunc = sig(Asm().raw(b"\x88\x50\x14").call("A").ret())                    # mov [eax+0x14], dl
    v = semantics.compare(base, trunc)
    assert v and v[0] == "reject" and v[1] == "width", v


def test_harmless_reorder_passes():
    """Two independent field stores in the other order, through other registers."""
    # mov eax, [ecx+8]; mov dword [eax+0x10], 0; mov byte [eax+0x14], 1; call A; ret
    base = sig(Asm().raw(b"\x8B\x41\x08").raw(b"\xC7\x40\x10\x00\x00\x00\x00").raw(b"\xC6\x40\x14\x01")
               .call("A").ret())
    # mov edx, [ecx+8]; mov byte [edx+0x14], 1; mov dword [edx+0x10], 0; call A; ret
    reorder = sig(Asm().raw(b"\x8B\x51\x08").raw(b"\xC6\x42\x14\x01").raw(b"\xC7\x42\x10\x00\x00\x00\x00")
                  .call("A").ret())
    assert semantics.compare(base, reorder) is None


def test_harmless_alias_passes():
    """`T *a = p; a->f = 0;`: the alias costs a register copy, the access stays a dword at +0x10."""
    base = sig(Asm().raw(b"\xC7\x41\x10\x00\x00\x00\x00").call("A").ret())     # mov dword [ecx+0x10], 0
    # mov esi, ecx; mov dword [esi+0x10], 0; call A; ret
    alias = sig(Asm().raw(b"\x8B\xF1").raw(b"\xC7\x46\x10\x00\x00\x00\x00").call("A").ret())
    assert semantics.compare(base, alias) is None


def test_rebased_pointer_passes():
    """fx/crashrecorder 0x17AAC0's MATCH: the start body read through a pointer 4 bytes further on, so every displacement of
    the object moved by 4 (the dword at -4/0 and the byte at +4 became 0/+4 and +8)."""
    # mov eax, [esi-4]; mov edx, [esi]; mov cl, [esi+4]; call A; ret
    base = sig(Asm().raw(b"\x8B\x46\xFC").raw(b"\x8B\x16").raw(b"\x8A\x4E\x04").call("A").ret())
    # mov eax, [esi]; mov edx, [esi+4]; mov cl, [esi+8]; call A; ret
    rebased = sig(Asm().raw(b"\x8B\x06").raw(b"\x8B\x56\x04").raw(b"\x8A\x4E\x08").call("A").ret())
    assert semantics.compare(base, rebased) is None


def test_stack_slots_ignored():
    """Stack slots move with the frame layout: [esp+k] widths are not compared."""
    base = sig(Asm().raw(b"\x8B\x44\x24\x08").call("A").ret())                 # mov eax, [esp+8]
    moved = sig(Asm().raw(b"\x8A\x44\x24\x08").call("A").ret())                # mov al, [esp+8]
    assert semantics.compare(base, moved) is None


def test_register_truncation_flagged():
    """`short t = lane;` on an int: a new movsx from a 16-bit register (dp's randomize_type); movzx from a byte
    register is bool codegen and is not counted."""
    base = sig(Asm().call("A").ret())
    v = semantics.compare(base, sig(Asm().raw(b"\x0F\xBF\xC1").call("A").ret()))      # movsx eax, cx
    assert v and v[0] == "flag" and v[1] == "width-ext", v
    assert semantics.compare(base, sig(Asm().raw(b"\x0F\xB6\xC0").call("A").ret())) is None   # movzx eax, al


def test_old_signature_without_widths():
    """A signature from before esc614 (no widths/exts keys) compares as before."""
    base = sig(Asm().call("A").ret())
    old = {k: v for k, v in base.items() if k not in ("widths", "exts")}
    assert semantics.compare(old, base) is None and semantics.compare(base, old) is None


# ---- search integration -----------------------------------------------------------------------------------

SRC = "int f(int a)\n{\n    A();\n    B();\n    return a;\n}\n"


class FakeAdapter(Adapter):
    """evaluate() 'compiles' by reading the call order off the text: A();B(); -> the base, B();A(); -> swapped."""
    name = "fake"

    def source(self):
        return SRC

    def anchor(self, text):
        return 0

    def evaluate(self, text, workdir, show=False):
        a, b = text.find("A()"), text.find("B()")
        if a < 0 or b < 0:
            raise BuildFailed("no")
        asm = Asm().call("A").call("B").ret() if a < b else Asm().call("B").call("A").ret()
        return (0 if a > b else 5), {}, None, sig(asm)


def test_search_rejects_swapped_variant():
    s = Search(FakeAdapter(), "unused", Options(jobs=1), child=True, text=SRC)
    s.base_sig = FakeAdapter().evaluate(SRC, "")[3]
    swapped = SRC.replace("A();\n    B();", "B();\n    A();")
    assert s.score_text(SRC, "") == 5
    assert s.score_text(swapped, "") is None          # would score 0 (a "MATCH") without the guard
    assert s.delta["sem_rej"] == 1 and s.delta["sem_kinds"] == {"reject call-order": 1}
    assert s.score_text(swapped, "") is None          # deduped as rejected, not rebuilt
    assert s.delta["dups"] == 1


def test_mask_count():
    """esc582 0xE2780: decomp-permuter's add_mask wrote `groups[id][0] & 0xFFFFFFFF` on a 64-bit id."""
    from permuter_core.search import mask_count
    from permuter_core.source import parse_body
    assert mask_count(parse_body("{ id = groups[id][0] & 0xFFFFFFFF; x &= 0xFFui64; y = a & 0x1F; }")) == 2
    assert mask_count(parse_body("{ id = groups[id][0]; p = &q; }")) == 0


class _DryGen:
    def batch(self, job):
        return ["int g() { return 0; }"] * 4, None   # never splices: no definition of f


def test_mix_falls_back_when_dp_builds_nothing():
    """esc585 0x154800: --gen mix fetched dp batch after batch whose every variant was refused before building."""
    s = Search(FakeAdapter(), "unused", Options(jobs=1, gen="mix", dp_fail_batches=3), child=True, text=SRC)
    s.dp = ("dir", dict(function="f", header=""))
    s.dp_gen = _DryGen()
    s.best_pool = [s.root0]
    rng = random.Random(1)
    for _ in range(3):
        assert s.dp_next(rng) is None
    assert s.dp is None and s.dp_fallback_msg and s.delta["dp"]["fallback"] == 1


def test_mix_keeps_dp_when_a_batch_built():
    s = Search(FakeAdapter(), "unused", Options(jobs=1, gen="mix", dp_fail_batches=2), child=True, text=SRC)
    s.dp = ("dir", dict(function="f", header=""))
    s.dp_gen = _DryGen()
    s.best_pool = [s.root0]
    rng = random.Random(1)
    assert s.dp_next(rng) is None                     # batch 1: nothing built
    s.dp_pending = None
    s.dp_gen = type("G", (), {"batch": lambda self, job: (["int f(int a)\n{\n    B();\n    A();\n    return a;\n}\n"], None)})()
    assert s.dp_next(rng) is not None                 # batch 2 yields a tree ...
    s.dp_batch_built = True                           # ... that the worker built
    assert s.dp_next(rng) is None and s.dp is not None and s.dp_dry == 0


def test_worker_not_stuck_on_an_oversized_tree():
    """esc587, the real cause of esc585's --gen mix stall: dp trees (macros expanded) were over the growth cap, and once
    one was the worker's current tree every mutation of it was refused without building, forever."""
    import threading
    from permuter_core.cparse import all_tokens

    class Counting(FakeAdapter):
        def __init__(self):
            self.n = 0

        def evaluate(self, text, workdir, show=False):
            self.n += 1
            if self.n >= 5:
                stop.set()
            return 5, {}, None, None

    stop = threading.Event()
    ad = Counting()
    big = "int f(int a)\n{\n" + "".join(f"    x{k} = a + {k};\n    A();\n" for k in range(8)) + "    return a;\n}\n"
    s = Search(ad, "unused", Options(jobs=1, max_growth=0.0, precheck=False, adapt=False), child=True, text=big)
    s._weights()
    s.best_pool, s.best_score, s.mode, s.last_sync = [s.root0], 5, "search", 1e18
    s.base_tokens = 1
    assert len(all_tokens(s.root0)) > 30 + 10            # the current tree is far over the cap (0 x 1 + 30)
    s.base_sig, s.base_masks, s.orig_score, s.dp, s.pool_ver, s.exiting = None, 0, 5, None, 0, False
    timer = threading.Timer(20.0, stop.set)
    timer.start()
    try:
        s._worker(0, type("Q", (), {"get_nowait": lambda self: (_ for _ in ()).throw(__import__("queue").Empty)})(),
                  type("O", (), {"put": lambda self, m: None})(), stop)
    finally:
        timer.cancel()
    assert ad.n >= 5, ad.n


if __name__ == "__main__":
    for k, fn in list(globals().items()):
        if k.startswith("test_") and callable(fn):
            fn()
            print("ok", k)
