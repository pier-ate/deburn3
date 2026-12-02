"""Minimal reader for WebAssembly relocatable objects (clang -c output): the symbol table with each function's
signature, for tools/webdata.py (docs/research/pc-port-web.md).

read(path) -> {"funcs": {name: (sig, flags, defined)}, "data": {name: (flags, defined, size)}}
sig is a `.functype` string: "(i32, f32) -> (i32)". Flags are the linking section's WASM_SYMBOL_* bits.
"""
import struct

UNDEFINED, BINDING_WEAK, BINDING_LOCAL, EXPLICIT_NAME = 0x10, 0x1, 0x2, 0x40
VALTYPES = {0x7F: "i32", 0x7E: "i64", 0x7D: "f32", 0x7C: "f64", 0x7B: "v128", 0x70: "funcref", 0x6F: "externref"}


class _R:
    def __init__(self, b, pos=0, end=None):
        self.b, self.p, self.end = b, pos, len(b) if end is None else end

    def u8(self):
        v = self.b[self.p]
        self.p += 1
        return v

    def uleb(self):
        v = shift = 0
        while True:
            c = self.b[self.p]
            self.p += 1
            v |= (c & 0x7F) << shift
            shift += 7
            if not c & 0x80:
                return v

    def name(self):
        n = self.uleb()
        s = self.b[self.p:self.p + n].decode("utf-8", "replace")
        self.p += n
        return s

    def limits(self):
        flags = self.u8()
        self.uleb()
        if flags & 1:
            self.uleb()


def read(path):
    b = open(path, "rb").read()
    if b[:4] != b"\0asm":
        raise ValueError(f"{path}: not a wasm object")
    r = _R(b, 8)
    types, func_types, imported_funcs = [], [], []   # imported_funcs: [(field, typeidx)]
    nglobals_imp = 0
    symtab = []
    while r.p < len(b):
        sid = r.u8()
        size = r.uleb()
        start = r.p
        end = start + size
        if sid == 1:
            n = r.uleb()
            for _ in range(n):
                form = r.u8()
                assert form == 0x60, hex(form)
                params = [VALTYPES.get(r.u8(), "?") for _ in range(r.uleb())]
                results = [VALTYPES.get(r.u8(), "?") for _ in range(r.uleb())]
                types.append("(" + ", ".join(params) + ") -> (" + ", ".join(results) + ")")
        elif sid == 2:
            n = r.uleb()
            for _ in range(n):
                r.name()
                field = r.name()
                kind = r.u8()
                if kind == 0:
                    imported_funcs.append((field, r.uleb()))
                elif kind == 1:
                    r.u8()
                    r.limits()
                elif kind == 2:
                    r.limits()
                elif kind == 3:
                    r.u8()
                    r.u8()
                    nglobals_imp += 1
                elif kind == 4:
                    r.u8()
                    r.uleb()
        elif sid == 3:
            func_types = [r.uleb() for _ in range(r.uleb())]
        elif sid == 0:
            nm = r.name()
            if nm == "linking":
                r.uleb()                                         # version
                while r.p < end:
                    st = r.u8()
                    plen = r.uleb()
                    pend = r.p + plen
                    if st == 8:                                  # WASM_SYMBOL_TABLE
                        for _ in range(r.uleb()):
                            kind = r.u8()
                            flags = r.uleb()
                            if kind in (0, 2, 4, 5):             # function, global, tag, table
                                idx = r.uleb()
                                name = None
                                if not (flags & UNDEFINED) or (flags & EXPLICIT_NAME):
                                    name = r.name()
                                symtab.append((kind, flags, idx, name, 0))
                            elif kind == 1:                      # data
                                name = r.name()
                                size = 0
                                if not flags & UNDEFINED:
                                    r.uleb()
                                    r.uleb()
                                    size = r.uleb()
                                symtab.append((kind, flags, 0, name, size))
                            elif kind == 3:                      # section
                                r.uleb()
                    r.p = pend
        r.p = end
    funcs, data = {}, {}
    nimp = len(imported_funcs)
    for kind, flags, idx, name, size in symtab:
        if kind == 0:
            if idx < nimp:
                field, ti = imported_funcs[idx]
                name = name or field
                funcs.setdefault(name, (types[ti], flags, False))
            else:
                ti = func_types[idx - nimp]
                if name:
                    funcs[name] = (types[ti], flags, True)
        elif kind == 1:
            if not (flags & UNDEFINED) or name not in data:
                data[name] = (flags, not flags & UNDEFINED, size)
    return {"funcs": funcs, "data": data}


if __name__ == "__main__":
    import sys
    d = read(sys.argv[1])
    for n, (sig, fl, df) in sorted(d["funcs"].items()):
        print("F", "def" if df else "und", hex(fl), n, sig)
    for n, (fl, df, sz) in sorted(d["data"].items()):
        print("D", "def" if df else "und", hex(fl), n, sz)
