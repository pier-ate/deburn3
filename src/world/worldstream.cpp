// Streamed world geometry (config/tu_split.csv tu 507, 0x19C640-0x19DBF0, .CRT$XCU segment 488).
// The pool reads blocks of "<track>streamed.dat" into status-table locks; each streamer keeps a
// ring of geometry (A) and lighting (B) blocks around its view. Placeholder names.
#include <string.h>
#include "core/maths.h"
#include "world/worldstream.h"
#include "game/locks.h"
#include "game/statustable.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"

extern CStatusTable g_statusTable;      // 0x003F9CC0

// The collision/geometry helpers the blocks hand off to (world_00x, cg1).
struct SBlockGeometry;
// The geometry block is a CMeshBatch (Relocate 0x19B440, this=ECX; world/staticworld.h) and m_A0 a
// CFixupHeader (Fixup 0x1B02B0, this=ECX; cg1/math_001.h).
#include "world/staticworld.h"
#include "cg1/math_001.h"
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

// FUNCTION: 0x0019c740 ?Start@CWorldStream@@
// Run the start-up states: claim the slots, queue the first blocks, then stream until the ring
// is full. Returns true once streaming (or when there is nothing to do).
bool CWorldStream::Start(bool flag, int owner)
{
    int i;
    switch (m_state) {
    case 1 :
    case 24 :
        g_streamOwner = -1;
        m_18 = flag;
        m_owner = owner;
        m_flush = m_locked = false;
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
    case 2 :
        memset(m_light, 0, sizeof (m_light));
        memset(m_near[0], 0, sizeof (m_near[0]));
        memset(m_near[1], 0, sizeof (m_near[1]));
        memset(m_near[2], 0, sizeof (m_near[2]));
        m_1C4 = 0;
        m_1C8 = 0;
        if (!m_busy) {
            if (!g_streamPool.m_open) {
                goto stream;
            }
        }
        g_streamOwner = -1;
        m_locked = false;
        for (i = 0; i < m_numA; i++) {
            if (m_blocksA[i]) {
                g_streamPool.ReleaseA(m_blocksA[i]);
                m_blocksA[i] = 0;
            }
        }
        for (i = 0; i < m_numB; i++) {
            if (m_blocksB[i]) {
                g_streamPool.ReleaseB(m_blocksB[i]);
                m_blocksB[i] = 0;
            }
        }
        m_state = 4;
        return false;
    case 4 :
        {
            int count = g_streamIndex->m_numSections;
            if (1 != g_streamPool.m_file->Poll()) {
                return false;
            } else {
                for (i = 0; i < m_numA - 1; i++) {
                    if (!m_blocksA[i]) {
                        m_blocksA[i] = g_streamPool.AcquireA();
                        if (!m_blocksA[i]) {
                            return false;
                        }
                    }
                }
                for (i = 0; i < m_numB - 1; i++) {
                    if (!m_blocksB[i]) {
                        m_blocksB[i] = g_streamPool.AcquireB();
                        if (!m_blocksB[i]) {
                            return false;
                        }
                    }
                }
                m_doneA = m_flush = false;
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
        }
    stream :
        m_state = 5;
    case 5 :
        Update();
        if (!m_flush) {
            return false;
        }
        m_curB = 8;
        m_curA = 4;
        m_4C = 8;
        m_48 = 4;
        m_state = 2;
        return true;
    default :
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
        ((CMeshBatch *)block->geometry)->Relocate();
        block->m_64 = 0;
        m_blocksA[m_slotA]->state = kBlockReady;
        m_stepA = 0;
        return true;
    }
    }
    return false;
}

// FUNCTION: 0x0019cd10 ?Update@CWorldStream@@
// One step of the streaming state machine (only while the file is open and idle). The Poll() test is a
// switch, not `!= 1`: a compare with 1 in the entry block counts as a use of the constant and makes it
// a function-wide EBX register; the game has `dec eax` and immediates (esc17).
void CWorldStream::Update()
{
    switch (g_streamPool.m_file->Poll()) {
    case FILESTATE_OPEN:
        break;
    default:
        return;
    }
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
            if (!m_flush) {
                m_loadedA++;
                m_nextA = (m_nextA + 1) % count;
                if (m_loadedA >= m_wantA)
                    m_doneA = true;
                m_phase = 0;
            } else
                m_phase = 2;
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
            m_loadedA++;
            m_loadedB++;
            m_nextA = (m_nextA + 1) % count;
            m_nextB = (m_nextB + 1) % count;
            int slotA = (m_slotA + 1) % m_numA;
            int slotB = (m_slotB + 1) % m_numB;
            g_streamPool.ReleaseA(m_blocksA[slotA]);
            g_streamPool.ReleaseB(m_blocksB[slotB]);
            m_blocksA[slotA] = 0;
            m_blocksB[slotB] = 0;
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

// Wraps a ring slot into 0..count-1. The count comes in by reference: read through the reference, the
// two uses here are not merged with the reads of the same member in ReadyA / ReadyB (the game re-reads
// [esi+8] / [esi+0xc] at every use; with the count read as a member, VC keeps it in EDI) (f11c).
static inline void WrapSlot(int &slot, const int &count)
{
    if (slot < 0) {
        slot += count;
    }
    slot %= count;
}

// The ready geometry block at a ring slot that may lie outside the ring, or 0.
static inline SStreamBlock *WrappedA(CWorldStream *stream, int slot)
{
    WrapSlot(slot, stream->m_numA);
    return stream->ReadyA(slot);
}

// ReadyA with the ring size by reference: read this way it is loaded again at each use (as in WrapSlot),
// while the wrap in the caller keeps it in a register.
static __forceinline SStreamBlock *ReadyAt(CWorldStream *stream, int slot, const int &numA)
{
    if ((stream->m_loadedA == stream->m_wantA || slot != stream->m_loadedA % numA) && slot >= 0 && slot < numA)
        return stream->m_blocksA[slot]->state == kBlockReady ? stream->m_blocksA[slot] : 0;
    return 0;
}

// Finds the geometry slot, within four of the current one, that holds the lighting block's section
// (-1: none is ready).
static __forceinline void FindGeometrySlot(CWorldStream *stream, int lightSlot, int &found)
{
    found = -1;
    SStreamBlock *lightBlock = stream->ReadyB(lightSlot);
    for (int i = stream->m_curA - 4; i <= stream->m_curA + 4; i++) {
        int slot = i;
        if (slot < 0) {
            slot += stream->m_numA;
        }
        slot %= stream->m_numA;
        if (ReadyAt(stream, slot, stream->m_numA)->section == lightBlock->section) {
            found = slot;
            return;
        }
    }
}

// FUNCTION: 0x0019cf20  (h5p 62 -> MATCH: RacerSection in the harness reads only, like the game's, so m_owner stays in EBX and is written out at every use (62 -> 30); the tail is an inline with the light slot by value and m_48 by reference, and its ready test reads m_numA through a reference (30 -> 0; plain ReadyA 22). History: one instruction pair: the game stores g_streamOwner from EAX and compares EAX again, this build folds the compare; the lighting-slot loads (m_4C, m_48) and the geometry loop registers (i/numA swapped) are scheduled differently. The goto form is the closest layout found; esc343: re-reading g_streamOwner for the second compare (no `current` local) and reading m_4C into a local before the m_48 store are both neutral (62); most of the 41 operand rows are branch offsets after the 1-byte-shorter folded store path; best score 62; tried esc530 (all 27-31 differing lines vs 28): `current == owner && QueueNext()`, `current = owner; g_streamOwner = current;` with `owner == current`, `current = m_owner` (27, a member reload; not kept), a `mine` bool, QueueNext per arm (else-if), m_locked as a conditional assignment; m_48 = -1 after the ReadyB line, a `light` local (all 28): the game loads m_4C before the m_48 store and compares m_24/m_2c after, ours compares first; f11c (all 62-72, none kept): the loop's wrap through Link's WrapSlot (64: the loop's wrap rows change, the game hoists m_numA into EBP for the wrap alone and re-reads [esi+8] inside ReadyA, WrapSlot hoists nothing and m_wantA instead), through WrappedA (106), a by-value wrap helper or a `numA` local (62, 69); the owner claim as a helper with the holder by reference (72) or returning the holder (64); `int slotB = m_4C` before the m_48 store, a LightFor helper that stores m_48 and returns ReadyB (64), the whole tail as a helper taking m_4C (345))
// Keeps the streamer's ring following its racer: queues blocks while the racer is within eight
// sections ahead, advances the ring once the block is loaded and the racer is past it, and picks
// the lighting block (m_4C) and the geometry slot (m_48) for the racer's section.
bool CWorldStream::Follow()
{
    if (*(unsigned __int64 *) & g_raceState.f0c == 0) {
        return true;
    }
    Update();
    int section = RacerSection(&g_raceState.racerPool[m_owner]);
    if (section == -1) {
        section = m_curB;
    }
    if (m_curB < section) {
        if (section > m_curB + 8) {
            goto release;
        }
    } else if (section < m_curB) {
        if (m_numB + section > m_curB + 8) {
            goto release;
        }
    } else {
        goto release;
    }
    if (!m_locked) {
        if (g_streamOwner == -1) {
            g_streamOwner = m_owner;
        }
        if (g_streamOwner == m_owner) {
            if (QueueNext()) {
                m_locked = true;
            }
        }
    }
    goto released;
release :
    if (g_streamOwner == m_owner) {
        g_streamOwner = -1;
    }
released :
    if (m_locked) {
        bool tooFar = false;
        if (section > m_curB) {
            if (section <= m_curB + 8) {
                if (section - m_curB > 4) {
                    tooFar = true;
                }
            }
        } else if (section < m_curB) {
            if (m_numB + section <= m_curB + 8) {
                if (4 < m_numB - m_curB + section) {
                    tooFar = true;
                }
            }
        }
        if (m_loadedB == m_wantB) {
            m_locked = false;
            m_curB = (m_curB + 1) % m_numB;
            m_curA = (m_curA + 1) % m_numA;
            g_streamOwner = -1;
        } else if (tooFar) {
            return false;
        }
    }
    if (section >= m_curB) {
        if (!(section > m_curB + 4)) {
            m_4C = section;
        }
    } else {
        if (m_numB + section <= 4 + m_curB) {
            m_4C = section;
        }
    }
    FindGeometrySlot(this, m_4C, m_48);
    return true;
}

// maths.h's AbsInt with the asm on a local copy of the argument (esc395): the copy is the stack-homed
// variable, so the caller's own value stays in a register and is stored only at the call.
inline int AbsIntCopy(int x)
{
#if defined(_M_IX86)
    int t = x;
    int r;
    __asm {
        mov     eax, t
        cdq
        xor     eax, edx
        sub     eax, edx
        mov     r, eax
    }
    return r;
#else
    return x < 0 ? -x : x;
#endif
}

// FUNCTION: 0x0019d100 ?Link@CWorldStream@@ (f14 3 -> MATCH: the link blocks are read through the `links` pointer local (`links[0]`, `links[1]`) that also stores them, not through the members m_1C4 / m_1C8: with the named pointer in the address VC makes the record offset the SIB base, `[j + block + 0x12a]`. History, f11c 82 -> 3: (1) WrapSlot takes the count by reference: 82 -> 48 (by value 94); (2) the link records and m_near indexed by a plain `i` / `e` (VC makes the j = i * 0xA9 offset and the m_near cursor itself, in the game's spill order) with `int diff = offset - delta`: 48 -> 33; (3) the geometry slot through the WrappedA helper, which gives the game's `mov ebp,eax` after ReadyA's merge: 33 -> 3 (the same helper for the lighting slot: 3). Left: the SIB order of the three own-offset reads, game `[j + block + 0x12a]` (ebx+eax, ebx+ecx, eax+edx), ours `[block + j + 0x12a]`; 20 forms all 3: a member array in a block struct, `i * 0xA9` char arithmetic in four operand orders, integer address arithmetic, pointer-typed index, a [17][0xA9] array view, records ending in the offset, an explicit j loop, `int i` at the top, unsigned i (6), a `flush` local, `!= 0` test, `&&` for the two record tests; the delta ifs as ternaries: 91. Earlier: esc395 125 -> 82 with `bool distant` set in each arm (the game's BL flag) and AbsIntCopy (asm on a local copy, so `offset` stays in EDI); `signed char offset`: 107)
// Links the ring around the current block: for each of the current geometry block's 17 neighbour
// records, finds the matching record of the block at m_48, then fills the near-block tables
// (geometry, lighting, lighting table) with the blocks that neighbour maps to.
void CWorldStream::Link()
{
    if (!m_flush) {
        return;
    }
    SStreamBlock *blockA = ReadyA(m_curA);
    int slotB = m_48;
    SStreamBlock **links = (SStreamBlock * *) & m_1C4;
    links[0] = blockA;
    SStreamBlock *blockB = ReadyA(slotB);
    links[1] = blockB;
    int numSections = g_streamIndex->m_numSections;
    int sectionB = blockB->section;
    int sectionA = blockA->section;
    int delta = 0;
    if (sectionB >= sectionA) {
        if (sectionB <= sectionA + 4) {
            delta = sectionB - sectionA;
        }
    } else {
        if (sectionB + numSections <= sectionA + 4) {
            delta = sectionB - sectionA + numSections;
        }
    }
    memset(m_near[0], 0, sizeof (m_near[0]));
    memset(m_near[1], 0, sizeof (m_near[1]));
    memset(m_near[2], 0, sizeof (m_near[2]));
    for (int i = 0; i < kStreamLinks; i++) {
        int offset = StreamLinks(links[0])[i].offset;
        int diff = offset - delta;
        for (int e = 0; e < kStreamLinks; e++) {
            if (diff == StreamLinks(links[1])[e].offset) {
                if (StreamLinks(links[1])[e].valid == 1) {
                    SStreamBlock *geometry = 0;
                    bool distant;
                    if (AbsIntCopy(offset) > 4) {
                        distant = true;
                    } else {
                        geometry = WrappedA(this, StreamLinks(links[0])[i].offset + m_curA);
                        distant = false;
                    }
                    int slot = StreamLinks(links[0])[i].offset + m_curB;
                    WrapSlot(slot, m_numB);
                    SStreamBlock *light = ReadyB(slot);
                    if (distant) {
                        if (StreamBlockCount(light) > 0) {
                            m_near[0][i] = light;
                            goto counted;
                        }
                    } else {
                        m_near[0][i] = geometry;
                    counted :
                        if (StreamBlockCount(light) > 0) {
                            m_near[1][i] = light;
                        }
                    }
                    m_near[2][i] = (SStreamBlock *)((char *) light + 0xA8);
                    break;
                }
            }
        }
    }
}

// FUNCTION: 0x0019d360 ?QueryB@CWorldStream@@
bool CWorldStream::QueryB(int slot, const void *a, void *b)
{
    SStreamBlock *block = ReadyB(slot);
    if (!block)
        return false;
    bool hit = ((CCollMesh *)block->m_A0)->Query(a, b) == 1;
    return hit;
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

extern CWorldStream g_worldStreams[];       // 0x007397C8 (stride 0x1CC)

// Result of CCollMesh::Query used by SampleLight: barycentric weights, the hit triangle's light
// indices and whether the triangle is flipped (placeholder layout).
struct SLightHit
{
    char                  pad00[0x54];
    float                 u;            // +0x54
    float                 v;            // +0x58
    char                  pad5C[4];
    const unsigned short *tri;          // +0x60 light indices at +6 +8 +0xA +0xC
    int                   flip;         // +0x64
    char                  pad68[8];
};  // 0x70 bytes: SampleLight's frame ends right after it (hit at esp+0xB0, frame 0x118 + 2 saves)

// m14s (26, scratch 16, 57 builds): BLOCK_BORDER in front of `v = hit.v` puts elements 3 and 4 right; elements 5 and 6 stay. On top of
// it: split loops 59-195, statement orders 16-198, array pointers 16-22, one shared third UnpackLight call 16-28.
// m8s (29 forms, 26 holds): the loop written out by hand 154-160 (its schedule differs from the unrolled loop's), whatever the order in elements 3 to 6.
// FUNCTION: 0x0019d400 ?SampleLight@CWorldStream@@ (NONMATCHING i1c 134 -> 26: the corners b and c turned into weighted offsets in place, one
// operation per statement (this also uncrosses their slots). Left: five scheduling rows in elements 3 to 6. No gain from about 560 forms around
// it (statement order, 3 x 3 or colour-struct loops, helpers, by-value parameters 167). Older: h12c: 134 holds, 930 climbed forms; h8p 168 -> 134: the blend as an inlined helper over
// references that steps `a` twice (BlendCorner). Left: the b and c slots are crossed against the game's. 1,000 climbed
// forms (colour structs, member / pointer walks, slot declaration orders) stop at 134. Older notes: w49ai: every expression form builds the identical code (168): single expression with a.c[i] repeated, `s + base` vs `base + s`, t before s, u/v copied to locals before the loop; VC value-numbers them all, so the XMM numbering (game A=XMM3, B=XMM1, C=XMM2, adds A += s then t += A; ours A=XMM1, B=XMM2, C=XMM3, s += A) is not reachable from the expression form; the game's later elements load A, C, B (ours A, B, C) and keep v in XMM1 from the first element on; structure, prologue, calls and ReadyB inline match, structure, prologue, calls and ReadyB inline match; only the SSE schedule of the 9-element blend differs (game loads A,B,C into xmm3,xmm1,xmm2 and subtracts C-A first); tried: single expression, dc/db temps, base/s/t temps; esc409: `(c-a)*v + ((b-a)*u + a)` builds the same code as base/s/t (168): the game numbers B=XMM1, C=XMM2, A=XMM3 and adds s INTO A's register (`movaps xmm4,xmm1; addss xmm3,xmm4`), ours A=XMM1 and adds A into s; f13a: `t` first then `base += (b - base) * u; a = t + base` builds the same code (168), `a.c[i] += s * u; a.c[i] = t * v + a.c[i]` 169)
void CWorldStream::SampleLight(int slot, const CVec4 *pos, SLight *out, float depth)
{
    if (slot < 0)
        return;
    SStreamBlock *block = ReadyB(slot);
    CVec4 ray[2];
    ray[0] = *pos;
    CVec4 down;
    down.x = 0.0f;
    down.y = 0.0f - depth;
    down.z = 0.0f;
    ray[1].v = _mm_add_ps(ray[0].v, down.v);
    SLightHit hit;
    if (!g_worldStreams[m_owner].QueryB(slot, ray, &hit))
        return;
    const SPackedLight *table = (const SPackedLight *)block->m_A4;
    const unsigned short *tri = hit.tri;
    SLight a, b, c;
    if (hit.flip == 0) {
        UnpackLight(&table[tri[3]], &a);
        UnpackLight(&table[tri[4]], &b);
        UnpackLight(&table[tri[5]], &c);
    } else {
        UnpackLight(&table[tri[5]], &a);
        UnpackLight(&table[tri[4]], &b);
        UnpackLight(&table[tri[6]], &c);
    }
    const float v = hit.v;
    const float u = hit.u;
    // The light at (u, v) of the triangle: a + (b - a) * u + (c - a) * v.
    for (int i = 0; i < 9; i++) {
        b.c[i] -= a.c[i];
        c.c[i] -= a.c[i];
        b.c[i] *= u;
        c.c[i] *= v;
        a.c[i] += b.c[i];
        a.c[i] += c.c[i];
    }
    *out = a;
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
    ((CMeshBatch *)geometry)->Relocate();
    m_64 = 1;
    if (m_A4)
        m_A4 += (int)this;
    if (m_A0) {
        m_A0 += (int)this;
        ((CFixupHeader *)m_A0)->Fixup();
    }
    FixupTable(m_A8, count);
}

// FUNCTION: 0x0019d7f0
bool BlockContains(const SBlockBounds *bounds, const CVec4 *pos)
{
    float x = pos->x;
    float z = pos->z;
    CVec4 v;
    v.v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(bounds->x.v, _mm_load1_ps(&x)),
                                _mm_mul_ps(bounds->z.v, _mm_load1_ps(&z))), bounds->offset.v);
    if (v.x < 0.0f || v.y < 0.0f || v.z < 0.0f || v.w < 0.0f)
        return false;
    return true;
}

// FUNCTION: 0x0019d870
// Opens "<track>streamed.dat" the first time (state 1 or 0x18), then reports success.
bool CStreamPool::Open(CgsID track)
{
    if (g_game.current == &g_special) {
        m_numA = 0x13;
        m_numB = 0x23;
    } else {
        m_numA = 10;
        m_numB = 0x12;
    }
    switch (m_state) {
    case 1:
    case 0x18:
        m_track = track;
        m_state = 2;
    case 2:
        break;
    default:
        return true;
    }
    if (m_open && m_file == 0) {
        char path[0x100];
        int index = g_game.trackList.Find(m_track);
        g_game.trackList.GetTrackPath(path, g_game.trackList.ids[index]);
        strcat(path, "streamed.dat");
        m_file = (CStreamFile *)g_fileDevice->OpenFile(path, FILEOPEN_READ | FILEOPEN_ASYNC);
        if (m_file == 0)
            return false;
    }
    m_state = 2;
    return true;
}

// FUNCTION: 0x0019d990
// Gives every held block back to the status table and closes the file.
void CStreamPool::Close()
{
    for (int i = 0; i < m_numA; i++) {
        if (m_blocksA[i]) {
            if (g_statusTable.mode == 2)
                g_statusTable.r4a0[i].state = kStatusDone;
            else
                g_statusTable.r180[i].state = kStatusDone;
            m_blocksA[i] = 0;
        }
    }
    for (int i = 0; i < m_numB; i++) {
        if (m_blocksB[i]) {
            if (g_statusTable.mode == 2)
                g_statusTable.r5d0[i].state = kStatusDone;
            else
                g_statusTable.r220[i].state = kStatusDone;
            m_blocksB[i] = 0;
        }
    }
    memset(m_blocksA, 0, sizeof(m_blocksA));
    memset(m_blocksB, 0, sizeof(m_blocksB));
    m_open = true;
    if (m_file) {
        while (m_file->Poll() != 1)
            ;
        m_file->Release();
    }
    m_file = 0;
    m_state = 0x18;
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
