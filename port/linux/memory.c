/* The Linux build: memory below 4 GB.
 *
 *   0x002CC000 - 0x0076C000   the Xbox' data, at its own addresses (port/platform/xbedata.cpp fills it)
 *   0x00800000 - 0x42000000   the executable, not relocatable (link.py); behind it, at a random distance of up to 1 GB, Linux' own heap
 *   0x42000000 - 0x77800000   the game's heap: malloc and new of the game's objects, and SDL's (the sound code keeps an SDL object)
 *   0x77800000 - 0x7F800000   stacks of the game's threads, the main thread's among them
 *   0x80000000, 0xF0000000    the Xbox' video memory, twice (port/platform/contiguous.cpp)
 *
 * The heap is a two-level segregated fit: free blocks in lists by size, the neighbours of a freed block joined at once. */
#include "w32.h"

#include <errno.h>
#include <linux/futex.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <unistd.h>

#define XBOX_LO 0x002CC000ul
#define XBOX_HI 0x0076C000ul
#define STACK_LO HEAP_HI
#define STACK_SIZE 0x00200000ul     /* (Windows gives a thread 1 MB) */
#define STACKS 64

/* ---- locks ---- */
static long futex(int *at, int op, int value)
{
    return syscall(SYS_futex, at, op | FUTEX_PRIVATE_FLAG, value, NULL, NULL, 0);
}

void b3_lock(int *l)
{
    int c = 0;
    if (__atomic_compare_exchange_n(l, &c, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
        return;
    for (int spin = 0; spin < 100; spin++) {
        c = 0;
        if (__atomic_compare_exchange_n(l, &c, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
            return;
        __builtin_ia32_pause();
    }
    while (__atomic_exchange_n(l, 2, __ATOMIC_ACQUIRE))
        futex(l, FUTEX_WAIT, 2);
}

void b3_unlock(int *l)
{
    if (__atomic_exchange_n(l, 0, __ATOMIC_RELEASE) == 2)
        futex(l, FUTEX_WAKE, 1);
}

/* ---- the heap ---- */
typedef struct Block {
    uint32_t before;        /* size of the block in front of this one */
    uint32_t size;          /* with this head, a multiple of 16; bit 0: in use */
    uint32_t want;          /* bytes asked for */
    uint32_t pad;
    uint32_t next, prev;    /* free blocks only: the list */
} Block;
enum { HEAD = 16, SMALLEST = 32, ROWS = 32, COLS = 16 };

static uint32_t s_list[ROWS][COLS], s_row, s_col[ROWS];
static int s_heapLock;

static Block *at(uint32_t a) { return (Block *)(uintptr_t)a; }
static uint32_t addr(const void *p) { return (uint32_t)(uintptr_t)p; }

static void place(uint32_t size, int *r, int *c)
{
    *r = 31 - __builtin_clz(size);
    *c = (size >> (*r - 4)) & 15;
}

static void put(Block *b)
{
    int r, c;
    place(b->size, &r, &c);
    b->prev = 0;
    b->next = s_list[r][c];
    if (b->next)
        at(b->next)->prev = addr(b);
    s_list[r][c] = addr(b);
    s_row |= 1u << r;
    s_col[r] |= 1u << c;
}

static void take(Block *b)
{
    int r, c;
    place(b->size, &r, &c);
    if (b->next)
        at(b->next)->prev = b->prev;
    if (b->prev)
        at(b->prev)->next = b->next;
    else if (!(s_list[r][c] = b->next) && !(s_col[r] &= ~(1u << c)))
        s_row &= ~(1u << r);
}

static Block *find(uint32_t size)
{
    int r, c;
    uint32_t up = size + (1u << (31 - __builtin_clz(size) - 4)) - 1;     /* every block of that list is large enough */
    place(up, &r, &c);
    uint32_t m = s_col[r] & (~0u << c);
    if (!m) {
        uint32_t rows = r == 31 ? 0 : s_row & (~0u << (r + 1));
        if (!rows)
            return NULL;
        r = __builtin_ctz(rows);
        m = s_col[r];
    }
    return at(s_list[r][__builtin_ctz(m)]);
}

static Block *after(Block *b) { return (Block *)((char *)b + (b->size & ~1u)); }

void *b3_low_alloc(size_t n)
{
    if (n > HEAP_HI - HEAP_LO - 4096)
        return NULL;
    uint32_t size = ((uint32_t)n + HEAD + 15) & ~15u;
    if (size < SMALLEST)
        size = SMALLEST;
    b3_lock(&s_heapLock);
    Block *b = find(size);
    if (b) {
        take(b);
        if (b->size - size >= SMALLEST) {
            Block *rest = (Block *)((char *)b + size);
            rest->size = b->size - size;
            rest->before = size;
            after(rest)->before = rest->size;
            b->size = size;
            put(rest);
        }
        b->size |= 1;
        b->want = (uint32_t)n;
    }
    b3_unlock(&s_heapLock);
    return b ? (char *)b + HEAD : NULL;
}

void b3_low_free(void *p)
{
    if (!p)
        return;
    Block *b = (Block *)((char *)p - HEAD);
    if (addr(p) < HEAP_LO || (uintptr_t)p >= HEAP_HI || ((uintptr_t)p & 15) || !(b->size & 1))
        b3_crash_here("free of a block that the heap does not have");
    b3_lock(&s_heapLock);
    b->size &= ~1u;
    Block *n = after(b);
    if (!(n->size & 1)) {
        take(n);
        b->size += n->size;
    }
    if (b->before) {
        Block *l = (Block *)((char *)b - b->before);
        if (!(l->size & 1)) {
            take(l);
            l->size += b->size;
            b = l;
        }
    }
    after(b)->before = b->size;
    put(b);
    if (b->size >= 8u << 20 && b->size < 256u << 20) {      /* give the pages of a large one back */
        uintptr_t lo = ((uintptr_t)b + sizeof *b + 4095) & ~4095ul, hi = (uintptr_t)after(b) & ~4095ul;
        madvise((void *)lo, hi - lo, MADV_DONTNEED);
    }
    b3_unlock(&s_heapLock);
}

static size_t size_of(const void *p) { return ((const Block *)((const char *)p - HEAD))->want; }

char *b3_low_text(const char *s)
{
    size_t n = strlen(s) + 1;
    char *t = b3_low_alloc(n);
    return t ? memcpy(t, s, n) : NULL;
}

static void map(uintptr_t lo, uintptr_t hi, const char *what)
{
    void *p = mmap((void *)lo, hi - lo, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0);
    if (p == (void *)lo)
        return;
    fprintf(stderr, "deburn3: %s: the memory at %#lx is not to be had (%s)\n", what, (unsigned long)lo, p == MAP_FAILED ? strerror(errno) : "taken");
    _exit(1);
}

void b3_memory_init(void)
{
    map(XBOX_LO, XBOX_HI, "the game's data");
    map(HEAP_LO, HEAP_HI, "the heap");
    map(STACK_LO, STACK_LO + STACKS * STACK_SIZE, "the stacks");
    for (int i = 0; i < STACKS; i++)            /* a stack that runs over stops here */
        mprotect((void *)(STACK_LO + i * STACK_SIZE), 65536, PROT_NONE);
    Block *b = at(HEAP_LO);
    b->size = HEAP_HI - HEAP_LO - 64;
    Block *end = after(b);
    end->before = b->size;
    end->size = 1;
    put(b);
}

/* ---- stacks ---- */
static int s_stackLock;
static unsigned char s_stackUsed[STACKS];

void *b3_low_stack(size_t *size)
{
    void *p = NULL;
    b3_lock(&s_stackLock);
    for (int i = 0; i < STACKS && !p; i++)
        if (!s_stackUsed[i]) {
            s_stackUsed[i] = 1;
            p = (void *)(STACK_LO + i * STACK_SIZE + 65536);
        }
    b3_unlock(&s_stackLock);
    *size = STACK_SIZE - 65536;
    return p;
}

void b3_low_stack_free(void *stack)
{
    b3_lock(&s_stackLock);
    s_stackUsed[((uintptr_t)stack - STACK_LO) / STACK_SIZE] = 0;
    b3_unlock(&s_stackLock);
}

__asm__(".text\n.globl b3_call_on\n.type b3_call_on, @function\nb3_call_on:\n"
        "\t.cfi_startproc\n\tpushq %rbp\n\t.cfi_def_cfa_offset 16\n\t.cfi_offset %rbp, -16\n\tmovq %rsp, %rbp\n\t.cfi_def_cfa_register %rbp\n"
        "\tmovq %rdi, %rsp\n\tandq $-16, %rsp\n\tmovq %rdx, %rdi\n\tcallq *%rsi\n\tmovq %rbp, %rsp\n\tpopq %rbp\n\t.cfi_def_cfa %rsp, 8\n\tret\n"
        "\t.cfi_endproc\n.size b3_call_on, .-b3_call_on\n"
        /* the stacks are there whole: nothing to touch page by page */
        ".globl w32___chkstk\nw32___chkstk:\n\tret\n");

void b3_default_float_mode(void) { __builtin_ia32_ldmxcsr(0x1F80); }

/* ---- the C library's functions ---- */
W void *w32_malloc(size_t n) { return b3_low_alloc(n); }
W void w32_free(void *p) { b3_low_free(p); }
W void *w32_operator_new(size_t n)
{
    void *p = b3_low_alloc(n ? n : 1);
    if (!p)
        b3_crash_here("out of memory");
    return p;
}
W void w32_operator_delete(void *p, size_t n)
{
    (void)n;
    b3_low_free(p);
}
W void *w32_calloc(size_t n, size_t size)
{
    size_t all;
    if (__builtin_mul_overflow(n, size, &all))
        return NULL;
    void *p = b3_low_alloc(all);
    return p ? memset(p, 0, all) : NULL;
}
W void *w32_realloc(void *p, size_t n)
{
    if (!p)
        return b3_low_alloc(n);
    if (!n) {
        b3_low_free(p);
        return NULL;
    }
    Block *b = (Block *)((char *)p - HEAD);
    if (n + HEAD <= (b->size & ~1u) && n + HEAD > (b->size & ~1u) / 2) {
        b->want = (uint32_t)n;
        return p;
    }
    void *q = b3_low_alloc(n);
    if (q) {
        size_t old = size_of(p);
        memcpy(q, p, old < n ? old : n);
        b3_low_free(p);
    }
    return q;
}

/* in front of an aligned block: where it really starts */
W void w32__aligned_free(void *p)
{
    if (p)
        b3_low_free(((void **)p)[-1]);
}
static void *aligned(void *old, size_t n, size_t align, int zero)
{
    if (old && !n) {
        w32__aligned_free(old);
        return NULL;
    }
    if (align < 16)
        align = 16;
    char *raw = b3_low_alloc(n + align + 16);
    if (!raw)
        return NULL;
    char *p = (char *)(((uintptr_t)raw + 16 + align - 1) & ~(align - 1));
    ((void **)p)[-1] = raw;
    size_t have = 0;
    if (old) {
        char *start = ((char **)old)[-1];
        have = size_of(start) - (size_t)((char *)old - start);
        memcpy(p, old, have < n ? have : n);
        b3_low_free(start);
    }
    if (zero && have < n)
        memset(p + have, 0, n - have);
    /* the block ends where the caller thinks it does, for the next call */
    ((Block *)(raw - HEAD))->want = (uint32_t)(p - raw + n);
    return p;
}
W void *w32__aligned_realloc(void *p, size_t n, size_t align) { return aligned(p, n, align, 0); }
W void *w32__aligned_recalloc(void *p, size_t count, size_t size, size_t align) { return aligned(p, count * size, align, 1); }

/* a copy from or to an address that may not be there: 0 instead of a fault (port/platform/testscript.cpp) */
W int w32_PortCopyMemory(void *to, const void *from, size_t n)
{
    struct iovec a = {to, n}, b = {(void *)from, n};
    return process_vm_readv(getpid(), &a, 1, &b, 1, 0) == (ssize_t)n;
}

/* ---- port/platform/contiguous.cpp's two views of one piece of memory ---- */
W void *w32_CreateFileMappingA(void *file, void *sa, DWORD protect, DWORD high, DWORD low, const char *name)
{
    (void)file; (void)sa; (void)protect; (void)high; (void)name;
    int fd = memfd_create("deburn3 video memory", MFD_CLOEXEC);
    if (fd < 0 || ftruncate(fd, low)) {
        b3_errno();
        return NULL;
    }
    return (void *)(uintptr_t)(fd + 1);
}
W void *w32_MapViewOfFileEx(void *mapping, DWORD access, DWORD high, DWORD low, size_t size, void *where)
{
    (void)access; (void)high;
    void *p = mmap(where, size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED_NOREPLACE, (int)(uintptr_t)mapping - 1, low);
    if (p == MAP_FAILED) {
        b3_errno();
        return NULL;
    }
    return p;
}
