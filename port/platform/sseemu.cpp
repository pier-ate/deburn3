// PC port: emulation of legacy SSE instructions that fault on a misaligned 16-byte memory operand.
//
// The matched source keeps the original's hand-written SSE (`__asm movaps xmm0, [esi]; minps xmm0, [edi]` in
// partdamage.cpp's CPhysicsDebug::GetBox, core/matrix.h, intersection.cpp's FrustumTest, ..). VC 7.1's frames put those
// operands on 16-byte boundaries (`and esp, -16`, the original's object layouts); the port's compiler lays frames
// out differently, so some of them land on 8 / 4 byte boundaries and the instruction raises #GP (Windows reports an
// access violation reading 0xFFFFFFFF). Compiler-generated code does not have the problem: portbuild compiles with
// /arch:AVX, whose VEX encodings take unaligned operands.
//
// A vectored handler decodes the faulting instruction; if it is one of the packed-single forms below with a memory
// operand, it performs the operation on the thread context's XMM registers (the FXSAVE image in
// CONTEXT.ExtendedRegisters) with an unaligned access and resumes after the instruction. Anything else is left to
// the crash report (port/platform/crash.cpp). $B3_SSEEMU_LOG=<n> prints the first n emulated sites.
#include <windows.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

DWORD *Gpr(CONTEXT *c, int r)
{
    switch (r) {
    case 0: return &c->Eax;
    case 1: return &c->Ecx;
    case 2: return &c->Edx;
    case 3: return &c->Ebx;
    case 4: return &c->Esp;
    case 5: return &c->Ebp;
    case 6: return &c->Esi;
    default: return &c->Edi;
    }
}

// Decodes a ModRM memory operand at p (after the opcode); returns its length in bytes (0 = register operand or
// unsupported) and the effective address.
int DecodeMem(CONTEXT *c, const unsigned char *p, DWORD *ea, int *reg)
{
    unsigned char modrm = p[0];
    int mod = modrm >> 6, rm = modrm & 7;
    *reg = (modrm >> 3) & 7;
    if (mod == 3)
        return 0;
    int len = 1;
    DWORD addr;
    if (rm == 4) {   // SIB
        unsigned char sib = p[1];
        len++;
        int scale = sib >> 6, index = (sib >> 3) & 7, base = sib & 7;
        DWORD b;
        if (base == 5 && mod == 0) {
            memcpy(&b, p + 2, 4);
            len += 4;
        } else {
            b = *Gpr(c, base);
        }
        addr = b + (index == 4 ? 0 : (*Gpr(c, index) << scale));
    } else if (rm == 5 && mod == 0) {
        memcpy(&addr, p + 1, 4);   // disp32, no base
        *ea = addr;
        return len + 4;
    } else {
        addr = *Gpr(c, rm);
    }
    if (mod == 1) {
        addr += (DWORD)(int)(signed char)p[len];
        len += 1;
    } else if (mod == 2) {
        DWORD d;
        memcpy(&d, p + len, 4);
        addr += d;
        len += 4;
    }
    *ea = addr;
    return len;
}

LONG CALLBACK SseFault(EXCEPTION_POINTERS *ep)
{
    EXCEPTION_RECORD *r = ep->ExceptionRecord;
    CONTEXT *c = ep->ContextRecord;
    if (r->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || r->NumberParameters < 2 ||
        r->ExceptionInformation[1] != 0xFFFFFFFF || !(c->ContextFlags & CONTEXT_EXTENDED_REGISTERS))
        return EXCEPTION_CONTINUE_SEARCH;
    const unsigned char *ip = (const unsigned char *)(size_t)c->Eip;
    if (IsBadReadPtr(ip, 16))
        return EXCEPTION_CONTINUE_SEARCH;
    int n = 0;
    bool p66 = false;
    if (ip[0] == 0x66) {
        p66 = true;
        n = 1;
    }
    if (ip[n] != 0x0F)
        return EXCEPTION_CONTINUE_SEARCH;
    unsigned char op = ip[n + 1];
    DWORD ea;
    int reg;
    int mlen = DecodeMem(c, ip + n + 2, &ea, &reg);
    if (!mlen)
        return EXCEPTION_CONTINUE_SEARCH;
    int len = n + 2 + mlen;
    float *x = (float *)(c->ExtendedRegisters + 160 + reg * 16);   // FXSAVE: XMM0 at byte 160
    float m[4];
    bool store = (op == 0x29 && !p66) || (op == 0x29 && p66) || (op == 0x7F && p66);
    if (IsBadReadPtr((void *)(size_t)ea, 16) || (store && IsBadWritePtr((void *)(size_t)ea, 16)))
        return EXCEPTION_CONTINUE_SEARCH;
    if (!store)
        memcpy(m, (void *)(size_t)ea, 16);
    unsigned char imm = 0;
    if (op == 0xC2 || op == 0xC6)
        imm = ip[len++];
    float d[4];
    memcpy(d, x, 16);
    if (p66 && op != 0x28 && op != 0x29 && op != 0x6F && op != 0x7F)
        return EXCEPTION_CONTINUE_SEARCH;   // only the moves of the 0x66 forms
    switch (op) {
    case 0x28: case 0x6F: memcpy(d, m, 16); break;                          // movaps / movapd / movdqa load
    case 0x29: case 0x7F: memcpy((void *)(size_t)ea, x, 16); break;         // store
    case 0x51: for (int i = 0; i < 4; i++) d[i] = sqrtf(m[i]); break;
    case 0x52: for (int i = 0; i < 4; i++) d[i] = 1.0f / sqrtf(m[i]); break;
    case 0x53: for (int i = 0; i < 4; i++) d[i] = 1.0f / m[i]; break;
    case 0x54: case 0x55: case 0x56: case 0x57: {                            // andps andnps orps xorps
        DWORD a[4], b[4];
        memcpy(a, d, 16);
        memcpy(b, m, 16);
        for (int i = 0; i < 4; i++)
            a[i] = op == 0x54 ? a[i] & b[i] : op == 0x55 ? ~a[i] & b[i] : op == 0x56 ? a[i] | b[i] : a[i] ^ b[i];
        memcpy(d, a, 16);
        break;
    }
    case 0x58: for (int i = 0; i < 4; i++) d[i] += m[i]; break;
    case 0x59: for (int i = 0; i < 4; i++) d[i] *= m[i]; break;
    case 0x5C: for (int i = 0; i < 4; i++) d[i] -= m[i]; break;
    case 0x5D: for (int i = 0; i < 4; i++) d[i] = d[i] < m[i] ? d[i] : m[i]; break;   // minps: src on NaN / tie
    case 0x5E: for (int i = 0; i < 4; i++) d[i] /= m[i]; break;
    case 0x5F: for (int i = 0; i < 4; i++) d[i] = d[i] > m[i] ? d[i] : m[i]; break;   // maxps
    case 0x14: { float t[4] = {d[0], m[0], d[1], m[1]}; memcpy(d, t, 16); break; }   // unpcklps
    case 0x15: { float t[4] = {d[2], m[2], d[3], m[3]}; memcpy(d, t, 16); break; }   // unpckhps
    case 0xC6: {                                                                     // shufps
        float t[4] = {d[imm & 3], d[(imm >> 2) & 3], m[(imm >> 4) & 3], m[(imm >> 6) & 3]};
        memcpy(d, t, 16);
        break;
    }
    case 0xC2: {                                                                     // cmpps
        DWORD t[4];
        for (int i = 0; i < 4; i++) {
            float a = d[i], b = m[i];
            bool un = a != a || b != b, v;
            switch (imm & 7) {
            case 0: v = !un && a == b; break;
            case 1: v = !un && a < b; break;
            case 2: v = !un && a <= b; break;
            case 3: v = un; break;
            case 4: v = un || a != b; break;
            case 5: v = un || !(a < b); break;
            case 6: v = un || !(a <= b); break;
            default: v = !un; break;
            }
            t[i] = v ? 0xFFFFFFFFu : 0;
        }
        memcpy(d, t, 16);
        break;
    }
    default:
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (!store)
        memcpy(x, d, 16);
    static int s_log = -1, s_logged;
    if (s_log < 0)
        s_log = getenv("B3_SSEEMU_LOG") ? atoi(getenv("B3_SSEEMU_LOG")) : 0;
    if (s_logged < s_log) {
        s_logged++;
        fprintf(stderr, "deburn3: sse-emu: op 0F %02X at exe+0x%lX, operand %08lX\n", op,
                (unsigned long)(c->Eip - (DWORD)(size_t)GetModuleHandleA(NULL)), (unsigned long)ea);
    }
    c->Eip += len;
    return EXCEPTION_CONTINUE_EXECUTION;
}

int Install()
{
    AddVectoredExceptionHandler(1, SseFault);
    return 0;
}
int s_installed = Install();

} // namespace
