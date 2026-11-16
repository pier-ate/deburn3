"""Tests for tools/gap3.py (esc679): python tools/test_gap3.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gap3  # noqa: E402

COPIES = {"CNetSession::FindSlot": "0x000FE590", "FindSlot": "0x000FE590"}


def cls(helper_row, rows):
    return gap3.classify(helper_row.split(" ")[0], helper_row, rows, COPIES)[0]


class Gap3(unittest.TestCase):
    def test_parts(self):
        self.assertEqual(gap3.parts("?SendRumble@CInput@@QAEXH@Z"), ("CInput", "SendRumble"))
        self.assertEqual(gap3.parts("?ChangeState@@YAXPAVCStateMachine@@_KH@Z"), ("", "ChangeState"))
        self.assertEqual(gap3.parts("??XCVec4@@QAE?AU0@M@Z"), ("CVec4", "?X"))

    def test_inline_a(self):
        row = "?SendRumble@CInput@@QAEXH@Z ours 1 game 0"
        rows = [("5", "ours calls ?SendRumble@CInput@@QAEXH@Z where the game calls ?SetLargeMotor@CXInputPad@@QAEXM@Z (1x)"),
                ("3+", row), ("3-", "?SetLargeMotor@CXInputPad@@QAEXM@Z ours 0 game 1")]
        self.assertEqual(cls(row, rows), "INLINE-a")

    def test_inline_b(self):
        row = "?FindSlot@CNetSession@@QAEPAUSNetSlot@@H@Z ours 1 game 0"
        self.assertEqual(cls(row, [("3+", row)]), "INLINE-b")

    def test_wrapper(self):
        row = "?Func_1204C0@CPlayerCar@@QAEXM@Z ours 1 game 0"
        rows = [("3+", row), ("3-", "?Func_1204C0@CVehicle@@QAEXM@Z ours 0 game 1")]
        self.assertEqual(cls(row, rows), "WRAPPER")

    def test_naming(self):
        row = "?Select@CGearbox@@QAEHMMMM@Z ours 1 game 0"
        rows = [("5", "ours calls ?Select@CGearbox@@QAEHMMMM@Z where the game calls _f_00121b50 (1x)"),
                ("3+", row), ("3-", "_f_00121b50 ours 0 game 1")]
        self.assertEqual(cls(row, rows), "NAMING")

    def test_twin(self):
        row = "?GetQuatOf@@YAXAAUCVec4@@ABUCMatrix@@@Z ours 1 game 0"
        rows = [("5", "ours calls ?GetQuatOf@@YAXAAUCVec4@@ABUCMatrix@@@Z where the game calls ?GetQuat@CMatrix@@QBEXAAUCVec4@@@Z (1x)"),
                ("3+", row), ("3-", "?GetQuat@CMatrix@@QBEXAAUCVec4@@@Z ours 0 game 1")]
        self.assertEqual(cls(row, rows), "TWIN")

    def test_tail(self):
        row = "?Func_18D790@CModelSlot1@@QAEXXZ ours 1 game 0"
        rows = [("conv", "lost=- game regs[ecx(fwd 0x18d790)] stack[-] tail-jmp  (0x5 bytes) | ours regs[ecx] stack[-] ret"),
                ("3+", row)]
        self.assertEqual(cls(row, rows), "TAIL")
        row = "?Fixup@CPackedTexture@@QAEXXZ ours 4 game 3"
        self.assertEqual(cls(row, [("3+", row)]), "TAIL")


if __name__ == "__main__":
    unittest.main()
