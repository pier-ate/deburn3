// PC port: B3_LEAFCHECK=1, the differential check of port/xbeleaves (docs/research/pc-port.md "XBE leaves in C").
//
// Start-up (port/platform/xbedata.cpp) copies every leaf in tools/portcode.py's g_portCodeLeaves out of the user's
// default.xbe and, after the data image is in place, calls PortLeafCheck, then exits with 0 when every leaf passed.
// For each leaf, many times over:
//  - a 64 KB arena (four 16 KB buffers between inaccessible pages) is filled with generated words: pointers into
//    the arena (some next to an earlier one, so arguments overlap), 0, 1, small integers, plain floats and random
//    words (no NaN / infinity patterns, and never an address of committed memory outside the arena, so a stray
//    write faults instead of landing somewhere);
//  - EAX, ECX, EDX, EBX, ESI, EDI, eight stack arguments and the data globals the leaf touches get such words;
//  - the XBE copy runs, then (from the same state) the C version, both through one trampoline;
//  - compared: EAX (when the leaf writes it), the stack bytes the callee pops, EBX / ESI / EDI / EBP, the x87 stack
//    depth, the whole arena and the globals. A run where the XBE copy faults (an input that is not a valid object)
//    is skipped; the C version faulting where the XBE copy did not is a failure.
// Not compared: ECX / EDX (scratch in every convention here; EDX:EAX for the time-stamp reader), flags, and the
// caller's argument slots (0x1FB1F0's family uses its first argument's slot as a scratch word). Time-stamp leaves:
// the C value must be the same or later (< 2^40 cycles).
#include "leafcheck.h"

#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <vector>

struct PortCodeName {
    unsigned va;
    const char *name;
};
extern "C" const PortCodeName g_portCodeNames[];

namespace {

// ---- the trampoline --------------------------------------------------------------------------------------------

unsigned s_fn, s_in[6], s_args[8], s_out[6], s_savedEsp, s_espBefore, s_espAfter, s_ebpBefore;
unsigned short s_fsw;

// calls s_fn with EAX ECX EDX EBX ESI EDI = s_in and s_args[0..7] on the stack; s_out = EAX EDX EBX ESI EDI EBP
__declspec(noinline) void CallRaw()
{
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        mov s_savedEsp, esp
        push dword ptr [s_args + 28]
        push dword ptr [s_args + 24]
        push dword ptr [s_args + 20]
        push dword ptr [s_args + 16]
        push dword ptr [s_args + 12]
        push dword ptr [s_args + 8]
        push dword ptr [s_args + 4]
        push dword ptr [s_args + 0]
        mov s_espBefore, esp
        mov s_ebpBefore, ebp
        mov eax, dword ptr [s_in + 0]
        mov ecx, dword ptr [s_in + 4]
        mov edx, dword ptr [s_in + 8]
        mov ebx, dword ptr [s_in + 12]
        mov esi, dword ptr [s_in + 16]
        mov edi, dword ptr [s_in + 20]
        call dword ptr [s_fn]
        mov dword ptr [s_out + 0], eax
        mov dword ptr [s_out + 4], edx
        mov dword ptr [s_out + 8], ebx
        mov dword ptr [s_out + 12], esi
        mov dword ptr [s_out + 16], edi
        mov dword ptr [s_out + 20], ebp
        mov s_espAfter, esp
        fnstsw s_fsw
        mov esp, s_savedEsp
        pop ebp
        pop edi
        pop esi
        pop ebx
    }
}

unsigned short s_fpcw;

void FpuReset()
{
    unsigned short cw = s_fpcw;
    __asm {
        fninit
        fldcw cw
    }
}

bool SafeCall()
{
    __try {
        CallRaw();
        return true;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER
                                                                  : EXCEPTION_CONTINUE_SEARCH) {
        FpuReset();
        return false;
    }
}

struct Result {
    unsigned out[6], popped, top, kept;
};

bool Run(const void *fn, Result &r)
{
    s_fn = (unsigned)(size_t)fn;
    if (!SafeCall())
        return false;
    memcpy(r.out, s_out, sizeof r.out);
    // callee-saved EBX / ESI / EDI / EBP: 1 where the leaf gave back what it got
    r.kept = (r.out[2] == s_in[3] ? 1 : 0) | (r.out[3] == s_in[4] ? 2 : 0) | (r.out[4] == s_in[5] ? 4 : 0) |
             (r.out[5] == s_ebpBefore ? 8 : 0);
    r.popped = s_espAfter - s_espBefore;
    r.top = (s_fsw >> 11) & 7;
    if (r.top)
        FpuReset();
    return true;
}

// ---- generated inputs ------------------------------------------------------------------------------------------

const unsigned kBuf = 0x4000, kBufs = 4, kArena = kBuf * kBufs;
unsigned char *s_arena, *s_snap, *s_afterX;
std::vector<std::pair<unsigned, unsigned>> s_committed;   // [lo, hi) of committed memory outside the arena
unsigned s_rng = 0x2545F491u;
unsigned s_recent[8], s_nrecent;

unsigned Rand()
{
    s_rng ^= s_rng << 13;
    s_rng ^= s_rng >> 17;
    s_rng ^= s_rng << 5;
    return s_rng;
}

bool Committed(unsigned v)
{
    auto it = std::upper_bound(s_committed.begin(), s_committed.end(), std::make_pair(v, 0xFFFFFFFFu));
    if (it == s_committed.begin())
        return false;
    --it;
    return v >= it->first && v < it->second;
}

unsigned Pointer()
{
    unsigned p;
    if (s_nrecent && Rand() % 4 == 0) {
        unsigned q = s_recent[Rand() % (s_nrecent < 8 ? s_nrecent : 8)];
        unsigned off = (q - (unsigned)(size_t)s_arena) % kBuf, base = q - off;
        int d = (int)(Rand() % 33) * 4 - 64;
        int o = (int)off + d;
        if (o < 0)
            o = 0;
        if (o > (int)(kBuf - 0x1000))
            o = kBuf - 0x1000;
        p = base + o;
    } else {
        p = (unsigned)(size_t)s_arena + (Rand() % kBufs) * kBuf + (Rand() % ((kBuf - 0x1000) / 4)) * 4;
    }
    s_recent[s_nrecent++ % 8] = p;
    return p;
}

unsigned Word()
{
    unsigned r = Rand() % 100;
    if (r < 30)
        return Pointer();
    if (r < 42)
        return 0;
    if (r < 50)
        return 1;
    if (r < 62)
        return Rand() % 16;
    if (r < 72) {
        float f = ((int)(Rand() % 20001) - 10000) / 64.0f;
        unsigned u;
        memcpy(&u, &f, 4);
        return u;
    }
    unsigned v = Rand();
    if (((v >> 23) & 0xFF) == 0xFF)
        v &= ~0x00800000u;          // no NaN / infinity: x87 and SSE treat their payloads differently
    if (Committed(v))
        v &= 0xFFFF;                // never a live address outside the arena (the low 64 KB is never mapped)
    return v;
}

void FillArena()
{
    s_nrecent = 0;
    unsigned *w = (unsigned *)s_snap;
    for (unsigned i = 0; i < kArena / 4; i++)
        w[i] = Word();
}

void MapCommitted()
{
    s_committed.clear();
    MEMORY_BASIC_INFORMATION mbi;
    unsigned a = 0x10000;
    while (a < 0xFFFF0000u && VirtualQuery((void *)(size_t)a, &mbi, sizeof mbi) == sizeof mbi) {
        unsigned lo = (unsigned)(size_t)mbi.BaseAddress, hi = lo + (unsigned)mbi.RegionSize;
        if (hi <= lo)
            break;
        if (mbi.State == MEM_COMMIT && !(lo >= (unsigned)(size_t)s_arena && hi <= (unsigned)(size_t)s_arena + kArena))
            s_committed.push_back(std::make_pair(lo, hi));
        a = hi;
    }
    std::sort(s_committed.begin(), s_committed.end());
}

// a leaf's data global: its Xbox address, size in bytes, and whether the check gives it generated values
struct Global {
    unsigned va, size;
    bool random;
};

void ReadGlobal(const Global &g, unsigned char *buf) { memcpy(buf, (void *)(size_t)g.va, g.size); }
void WriteGlobal(const Global &g, const unsigned char *buf) { memcpy((void *)(size_t)g.va, buf, g.size); }

const char *NameOf(unsigned va)
{
    for (const PortCodeName *n = g_portCodeNames; n->name; n++)
        if (n->va == va)
            return n->name;
    return "";
}

bool TscClose(unsigned long long x, unsigned long long c) { return c == x || (c > x && c - x < (1ull << 40)); }

// one leaf: 0 = passed
int CheckLeaf(const PortCodeLeaf &l, unsigned want, unsigned maxAttempts, unsigned cva)
{
    unsigned kind = 0;
    const void *fc = PortCodeFunction(cva, &kind), *fx = PortLeafCopy(l.va);
    if (!fx || !fc || kind != 2) {
        printf("leafcheck: 0x%06X FAIL: no %s (kind %u)\n", l.va, !fx ? "XBE copy" : "C version", kind);
        return 1;
    }
    Global g[4];
    unsigned ng = 0;
    for (unsigned i = 0; i < 4; i++)
        if (l.globals[i]) {
            unsigned size = (l.globals[i] >> 24) & 0x7F;
            g[ng].va = l.globals[i] & 0xFFFFFF;
            g[ng].size = size ? (size > 8 ? 8 : size) : 4;
            g[ng].random = (l.globals[i] & 0x80000000u) != 0;
            ng++;
        }
    unsigned char orig[4][8], in[4][8], gx[4][8];
    for (unsigned i = 0; i < ng; i++)
        ReadGlobal(g[i], orig[i]);

    unsigned passes = 0, attempts = 0, faults = 0;
    char why[200] = "";
    while (passes < want && attempts < maxAttempts && !*why) {
        if (attempts++ % 8 == 0)
            FillArena();
        for (unsigned i = 0; i < 6; i++)
            s_in[i] = Word();
        unsigned args[8];
        for (unsigned i = 0; i < 8; i++)
            args[i] = Word();
        for (unsigned i = 0; i < ng; i++) {
            memcpy(in[i], orig[i], 8);
            if (g[i].random)
                for (unsigned b = 0; b < g[i].size; b += 4) {
                    unsigned w = Word();
                    memcpy(in[i] + b, &w, g[i].size - b < 4 ? g[i].size - b : 4);
                }
        }
        unsigned regs[6];
        memcpy(regs, s_in, sizeof regs);

        Result rx, rc;
        memcpy(s_arena, s_snap, kArena);
        for (unsigned i = 0; i < ng; i++)
            WriteGlobal(g[i], in[i]);
        memcpy(s_args, args, sizeof args);
        if (!Run(fx, rx)) {
            faults++;
            continue;
        }
        memcpy(s_afterX, s_arena, kArena);
        for (unsigned i = 0; i < ng; i++)
            ReadGlobal(g[i], gx[i]);

        memcpy(s_arena, s_snap, kArena);
        for (unsigned i = 0; i < ng; i++)
            WriteGlobal(g[i], in[i]);
        memcpy(s_args, args, sizeof args);
        memcpy(s_in, regs, sizeof regs);
        if (!Run(fc, rc)) {
            sprintf(why, "the C version faulted where the XBE copy did not");
            break;
        }
        if (rx.popped != rc.popped)
            sprintf(why, "stack clean-up %u vs %u bytes", rx.popped - 0, rc.popped);
        else if (rx.top != rc.top)
            sprintf(why, "x87 stack depth %u vs %u", rx.top, rc.top);
        else if (rx.kept != rc.kept || rc.kept != 15)
            sprintf(why, "callee-saved EBX/ESI/EDI/EBP kept: mask %X vs %X", rx.kept, rc.kept);
        else if ((l.flags & LEAF_EAX) && rx.out[0] != rc.out[0] &&
                 !((l.flags & LEAF_TSC) && TscClose(((unsigned long long)rx.out[1] << 32) | rx.out[0],
                                                    ((unsigned long long)rc.out[1] << 32) | rc.out[0])))
            sprintf(why, "EAX %08X vs %08X", rx.out[0], rc.out[0]);
        if (!*why && memcmp(s_afterX, s_arena, kArena)) {
            unsigned o = 0;
            while (s_afterX[o] == s_arena[o])
                o++;
            o &= ~3u;
            unsigned a, b;
            memcpy(&a, s_afterX + o, 4);
            memcpy(&b, s_arena + o, 4);
            sprintf(why, "memory differs at arena+0x%X: %08X vs %08X", o, a, b);
        }
        for (unsigned i = 0; i < ng && !*why; i++) {
            unsigned char gc[8];
            ReadGlobal(g[i], gc);
            if (memcmp(gx[i], gc, g[i].size)) {
                unsigned long long x = 0, c = 0;
                memcpy(&x, gx[i], g[i].size);
                memcpy(&c, gc, g[i].size);
                if (!((l.flags & LEAF_TSC) && g[i].size == 8 && TscClose(x, c)))
                    sprintf(why, "global 0x%06X: %llX vs %llX", g[i].va, x, c);
            }
        }
        if (*why) {
            printf("leafcheck: 0x%06X   inputs: EAX..EDI %08X %08X %08X %08X %08X %08X args %08X %08X %08X %08X %08X\n",
                   l.va, regs[0], regs[1], regs[2], regs[3], regs[4], regs[5], args[0], args[1], args[2], args[3],
                   args[4]);
            break;
        }
        passes++;
    }
    for (unsigned i = 0; i < ng; i++)
        WriteGlobal(g[i], orig[i]);
    if (!*why && passes < want / 4)
        sprintf(why, "only %u runs without a fault in %u attempts", passes, attempts);
    printf("leafcheck: 0x%06X %-34s %4u B %s %u runs (%u faulting inputs skipped)%s%s\n", l.va, NameOf(l.va), l.size,
           *why ? "FAIL" : "PASS", passes, faults, *why ? ": " : "", why);
    return *why ? 1 : 0;
}

}  // namespace

int PortLeafCheck()
{
    __asm fnstcw s_fpcw
    // the arena between reserved, inaccessible 64 KB blocks
    unsigned char *res = (unsigned char *)VirtualAlloc(NULL, kArena * 3, MEM_RESERVE, PAGE_NOACCESS);
    s_arena = res ? (unsigned char *)VirtualAlloc(res + kArena, kArena, MEM_COMMIT, PAGE_READWRITE) : 0;
    s_snap = (unsigned char *)malloc(kArena);
    s_afterX = (unsigned char *)malloc(kArena);
    if (!s_arena || !s_snap || !s_afterX) {
        printf("leafcheck: no memory\n");
        return 1;
    }
    MapCommitted();
    if (const char *s = getenv("B3_LEAFCHECK_SEED"))
        s_rng = (unsigned)strtoul(s, 0, 0) | 1;
    unsigned want = 2000;
    if (const char *s = getenv("B3_LEAFCHECK_RUNS"))
        want = (unsigned)strtoul(s, 0, 0);
    // B3_LEAFCHECK_SHIFT=1: a negative control, each XBE copy against the NEXT leaf's C version (all but the pairs
    // that really behave alike must fail)
    const char *shift = getenv("B3_LEAFCHECK_SHIFT");
    bool shifted = shift && *shift == '1';
    unsigned n = 0, bad = 0, bytes = 0;
    for (const PortCodeLeaf *l = g_portCodeLeaves; l->va; l++) {
        unsigned cva = shifted ? (l[1].va ? l[1].va : g_portCodeLeaves[0].va) : l->va;
        bad += CheckLeaf(*l, want, want * 40, cva);
        n++;
        bytes += l->size;
    }
    printf("leafcheck: %u leaves (%u bytes of XBE code), %u passed, %u failed\n", n, bytes, n - bad, bad);
    fflush(stdout);
    return (int)bad;
}
