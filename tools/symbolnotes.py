"""Correct rows of config/symbols.csv that still say a function is missing or does not match.

usage: python tools/symbolnotes.py              dry run: the numbers and a sample of the changed rows (--all: every one)
       python tools/symbolnotes.py --apply      write the file

Only rows whose address has a `// FUNCTION:` line in src/ are changed, as every one of those functions matches now:
- a confidence that says the code does not match (STATUS) becomes `matched`. Words like `guess` and `likely` say how sure the name is: they stay;
- the phrases of REMOVE are cut out of the note ("not decompiled", "stand-in only", "NONMATCHING regalloc", "near match", "MATCH").
Everything else in a note stays. The text is changed in place, so line ends, quotes and rows with unquoted commas stay as they are.
Tests: tools/test_symbolnotes.py."""
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CSV = ROOT / "config" / "symbols.csv"
FIELD = re.compile(r'"(?:[^"]|"")*"|[^,\r\n]*')
CONFIDENCE = {"matched", "likely", "medium", "med", "low", "guess", "high", "ps2-high", "nonmatching", "confirmed", "unverified",
              "tentative", "unknown", "unmatched", "none", "stub", "approx"}
STATUS = {"nonmatching", "unmatched", "stub"}       # about the code; the others say how sure the name is

# What may follow NONMATCHING as its reason. Other words after it say what the function does and stay.
REASON = (r"(?:(?:[:,]? *(?:\d+|\+4|one|only|last|loop|block|stack|store|item|copy|only|head|tail|temp|xmm|XMM|push|and|esp|esi|ebx|edx|mov|"
          r"setne|movzx|cvttss2si|hoist(?:ed)?|load|RNG|step|FeFree|folding|inline|SetMode|CUtf8Text|dead|switch|skeleton|slot|slots|swap|"
          r"a|float|product|order|regalloc|reg|regs|register|registers|alloc|add|base|pointer|bias|index|roles|scheduling|schedule|"
          r"convention|placement|layout|lines?|insns?|instr|frame|alignment|rotation|codegen|numbering|prologue|draft|near-miss|"
          r"cmp|branch|temporaries|state-5|jmp-into-block|this|in|ECX|float->int|ESI/EDX|base/index|stand-in)(?![\w>/.-]))+)")
END = r"(?= *(?:[;).\"]|$))"
START = r"(?:(?<=^)|(?<=[;\"(,]) *|(?<=\. )|(?<=^p\d\d\d_\w\w\w\w ))"
REMOVE = [re.compile(p) for p in (
    # in brackets behind a description
    r" *\((?:src exists |src annotated )?NONMATCHING[^()]*\)\.?",
    r" *\((?:not (?:yet )?decompiled|undecompiled|stand-in only|(?:harness )?MATCH|match(?:es|ed) in harness)\)",
    r",? *not decompiled \(stand-in(?: only)?\)",
    r",? *not decompiled \(0x[0-9A-F]+ bytes\)",
    r", *not decompiled(?=[,)])",
    r", harness score \d+ \(\w+\)",
    # a statement of its own
    START + r"(?:src annotated )?NONMATCHING(?: \([^()]*\)|" + REASON + r")?" + END,
    START + r"near match(?:: [\w/]+ load order)?" + END,
    START + r"not matched: convention" + END,
    START + r"(?:convention|scheduling|ebp push placement) differs" + END,
    START + r"stand-in only" + END,
    START + r"(?:harness )?MATCH(?: \(m7c\))?" + END,
    START + r"(?:already )?match(?:ed|es in harness|ed in harness)" + END,
    START + r"not drafted" + END,
    START + r"MVP draft; body is a long sketch with many unresolved locals" + END,
    r" *\(score \d+, register tie\)",
    r"(?<=^)not decompiled: ",
    r"(?<=\()not decompiled, (?=\d+ bytes\))",
    # at the end of a description
    r",? *\b(?:not (?:yet )?decompiled|undecompiled)" + END,
    r"(?<=\.cpp) MATCH" + END,
    r"(?<=[\w)]) NONMATCHING" + END,
    # the word in front of a description
    r"\bNONMATCHING:? (?=(?:builds|one smoothing|voice|end-key)\b)",
)]
REMOVE.insert(0, re.compile(r" *\bScoring \d+ \(NONMATCHING\)\.?"))
LOWER = re.compile(START + r"nonmatching" + END)


def split(line):
    """[(start, end)] of a row's fields in its text"""
    out, at = [], 0
    while True:
        m = FIELD.match(line, at)
        out.append(m.span())
        at = m.end()
        if at >= len(line) or line[at] != ",":
            return out
        at += 1


def clean_note(text):
    """A note's text (quotes included) without the stale phrases; the same text if it has none"""
    quoted = len(text) > 1 and text[0] == text[-1] == '"' and text.count('"') % 2 == 0
    body = old = text[1:-1] if quoted else text
    for pattern in REMOVE + [LOWER]:
        body = pattern.sub("", body)
    if body == old:
        return text
    body = re.sub(r" *;(?: *;)+", ";", body)            # what is left round a cut phrase
    body = re.sub(r"\( *[;,] *", "(", body)
    body = re.sub(r" *[;,] *\)", ")", body)
    body = re.sub(r"^[ ;,.]+|[ ;,]+$", "", body)
    return f'"{body}"' if quoted else body


def clean_row(line, functions):
    """A row without its line end, corrected"""
    fields = split(line)
    cells = [line[a:b] for a, b in fields]
    if not re.fullmatch(r"0x[0-9A-Fa-f]+", cells[0]) or int(cells[0], 16) not in functions:
        return line
    at = next((i for i in range(4, len(cells)) if cells[i] in CONFIDENCE), None)    # an unquoted comma moves the columns
    if at is None or at + 2 >= len(cells):
        return line
    confidence = "matched" if cells[at] in STATUS else cells[at]
    return line[:fields[at][0]] + confidence + line[fields[at][1]:fields[at + 2][0]] + clean_note(line[fields[at + 2][0]:])


def functions_of(src):
    """{address: file} of the FUNCTION lines below src"""
    out = {}
    for path in sorted(p for p in src.rglob("*") if p.suffix in (".c", ".cpp", ".h", ".inc")):
        for m in re.finditer(r"^\s*// FUNCTION: 0x([0-9a-fA-F]+)", path.read_text(encoding="utf-8", errors="replace"), re.M):
            out[int(m[1], 16)] = path.relative_to(src).as_posix()
    return out


def clean_file(text, functions):
    """(new text, [(old row, new row)])"""
    out, changes = [], []
    for line in re.split(r"(\r?\n)", text):
        new = line if line in ("", "\n", "\r\n") else clean_row(line, functions)
        if new != line:
            changes.append((line, new))
        out.append(new)
    return "".join(out), changes


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--all", action="store_true", help="list every row whose note changes")
    a = ap.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    text = CSV.read_bytes().decode("utf-8")
    new, changes = clean_file(text, functions_of(ROOT / "src"))
    notes = [(o, n) for o, n in changes if clean_note(o[split(o)[4][1]:]) != o[split(o)[4][1]:]]
    for old, now in notes if a.all else notes[::max(1, len(notes) // 25)]:
        print(f"- {old}\n+ {now}")
    print(f"{len(changes)} rows change, {len(notes)} of them in the note")
    if a.apply:
        CSV.write_bytes(new.encode("utf-8"))
        print("written")


if __name__ == "__main__":
    main()
