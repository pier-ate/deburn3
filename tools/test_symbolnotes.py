"""Tests of tools/symbolnotes.py: python tools/test_symbolnotes.py"""
import unittest

import symbolnotes as sn

FUNCTIONS = {0x1000: "ai/a.cpp", 0x2000: "renderware/b.c"}


class Notes(unittest.TestCase):
    def check(self, old, new):
        self.assertEqual(sn.clean_note(old), new)

    def test_whole_notes(self):
        for note in ("NONMATCHING", "NONMATCHING regalloc", "NONMATCHING: 6 insns scheduling", "NONMATCHING (register schedule)",
                     "not decompiled", "not yet decompiled", "stand-in only", "near match", "near match: src/dst load order", "MATCH",
                     "matched in harness", "not decompiled (stand-in only)", "nonmatching", "convention differs"):
            self.check(note, "")

    def test_the_rest_stays(self):
        self.check("called by 0x28E50; not decompiled", "called by 0x28E50")
        self.check("qsort callback; NONMATCHING (block layout)", "qsort callback")
        self.check("NONMATCHING; plain twin of the header inline", "plain twin of the header inline")
        self.check("stand-in only; clobbers eax ecx edx", "clobbers eax ecx edx")
        self.check("random bank path pick (NONMATCHING)", "random bank path pick")
        self.check("callee of 0x1653A0 (src/fx/crashtags.cpp, not decompiled)", "callee of 0x1653A0 (src/fx/crashtags.cpp)")
        self.check("src/eaonline/tagfield.cpp MATCH", "src/eaonline/tagfield.cpp")
        self.check("NONMATCHING one smoothing pass over key tangents", "one smoothing pass over key tangents")
        self.check('"0x47C bytes, not decompiled"', '"0x47C bytes"')

    def test_unrelated_words_stay(self):
        for note in ("next goal slot with matching goal car key", "whose +0x28 key matches (0 = none)", "member form matches (esc562); x",
                     "clears dir block when pose/model offset sign differs", "decompiled in src/render/lensflare.cpp; y", "MMX inline asm",
                     '"sprintf(""%s%s%s"",dir,ext)"', "applies the 0x41CFEC rewrite rules {match,mask,replace}"):
            self.check(note, note)


class Rows(unittest.TestCase):
    def test_confidence(self):
        self.assertEqual(sn.clean_row("0x00001000,F,func,cdecl,nonmatching,p1,not decompiled", FUNCTIONS), "0x00001000,F,func,cdecl,matched,p1,")
        self.assertEqual(sn.clean_row("0x00001000,F,func,cdecl,guess,p1,not decompiled", FUNCTIONS), "0x00001000,F,func,cdecl,guess,p1,")
        self.assertEqual(sn.clean_row("0x00002000,F,func,cdecl,guess,p1,x", FUNCTIONS), "0x00002000,F,func,cdecl,guess,p1,x")
        for row in ("0x00003000,F,func,cdecl,guess,p1,not decompiled", "address,name,kind,convention,confidence,source,notes"):
            self.assertEqual(sn.clean_row(row, FUNCTIONS), row)

    def test_quotes_and_unquoted_commas(self):
        self.assertEqual(sn.clean_row('0x1000,F,func,"a, b",low,p1,"x, y; not decompiled"', FUNCTIONS), '0x1000,F,func,"a, b",low,p1,"x, y"')
        self.assertEqual(sn.clean_row("0x1000,F,func,this(a,b),low,p1,x, not decompiled", FUNCTIONS), "0x1000,F,func,this(a,b),low,p1,x")
        self.assertEqual(sn.clean_row("0x1000,F,func,cdecl,odd,p1,x", FUNCTIONS), "0x1000,F,func,cdecl,odd,p1,x")

    def test_line_ends_and_second_run(self):
        text = "0x1000,F,func,,low,p,NONMATCHING\r\n0x3000,G,func,,low,p,z\n0x1000,F,func,,low,p,z"
        new, changes = sn.clean_file(text, FUNCTIONS)
        self.assertEqual(new, "0x1000,F,func,,low,p,\r\n0x3000,G,func,,low,p,z\n0x1000,F,func,,low,p,z")
        self.assertEqual(len(changes), 1)
        self.assertEqual(sn.clean_file(new, FUNCTIONS), (new, []))


if __name__ == "__main__":
    unittest.main()
