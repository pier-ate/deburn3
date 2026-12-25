"""Minimal i386 COFF object writer (for extracted blobs and link experiments).

    obj = Coff()
    s = obj.section(".text", data, chars=Coff.CODE)
    obj.symbol("_foo", s, 0x10)               # defined, external
    obj.reloc(s, 0x20, "__imp__Bar@4", Coff.DIR32)
    obj.write("foo.obj")

Undefined symbols are created on first use in reloc() or extern().
"""
import struct

IMAGE_REL_I386_DIR32 = 0x06
IMAGE_REL_I386_REL32 = 0x14


class Coff:
    CODE = 0x60500020    # CNT_CODE | MEM_EXECUTE | MEM_READ | ALIGN_16BYTES
    RDATA = 0x40300040   # INITIALIZED_DATA | MEM_READ | ALIGN_4BYTES
    DATA = 0xC0300040    # INITIALIZED_DATA | MEM_READ | MEM_WRITE | ALIGN_4BYTES
    BSS = 0xC0300080     # UNINITIALIZED_DATA | MEM_READ | MEM_WRITE | ALIGN_4BYTES
    DIR32 = IMAGE_REL_I386_DIR32
    REL32 = IMAGE_REL_I386_REL32

    @staticmethod
    def align_flag(n):
        """IMAGE_SCN_ALIGN_* bits for an alignment of n bytes (1..8192)."""
        return (n.bit_length()) << 20

    def __init__(self):
        self.sections = []   # dicts: name, data (bytes or None for bss), size, chars, relocs
        self.symbols = []    # (name, section_index (1-based, 0 = undefined), value, storage_class)
        self._symidx = {}

    def section(self, name, data, chars, size=None, comdat=0):
        """comdat: 0 = plain section; else an IMAGE_COMDAT_SELECT_* value (1 NODUPLICATES, 2 ANY). The section
        then gets IMAGE_SCN_LNK_COMDAT and an aux record; the next external symbol() defined in it is the COMDAT
        symbol (the name /ORDER files list; tools/finallink.py)."""
        self.sections.append(dict(name=name, data=data, size=len(data) if data is not None else size,
                                  chars=chars | (0x1000 if comdat else 0), relocs=[], comdat=comdat))
        idx = len(self.sections)
        self._add_sym(name, idx, 0, 3)  # section symbol (static)
        if comdat:
            self.symbols.append((None, idx, comdat, -1))   # aux section-definition record
        return idx

    def _add_sym(self, name, sec, value, cls):
        self._symidx[(name, sec if cls == 3 else None)] = len(self.symbols)
        self.symbols.append((name, sec, value, cls))
        return len(self.symbols) - 1

    def symbol(self, name, sec, value, static=False):
        return self._add_sym(name, sec, value, 3 if static else 2)

    def extern(self, name):
        key = (name, None)
        if key not in self._symidx:
            return self._add_sym(name, 0, 0, 2)
        return self._symidx[key]

    def reloc(self, sec, offset, name, typ=DIR32):
        si = self._symidx.get((name, None))
        if si is None:
            si = self.extern(name)
        self.sections[sec - 1]["relocs"].append((offset, si, typ))

    def write(self, path):
        nsec = len(self.sections)
        hdr_size = 20 + 40 * nsec
        off = hdr_size
        layout = []
        for s in self.sections:
            raw = off if s["data"] is not None else 0
            if s["data"] is not None:
                off += len(s["data"])
            rel = off if s["relocs"] else 0
            ovfl = len(s["relocs"]) >= 0xFFFF   # IMAGE_SCN_LNK_NRELOC_OVFL: extra leading entry holds the count
            off += 10 * (len(s["relocs"]) + ovfl)
            layout.append((raw, rel))
        symptr = off
        strtab = bytearray(4)
        out = bytearray(struct.pack("<HHIIIHH", 0x14C, nsec, 0, symptr, len(self.symbols), 0, 0))
        for s, (raw, rel) in zip(self.sections, layout):
            name = s["name"].encode()
            if len(name) > 8:
                o = len(strtab)
                strtab += name + b"\0"
                name = b"/" + str(o).encode()
            out += name.ljust(8, b"\0")
            ovfl = len(s["relocs"]) >= 0xFFFF
            chars = s["chars"] | (0x01000000 if ovfl else 0)
            nrel = 0xFFFF if ovfl else len(s["relocs"])
            out += struct.pack("<IIIIIIHHI", 0, 0, s["size"], raw, rel, 0, nrel, 0, chars)
        for s in self.sections:
            if s["data"] is not None:
                out += s["data"]
            if len(s["relocs"]) >= 0xFFFF:
                out += struct.pack("<IIH", len(s["relocs"]) + 1, 0, 0)
            for (o, si, t) in s["relocs"]:
                out += struct.pack("<IIH", o, si, t)
        for i, (name, sec, value, cls) in enumerate(self.symbols):
            if cls == -1:     # aux section definition: Length, NumberOfRelocations, NumberOfLinenumbers, CheckSum,
                s = self.sections[sec - 1]    # Number, Selection
                out += struct.pack("<IHHIHB3x", s["size"], min(len(s["relocs"]), 0xFFFF), 0,
                                   s.get("checksum", 0), 0, value)    # (p4x) ealink.py sets it: /OPT:ICF compares it
                continue
            naux = 1 if i + 1 < len(self.symbols) and self.symbols[i + 1][3] == -1 else 0
            nb = name.encode()
            if len(nb) <= 8:
                ne = nb.ljust(8, b"\0")
            else:
                ne = struct.pack("<II", 0, len(strtab))
                strtab += nb + b"\0"
            typ = 0x20 if cls == 2 and sec else 0
            out += ne + struct.pack("<IhHBB", value, sec, typ, cls, naux)
        struct.pack_into("<I", strtab, 0, len(strtab))
        out += strtab
        with open(path, "wb") as f:
            f.write(out)
