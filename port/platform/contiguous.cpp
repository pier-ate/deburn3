// PC port: the Xbox's contiguous memory map (port/include/port/contiguous.h): one section mapped at the cached
// alias 0x80000000 and the write-combined alias 0xF0000000, and a first-fit allocator over its offsets (the
// "physical" addresses). XPhysicalAlloc / XPhysicalFree and MmAllocateContiguousMemory(Ex) /
// MmFreeContiguousMemory / MmGetPhysicalAddress allocate from it.
#include <windows.h>

#include <port/contiguous.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

struct Range { unsigned long start, size; };

// Free ranges sorted by address and used blocks (start, size), both small arrays: the game makes a few hundred
// contiguous allocations at most.
const int kMaxRanges = 4096;
Range s_free[kMaxRanges];
int s_numFree;
Range s_used[kMaxRanges];
int s_numUsed;
CRITICAL_SECTION s_lock;
bool s_ready;

void Fail(const char *what)
{
    fprintf(stderr, "deburn3: contiguous memory: %s (error %lu)\n", what, GetLastError());
    fflush(stderr);
    abort();
}

void Init()
{
    if (s_ready)
        return;
    InitializeCriticalSection(&s_lock);
    HANDLE section = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, PORT_CONTIGUOUS_SIZE, NULL);
    if (!section)
        Fail("CreateFileMapping");
    if (MapViewOfFileEx(section, FILE_MAP_ALL_ACCESS, 0, 0, PORT_CONTIGUOUS_SIZE,
                        (void *)(size_t)PORT_CONTIGUOUS_CACHED) != (void *)(size_t)PORT_CONTIGUOUS_CACHED)
        Fail("cannot map the cached alias at 0x80000000 (is the exe large-address-aware?)");
    if (MapViewOfFileEx(section, FILE_MAP_ALL_ACCESS, 0, 0, PORT_CONTIGUOUS_SIZE,
                        (void *)(size_t)PORT_CONTIGUOUS_WC) != (void *)(size_t)PORT_CONTIGUOUS_WC)
        Fail("cannot map the write-combined alias at 0xF0000000");
    // physical page 0 stays unused: a zero Data / address means "none"
    s_free[0].start = 0x1000;
    s_free[0].size = PORT_CONTIGUOUS_SIZE - 0x1000;
    s_numFree = 1;
    s_ready = true;
}

void AddFree(unsigned long start, unsigned long size)
{
    int i = 0;
    while (i < s_numFree && s_free[i].start < start)
        i++;
    // merge with the neighbours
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
    Init();
    if (alignment < 16)
        alignment = 16;
    size = (size + 15) & ~15ul;
    if (!size)
        size = 16;
    void *result = NULL;
    EnterCriticalSection(&s_lock);
    for (int i = 0; i < s_numFree; i++) {
        unsigned long start = (s_free[i].start + alignment - 1) & ~(alignment - 1);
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
        result = PortContiguousVirtual(start);
        memset(result, 0, size);
        break;
    }
    LeaveCriticalSection(&s_lock);
    if (!result)
        fprintf(stderr, "deburn3: contiguous memory: no room for %lu bytes\n", size);
    return result;
}

void PortContiguousFree(void *block)
{
    if (!block)
        return;
    Init();
    unsigned long phys = PortPhysical(block);
    EnterCriticalSection(&s_lock);
    for (int i = 0; i < s_numUsed; i++) {
        if (s_used[i].start == phys) {
            AddFree(s_used[i].start, s_used[i].size);
            s_used[i] = s_used[--s_numUsed];
            LeaveCriticalSection(&s_lock);
            return;
        }
    }
    LeaveCriticalSection(&s_lock);
    fprintf(stderr, "deburn3: contiguous memory: free of an unknown block %p\n", block);
}

// ---- the XAPI / kernel entry points ----
extern "C" LPVOID WINAPI XPhysicalAlloc(SIZE_T size, ULONG_PTR maxAddress, ULONG_PTR alignment, DWORD protect)
{
    (void)maxAddress; (void)protect;   // every block is below any limit; cached and write-combined both map it
    return PortContiguousAlloc((unsigned long)size, alignment ? (unsigned long)alignment : 0x1000);
}
extern "C" VOID WINAPI XPhysicalFree(LPVOID p) { PortContiguousFree(p); }

extern "C" void *__stdcall MmAllocateContiguousMemory(unsigned long size) { return PortContiguousAlloc(size, 0x1000); }
extern "C" void *__stdcall MmAllocateContiguousMemoryEx(unsigned long size, unsigned long lowest,
                                                        unsigned long highest, unsigned long alignment,
                                                        unsigned long protect)
{
    (void)lowest; (void)highest; (void)protect;
    return PortContiguousAlloc(size, alignment ? alignment : 0x1000);
}
extern "C" void __stdcall MmFreeContiguousMemory(void *p) { PortContiguousFree(p); }
extern "C" unsigned long __stdcall MmGetPhysicalAddress(void *p) { return PortPhysical(p); }
