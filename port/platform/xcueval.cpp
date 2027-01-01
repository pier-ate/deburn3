// PC port: the XBE's .CRT$XCU dynamic initialisers evaluated at start-up from the user's own default.xbe
// (docs/research/pc-port.md "XCU at run time (xcu1)"). Before xcu1 tools/portxcu.py did this at build time and the
// build carried the ~16,000 resulting values; now the build carries none.
//
// The table 0x3B2390.. holds ~14,000 initialiser pointers. Almost all are constant float expressions VC 7.1 computes
// at run time (`movss xmm0,[a]; subss xmm0,[b]; movss [g],xmm0; ret`); a few call constructors. This file decodes
// and runs each initialiser on a small interpreter over the XBE's file image (a byte overlay for the writes, so later
// initialisers read earlier results): SSE scalar / packed float ops with exact IEEE single-precision semantics
// (plain float arithmetic, one operation per statement: SSE scalar code on x86, f32 ops on wasm, no extended
// precision), integer moves, and the stack frame of the aligned ones. An initialiser that calls or jumps to other code
// is a constructor: it becomes an ordered marker (size 0) that port/platform/xcu.cpp runs with the port's compiled
// constructor. An instruction the interpreter does not know is reported and the initialiser is left out.
//
// Portable C++ (no inline asm, no exceptions): it also builds for the web port. Results equal tools/portxcu.py's
// (the build-time evaluator, kept as the reference: B3_XCU_CHECK).
#include <port/xcueval.h>
#include <port/region.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unordered_map>

namespace {

const unsigned kTableLo = 0x3B2390, kTableHi = 0x3BFDB0;   // the .CRT$XCU table
const unsigned kStackTop = 0x7FF00000;
const unsigned kCodeLo = 0x11000, kIdentHi = 0x76C000;     // an integer store in this range is an address: PTR
const unsigned kPtr = 0x100;
// Constructor wrappers whose constructor only stores member vtables (`mov eax,this; jmp ctor`, the ctor a run of
// `mov dword [eax+d],vtable`): after the marker the replay also stores the XBE's own vtables, whose slots start-up
// already redirected to the port's functions (the port's compiled constructor would give the members the compiler's
// placeholder vtables). 0x26AED0: CScreenMgr::CScreenMgr 0x63B80 (99 member vtables) for g_screenMgr 0x559390.
// (The European release has the tables in another order and a larger screen manager: PortPalXcu adds these stores itself.)
const unsigned kVtableCtors[] = {0x26AED0};
const unsigned kPalTableMove = 0x3C0;

struct Section {
    unsigned va, vsz, raw, rsz;
};

float AsFloat(unsigned u) { float f; memcpy(&f, &u, 4); return f; }
unsigned AsBits(float f) { unsigned u; memcpy(&u, &f, 4); return u; }

enum { ST_RET = 0, ST_CTOR = 1, ST_BAD = -1 };

class Evaluator {
public:
    Evaluator(const unsigned char *file, size_t size) : d_(file), n_(size)
    {
        unsigned base = U32At(0x104), count = U32At(0x11C), hdr = U32At(0x120) - base;
        for (unsigned i = 0; i < count; i++) {
            size_t h = (size_t)hdr + (size_t)i * 56;
            if (h + 56 > n_)
                break;
            Section s = {U32At(h + 4), U32At(h + 8), U32At(h + 12), U32At(h + 16)};
            secs_.push_back(s);
        }
        mem_.reserve(1 << 16);
    }

    // Reads a byte of the file image (zero past the section's raw data); false outside every section.
    bool Byte(unsigned va, unsigned char *b) const
    {
        for (size_t i = 0; i < secs_.size(); i++) {
            const Section &s = secs_[i];
            if (va >= s.va && va - s.va < s.vsz) {
                unsigned off = va - s.va;
                *b = off < s.rsz && (size_t)s.raw + off < n_ ? d_[s.raw + off] : 0;
                return true;
            }
        }
        return false;
    }
    bool ReadImage(unsigned va, unsigned n, unsigned char *out) const
    {
        for (unsigned i = 0; i < n; i++)
            if (!Byte(va + i, out + i))
                return false;
        return true;
    }

    // Runs the initialiser at fn. wet: executes (loads/stores/overlay); dry: only decodes up to the first
    // call/jmp (ST_CTOR) or ret (ST_RET).
    int Run(unsigned fn, bool dry, std::vector<PortXcuWrite> *writes)
    {
        dry_ = dry;
        writes_ = writes;
        why_ = 0;
        memset(r_, 0, sizeof r_);
        memset(x_, 0, sizeof x_);
        r_[4] = kStackTop;
        pc_ = fn;
        for (int step = 0; step < 4000; step++) {
            int st = Step();
            if (st != 2)
                return st;
        }
        why_ = "no ret";
        return ST_BAD;
    }

    const char *why() const { return why_; }
    unsigned failPc() const { return pc_; }

private:
    unsigned U32At(size_t o) const
    {
        unsigned v = 0;
        if (o + 4 <= n_)
            memcpy(&v, d_ + o, 4);
        return v;
    }

    const unsigned char *d_;
    size_t n_;
    std::vector<Section> secs_;
    std::unordered_map<unsigned, unsigned char> mem_;   // initialiser writes (globals) and the stack
    unsigned r_[8];                                     // eax ecx edx ebx esp ebp esi edi
    unsigned x_[8][4];
    unsigned pc_;
    bool dry_;
    bool bad_;
    const char *why_;
    std::vector<PortXcuWrite> *writes_;

    // ---- instruction fetch
    unsigned F8()
    {
        unsigned char b = 0;
        if (!Byte(pc_, &b))
            Bad("fetch outside the image");
        pc_++;
        return b;
    }
    unsigned F32()
    {
        unsigned v = F8();
        v |= F8() << 8;
        v |= F8() << 16;
        v |= F8() << 24;
        return v;
    }
    unsigned F16()
    {
        unsigned v = F8();
        return v | F8() << 8;
    }
    void Bad(const char *w)
    {
        if (!bad_) {
            bad_ = true;
            why_ = w;
        }
    }

    // ---- memory
    unsigned Load(unsigned va, unsigned n)
    {
        if (dry_)
            return 0;
        unsigned v = 0;
        for (unsigned i = 0; i < n; i++) {
            unsigned char b = 0;
            auto it = mem_.find(va + i);
            if (it != mem_.end())
                b = it->second;
            else if (!Byte(va + i, &b))
                Bad("read outside the image");
            v |= (unsigned)b << (8 * i);
        }
        return v;
    }
    void Store(unsigned va, unsigned n, unsigned v)
    {
        if (dry_)
            return;
        for (unsigned i = 0; i < n; i++)
            mem_[va + i] = (unsigned char)(v >> (8 * i));
        if (va < kStackTop - 0x100000) {
            PortXcuWrite w = {va, n == 4 ? v : v & ((1u << (8 * n)) - 1), n};
            writes_->push_back(w);
        }
    }

    // ---- registers
    unsigned GetReg(unsigned i, unsigned sz) const
    {
        if (sz == 4)
            return r_[i];
        if (sz == 2)
            return r_[i] & 0xFFFF;
        return i < 4 ? r_[i] & 0xFF : (r_[i - 4] >> 8) & 0xFF;
    }
    void SetReg(unsigned i, unsigned sz, unsigned v)
    {
        if (sz == 4)
            r_[i] = v;
        else if (sz == 2)
            r_[i] = (r_[i] & 0xFFFF0000u) | (v & 0xFFFF);
        else if (i < 4)
            r_[i] = (r_[i] & 0xFFFFFF00u) | (v & 0xFF);
        else
            r_[i - 4] = (r_[i - 4] & 0xFFFF00FFu) | ((v & 0xFF) << 8);
    }

    struct Rm {
        bool isReg;
        unsigned reg, rm, addr;
    };
    Rm ModRM()
    {
        Rm m = {false, 0, 0, 0};
        unsigned b = F8(), mod = b >> 6;
        m.reg = (b >> 3) & 7;
        m.rm = b & 7;
        if (mod == 3) {
            m.isReg = true;
            return m;
        }
        int base = -1, index = -1;
        unsigned scale = 0, disp = 0;
        if (m.rm == 4) {
            unsigned sib = F8();
            scale = sib >> 6;
            if (((sib >> 3) & 7) != 4)
                index = (int)((sib >> 3) & 7);
            if ((sib & 7) == 5 && mod == 0)
                disp = F32();
            else
                base = (int)(sib & 7);
        } else if (m.rm == 5 && mod == 0) {
            disp = F32();
        } else {
            base = (int)m.rm;
        }
        if (mod == 1)
            disp = (unsigned)(int)(signed char)F8();
        else if (mod == 2)
            disp = F32();
        m.addr = disp + (base >= 0 ? r_[base] : 0) + (index >= 0 ? r_[index] << scale : 0);
        return m;
    }
    unsigned GetRm(const Rm &m, unsigned sz)
    {
        return m.isReg ? GetReg(m.rm, sz) : Load(m.addr, sz);
    }
    // a mov into memory: an address-looking dword is flagged PTR (the replay translates it)
    void SetRm(const Rm &m, unsigned sz, unsigned v, bool isMov)
    {
        if (m.isReg) {
            SetReg(m.rm, sz, v);
            return;
        }
        Store(m.addr, sz, v);
        if (isMov && !dry_ && sz == 4 && v >= kCodeLo && v < kIdentHi && !writes_->empty() &&
            writes_->back().addr == m.addr)
            writes_->back().size = 4 | kPtr;
    }

    // ---- SSE
    void SrcX(const Rm &m, unsigned out[4], bool packed)
    {
        if (m.isReg) {
            memcpy(out, x_[m.rm], 16);
            return;
        }
        if (packed)
            for (int i = 0; i < 4; i++)
                out[i] = Load(m.addr + 4 * i, 4);
        else
            out[0] = Load(m.addr, 4);
    }

    int Sse0F(bool f3, bool p66)
    {
        unsigned op = F8();
        if (p66)
            return Unknown("66 0F");
        switch (op) {
        case 0x10: case 0x11: {
            Rm m = ModRM();
            if (f3) {   // movss
                if (op == 0x10) {
                    if (m.isReg)
                        x_[m.reg][0] = x_[m.rm][0];
                    else {
                        unsigned v = Load(m.addr, 4);
                        x_[m.reg][0] = v; x_[m.reg][1] = x_[m.reg][2] = x_[m.reg][3] = 0;
                    }
                } else if (m.isReg) {
                    x_[m.rm][0] = x_[m.reg][0];
                } else {
                    Store(m.addr, 4, x_[m.reg][0]);
                }
                return 2;
            }
            return Movaps(op == 0x10, m);   // movups
        }
        case 0x28: case 0x29:
            return Movaps(op == 0x28, ModRM());
        case 0x2A: {   // cvtsi2ss xmm, r/m32
            if (!f3)
                return Unknown("0F 2A");
            Rm m = ModRM();
            int v = (int)GetRm(m, 4);
            x_[m.reg][0] = AsBits((float)v);
            return 2;
        }
        case 0x51: case 0x58: case 0x59: case 0x5C: case 0x5D: case 0x5E: case 0x5F: {
            Rm m = ModRM();
            unsigned s[4];
            if (f3) {
                SrcX(m, s, false);
                float a = AsFloat(x_[m.reg][0]), b = AsFloat(s[0]);
                float v;
                volatile float t;   // one rounding to single precision per operation
                switch (op) {
                case 0x58: t = a + b; v = t; break;
                case 0x5C: t = a - b; v = t; break;
                case 0x59: t = a * b; v = t; break;
                case 0x5E: t = a / b; v = t; break;
                case 0x5D: v = a < b ? a : b; break;   // SSE: the second operand unless a < b
                case 0x5F: v = a > b ? a : b; break;
                default: t = SqrtF(b); v = t; break;
                }
                x_[m.reg][0] = AsBits(v);
                return 2;
            }
            if (op == 0x51 || op == 0x5D || op == 0x5F)
                return Unknown("packed min/max/sqrt");
            SrcX(m, s, true);
            for (int i = 0; i < 4; i++) {
                float a = AsFloat(x_[m.reg][i]), b = AsFloat(s[i]);
                volatile float t;
                switch (op) {
                case 0x58: t = a + b; break;
                case 0x5C: t = a - b; break;
                case 0x59: t = a * b; break;
                default: t = a / b; break;
                }
                x_[m.reg][i] = AsBits(t);
            }
            return 2;
        }
        case 0x54: case 0x55: case 0x56: case 0x57: {
            if (f3)
                return Unknown("F3 0F logic");
            Rm m = ModRM();
            unsigned s[4];
            SrcX(m, s, true);
            for (int i = 0; i < 4; i++) {
                unsigned a = x_[m.reg][i];
                x_[m.reg][i] = op == 0x54 ? a & s[i] : op == 0x55 ? ~a & s[i] : op == 0x56 ? a | s[i] : a ^ s[i];
            }
            return 2;
        }
        case 0xC6: {   // shufps xmm, xmm/m128, imm8
            Rm m = ModRM();
            unsigned s[4], k = F8(), dst[4];
            SrcX(m, s, true);
            memcpy(dst, x_[m.reg], 16);
            x_[m.reg][0] = dst[k & 3];
            x_[m.reg][1] = dst[(k >> 2) & 3];
            x_[m.reg][2] = s[(k >> 4) & 3];
            x_[m.reg][3] = s[(k >> 6) & 3];
            return 2;
        }
        default:
            // conditional jumps and everything else
            return Unknown("0F opcode");
        }
    }
    static float SqrtF(float v);
    int Movaps(bool load, const Rm &m)
    {
        if (load) {
            if (m.isReg)
                memcpy(x_[m.reg], x_[m.rm], 16);
            else
                for (int i = 0; i < 4; i++)
                    x_[m.reg][i] = Load(m.addr + 4 * i, 4);
        } else if (m.isReg) {
            memcpy(x_[m.rm], x_[m.reg], 16);
        } else {
            for (int i = 0; i < 4; i++)
                Store(m.addr + 4 * i, 4, x_[m.reg][i]);
        }
        return 2;
    }

    int Unknown(const char *w)
    {
        Bad(w);
        return ST_BAD;
    }

    unsigned Alu(unsigned which, unsigned a, unsigned b)   // 0 add 1 or 4 and 5 sub 6 xor
    {
        switch (which) {
        case 0: return a + b;
        case 1: return a | b;
        case 4: return a & b;
        case 5: return a - b;
        default: return a ^ b;
        }
    }
    static bool AluKind(unsigned which) { return which == 0 || which == 1 || which == 4 || which == 5 || which == 6; }

    // one instruction: 2 = go on, ST_RET / ST_CTOR / ST_BAD
    int Step()
    {
        bad_ = false;
        bool p66 = false, f3 = false;
        unsigned op = F8();
        for (;; op = F8()) {
            if (op == 0x66)
                p66 = true;
            else if (op == 0xF3)
                f3 = true;
            else
                break;
        }
        unsigned osz = p66 ? 2 : 4;
        int st = 2;
        if (op == 0x0F) {
            st = Sse0F(f3, p66);
        } else if (op == 0xC3 || op == 0xC2) {
            if (op == 0xC2)
                F16();
            if (!dry_ && r_[4] != kStackTop)
                return Unknown("unbalanced stack at ret");
            return bad_ ? ST_BAD : ST_RET;
        } else if (op == 0xE8 || op == 0xE9 || op == 0xEB) {
            return dry_ ? ST_CTOR : Unknown("call/jmp");
        } else if (op == 0xFF) {
            Rm m = ModRM();
            if (m.reg >= 2 && m.reg <= 5)
                return dry_ ? ST_CTOR : Unknown("call/jmp");
            return Unknown("FF group");
        } else if (op < 0x40 && (op & 7) < 4 && AluKind(op >> 3)) {
            unsigned sz = (op & 1) ? osz : 1;
            Rm m = ModRM();
            if (op & 2) {   // reg <- reg, r/m
                unsigned v = Alu(op >> 3, GetReg(m.reg, sz), GetRm(m, sz));
                SetReg(m.reg, sz, v);
            } else {        // r/m <- r/m, reg: the destination must be a register
                if (!m.isReg)
                    return Unknown("alu to memory");
                SetReg(m.rm, sz, Alu(op >> 3, GetReg(m.rm, sz), GetReg(m.reg, sz)));
            }
        } else if (op == 0x80 || op == 0x81 || op == 0x83) {
            unsigned sz = op == 0x80 ? 1 : osz;
            Rm m = ModRM();
            unsigned imm = op == 0x81 ? (sz == 2 ? F16() : F32()) : (unsigned)(int)(signed char)F8();
            if (!m.isReg || !AluKind(m.reg))
                return Unknown("alu group");
            unsigned mask = sz == 4 ? 0xFFFFFFFFu : (1u << (8 * sz)) - 1;
            SetReg(m.rm, sz, Alu(m.reg, GetReg(m.rm, sz), imm & mask));
        } else if (op >= 0x50 && op <= 0x57) {
            unsigned v = r_[op - 0x50];
            r_[4] -= 4;
            Store(r_[4], 4, v);
        } else if (op >= 0x58 && op <= 0x5F) {
            unsigned v = Load(r_[4], 4);
            r_[4] += 4;
            r_[op - 0x58] = v;
        } else if (op == 0x68 || op == 0x6A) {
            unsigned v = op == 0x68 ? F32() : (unsigned)(int)(signed char)F8();
            r_[4] -= 4;
            Store(r_[4], 4, v);
        } else if (op == 0x88 || op == 0x89) {
            unsigned sz = op == 0x88 ? 1 : osz;
            Rm m = ModRM();
            SetRm(m, sz, GetReg(m.reg, sz), true);
        } else if (op == 0x8A || op == 0x8B) {
            unsigned sz = op == 0x8A ? 1 : osz;
            Rm m = ModRM();
            SetReg(m.reg, sz, GetRm(m, sz));
        } else if (op == 0x8D) {
            Rm m = ModRM();
            if (m.isReg)
                return Unknown("lea reg");
            r_[m.reg] = m.addr;
        } else if (op >= 0xA0 && op <= 0xA3) {
            unsigned sz = (op & 1) ? osz : 1, a = F32();
            Rm m = {false, 0, 0, a};
            if (op < 0xA2)
                SetReg(0, sz, Load(a, sz));
            else
                SetRm(m, sz, GetReg(0, sz), true);
        } else if (op >= 0xB0 && op <= 0xB7) {
            SetReg(op - 0xB0, 1, F8());
        } else if (op >= 0xB8 && op <= 0xBF) {
            SetReg(op - 0xB8, osz, osz == 2 ? F16() : F32());
        } else if (op == 0xC6 || op == 0xC7) {
            unsigned sz = op == 0xC6 ? 1 : osz;
            Rm m = ModRM();
            unsigned imm = sz == 1 ? F8() : sz == 2 ? F16() : F32();
            if (m.reg != 0)
                return Unknown("C6/C7 group");
            SetRm(m, sz, imm, true);
        } else if (op == 0xC9) {   // leave
            r_[4] = r_[5];
            r_[5] = Load(r_[4], 4);
            r_[4] += 4;
        } else if (op == 0x90) {
        } else {
            return Unknown("opcode");
        }
        if (bad_)
            return ST_BAD;
        return st;
    }
};

// IEEE single-precision square root (SSE sqrtss): a double sqrt rounded to single is correctly rounded (double has
// more than 2 * 24 + 2 bits)
float Evaluator::SqrtF(float v) { return (float)sqrt((double)v); }

std::vector<PortXcuWrite> s_result;

}   // namespace

// Decodes the vtable stores of a constructor wrapper (`mov eax,this; jmp ctor`, ctor = `mov [eax+d],imm/reg` run).
static bool VtableStores(const Evaluator &ev, unsigned wrapper, std::vector<PortXcuWrite> &out)
{
    unsigned char b[0x1000];
    unsigned char w[16];
    if (!ev.ReadImage(wrapper, 10, w) || w[0] != 0xB8 || w[5] != 0xE9)
        return false;
    unsigned this_, rel, ctor;
    memcpy(&this_, w + 1, 4);
    memcpy(&rel, w + 6, 4);
    ctor = wrapper + 10 + rel;
    unsigned have = 0;
    while (have < sizeof b && ev.Byte(ctor + have, &b[have]))
        have++;
    unsigned regs[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    bool known[8] = {false, false, false, false, false, false, false, false};
    unsigned p = 0;
    while (p + 8 < have) {
        unsigned op = b[p];
        if (op == 0xC3)
            return true;
        if (op >= 0xB9 && op <= 0xBF) {   // mov reg (not eax), imm32
            memcpy(&regs[op - 0xB8], b + p + 1, 4);
            known[op - 0xB8] = true;
            p += 5;
            continue;
        }
        if (op == 0xC7 || op == 0x89) {   // mov dword [eax + disp], imm32 / reg
            unsigned mod = b[p + 1] >> 6, rm = b[p + 1] & 7, reg = (b[p + 1] >> 3) & 7, q = p + 2, disp = 0;
            if (rm != 0 || mod == 3 || (op == 0xC7 && reg != 0))
                return false;
            if (mod == 1)
                disp = (unsigned)(int)(signed char)b[q++];
            else if (mod == 2) {
                memcpy(&disp, b + q, 4);
                q += 4;
            }
            unsigned v;
            if (op == 0xC7) {
                memcpy(&v, b + q, 4);
                q += 4;
            } else if (known[reg]) {
                v = regs[reg];
            } else {
                return false;
            }
            PortXcuWrite pw = {this_ + disp, v, 4 | kPtr};
            out.push_back(pw);
            p = q;
            continue;
        }
        return false;
    }
    return false;
}

void PortXcuEvaluate(const unsigned char *file, size_t size, PortXcuStats *stats)
{
    s_result.clear();
    PortXcuStats st = {0, 0, 0, 0, 0};
    clock_t t0 = clock();
    Evaluator ev(file, size);
    unsigned reported = 0;
    std::vector<PortXcuWrite> w;
    // the European release has the table 0x3C0 further on, with the same initialisers in the same order
    const unsigned move = PortIsPal() ? kPalTableMove : 0;
    for (unsigned slot = kTableLo + move; slot < kTableHi + move; slot += 4) {
        unsigned char sb[4];
        if (!ev.ReadImage(slot, 4, sb))
            break;
        unsigned fn;
        memcpy(&fn, sb, 4);
        if (!fn)
            continue;
        st.initialisers++;
        int k = ev.Run(fn, true, &w);
        if (k == ST_CTOR) {
            PortXcuWrite m = {fn, slot, 0};
            s_result.push_back(m);
            st.constructors++;
            for (unsigned v : kVtableCtors)
                if (v == fn && (!getenv("B3_XCU_VTABLES") || *getenv("B3_XCU_VTABLES") != '0') &&
                    !VtableStores(ev, fn, s_result)) {
                    fprintf(stderr, "deburn3: XCU: vtable constructor wrapper %#x has an unexpected shape\n", fn);
                    st.unknown++;
                }
            continue;
        }
        w.clear();
        k = ev.Run(fn, false, &w);
        if (k != ST_RET) {
            st.unknown++;
            if (reported++ < 8)
                fprintf(stderr, "deburn3: XCU: initialiser %#x not evaluated (%s at %#x)\n", fn,
                        ev.why() ? ev.why() : "?", ev.failPc());
            continue;
        }
        s_result.insert(s_result.end(), w.begin(), w.end());
        st.evaluated++;
    }
    if (PortIsPal())
        PortPalXcu(s_result);
    st.ms = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
    if (stats)
        *stats = st;
}

const std::vector<PortXcuWrite> &PortXcuResult() { return s_result; }

void PortXcuDiagnostics()
{
    const char *dump = getenv("B3_XCU_DUMP"), *check = getenv("B3_XCU_CHECK");
    if (dump && *dump) {
        FILE *f = fopen(dump, "wb");
        if (f) {
            for (const PortXcuWrite &w : s_result)
                fwrite(&w, sizeof w, 1, f);
            fclose(f);
        }
    }
    if (check && *check) {
        FILE *f = fopen(check, "rb");
        if (!f) {
            fprintf(stderr, "deburn3: B3_XCU_CHECK: cannot read %s\n", check);
            exit(2);
        }
        std::vector<PortXcuWrite> ref;
        PortXcuWrite w;
        while (fread(&w, sizeof w, 1, f) == 1)
            ref.push_back(w);
        fclose(f);
        size_t n = ref.size() < s_result.size() ? ref.size() : s_result.size(), diffs = 0;
        for (size_t i = 0; i < n; i++)
            if (ref[i].addr != s_result[i].addr || ref[i].value != s_result[i].value || ref[i].size != s_result[i].size) {
                if (diffs++ < 10)
                    fprintf(stderr, "deburn3: XCU check: entry %zu: runtime {%#x, %#x, %u} reference {%#x, %#x, %u}\n", i,
                            s_result[i].addr, s_result[i].value, s_result[i].size, ref[i].addr, ref[i].value, ref[i].size);
            }
        if (ref.size() != s_result.size())
            diffs += (ref.size() > s_result.size() ? ref.size() - s_result.size() : s_result.size() - ref.size());
        fprintf(stderr, "deburn3: XCU check: %zu runtime entries, %zu reference entries, %zu differences\n",
                s_result.size(), ref.size(), diffs);
        fflush(stderr);
        exit(diffs ? 1 : 0);
    }
}
