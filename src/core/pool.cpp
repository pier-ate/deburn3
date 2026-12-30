// A pool of elements of one size in a block of memory (CPool).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include <stddef.h>
#include "cg1/spheretree.h"
#include "core/rdataconst.h"
#include "core/threadhandle.h"

// Not of the pool: the thread table and memory that nothing in the game touches. In the game they belong to files between
// cg1/online/lobbyclient and cg1/render2d/uilist whose code is gone (the PS2 version has GtThreadMgr.cpp).
SThreadHandle g_threads[4];                              // 0x0049FA54
char g_unknown49FA74[0x24];                              // 0x0049FA74

// FUNCTION: 0x001bef30
// Carves `memory` into `count` aligned elements of `size` bytes and chains them; each one is
// filled from `init` when given.
// memoryBytes, the bytes available at `memory`, is never read, but the callers (0x1C17F0, 0x1C6660) work it out.
void CPool::Init(int size, int align, int count, const void *init, void *memory, int memoryBytes)
{
    if (align == 0)
        m_align = 1;
    else
        m_align = align;
    if (count == 0) {
        m_block = NULL;
        m_stride = size;
        m_count = 0;
        m_free = NULL;
        return;
    }
    SPoolNode *node = (SPoolNode *)((((int)memory + m_align + 7) & ~(m_align - 1)) - 8);
    int stride = (m_align + size + 7) & ~(m_align - 1);
    m_block = node;
    m_free = node;
    node->m_prev = NULL;
    for (unsigned int i = 1; i < (unsigned int)count; i++) {
        SPoolNode *prev;
        prev = node;
        node = (SPoolNode *)((char *)node + stride);
        prev->m_next = node;
        node->m_prev = prev;
    }
    node->m_next = NULL;
    if (init) {
        SPoolNode *n = m_free;
        do {
            char *dst = (char *)(n + 1);
            const char *src = (const char *)init;
            for (int j = size; j != 0; j--)
                *dst++ = *src++;
            n = n->m_next;
        } while (n);
        m_stride = stride;
        m_count = count;
    } else {
        // ONLY-MATCHING: both arms store the pair, the compiler merges them
        m_stride = stride;
        m_count = count;
    }
}

// FUNCTION: 0x001beff0
// Re-chains the free nodes in address order. First every free node gets the mark m_prev = 1, which no real address has; then the
// block is walked from its start and the marked nodes are linked, until all are found.
void CPool::RebuildFreeList()
{
    if (m_block == NULL || m_free == NULL)
        return;
    int count = 0;
    for (SPoolNode *n = m_free; n; n = n->m_next) {
        n->m_prev = (SPoolNode *)1;
        count++;
    }
    SPoolNode *prev = NULL;
    for (SPoolNode *n = m_block; ; n = (SPoolNode *)((char *)n + m_stride)) {
        if (n->m_prev == (SPoolNode *)1) {
            if (prev == NULL) {
                m_free = n;
                n->m_prev = NULL;
            } else {
                prev->m_next = n;
                n->m_prev = prev;
            }
            prev = n;
            if (--count == 0) {
                n->m_next = NULL;
                return;
            }
        }
    }
}
