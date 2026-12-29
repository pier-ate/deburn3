"""python tools/test_numbernames.py"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numbernames as n  # noqa: E402

os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

assert n.name_id("SELECT") == 0xB701A7E2A9E00000 and n.id_name(0x53706B33CF000000).rstrip() == "BACK"
assert n.id_name(n.name_id("S_PCINGAME__")) == "S_PCINGAME__"

NAMES = n.constants(["enum { TEXT_A = 0x100, TEXT_B, /* no */ TEXT_LOW = 0x15 };\nenum EPhase { PHASE_START, PHASE_END, PHASE_FADE_IN };  // x\n#define SOUND_SELECT 0xB701A7E2A9E00000ui64\n",
                     "const unsigned __int64 kMenuStateGame = 0x94413EDB6B01A028ui64;   // y\nenum { DRIVERKIND_NONE, DRIVERKIND_LOCAL };\nenum { ONLINETYPE_RACE, ONLINETYPE_X = 5, OTHER = 7 };"])
assert NAMES == {"TEXT_A": 0x100, "TEXT_B": 0x101, "TEXT_LOW": 0x15, "PHASE_START": 0, "PHASE_END": 1, "PHASE_FADE_IN": 2, "SOUND_SELECT": 0xB701A7E2A9E00000,
                 "kMenuStateGame": 0x94413EDB6B01A028, "DRIVERKIND_NONE": 0, "DRIVERKIND_LOCAL": 1, "ONLINETYPE_RACE": 0, "ONLINETYPE_X": 5}
L = n.Lists(NAMES)


def new(t, want):
    got = n.rewrite(t, L)[0]
    assert got == want, got
    assert n.same(t, got, NAMES) is None, n.same(t, got, NAMES)


# texts
new("p = b->strings[0x100]; q = b->strings[0x404 / 4]; r = b->strings[21];", "p = b->strings[TEXT_A]; q = b->strings[TEXT_B]; r = b->strings[TEXT_LOW];")
new("p = b->strings[0x100 + i]; q = b->strings[k ? 0x101 : 0x100]; r = b->strings[i + 0x15];", "p = b->strings[TEXT_A + i]; q = b->strings[k ? TEXT_B : TEXT_A]; r = b->strings[i + 0x15];")
new("p = b->strings[t[0x100]]; q = b->strings[x == 0x100]; r = b->strings[f(0x100)];", "p = b->strings[t[0x100]]; q = b->strings[x == 0x100]; r = b->strings[f(0x100)];")
new("WStrNCpy(buf, BarText(0x100), 0x100);  // 0x100", "WStrNCpy(buf, BarText(TEXT_A), 0x100);  // 0x100")
new("g.m_error.Show(0x100, 0x101, 2); w.Show(0x100, 0x101);", "g.m_error.Show(TEXT_A, TEXT_B, 2); w.Show(0x100, 0x101);")
new("textId = (a == 0x100) ? i + 0x100 : 0x101; size = 0x100;", "textId = (a == 0x100) ? i + TEXT_A : TEXT_B; size = 0x100;")
new("if (textId != 0x100 && n > 0x100) s->m_titleId = 0x101;", "if (textId != TEXT_A && n > 0x100) s->m_titleId = TEXT_B;")
new("int text;\ntext = 0x100;", "int text;\ntext = TEXT_A;")
new("char *text = p;\nif (*text == 0x100) text = 0x100;", "char *text = p;\nif (*text == 0x100) text = 0x100;")
new("int FeTextIdForBit(int bit)\n{\n    if (bit == 0x100) return 0x100;\n    return 0x101;\n}\nint Other()\n{\n    return 0x100;\n}\n",
    "int FeTextIdForBit(int bit)\n{\n    if (bit == 0x100) return TEXT_A;\n    return TEXT_B;\n}\nint Other()\n{\n    return 0x100;\n}\n")
new("const int kRankText[3] = { 0x100, 0x101 };", "const int kRankText[3] = { TEXT_A, TEXT_B };")
assert n.rewrite("b->strings[0x222];", L)[2] == {"text 0x222": 1}

# ids: a constant with a place of its own stays
new("g_sfx.Play(b, 0xB701A7E2A9E00000ui64, 1.0f);\nconst CgsID kA = 0xB701A7E2A9E00000ui64;  // 0x0039CB28\nflow->SetState(0x94413EDB6B01A028ui64, 0);",
    "g_sfx.Play(b, SOUND_SELECT, 1.0f);\nconst CgsID kA = 0xB701A7E2A9E00000ui64;  // 0x0039CB28\nflow->SetState(kMenuStateGame, 0);")

# members; a file without the header keeps its number
new("if (g_frontEndShared.m_phase == 2 || m_phase == 2) g_frontEndShared.m_phase = 1;",
    "if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_FADE_IN || m_phase == 2) g_frontEndShared.m_phase = CFrontEndShared::PHASE_END;")
new("switch (g_frontEndShared.m_phase) {\ncase 0:\n    switch (x) { case 1: y(); }\ncase 1: case 9:\n}",
    "switch (g_frontEndShared.m_phase) {\ncase CFrontEndShared::PHASE_START:\n    switch (x) { case 1: y(); }\ncase CFrontEndShared::PHASE_END: case 9:\n}")
new("if (c->m_driverKind == 1 && t->m_car->m_driverKind != 0 && m_driverKind == 1) g.m_driverKind = 1.0f;",
    "if (c->m_driverKind == DRIVERKIND_LOCAL && t->m_car->m_driverKind != DRIVERKIND_NONE && m_driverKind == DRIVERKIND_LOCAL) g.m_driverKind = 1.0f;")
new("x = mode->GetOnlineGameModeType() == 5 ? 1 : 0;", "x = mode->GetOnlineGameModeType() == ONLINETYPE_X ? 1 : 0;")
assert n.rewrite("c->m_driverKind = 1;", L, lambda h: None if h == "vehicle/driverkind.h" else 0)[0] == "c->m_driverKind = 1;"
assert n.rewrite("c->m_driverKind = 1; c->m_driverKind = 1;", L, lambda h: 20)[0] == "c->m_driverKind = 1; c->m_driverKind = DRIVERKIND_LOCAL;"        # the #include stands between
assert n.early("x = TEXT_A;", NAMES, lambda h: 20) == ["TEXT_A"] and not n.early("x = TEXT_A;  // y", NAMES, lambda h: 0)

# the proof sees another number, another name, another comment
assert n.same("b->strings[0x100];", "b->strings[TEXT_B];", NAMES)
assert n.same("a = 1;  // x", "a = 1;  // y", NAMES) and n.same("a = 1;", "a = 1; b;", NAMES) and n.same("x[0x10 / 4]", "x[4]", NAMES)
assert n.same("a = 010;", "a = 8;", NAMES) is None

# the shared lists themselves: no number twice, no name of a sound that its id does not spell
real = n.constants(n.read(os.path.join("include", h)) for h in n.HEADERS)
texts = [v for k, v in real.items() if k.startswith("TEXT_")]
assert len(texts) == len(set(texts)) and texts == sorted(texts) and max(texts) == 0xF90, "TEXT_ out of order or doubled"
for k, v in real.items():
    if k.startswith("SOUND_"):
        assert n.id_name(v).rstrip(" _") == k[6:], k
t = n.read("include/core/textids.h")
assert not re.search(r"TEXT_\w+\s*,", t), "every text gets its number written down"
print("ok:", len(texts), "texts,", sum(k.startswith("SOUND_") for k in real), "sounds")
