// Streamed world geometry (config/tu_split.csv tu 507, 0x19C640-0x19DBF0, .CRT$XCU segment 488).
// The pool reads blocks of "<track>streamed.dat" into status-table locks; each streamer keeps a
// ring of geometry (A) and lighting (B) blocks around its view. Placeholder names.
#include <string.h>
#include "world/worldstream.h"
#include "game/locks.h"
#include "game/statustable.h"

extern CStatusTable g_statusTable;      // 0x003F9CC0

// The collision/geometry helpers the blocks hand off to (world_00x, cg1).
struct SBlockGeometry;
void FixupGeometry(void *geometry);                             // 0x19B440 (geometry=ECX)
void RegisterGeometry(void *geometry);                           // 0x1B02B0 (geometry=ECX)
struct CCollMesh
{
    int Query(const void *a, void *b);                          // 0x1AF980 (this=EDI, ret 8)
};
void __stdcall WalkMesh(int mesh, void *fn, void *a, void *b);  // 0x1AFF70 (ret 0x10)

// FUNCTION: 0x0019c640
void UnpackLight(const SPackedLight *p, SLight *light)
{
    float *c = light->c;
    const float scale = 1.0f / 128.0f;
    float f;
    f = p->c[0] * 1.6f;
    c[0] = f * scale;
    f = p->c[1] * 0.6f;
    c[1] = f * scale;
    f = p->c[2] * 0.6f;
    c[2] = f * scale;
    f = p->c[3] * 0.6f;
    c[3] = f * scale;
    int i = 4;
    do {
        f = p->c[i] * 0.4f;
        c[i] = f * scale;
        i++;
    } while (i < 9);
}

// FUNCTION: 0x0019c6e0 ?Reset@CWorldStream@@
void CWorldStream::Reset()
{
    m_18 = false;
    m_flush = false;
    m_doneA = false;
    m_doneB = false;
    m_locked = false;
    m_busy = false;
    m_phase = 0;
    m_stepA = 0;
    m_stepB = 0;
    m_owner = -1;
    m_section = 0;
    m_slotB = -1;
    m_slotA = -1;
    m_nextB = -1;
    m_nextA = -1;
    m_curB = -1;
    m_curA = -1;
    m_loadedB = -1;
    m_loadedA = -1;
    m_4C = -1;
    m_48 = -1;
    m_numB = -1;
    m_numA = -1;
    m_wantB = -1;
    m_wantA = -1;
    g_streamOwner = -1;
    m_state = 1;
}

// FUNCTION: 0x0019c740 ?Start@CWorldStream@@  (NONMATCHING: register allocation of the release/acquire loops and the shared-tail layout of the state switch differ)
// Run the start-up states: claim the slots, queue the first blocks, then stream until the ring
// is full. Returns true once streaming (or when there is nothing to do).
bool CWorldStream::Start(bool flag, int owner)
{
    switch (m_state) {
    case 1:
    case 24:
        g_streamOwner = -1;
        m_18 = flag;
        m_owner = owner;
        m_locked = false;
        m_flush = false;
        m_doneA = false;
        m_doneB = false;
        m_phase = 0;
        m_stepA = 0;
        m_stepB = 0;
        m_section = 0;
        m_slotB = -1;
        m_slotA = -1;
        m_loadedB = -1;
        m_loadedA = -1;
        m_wantB = -1;
        m_wantA = -1;
        m_4C = -1;
        m_48 = -1;
        m_numA = 10;
        m_numB = 18;
        m_busy = true;
        m_state = 2;
    case 2:
        for (int i = 0; i < 9; i++)
            m_light[i] = 0.0f;
        memset(m_near[0], 0, sizeof(m_near[0]));
        memset(m_near[1], 0, sizeof(m_near[1]));
        memset(m_near[2], 0, sizeof(m_near[2]));
        m_1C4 = 0;
        m_1C8 = 0;
        if (!m_busy && !g_streamPool.m_open)
            goto stream;
        g_streamOwner = -1;
        m_locked = false;
        for (int i = 0; i < m_numA; i++) {
            if (m_blocksA[i]) {
                g_streamPool.ReleaseA(m_blocksA[i]);
                m_blocksA[i] = 0;
            }
        }
        for (int i = 0; i < m_numB; i++) {
            if (m_blocksB[i]) {
                g_streamPool.ReleaseB(m_blocksB[i]);
                m_blocksB[i] = 0;
            }
        }
        m_state = 4;
        return false;
    case 4: {
        int count = g_streamIndex->m_numSections;
        if (g_streamPool.m_file->Poll() != 1)
            return false;
        for (int i = 0; i < m_numA - 1; i++) {
            if (!m_blocksA[i]) {
                m_blocksA[i] = g_streamPool.AcquireA();
                if (!m_blocksA[i])
                    return false;
            }
        }
        for (int i = 0; i < m_numB - 1; i++) {
            if (!m_blocksB[i]) {
                m_blocksB[i] = g_streamPool.AcquireB();
                if (!m_blocksB[i])
                    return false;
            }
        }
        m_flush = false;
        m_doneA = false;
        m_doneB = false;
        m_phase = 0;
        m_stepA = 0;
        m_stepB = 0;
        m_loadedA = 0;
        m_loadedB = 0;
        m_4C = 0;
        m_48 = 0;
        m_nextB = (g_streamPool.m_section + count - 8) % count;
        m_nextA = (g_streamPool.m_section + count - 4) % count;
        m_wantB = 17;
        m_wantA = 9;
        m_busy = false;
    }
    stream:
        m_state = 5;
    case 5:
        Update();
        if (!m_flush)
            return false;
        m_curB = 8;
        m_curA = 4;
        m_4C = 8;
        m_48 = 4;
        m_state = 2;
        return true;
    default:
        return true;
    }
}

// FUNCTION: 0x0019ca30 ?Stop@CWorldStream@@
// Give every block back to the pool and drop out of the ring.
void CWorldStream::Stop()
{
    for (int i = 0; i < m_numA; i++) {
        if (m_blocksA[i]) {
            g_streamPool.ReleaseA(m_blocksA[i]);
            m_blocksA[i] = 0;
        }
    }
    for (int i = 0; i < m_numB; i++) {
        if (m_blocksB[i]) {
            for (int j = 0; j < g_streamPool.m_numB; j++) {
                if (m_blocksB[i] == g_streamPool.m_blocksB[j]) {
                    if (g_statusTable.mode == 2)
                        g_statusTable.r5d0[j].state = kStatusDone;
                    else
                        g_statusTable.r220[j].state = kStatusDone;
                    g_streamPool.m_blocksB[j] = 0;
                    break;
                }
            }
            m_blocksB[i] = 0;
        }
    }
    m_flush = false;
    m_doneA = false;
    m_doneB = false;
    m_slotB = -1;
    m_slotA = -1;
    m_nextB = -1;
    m_nextA = -1;
    m_curB = -1;
    m_curA = -1;
    m_loadedB = -1;
    m_loadedA = -1;
    m_numB = -1;
    m_numA = -1;
    m_wantB = -1;
    m_wantA = -1;
    m_4C = -1;
    m_48 = -1;
    m_state = 24;
    g_streamOwner = -1;
}

// FUNCTION: 0x0019cb40 ?QueueNext@CWorldStream@@
// With the ring caught up, claim the next pair of slots.
bool CWorldStream::QueueNext()
{
    int b = m_wantB;
    if (m_loadedB == b) {
        int slotA = m_wantA % m_numA;
        int slotB = b % m_numB;
        m_blocksA[slotA] = g_streamPool.AcquireA();
        SStreamBlock *blockB = g_streamPool.AcquireB();
        m_blocksB[slotB] = blockB;
        if (m_blocksA[slotA] && blockB) {
            m_wantB++;
            m_wantA++;
            m_busy = true;
            g_streamPool.m_open = true;
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x0019cbb0 ?StepB@CWorldStream@@
// Seek, read and fix up the next lighting block; true when one is ready.
bool CWorldStream::StepB()
{
    switch (m_stepB) {
    case 1:
        m_section = &g_streamIndex->m_sections[m_nextB];
        g_streamPool.m_file->Seek(m_section->offsetB, 0, 0);
        m_stepB = 2;
        break;
    case 2:
        m_slotB = m_loadedB % m_numB;
        g_streamPool.m_file->Read(m_blocksB[m_slotB], m_section->sizeB);
        m_stepB = 3;
        break;
    case 3:
        m_blocksB[m_slotB]->Fixup(g_streamIndex->m_34);
        m_blocksB[m_slotB]->state = kBlockReady;
        m_stepB = 0;
        return true;
    }
    return false;
}

// FUNCTION: 0x0019cc60 ?StepA@CWorldStream@@
// Seek, read and fix up the next geometry block; true when one is ready.
bool CWorldStream::StepA()
{
    switch (m_stepA) {
    case 1:
        m_section = &g_streamIndex->m_sections[m_nextA];
        g_streamPool.m_file->Seek(m_section->offsetA, 0, 0);
        m_stepA = 2;
        break;
    case 2:
        m_slotA = m_loadedA % m_numA;
        g_streamPool.m_file->Read(m_blocksA[m_slotA], m_section->sizeA);
        m_stepA = 3;
        break;
    case 3: {
        SStreamBlock *block = m_blocksA[m_slotA];
        FixupGeometry(block->geometry);
        block->m_64 = 0;
        m_blocksA[m_slotA]->state = kBlockReady;
        m_stepA = 0;
        return true;
    }
    }
    return false;
}

// FUNCTION: 0x0019cd10 ?Update@CWorldStream@@  (NONMATCHING: this build keeps the constant 1 in EBX and lays out the phase arms differently)
// One step of the streaming state machine (only while the file is idle).
void CWorldStream::Update()
{
    if (g_streamPool.m_file->Poll() != 1)
        return;
    int count = g_streamIndex->m_numSections;
    switch (m_phase) {
    case 0:
        if (m_loadedA < m_wantA)
            m_phase = 1;
        else if (m_loadedB < m_wantB)
            m_phase = 2;
        if (m_doneA && m_doneB && !m_flush)
            m_flush = true;
        break;
    case 1:
        if (m_stepA == 0)
            m_stepA = 1;
        if (StepA()) {
            if (m_flush) {
                m_phase = 2;
                return;
            }
            m_loadedA++;
            m_nextA = (m_nextA + 1) % count;
            if (m_loadedA >= m_wantA)
                m_doneA = true;
            m_phase = 0;
        }
        break;
    case 2:
        if (m_stepB == 0)
            m_stepB = 1;
        if (StepB()) {
            if (!m_flush) {
                m_loadedB++;
                m_nextB = (m_nextB + 1) % count;
                if (m_loadedB >= m_wantB)
                    m_doneB = true;
            }
            m_phase = 3;
        }
        break;
    case 3:
        if (m_flush) {
            m_loadedB++;
            m_loadedA++;
            m_nextA = (m_nextA + 1) % count;
            m_nextB = (m_nextB + 1) % count;
            int slotA = (m_slotA + 1) % m_numA;
            int slotB = (m_slotB + 1) % m_numB;
            g_streamPool.ReleaseA(m_blocksA[slotA]);
            g_streamPool.ReleaseB(m_blocksB[slotB]);
            m_blocksA[slotA] = 0;
            m_blocksB[slotB] = 0;
            m_phase = 0;
            return;
        }
        m_phase = 0;
        break;
    }
}

// FUNCTION: 0x0019cee0 ?SectionOfB@CWorldStream@@
// The track section a ready lighting slot holds, or -1.
int CWorldStream::SectionOfB(int slot)
{
    if (slot >= 0 && (m_loadedB == m_wantB || slot != m_loadedB % m_numB) && slot < m_numB) {
        SStreamBlock *b = m_blocksB[slot]->state == kBlockReady ? m_blocksB[slot] : 0;
        if (b)
            return b->section;
    }
    return -1;
}

// FUNCTION: 0x0019d360 ?QueryB@CWorldStream@@  (NONMATCHING: the game takes slot in ESI without saving it; this build copies it, and the mesh stand-in convention (EDI) is not reproduced)
bool CWorldStream::QueryB(int slot, const void *a, void *b)
{
    SStreamBlock *block = ReadyB(slot);
    if (!block)
        return false;
    return ((CCollMesh *)block->m_A0)->Query(a, b) == 1;
}

// FUNCTION: 0x0019d3b0 ?WalkB@CWorldStream@@
bool CWorldStream::WalkB(int slot, void *fn, void *a, void *b)
{
    SStreamBlock *block = ReadyB(slot);
    if (!block)
        return false;
    WalkMesh(block->m_A0, fn, a, b);
    return true;
}

// FUNCTION: 0x0019d710 ?ForEachB@CWorldStream@@
// Call fn on the nine lighting slots around the current one.
void CWorldStream::ForEachB(BlockFn fn, void *context)
{
    int i = m_4C - 4;
    if (i < 0)
        i += m_numB;
    int end = i + 9;
    for (; i < end; i++) {
        int slot = i % m_numB;
        fn(m_blocksB[slot], slot, context);
    }
}

// FUNCTION: 0x0019d760
void FixupTable(int *table, int count)
{
    if (count != 0) {
        table[0] += (int)table;
        table[1] += (int)table;
    }
    for (int i = 0; i < count; i++) {
        int *entry = &((int *)table[1])[i];
        if (*entry)
            *entry += (int)table;
    }
}

// FUNCTION: 0x0019d7a0 ?Fixup@SStreamBlock@@
// Turn the block's offsets into pointers once it has been read.
void SStreamBlock::Fixup(int count)
{
    FixupGeometry(geometry);
    m_64 = 1;
    if (m_A4)
        m_A4 += (int)this;
    if (m_A0) {
        m_A0 += (int)this;
        RegisterGeometry((void *)m_A0);
    }
    FixupTable(m_A8, count);
}

// FUNCTION: 0x0019da70 ?AcquireA@CStreamPool@@
SStreamBlock *CStreamPool::AcquireA()
{
    for (int i = 0; i < m_numA; i++) {
        if (m_blocksA[i] == 0) {
            CLock *lock = g_statusTable.mode == 2 ? (CLock *)&g_statusTable.r4a0[i].state
                                                  : (CLock *)&g_statusTable.r180[i].state;
            m_blocksA[i] = (SStreamBlock *)lock->TryAcquire(g_statusTable.mode);
            if (!m_blocksA[i])
                return 0;
            m_blocksA[i]->state = 0;
            return m_blocksA[i];
        }
    }
    return 0;
}

// FUNCTION: 0x0019dad0 ?ReleaseA@CStreamPool@@
void CStreamPool::ReleaseA(SStreamBlock *block)
{
    for (int i = 0; i < m_numA; i++) {
        if (block == m_blocksA[i]) {
            if (g_statusTable.mode == 2) {
                g_statusTable.r4a0[i].state = kStatusDone;
                m_blocksA[i] = 0;
                return;
            }
            g_statusTable.r180[i].state = kStatusDone;
            m_blocksA[i] = 0;
            return;
        }
    }
}

// FUNCTION: 0x0019db30 ?AcquireB@CStreamPool@@
SStreamBlock *CStreamPool::AcquireB()
{
    for (int i = 0; i < m_numB; i++) {
        if (m_blocksB[i] == 0) {
            CLock *lock = g_statusTable.mode == 2 ? (CLock *)&g_statusTable.r5d0[i].state
                                                  : (CLock *)&g_statusTable.r220[i].state;
            m_blocksB[i] = (SStreamBlock *)lock->TryAcquire(g_statusTable.mode);
            if (!m_blocksB[i])
                return 0;
            m_blocksB[i]->state = 0;
            return m_blocksB[i];
        }
    }
    return 0;
}

// FUNCTION: 0x0019db90 ?ReleaseB@CStreamPool@@
void CStreamPool::ReleaseB(SStreamBlock *block)
{
    for (int i = 0; i < m_numB; i++) {
        if (block == m_blocksB[i]) {
            if (g_statusTable.mode == 2) {
                g_statusTable.r5d0[i].state = kStatusDone;
                m_blocksB[i] = 0;
                return;
            }
            g_statusTable.r220[i].state = kStatusDone;
            m_blocksB[i] = 0;
            return;
        }
    }
}
