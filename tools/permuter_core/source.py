"""Locating a function body in a source file and parsing its signature (C/C++, no project knowledge)."""
import re

from .cparse import ParseError, block, is_id, join, lex, match_close, parse_stmts, split_top


def skip_ws_comments(text, i):
    while i < len(text):
        if text[i].isspace():
            i += 1
        elif text.startswith("//", i):
            i = text.find("\n", i)
            i = len(text) if i < 0 else i
        elif text.startswith("/*", i):
            i = text.find("*/", i) + 2
        else:
            break
    return i


def find_body_end(text, i):
    """text[i] == '{': index of the matching '}' (skips strings, chars and comments)."""
    d = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c == '"' or c == "'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            i = j + 1
            continue
        if text.startswith("//", i):
            i = text.find("\n", i)
            if i < 0:
                return -1
            continue
        if text.startswith("/*", i):
            i = text.find("*/", i) + 2
            continue
        if c == "{":
            d += 1
        elif c == "}":
            d -= 1
            if d == 0:
                return i
        i += 1
    return -1


class Func:
    """A function definition inside a source text, found from an anchor position: the first definition after
    `anchor` (comment lines may sit between). `with_body` rebuilds the text with another body."""

    def __init__(self, text, anchor):
        j = skip_ws_comments(text, anchor)
        brace = text.find("{", j)
        semi = text.find(";", j)
        if brace < 0 or (0 <= semi < brace):
            raise ValueError("no function definition after the anchor")
        self.decl = text[j:brace].strip()
        self.body_start = brace
        self.body_end = find_body_end(text, brace)
        if self.body_end < 0:
            raise ValueError("unbalanced function body")
        self.body = text[brace:self.body_end + 1]
        self.text = text

    def with_body(self, body):
        return self.text[:self.body_start] + body + self.text[self.body_end + 1:]

    def signature(self):
        """(params [(type, name)], return type, class name or '')."""
        d = re.sub(r"/\*.*?\*/", " ", self.decl, flags=re.S)
        d = re.sub(r"//[^\n]*", "", d)
        # code before the definition proper (e.g. a macro invocation line): keep what follows the last
        # top-level `)` or `;` that ends a line
        depth, cut = 0, 0
        for k, c in enumerate(d):
            depth += c == "("
            depth -= c == ")"
            if depth == 0 and c in ");" and re.match(r"[ \t]*\r?\n\s*[A-Za-z_]", d[k + 1:]):
                cut = k + 1
        d = re.sub(r"\s+", " ", d[cut:]).strip()
        o = d.index("(")
        c = d.rindex(")")
        head = d[:o].strip()
        name = re.split(r"[\s*&]+", head)[-1]
        ret = head[:len(head) - len(name)].strip() or "void"
        ret = re.sub(r"\b(static|inline|virtual|extern|__(?!int(?:8|16|32|64))\w+)\b", "", ret).strip() or "void"
        cls = name.split("::")[-2] if "::" in name else ""
        params = []
        for p in split_top(lex(d[o + 1:c]), ","):
            if not p or p == ["void"] or p == ["..."]:
                continue
            if "=" in p:
                p = p[:p.index("=")]
            if is_id(p[-1]) and len(p) > 1:
                params.append((join(p[:-1]), p[-1]))
        return params, ret, cls


def parse_body(body):
    """The statement tree of a `{ ... }` body (raises ParseError)."""
    toks = lex(body)
    if not toks or toks[0] != "{" or match_close(toks, 0) != len(toks) - 1:
        raise ParseError("body")
    return block(parse_stmts(toks, 1, len(toks) - 1))
