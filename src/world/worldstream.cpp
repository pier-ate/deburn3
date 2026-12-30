// The streamed world: the track is read in blocks from "<track>streamed.dat" while the player drives. The pool (CStreamPool)
// hands out the memory for the blocks; each streamer (CWorldStream, one per view) keeps a ring of geometry (A) and lighting (B)
// blocks around its racer. A lighting block also holds geometry (all that is drawn of the sections further away), the collision
// triangles, and the light at a point of the road (SampleLight).
// This file's copy of the header's 0.8 (0x003A5600) under the name the other files read it by.
#define krLightLimit g_k3A5600
extern const float g_k3A5600;
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include <string.h>
#include "core/maths.h"
#include "world/worldstream.h"
#include "game/memoryblock.h"
#include "game/memorymanager.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
const float krUnitRange = krUnitScale / krFarDistance;                  // 0x0060E82C 0.001


// SStreamBlock::geometry is a CMeshBatch (world/staticworld.h) and collision a CCollMesh (cg1/intersection.h).
#include "world/staticworld.h"
#include "cg1/intersection.h"
void __stdcall WalkMesh(int mesh, void *fn, void *a, void *b);  // 0x1AFF70

// The light as floats: a byte of -128..127 stands for -1..1 times the range of its coefficient, 1.6 for the first, 0.6 for the
// next three, 0.4 for the last five. The products of the header's constants must stay: through them this file's 0.75 and 0.8 are
// the ones that the rest of the program reads (docs/research/final-link.md, "A named value that is folded away").
// FUNCTION: 0x0019c640
void UnpackLight(const SPackedLight *p, SLight *light)
{
    float *c = light->c;
    const float scale = 1.0f / 128.0f;
    float f;
    f = p->c[0] * (krLightScale * krLightLimit);
    c[0] = f * scale;
    f = p->c[1] * (krLightHigh * krLightLimit);
    c[1] = f * scale;
    f = p->c[2] * (krLightHigh * krLightLimit);
    c[2] = f * scale;
    f = p->c[3] * (krLightHigh * krLightLimit);
    c[3] = f * scale;
    int i = 4;
    do {
        f = p->c[i] * (krLightMiddle * krLightLimit);
        c[i] = f * scale;
        i++;
    } while (i < 9);
}

// FUNCTION: 0x0019c6e0 ?Reset@CWorldStream@@
void CWorldStream::Reset()
{
    m_splitScreen = false;
    m_ringsLoaded = false;
    m_doneA = false;
    m_doneB = false;
    m_locked = false;
    m_moved = false;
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
    m_lightSlot = -1;
    m_geometrySlot = -1;
    m_numB = -1;
    m_numA = -1;
    m_wantB = -1;
    m_wantA = -1;
    g_streamOwner = -1;
    m_state = LOADSTEP_BEGIN;
}

// FUNCTION: 0x0019c740 ?Start@CWorldStream@@
// Fills the ring, a step per call: gives back old blocks, gets the memory for new ones, then reads until the ring is full (true).
// The ring begins 4 (geometry) and 8 (lighting) sections behind the first player's place on the grid, so that this place is
// in the middle. If the race starts again and no ring has moved since the last start, all of that is left out.
bool CWorldStream::Start(bool splitScreen, int owner)
{
    int i;
    switch (m_state) {
    case LOADSTEP_BEGIN :
    case LOADSTEP_RELEASED :
        g_streamOwner = -1;
        m_splitScreen = splitScreen;
        m_owner = owner;
        m_ringsLoaded = m_locked = false;
        m_doneA = false;
        m_doneB = false;
        m_phase = STREAMPHASE_IDLE;
        m_stepA = BLOCKSTEP_NONE;
        m_stepB = BLOCKSTEP_NONE;
        m_section = 0;
        m_slotB = -1;
        m_slotA = -1;
        m_loadedB = -1;
        m_loadedA = -1;
        m_wantB = -1;
        m_wantA = -1;
        m_lightSlot = -1;
        m_geometrySlot = -1;
        m_numA = 10;
        m_numB = 18;
        m_moved = true;
        m_state = STREAMSTEP_CLAIM;
    case STREAMSTEP_CLAIM :
        memset(m_visible, 0, sizeof (m_visible));
        memset(m_near[0], 0, sizeof (m_near[0]));
        memset(m_near[1], 0, sizeof (m_near[1]));
        memset(m_near[2], 0, sizeof (m_near[2]));
        m_curGeometry = 0;
        m_wantedGeometry = 0;
        if (!m_moved) {
            if (!g_streamPool.m_moved) {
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
        m_state = STREAMSTEP_FIRST;
        return false;
    case STREAMSTEP_FIRST :
        {
            int count = g_streamIndex->m_numSections;
            if (FILESTATE_OPEN != g_streamPool.m_file->Poll()) {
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
                m_doneA = m_ringsLoaded = false;
                m_doneB = false;
                m_phase = STREAMPHASE_IDLE;
                m_stepA = BLOCKSTEP_NONE;
                m_stepB = BLOCKSTEP_NONE;
                m_loadedA = 0;
                m_loadedB = 0;
                m_lightSlot = 0;
                m_geometrySlot = 0;
                m_nextB = (g_streamPool.m_section + count - 8) % count;
                m_nextA = (g_streamPool.m_section + count - 4) % count;
                m_wantB = 17;
                m_wantA = 9;
                m_moved = false;
            }
        }
    stream :
        m_state = STREAMSTEP_FILL;
    case STREAMSTEP_FILL :
        Update();
        if (!m_ringsLoaded) {
            return false;
        }
        m_curB = 8;
        m_curA = 4;
        m_lightSlot = 8;
        m_geometrySlot = 4;
        m_state = STREAMSTEP_CLAIM;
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
                    if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN)
                        g_memoryManager.m_splitStreamBlocksB[j].busy = kBlockGivenBack;
                    else
                        g_memoryManager.m_raceStreamBlocksB[j].busy = kBlockGivenBack;
                    g_streamPool.m_blocksB[j] = 0;
                    break;
                }
            }
            m_blocksB[i] = 0;
        }
    }
    m_ringsLoaded = false;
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
    m_lightSlot = -1;
    m_geometrySlot = -1;
    m_state = LOADSTEP_RELEASED;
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
            m_moved = true;
            g_streamPool.m_moved = true;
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
    case BLOCKSTEP_SEEK:
        m_section = &g_streamIndex->m_sections[m_nextB];
        g_streamPool.m_file->Seek(m_section->offsetB, 0, 0);
        m_stepB = BLOCKSTEP_READ;
        break;
    case BLOCKSTEP_READ:
        m_slotB = m_loadedB % m_numB;
        g_streamPool.m_file->Read(m_blocksB[m_slotB], m_section->sizeB);
        m_stepB = BLOCKSTEP_FIXUP;
        break;
    case BLOCKSTEP_FIXUP:
        m_blocksB[m_slotB]->Fixup(g_streamIndex->m_tableCount);
        m_blocksB[m_slotB]->state = kBlockReady;
        m_stepB = BLOCKSTEP_NONE;
        return true;
    }
    return false;
}

// FUNCTION: 0x0019cc60 ?StepA@CWorldStream@@
// Seek, read and fix up the next geometry block; true when one is ready.
bool CWorldStream::StepA()
{
    switch (m_stepA) {
    case BLOCKSTEP_SEEK:
        m_section = &g_streamIndex->m_sections[m_nextA];
        g_streamPool.m_file->Seek(m_section->offsetA, 0, 0);
        m_stepA = BLOCKSTEP_READ;
        break;
    case BLOCKSTEP_READ:
        m_slotA = m_loadedA % m_numA;
        g_streamPool.m_file->Read(m_blocksA[m_slotA], m_section->sizeA);
        m_stepA = BLOCKSTEP_FIXUP;
        break;
    case BLOCKSTEP_FIXUP: {
        SStreamBlock *block = m_blocksA[m_slotA];
        ((CMeshBatch *)block->geometry)->Relocate();
        block->relocated = 0;
        m_blocksA[m_slotA]->state = kBlockReady;
        m_stepA = BLOCKSTEP_NONE;
        return true;
    }
    }
    return false;
}

// FUNCTION: 0x0019cd10 ?Update@CWorldStream@@
// One step of the streaming state machine (only while the file is open and idle).
// The Poll() test must stay a switch.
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
    case STREAMPHASE_IDLE:
        if (m_loadedA < m_wantA)
            m_phase = STREAMPHASE_GEOMETRY;
        else if (m_loadedB < m_wantB)
            m_phase = STREAMPHASE_LIGHTING;
        if (m_doneA && m_doneB && !m_ringsLoaded)
            m_ringsLoaded = true;
        break;
    case STREAMPHASE_GEOMETRY:
        if (m_stepA == BLOCKSTEP_NONE)
            m_stepA = BLOCKSTEP_SEEK;
        if (StepA()) {
            if (!m_ringsLoaded) {
                m_loadedA++;
                m_nextA = (m_nextA + 1) % count;
                if (m_loadedA >= m_wantA)
                    m_doneA = true;
                m_phase = STREAMPHASE_IDLE;
            } else
                m_phase = STREAMPHASE_LIGHTING;
        }
        break;
    case STREAMPHASE_LIGHTING:
        if (m_stepB == BLOCKSTEP_NONE)
            m_stepB = BLOCKSTEP_SEEK;
        if (StepB()) {
            if (!m_ringsLoaded) {
                m_loadedB++;
                m_nextB = (m_nextB + 1) % count;
                if (m_loadedB >= m_wantB)
                    m_doneB = true;
            }
            m_phase = STREAMPHASE_DONE;
        }
        break;
    case STREAMPHASE_DONE:
        if (m_ringsLoaded) {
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
        m_phase = STREAMPHASE_IDLE;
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

// Wraps a ring slot into 0..count-1. The count must stay a reference.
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

// ReadyA with the ring size as a reference (must stay one, as in WrapSlot).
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

// FUNCTION: 0x0019cf20
// Keeps the streamer's ring following its racer: queues the next blocks while the racer is one to eight
// sections ahead of the ring's middle, moves the middle on by one once they are loaded, and picks
// the lighting block (m_lightSlot) and the geometry slot (m_geometrySlot) for the racer's section. The ring never moves back.
// `section` is the racer's slot in m_blocksB, and so is m_curB; the ends of the ring meet, hence the sums with m_numB.
// Returns false, so that the game waits, when the racer is more than four sections ahead of the middle and the next block still loads.
bool CWorldStream::Follow()
{
    if (*(unsigned __int64 *) & g_raceState.trackIdLo == 0) {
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
            m_lightSlot = section;
        }
    } else {
        if (m_numB + section <= 4 + m_curB) {
            m_lightSlot = section;
        }
    }
    FindGeometrySlot(this, m_lightSlot, m_geometrySlot);
    return true;
}

// maths.h's AbsInt, working on a copy of the argument. The copy must stay.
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

// FUNCTION: 0x0019d100 ?Link@CWorldStream@@
// Collects what is drawn from here. The block of each track section lists the 17 sections that can be seen from it. A section
// that both the ring's middle and the racer's own section list goes into the tables m_near: up to four sections away with its
// geometry block, further away with the simple meshes of its lighting block; then its lighting block, and its table of scenery.
// Must stay: the two blocks are read through `links`, not as m_curGeometry / m_wantedGeometry, and `distant` is set in each arm.
void CWorldStream::Link()
{
    if (!m_ringsLoaded) {
        return;
    }
    SStreamBlock *blockA = ReadyA(m_curA);
    int slotB = m_geometrySlot;
    SStreamBlock **links = (SStreamBlock * *) & m_curGeometry;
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
                    m_near[2][i] = (SStreamBlock *)light->m_table;
                    break;
                }
            }
        }
    }
}

// Whether the line from a[0] to a[1] (CVec4) hits the collision triangles of lighting block `slot`; `b` receives the hit (SMeshHit).
// FUNCTION: 0x0019d360 ?QueryB@CWorldStream@@
bool CWorldStream::QueryB(int slot, const void *a, void *b)
{
    SStreamBlock *block = ReadyB(slot);
    if (!block)
        return false;
    bool hit = ((CCollMesh *)block->collision)->Query(a, b) == 1;
    return hit;
}

// Hands the collision triangles of lighting block `slot` to WalkMesh (cg1/math/intersection.cpp) with fn, a and b.
// FUNCTION: 0x0019d3b0 ?WalkB@CWorldStream@@
bool CWorldStream::WalkB(int slot, void *fn, void *a, void *b)
{
    SStreamBlock *block = ReadyB(slot);
    if (!block)
        return false;
    WalkMesh(block->collision, fn, a, b);
    return true;
}

#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[])  // 0x007397C8 (stride 0x1CC)

// The hit as SampleLight reads it, a SMeshHit (cg1/intersection.h): barycentric weights, the hit triangle's light indices and whether
// it is the second triangle of a quad. Must stay a struct of its own without constructors: with SMeshHit the function differs.
struct SLightHit
{
    char                  pad00[0x54];
    float                 u;            // +0x54
    float                 v;            // +0x58
    char                  pad5C[4];
    const unsigned short *indices;      // +0x60 light indices at +6 +8 +0xA +0xC
    int                   triIndex;     // +0x64
    char                  pad68[8];
};  // 0x70 bytes

// Unpack light `index` of the block's light table.
static __forceinline void UnpackCorner(const SPackedLight *table, int index, SLight *light)
{
    UnpackLight(&table[index], light);
}

// FUNCTION: 0x0019d400 ?SampleLight@CWorldStream@@
// The light at a point: finds the road triangle under it (at most `depth` below) and blends the light of its three corners. It
// lights the cars. No local may be added or removed here, and the loop must stay one operation per statement.
void CWorldStream::SampleLight(int slot, const CVec4 *pos, SLight *out, float depth)
{
    if (slot < 0)
        return;
    SStreamBlock *block = ReadyB(slot);
    CVec4 ray[2];
    ray[0] = *pos;
    CVec4 down;
    down.x = 0.0f;
    float drop = 0.0f - depth;
    down.y = drop;
    down.z = 0.0f;
    ray[1].v = _mm_add_ps(ray[0].v, down.v);
    SLightHit hit;
    bool found = g_worldStreams[m_owner].QueryB(slot, ray, &hit);
    if (!found)
        return;
    int lights = block->lightTable;
    const SPackedLight *table = (const SPackedLight *)lights;
    const unsigned short *tri = hit.indices;
    SLight corner0, corner1, corner2;
    int flip = hit.triIndex;
    if (flip == 0) {
        UnpackCorner(table, tri[3], &corner0);
        UnpackCorner(table, tri[4], &corner1);
        UnpackCorner(table, tri[5], &corner2);
    } else {
        UnpackCorner(table, tri[5], &corner0);
        UnpackCorner(table, tri[4], &corner1);
        UnpackCorner(table, tri[6], &corner2);
    }
    const float v = hit.v;
    const float u = hit.u;
    // The light at (u, v) of the triangle: corner0 + (corner1 - corner0) * u + (corner2 - corner0) * v.
    for (int i = 0; i < 9; i++) {
        corner1.c[i] -= corner0.c[i];
        corner2.c[i] -= corner0.c[i];
        corner1.c[i] *= u;
        corner2.c[i] *= v;
        corner0.c[i] += corner1.c[i];
        corner0.c[i] += corner2.c[i];
    }
    *out = corner0;
}

// FUNCTION: 0x0019d710 ?ForEachB@CWorldStream@@
// Calls fn on the nine lighting slots around the racer's. All nine are loaded: the ring reaches eight sections to both sides of its
// middle, and the racer's slot is at most four away from that (Follow).
void CWorldStream::ForEachB(BlockFn fn, void *context)
{
    int i = m_lightSlot - 4;
    if (i < 0)
        i += m_numB;
    int end = i + 9;
    for (; i < end; i++) {
        int slot = i % m_numB;
        fn(m_blocksB[slot], slot, context);
    }
}

// Turns the offsets of a lighting block's m_table into pointers. `count`: how many kinds of scenery the track has.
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
// Turns the offsets of a lighting block into pointers once it has been read (a geometry block needs only the first line).
void SStreamBlock::Fixup(int count)
{
    ((CMeshBatch *)geometry)->Relocate();
    relocated = 1;
    if (lightTable)
        lightTable += (int)this;
    if (collision) {
        collision += (int)this;
        ((CCollMesh *)collision)->Fixup();
    }
    FixupTable(m_table, count);
}

// Whether `pos`, seen from above, lies in the section's four-sided outline (each lane of the vector is one side).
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
// Opens "<track>streamed.dat" the first time, then reports success. Split screen has two streams and so nearly twice the blocks.
// It stays at POOLSTEP_OPEN, with the file open.
bool CStreamPool::Open(CgsID track)
{
    if (g_game.current == &g_splitScreenStage) {
        m_numA = 0x13;
        m_numB = 0x23;
    } else {
        m_numA = 10;
        m_numB = 0x12;
    }
    switch (m_state) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_RELEASED:
        m_track = track;
        m_state = POOLSTEP_OPEN;
    case POOLSTEP_OPEN:
        break;
    default:
        return true;
    }
    if (m_moved && m_file == 0) {
        char path[0x100];
        int index = g_game.trackList.Find(m_track);
        g_game.trackList.GetTrackPath(path, g_game.trackList.ids[index]);
        strcat(path, "streamed.dat");
        m_file = (CStreamFile *)g_fileDevice->OpenFile(path, FILEOPEN_READ | FILEOPEN_ASYNC);
        if (m_file == 0)
            return false;
    }
    m_state = POOLSTEP_OPEN;
    return true;
}

// FUNCTION: 0x0019d990
// Gives every held block back to the status table and closes the file.
void CStreamPool::Close()
{
    for (int i = 0; i < m_numA; i++) {
        if (m_blocksA[i]) {
            if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN)
                g_memoryManager.m_splitStreamBlocksA[i].busy = kBlockGivenBack;
            else
                g_memoryManager.m_raceStreamBlocksA[i].busy = kBlockGivenBack;
            m_blocksA[i] = 0;
        }
    }
    for (int i = 0; i < m_numB; i++) {
        if (m_blocksB[i]) {
            if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN)
                g_memoryManager.m_splitStreamBlocksB[i].busy = kBlockGivenBack;
            else
                g_memoryManager.m_raceStreamBlocksB[i].busy = kBlockGivenBack;
            m_blocksB[i] = 0;
        }
    }
    memset(m_blocksA, 0, sizeof(m_blocksA));
    memset(m_blocksB, 0, sizeof(m_blocksB));
    m_moved = true;
    if (m_file) {
        while (m_file->Poll() != FILESTATE_OPEN)
            ;
        m_file->Release();
    }
    m_file = 0;
    m_state = LOADSTEP_RELEASED;
}

// The memory for a geometry block: takes the first free slot of the pool, 0 if none is free or its memory is still in use.
// FUNCTION: 0x0019da70 ?AcquireA@CStreamPool@@
SStreamBlock *CStreamPool::AcquireA()
{
    for (int i = 0; i < m_numA; i++) {
        if (m_blocksA[i] == 0) {
            CMemoryBlock *lock = g_memoryManager.mode == MEMMODE_SPLIT_SCREEN ? &g_memoryManager.m_splitStreamBlocksA[i]
                                                  : &g_memoryManager.m_raceStreamBlocksA[i];
            m_blocksA[i] = (SStreamBlock *)lock->TryAcquire(g_memoryManager.mode);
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
            if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN) {
                g_memoryManager.m_splitStreamBlocksA[i].busy = kBlockGivenBack;
                m_blocksA[i] = 0;
                return;
            }
            g_memoryManager.m_raceStreamBlocksA[i].busy = kBlockGivenBack;
            m_blocksA[i] = 0;
            return;
        }
    }
}

// The same two functions for the lighting blocks.
// FUNCTION: 0x0019db30 ?AcquireB@CStreamPool@@
SStreamBlock *CStreamPool::AcquireB()
{
    for (int i = 0; i < m_numB; i++) {
        if (m_blocksB[i] == 0) {
            CMemoryBlock *lock = g_memoryManager.mode == MEMMODE_SPLIT_SCREEN ? &g_memoryManager.m_splitStreamBlocksB[i]
                                                  : &g_memoryManager.m_raceStreamBlocksB[i];
            m_blocksB[i] = (SStreamBlock *)lock->TryAcquire(g_memoryManager.mode);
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
            if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN) {
                g_memoryManager.m_splitStreamBlocksB[i].busy = kBlockGivenBack;
                m_blocksB[i] = 0;
                return;
            }
            g_memoryManager.m_raceStreamBlocksB[i].busy = kBlockGivenBack;
            m_blocksB[i] = 0;
            return;
        }
    }
}

// ==== data this file owns ====
int g_streamOwner;                                       // 0x00494EF8
// ==== end of data ====
