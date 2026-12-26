// online_r550. Part of online_010.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "core/consts/oldnames.h"
#include <stddef.h>
#include "cg1/spheretree.h"
#include "core/rdataconst.h"

// FUNCTION: 0x001bef30
// Carves `memory` into `count` aligned elements of `size` bytes and chains them; each one is
// filled from `init` when given.
// g21: memoryBytes (the bytes available at `memory`) is never read here, and LTCG drops it from the convention
// (EAX / EBX / ESI + 3 pushed, ret 0xC as the game); the callers' argument expressions are what the game's
// code shows (InitPoolView2D 0x1C17F0 42 -> 9, InitSpriteView 0x1C6660 MATCH without a volatile). In the
// whole-program link this function lost EBX to two aligned holders above InitSpriteView (loadscreen 0x63050's
// deleted __m128 temporary, hud_008 Construct's CVec4 locals): fixed there, 58 -> 17.
// k3s 17 -> MATCH: m_stride and m_count stored in both arms of `if (init)`. Only the pair works (m_stride alone in
// both arms, or m_count alone: 17). About 50 other forms (loops, declarations, types) had left the EBP / EDI swap.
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
        // matching: both arms store the pair; VC merges them after counting the uses, which gives stride EDI
        m_stride = stride;
        m_count = count;
    }
}

// FUNCTION: 0x001beff0
// Re-chains the free nodes in address order.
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
