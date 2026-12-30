// The Xbox's memory manager, g_memoryManager (vtable 0x3AAE48): three buffers cut into blocks for tracks, cars, sounds and so on, each
// with a record of who may use it and whether it is taken. It adds six records (types 4 and 0x1D-0x20) to CB3MemoryManager
// (game/memorymanager.h, whose functions are in game/memorymanager.cpp). Also the start of the save flow (vtable 0x3AAE28).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "cg1/statemachine.h"
#include "gamemodes/savestate.h"
#include "game/memorymanager.h"
#include "game/memoryblock.h"
#include "core/defs.h"
#include "core/maths.h"
#include "core/startvalue.h"

// XAPI
extern "C" void __stdcall XPhysicalFree(void *address);
#include "gamemodes/saveflow.h"

static const CgsID kMasterIdle = 0x93CB4D00AA95607Fui64;
#include "gamemodes/memorymanagerxbox.h"
#include "core/inobject.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"
#include "gamemodes/challenge.h"
#include "core/rdataconst.h"
#include "game/racers.h"
#include "gamemodes/carparts.h"
#include "gamemodes/racestats.h"
#include "game/savegame.h"              // g_profile
#include "profile/calculateddata.h"

// CMemoryBlock::TryAcquire (0x18BB0), as the game has it inlined for four of the types this class adds.
static inline int TryAcquireInline(CMemoryBlock &block, int id)
{
    if (block.mode >= 0 && block.mode != id)
        return 0;
    if (block.busy != 0)
        return 0;
    block.busy = -1;
    return block.address;
}

// FUNCTION: 0x00022ef0
// Caller 0x18660: g_memCardMaster.Init(...). Enters the idle state (SetState written out).
void CB3MemCardMasterFSM::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    CStateMachine::Init(context, table, clock);
    CState *next = FindState(kMasterIdle);
    if (m_current != next) {
        OnLeave(next, 0);
        CState *prev = m_current;
        m_current = next;
        if (m_clock) {
            m_enterTime = m_clock->m_time;
            if (next)
                next->m_enterTime = m_clock->m_time;
        }
        OnEnter(prev, 0);
    }
}

static inline void InitBlock(CMemoryBlock &l, int owner, int size, unsigned char *p)
{
    l.busy = 0;
    l.address = (int)p;
    l.mode = owner;
    l.size = size;
}

// FUNCTION: 0x00022f60
// Slot 0: allocates the three buffers, 30 MB together, and divides them among the records. L[n] is the record at +0x4 + n * 0x10
// (the members in game/memorymanager.h, each with its offset). The owner is a MEMMODE_ value: -1 anyone, 0 the front end, 1 the events of
// one player, 2 the split screen; those three use buffer 1 in turn. L[22], L[72] and L[145], the unused type 3, get nothing.
void CB3MemoryManagerXBox::Construct()
{
    CMemoryBlock *L = reinterpret_cast<CMemoryBlock *>(reinterpret_cast<char *>(this) + 4);
    mode = MEMMODE_NONE;
    m_modeHold = 0;
    // 4: PAGE_READWRITE; 0x404: with PAGE_WRITECOMBINE, for the font textures, which the processor only writes.
    m_buffers[0] = XPhysicalAlloc(0x3c3e00, MAXULONG_PTR, 0, 4);
    m_buffers[1] = XPhysicalAlloc(0x1a37000, MAXULONG_PTR, 0, 4);
    void *b2 = XPhysicalAlloc(0x20c00, MAXULONG_PTR, 0, 0x404);
    unsigned char *b0 = static_cast<unsigned char *>(m_buffers[0]);
    // The three users of buffer 1. Must stay three locals.
    unsigned char *shared = static_cast<unsigned char *>(m_buffers[1]);
    unsigned char *one = static_cast<unsigned char *>(m_buffers[1]);
    unsigned char *two = static_cast<unsigned char *>(m_buffers[1]);
    m_buffers[2] = b2;
    // Buffer 0: what stays loaded all the time.
    InitBlock(L[0], -1, 0x180000, b0);
    InitBlock(L[1], -1, 0x41800, b0 + 0x180000);
    InitBlock(L[2], -1, 0x1000, b0 + 0x1c1800);
    InitBlock(L[3], -1, 0x5000, b0 + 0x1c2800);
    InitBlock(L[4], -1, 0x9800, b0 + 0x1c7800);
    InitBlock(m_soundVoices, -1, 0x801c0, b0 + 0x1d1000);
    InitBlock(m_musicBuffer, -1, 0x20000, b0 + 0x251200);
    InitBlock(m_streamPool, -1, 0x102000, b0 + 0x271200);
    InitBlock(L[5], -1, 0x8000, b0 + 0x373200);
    InitBlock(L[6], -1, 0x4000, b0 + 0x37b600);
    InitBlock(m_fontTextures, -1, 0x20c00, static_cast<unsigned char *>(b2));
    InitBlock(L[15], -1, 0x20800, b0 + 0x3a3600);
    for (int i = 0; i < 8; i++)
        InitBlock(L[7 + i], -1, 0x4800, b0 + 0x37f600 + i * 0x4800);
    // Buffer 1 as the front end uses it (MEMMODE_FRONT_END) ..
    for (int i = 0; i < 2; i++)
        InitBlock(L[142 + i], 0, 0x9d800, shared + i * 0x9d800);
    InitBlock(L[144], 0, 0x20000, shared + 0x13b000);
    InitBlock(L[146], 0, 0x80000, shared + 0x15b000);
    InitBlock(L[147], 0, 0x100000, shared + 0x1db000);
    InitBlock(L[148], 0, 0xa00000, shared + 0x2db000);
    InitBlock(L[150], 0, 0x500000, shared + 0xcdb400);
    InitBlock(L[151], 0, 0x64000, shared + 0x11db400);
    InitBlock(L[149], 0, 0x400, shared + 0xcdb000);
    // .. as an event of one player uses it (MEMMODE_RACE) ..
    for (int i = 0; i < 6; i++)
        InitBlock(L[16 + i], 1, 0x9d800, one + i * 0x9d800);
    InitBlock(m_environment[0], 1, 0x80000, one + 0x3b1000);
    InitBlock(L[23], 1, 0xd00000, one + 0x431000);
    for (int i = 0; i < 10; i++)
        InitBlock(L[24 + i], 1, 0x28000, one + 0x1131000 + i * 0x28000);
    for (int i = 0; i < 18; i++)
        InitBlock(L[34 + i], 1, 0x18000, one + 0x12c1000 + i * 0x18000);
    InitBlock(L[52], 1, 0x176000, one + 0x1471000);
    InitBlock(L[53], 1, 0x18000, one + 0x15e7000);
    for (int i = 0; i < 12; i++)
        InitBlock(L[54 + i], 1, 0x5a000, one + 0x15ff000 + i * 0x5a000);
    // .. and as the split screen uses it (MEMMODE_SPLIT_SCREEN): less for the fixed part of the track, more for its streamed parts.
    for (int i = 0; i < 6; i++)
        InitBlock(L[66 + i], 2, 0x9d800, two + i * 0x9d800);
    InitBlock(m_environment[1], 2, 0x80000, two + 0x3b1000);
    InitBlock(L[73], 2, 0xa00000, two + 0x431000);
    for (int i = 0; i < 19; i++)
        InitBlock(L[74 + i], 2, 0x28000, two + 0xe31000 + i * 0x28000);
    for (int i = 0; i < 35; i++)
        InitBlock(L[93 + i], 2, 0x18000, two + 0x1129000 + i * 0x18000);
    InitBlock(L[128], 2, 0x176000, two + 0x1471000);
    InitBlock(L[129], 2, 0x18000, two + 0x15e7000);
    for (int i = 0; i < 12; i++)
        InitBlock(L[130 + i], 2, 0x5a000, two + 0x15ff000 + i * 0x5a000);
}

// FUNCTION: 0x000237d0
void CB3MemoryManagerXBox::Destruct()
{
    XPhysicalFree(m_buffers[0]);
    XPhysicalFree(m_buffers[1]);
    XPhysicalFree(m_buffers[2]);
}

// FUNCTION: 0x00023800
// Once per frame: a block that was given back (busy = kBlockGivenBack) is free again when its count has run out.
void CB3MemoryManagerXBox::Update()
{
    CB3MemoryManager::Update();
    if (m_fontTextures.busy > 0)
        m_fontTextures.busy--;
    if (m_soundVoices.busy > 0)
        m_soundVoices.busy--;
    if (m_musicBuffer.busy > 0)
        m_musicBuffer.busy--;
    if (m_streamPool.busy > 0)
        m_streamPool.busy--;
    if (m_environment[0].busy > 0)
        m_environment[0].busy--;
    if (m_environment[1].busy > 0)
        m_environment[1].busy--;
}

// FUNCTION: 0x00023870
// Takes the block of `type` (MEMBLOCK_) for the current mode; its address, or 0 if it can't be had now. This class's own types here,
// the rest in the base class. Only the environment has a block for each mode; the menus' is the base's.
int CB3MemoryManagerXBox::AcquireBlock(int type, int index)
{
    switch (type) {
    case MEMBLOCK_FONT_TEXTURES:
        return TryAcquireInline(m_fontTextures, mode);
    case MEMBLOCK_SOUND_VOICES:
        return TryAcquireInline(m_soundVoices, mode);
    case MEMBLOCK_MUSIC:
        return TryAcquireInline(m_musicBuffer, mode);
    case MEMBLOCK_STREAM_POOL:
        return TryAcquireInline(m_streamPool, mode);
    case MEMBLOCK_ENVIRONMENT:
        if (mode == MEMMODE_FRONT_END)
            return m_menuEnvironment.TryAcquire(mode);
        else if (mode == MEMMODE_SPLIT_SCREEN)
            return m_environment[1].TryAcquire(mode);
        else
            return m_environment[0].TryAcquire(mode);
    default:
        return CB3MemoryManager::AcquireBlock(type, index);
    }
}

// FUNCTION: 0x000239e0
void CB3MemoryManagerXBox::ReleaseBlock(int type, int index)
{
    switch (type) {
    case MEMBLOCK_FONT_TEXTURES:
        m_fontTextures.busy = kBlockGivenBack;
        break;
    case MEMBLOCK_SOUND_VOICES:
        m_soundVoices.busy = kBlockGivenBack;
        break;
    case MEMBLOCK_STREAM_POOL:
        m_streamPool.busy = kBlockGivenBack;
        break;
    case MEMBLOCK_MUSIC:
        m_musicBuffer.busy = kBlockGivenBack;
        break;
    case MEMBLOCK_ENVIRONMENT:
        if (mode == MEMMODE_FRONT_END)
            m_menuEnvironment.busy = kBlockGivenBack;
        else if (mode == MEMMODE_SPLIT_SCREEN)
            m_environment[1].busy = kBlockGivenBack;
        else
            m_environment[0].busy = kBlockGivenBack;
        break;
    default:
        CB3MemoryManager::ReleaseBlock(type, index);
        break;
    }
}

// FUNCTION: 0x00023ab0
// Slot 5: for MEMBLOCK_PROP_TABLE the address of the current mode's buffer, without taking it; 0 for any other type.
// No caller is known. Non-virtual here: the base declares slot 5 as void PeekBlock().
// Must stay: the early `return 0`s and the local copy of mode.
int CB3MemoryManagerXBox::PeekBlock(int type, int index)
{
    if (type != MEMBLOCK_PROP_TABLE)
        return 0;
    int m = mode;
    if (mode == MEMMODE_SPLIT_SCREEN) {
        if (m_splitPropTable.mode < 0 || m_splitPropTable.mode == m)
            return m_splitPropTable.address;
        return 0;
    }
    if (m_racePropTable.mode < 0 || m_racePropTable.mode == m)
        return m_racePropTable.address;
    return 0;
}

// FUNCTION: 0x00023b00
int CB3MemoryManagerXBox::GetBlockSize(int type)
{
    switch (type) {
    case MEMBLOCK_FONT_TEXTURES:
        return m_fontTextures.size;
    case MEMBLOCK_SOUND_VOICES:
        return m_soundVoices.size;
    case MEMBLOCK_MUSIC:
        return m_musicBuffer.size;
    case MEMBLOCK_STREAM_POOL:
        return m_streamPool.size;
    case MEMBLOCK_ENVIRONMENT:
        if (mode == MEMMODE_FRONT_END)
            return m_menuEnvironment.size;
        else if (mode == MEMMODE_SPLIT_SCREEN)
            return m_environment[1].size;
        else
            return m_environment[0].size;
    default:
        return CB3MemoryManager::GetBlockSize(type);
    }
}

CB3MemoryManagerXBox g_memoryManager;                             // 0x003F9CC0
// Its vtable 0x3AAE48. Slot 5 is PeekBlock 0x23AB0 (declared outside the vtable, gamemodes/memorymanagerxbox.h); the base's slots 0
// and 1 stand only in the base's own vtable, which nothing uses.
#pragma comment(linker, "/alternatename:?PeekBlock@CB3MemoryManager@@UAEXXZ=?PeekBlock@CB3MemoryManagerXBox@@QAEHHH@Z")
#pragma comment(linker, "/alternatename:?Construct@CB3MemoryManager@@UAEXXZ=?Construct@CB3MemoryManagerXBox@@UAEXXZ")
#pragma comment(linker, "/alternatename:?Destruct@CB3MemoryManager@@UAEXXZ=?Destruct@CB3MemoryManagerXBox@@UAEXXZ")
