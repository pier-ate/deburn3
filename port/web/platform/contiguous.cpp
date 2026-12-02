// deburn3 web build: the Xbox's contiguous memory (port/web/include/port/contiguous.h). One arena in the module's
// zero-initialised data (no bytes in the .wasm), a first-fit allocator over it as in port/platform/contiguous.cpp; a
// block's "physical" address is its linear address (WebAssembly cannot map one memory at two addresses).
#include <windows.h>

#include <port/contiguous.h>

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

struct Range { unsigned long start, size; };   // offsets into s_arena

alignas(4096) char s_arena[PORT_CONTIGUOUS_SIZE];
const int kMaxRanges = 4096;
Range s_free[kMaxRanges] = {{0x1000, PORT_CONTIGUOUS_SIZE - 0x1000}};
int s_numFree = 1;
Range s_used[kMaxRanges];
int s_numUsed;
pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;

void Fail(const char *what)
{
    fprintf(stderr, "deburn3: contiguous memory: %s\n", what);
    fflush(stderr);
    abort();
}

void AddFree(unsigned long start, unsigned long size)
{
    int i = 0;
    while (i < s_numFree && s_free[i].start < start)
        i++;
    bool left = i > 0 && s_free[i - 1].start + s_free[i - 1].size == start;
    bool right = i < s_numFree && start + size == s_free[i].start;
    if (left && right) {
        s_free[i - 1].size += size + s_free[i].size;
        memmove(&s_free[i], &s_free[i + 1], (s_numFree - i - 1) * sizeof(Range));
        s_numFree--;
    } else if (left) {
        s_free[i - 1].size += size;
    } else if (right) {
        s_free[i].start = start;
        s_free[i].size += size;
    } else {
        if (s_numFree == kMaxRanges)
            Fail("too many free ranges");
        memmove(&s_free[i + 1], &s_free[i], (s_numFree - i) * sizeof(Range));
        s_free[i].start = start;
        s_free[i].size = size;
        s_numFree++;
    }
}

}  // namespace

void *PortContiguousAlloc(unsigned long size, unsigned long alignment)
{
    if ((size_t)s_arena + sizeof s_arena > 0x10000000u)
        Fail("the arena is not below 0x10000000 (the game masks physical addresses with 0x0FFFFFFF)");
    if (alignment < 16)
        alignment = 16;
    size = (size + 15) & ~15ul;
    if (!size)
        size = 16;
    void *result = NULL;
    unsigned long base = (unsigned long)(size_t)s_arena;   // 4 KB aligned: offsets keep the alignment
    pthread_mutex_lock(&s_lock);
    for (int i = 0; i < s_numFree; i++) {
        unsigned long start = ((base + s_free[i].start + alignment - 1) & ~(alignment - 1)) - base;
        unsigned long end = s_free[i].start + s_free[i].size;
        if (start + size > end || start < s_free[i].start)
            continue;
        if (s_numUsed == kMaxRanges)
            Fail("too many blocks");
        Range r = s_free[i];
        memmove(&s_free[i], &s_free[i + 1], (s_numFree - i - 1) * sizeof(Range));
        s_numFree--;
        if (start > r.start)
            AddFree(r.start, start - r.start);
        if (start + size < end)
            AddFree(start + size, end - start - size);
        s_used[s_numUsed].start = start;
        s_used[s_numUsed].size = size;
        s_numUsed++;
        result = s_arena + start;
        memset(result, 0, size);
        break;
    }
    pthread_mutex_unlock(&s_lock);
    if (!result)
        fprintf(stderr, "deburn3: contiguous memory: no room for %lu bytes\n", size);
    return result;
}

void PortContiguousFree(void *block)
{
    if (!block)
        return;
    unsigned long off = (unsigned long)((char *)block - s_arena);
    pthread_mutex_lock(&s_lock);
    for (int i = 0; i < s_numUsed; i++) {
        if (s_used[i].start == off) {
            AddFree(s_used[i].start, s_used[i].size);
            s_used[i] = s_used[--s_numUsed];
            pthread_mutex_unlock(&s_lock);
            return;
        }
    }
    pthread_mutex_unlock(&s_lock);
    fprintf(stderr, "deburn3: contiguous memory: free of an unknown block %p\n", block);
}

extern "C" LPVOID WINAPI XPhysicalAlloc(SIZE_T size, ULONG_PTR, ULONG_PTR alignment, DWORD)
{
    return PortContiguousAlloc((unsigned long)size, alignment ? (unsigned long)alignment : 0x1000);
}
extern "C" VOID WINAPI XPhysicalFree(LPVOID p) { PortContiguousFree(p); }
extern "C" void *__stdcall MmAllocateContiguousMemory(unsigned long size) { return PortContiguousAlloc(size, 0x1000); }
extern "C" void *__stdcall MmAllocateContiguousMemoryEx(unsigned long size, unsigned long, unsigned long,
                                                        unsigned long alignment, unsigned long)
{
    return PortContiguousAlloc(size, alignment ? alignment : 0x1000);
}
extern "C" void __stdcall MmFreeContiguousMemory(void *p) { PortContiguousFree(p); }
extern "C" unsigned long __stdcall MmGetPhysicalAddress(void *p) { return PortPhysical(p); }
