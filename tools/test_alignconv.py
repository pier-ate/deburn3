"""Tests for tools/alignconv.py (aligned-frame context of register-param targets). Run: python tools/test_alignconv.py"""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import alignconv as ac  # noqa: E402


class I:
    def __init__(self, mnemonic, op_str=""):
        self.mnemonic, self.op_str = mnemonic, op_str


def test_is_align():
    assert ac.is_align(I("and", "esp, 0xfffffff0"))
    assert ac.is_align(I("and", "esp, 0xfffffff8"))
    assert not ac.is_align(I("and", "esp, 0xfffffffc"))
    assert not ac.is_align(I("and", "eax, 0xfffffff0"))
    assert not ac.is_align(I("sub", "esp, 0x10"))


def test_prologue_aligned_window():
    head = [I("push", "ebp"), I("mov", "ebp, esp"), I("and", "esp, 0xfffffff8"), I("sub", "esp, 0xc")]
    assert ac.prologue_aligned(head)
    late = [I("nop")] * ac.PROLOGUE + [I("and", "esp, 0xfffffff0")]
    assert not ac.prologue_aligned(late)


def test_ancestors_depths():
    # entry -> helper -> target, entry -> target (depth 1 wins), other -> helper
    callers_of = {3: {2, 1}, 2: {1, 4}}
    assert ac.ancestors(3, callers_of) == {1: 1, 2: 1, 4: 2}
    # cycles terminate and never list the target itself
    assert ac.ancestors(5, {5: {6}, 6: {5}}) == {6: 1}


if __name__ == "__main__":
    for k, f in list(globals().items()):
        if k.startswith("test_"):
            f()
    print("ok")
