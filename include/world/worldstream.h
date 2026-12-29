// The part of the track that is read while the player drives (src/world/worldstream.cpp): the block pool that reads
// "<track>streamed.dat" (0x739B60) and the per-view streamers that keep a ring of blocks around the
// player's car (0x1CC bytes each, the first at 0x7397C8).
//
// The pool and the streamers are members of the world object 0x60EA00 (+0x12B160, +0x12ADC8);
// they are declared here as globals at those addresses.
#ifndef WORLD_WORLDSTREAM_H
#define WORLD_WORLDSTREAM_H

#include <stddef.h>
#include "core/inobject.h"
#include "core/defs.h"
#include "core/vec4.h"
#include "assets/idlist.h"

enum { kBlockReady = 2 };

// The streamed-file reader (an interface; slots 1, 2, 4 and 7 are used).
class CStreamFile
{
public:
    virtual void Open();
    virtual void Release();                                     // slot 1 (+0x04)
    virtual void Read(void *dst, unsigned size);                // slot 2 (+0x08)
    virtual void Write();
    virtual void Seek(unsigned offset, int a, int b);           // slot 4 (+0x10)
    virtual void Update();
    virtual void Cancel();
    virtual int  Poll();                                        // slot 7 (+0x1C) 1 = idle
};

// Nine signed bytes of packed lighting (one band-0, three band-1, five band-2 coefficients).
struct SPackedLight
{
    signed char c[9];
};
// The same as floats.
struct SLight
{
    float c[9];
};
void UnpackLight(const SPackedLight *p, SLight *light);         // 0x19C640 (p=EDX, light=ECX)

// A loaded block of streamed geometry (the lock value of its pool slot points at it).
struct SStreamBlock
{
    int   state;                        // +0x00 kBlockReady once fixed up
    int   section;                      // +0x04 track section index
    char  pad08[0x10 - 0x08];
    float corners[4][4];                // +0x10 the bottom corners of its box (CVec4 each); the w of the first is the height
    char  geometry[0x10];               // +0x50 (fixed up by 0x19B440)
    short count;                        // +0x60 how many mesh parts `geometry` has (CMeshBatch::numParts)
    char  pad62[2];
    int   relocated;                         // +0x64 once fixed up: 1 in a lighting block, 0 in a geometry block. No reader found
    char  pad68[0x70 - 0x68];
    float bounds[3][4];                 // +0x70 of a lighting block: a SBlockBounds
    int   collision;                        // +0xA0 offset, then pointer
    int   lightTable;                         // +0xA4 offset, then pointer
    int   m_table[2];                      // +0xA8 the scenery that is drawn many times (SInstanceBlock, world/entitymgr.cpp): [0] how many
                                        // of each kind stand in the section, [1] a table with the matrices of each kind

    void Fixup(int count);                                      // 0x19D7A0 (this=ESI, count=EDI)
};

// One section of the track's stream index (16 bytes; g_streamIndex->m_sections).
struct SStreamSection
{
    unsigned offsetA;                   // +0x00
    unsigned offsetB;                   // +0x04
    unsigned sizeA;                     // +0x08
    unsigned sizeB;                     // +0x0C
};
struct CMatrix;
struct SCrashProp;                      // world/entitymgr.h
// The track's own tables. The props in them are copied to the SCrashPropTable (world/entitymgr.h) by CopyWorldStreamIndex 0x18CBC0.
struct SStreamIndex
{
    char            pad00[0x34];
    short           m_tableCount;               // +0x34
    unsigned char   m_numPropTypes;     // +0x36
    char            pad37[0x3C - 0x37];
    char           *m_propBoxes;                // +0x3C records of 0x70 bytes that begin with the box of a prop (maximum, minimum)
    unsigned short  m_numPropMatrices;  // +0x40
    char            pad42[2];
    unsigned char  *m_propKinds;        // +0x44 [type]
    CMatrix        *m_propMatrices;     // +0x48
    unsigned char **m_propCounts;       // +0x4C [section][type]
    SCrashProp   ***m_propLists;        // +0x50 [section][type] -> props
    short           m_numSections;      // +0x54
    char            pad56[2];
    SStreamSection *m_sections;         // +0x58
};
typedef char CheckOffset_StreamIndex[offsetof(SStreamIndex, m_propBoxes) == 0x3C && offsetof(SStreamIndex, m_propLists) == 0x50 &&
                                     offsetof(SStreamIndex, m_sections) == 0x58 ? 1 : -1];

// A neighbour record in a block's link table (17 of them at SStreamBlock+0x12A, 0xA9 bytes each):
// the section offset of a neighbouring block, and whether it is usable.
struct SStreamLink
{
    signed char offset;                 // +0x00
    char        valid;                  // +0x01 1 = usable
    char        pad02;
    // Per material of this block the first mesh part of the neighbour, -1 = none. firstRowParts is for its block in the
    // first row (m_near[0], detailed when it is near), secondRowParts for the one in the second (m_near[1], always the simple meshes).
    signed char firstRowParts[0x53];         // +0x03
    signed char secondRowParts[0x53];        // +0x56
};
enum { kStreamLinks = 17 };

// A block of the geometry ring: what is drawn from a place in this section of the track.
struct SStreamGeometry
{
    int         state;                  // +0x000 as SStreamBlock
    int         section;                // +0x004
    char        pad008[0x71 - 0x08];
    signed char numMaterials;           // +0x071 in `materials`
    char        pad072;
    signed char numOpaque;              // +0x073 the first of them, drawn in the first pass
    signed char meshLists[8];           // +0x074 mesh lists of the static world near here (-1 none)
    char        pad07C;
    signed char blurredList;            // +0x07D its list drawn after the world (RenderBlurredSection)
    signed char waterList;              // +0x07E its list of water
    signed char reflectedList;          // +0x07F its list of the meshes that the water shows
    float       waterHeight;            // +0x080 plane of the reflection
    short       materials[0x53];        // +0x084
    SStreamLink links[kStreamLinks];    // +0x12A
};
typedef char CheckOffset_StreamLinks[offsetof(SStreamGeometry, links) == 0x12A ? 1 : -1];
inline SStreamLink *StreamLinks(SStreamBlock *block) { return ((SStreamGeometry *)block)->links; }
// How many mesh parts a lighting block has. Link leaves out those with none: there is nothing to draw in them.
inline short StreamBlockCount(SStreamBlock *block) { return block->count; }

#include "core/loadsteps.h"

// CWorldStream::m_state, the steps of Start after LOADSTEP_BEGIN. Once the ring is full it stays at STREAMSTEP_CLAIM.
enum EStreamStep
{
    STREAMSTEP_CLAIM = 2,               // clear the lists, give back the blocks of the race before; when a race starts again and no ring
                                        // has moved since, the blocks are kept and nothing is read
    STREAMSTEP_FIRST = 4,               // get the memory of the blocks; begin some sections behind the player
    STREAMSTEP_FILL  = 5                // read until both rings are full
};

// CWorldStream::m_phase: what Update is reading.
enum EStreamPhase
{
    STREAMPHASE_IDLE     = 0,           // looks for the next block that is wanted
    STREAMPHASE_GEOMETRY = 1,
    STREAMPHASE_LIGHTING = 2,
    STREAMPHASE_DONE     = 3            // both are read: move the ring on
};

// CWorldStream::m_stepA and m_stepB: how far the block that is being read is.
enum EStreamBlockStep
{
    BLOCKSTEP_NONE  = 0,
    BLOCKSTEP_SEEK  = 1,
    BLOCKSTEP_READ  = 2,
    BLOCKSTEP_FIXUP = 3                 // it is in: turn its offsets into pointers
};

enum { POOLSTEP_OPEN = 2 };             // CStreamPool::m_state, the one step of Open after LOADSTEP_BEGIN; it stays there

// The block pool: slots A (geometry) and B ("lighting"), each backed by a status-table lock. A B block holds more than its name
// says: the simple geometry of a section that is drawn far away, the collision triangles and the light of the road.
class CStreamPool
{
public:
    bool          Open(CgsID track);                // 0x19D870 (this=EBX, track on the stack, ret 8)
    void          Close();                          // 0x19D990 (this=ESI)
    SStreamBlock *AcquireA();                       // 0x19DA70 (this=EDI)
    void          ReleaseA(SStreamBlock *block);    // 0x19DAD0 (this=ESI, block=EDI)
    SStreamBlock *AcquireB();                       // 0x19DB30 (this=EDI)
    void          ReleaseB(SStreamBlock *block);    // 0x19DB90 (this=ESI, block=EDI)

    CStreamFile  *m_file;               // +0x00
    // Not whether the file is open: true from the first time that a ring moves (QueueNext), and after Close; PrepareWorld (0x1AA100)
    // clears it when the start of the track is loaded. While it is false, starting the race again needs no loading.
    bool          m_moved;               // +0x04 (0x739B64)
    char          pad05[3];
    CgsID         m_track;              // +0x08
    SStreamBlock *m_blocksA[19];        // +0x10
    SStreamBlock *m_blocksB[35];        // +0x5C (0x739BBC)
    int           m_numA;               // +0xE8
    int           m_numB;               // +0xEC (0x739C4C)
    int           m_state;              // +0xF0
    int           m_F4;                 // +0xF4 never used
    int           m_section;            // +0xF8 (0x739C58) the first player's section on the grid (CB3PlayerCar::Prepare)
    int           m_unread;             // +0xFC the second player's, written as m_section[1]; no reader known
};

// The streamer of one view: its ring of geometry (A) and lighting (B) blocks.
class CWorldStream
{
public:
    void Reset();                                           // 0x19C6E0 (this=EAX)
    bool Start(bool splitScreen, int owner);                // 0x19C740 (all on the stack, ret 0xC)
    void Stop();                                            // 0x19CA30 (this on the stack, ret 4)
    bool QueueNext();                                       // 0x19CB40 (this=ESI)
    bool StepB();                                           // 0x19CBB0 (this=EBX)
    bool StepA();                                           // 0x19CC60 (this=ESI)
    void Update();                                          // 0x19CD10 (this on the stack, ret 4)
    bool Follow();                                          // 0x19CF20 (this=EAX)
    void Link();                                            // 0x19D100 (this=ESI)
    int  SectionOfB(int slot);                              // 0x19CEE0 (this=ECX, slot=ESI)
    bool QueryB(int slot, const void *a, void *b);          // 0x19D360 (this=ECX, slot=ESI, ret 8)
    bool WalkB(int slot, void *fn, void *a, void *b);       // 0x19D3B0 (this=ECX, slot=ESI, ret 0xC)
    typedef void (*BlockFn)(SStreamBlock *block, int slot, void *context);
    void ForEachB(BlockFn fn, void *context);               // 0x19D710 (this=EDI, ret 8)
    // 0x19D400 (this=ECX, slot=EAX, pos/out/depth on the stack, ret 0xC): drops a ray of length
    // `depth` straight down from `pos` through lighting block `slot` of this stream's owner and
    // writes the lighting interpolated at the hit.
    void SampleLight(int slot, const CVec4 *pos, SLight *out, float depth);

    // A ready B block, or 0.
    SStreamBlock *ReadyB(int slot)
    {
        if ((m_loadedB == m_wantB || slot != m_loadedB % m_numB) && slot >= 0 && slot < m_numB)
            return m_blocksB[slot]->state == kBlockReady ? m_blocksB[slot] : 0;
        return 0;
    }

    // A ready A block, or 0.
    SStreamBlock *ReadyA(int slot)
    {
        if ((m_loadedA == m_wantA || slot != m_loadedA % m_numA) && slot >= 0 && slot < m_numA)
            return m_blocksA[slot]->state == kBlockReady ? m_blocksA[slot] : 0;
        return 0;
    }

    int           m_curA;               // +0x000 the slot in m_blocksA in the middle of the ring
    int           m_curB;               // +0x004 the same in m_blocksB
    int           m_numA;               // +0x008 the slots of the ring: 10. One is always empty, for the next block
    int           m_numB;               // +0x00C 18, the same
    int           m_state;              // +0x010 ELoadStep, EStreamStep
    SStreamSection *m_section;          // +0x014 where in the file the block that is being read lies
    bool          m_splitScreen;        // +0x018 two human players, each with a stream
    bool          m_moved;               // +0x019 the ring has moved since the start (or was never filled): as CStreamPool::m_moved
    char          pad1A[2];
    int           m_owner;              // +0x01C the local player it follows
    int           m_loadedA;            // +0x020 how many blocks have been read since the start; modulo m_numA the slot that is
    int           m_loadedB;            // +0x024     being read or empty
    int           m_wantA;              // +0x028 how many are to be read; above m_loadedA while a block is on its way
    int           m_wantB;              // +0x02C
    int           m_slotA;              // +0x030 the slot that was read last
    int           m_slotB;              // +0x034
    int           m_phase;              // +0x038 EStreamPhase
    int           m_stepA;              // +0x03C EStreamBlockStep
    int           m_stepB;              // +0x040
    bool          m_ringsLoaded;        // +0x044 set once m_doneA and m_doneB are, cleared when a load starts
    bool          m_doneA;              // +0x045
    bool          m_doneB;              // +0x046
    bool          m_locked;             // +0x047 the ring is moving on: the next blocks have been asked for (Follow)
    int           m_geometrySlot;                 // +0x048 where in m_blocksA the block of the racer's section is
    int           m_lightSlot;                 // +0x04C the same in m_blocksB (a slot, not a section)
    int           m_nextA;              // +0x050 the track section to read next
    int           m_nextB;              // +0x054
    unsigned short m_visible[18];       // +0x058 of each of the 17 near blocks, bits 0-1: the frustum test (2 = wholly inside)
    SStreamBlock *m_near[3][18];        // +0x07C the blocks around the current one, three rows: what is drawn, the
                                        // simple meshes (for the environment cube), the scenery (SStreamBlock::m_table). See Link
    SStreamBlock *m_blocksA[10];        // +0x154
    SStreamBlock *m_blocksB[18];        // +0x17C
    int           m_curGeometry;                // +0x1C4 the geometry block in the middle of the ring (SStreamGeometry), set by Link
    int           m_wantedGeometry;                // +0x1C8 the one of the racer's section, at m_geometrySlot
};
typedef char CheckSize_CWorldStream[sizeof(CWorldStream) == 0x1CC ? 1 : -1];

// The three rows (x, z, offset) of a B block's bounds test at SStreamBlock+0x70.
struct SBlockBounds
{
    CVec4 x, z, offset;
};
// 0x19D7F0 (bounds=EAX, pos=ECX): true if x * pos.x + z * pos.z - offset is non-negative in all
// four lanes (a position inside the block's lighting region).
bool BlockContains(const SBlockBounds *bounds, const CVec4 *pos);

// Relocate a block's pointer table (0x19D760, table=EDX, count=EDI).
void FixupTable(int *table, int count);

struct CRacer;
// 0x18CAF0 (racer=EAX): where the racer is, as a slot of m_blocksB of its stream (not a number of a track section), or -1.
int RacerSection(CRacer *racer);

#define g_streamPool IN_OBJECT(g_world, 0x12b160, CStreamPool *)  // 0x00739B60
#define g_streamIndex IN_OBJECT(g_world, 0x12adb4, SStreamIndex **)  // 0x007397B4
extern int           g_streamOwner;     // 0x00494EF8 the streamer allowed to queue blocks

#endif
