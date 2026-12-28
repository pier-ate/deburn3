// States of the two save flows: finding, reading and writing the player's profile on the hard disk or memory card.
#ifndef GAMEMODES_SAVESTATE_H
#define GAMEMODES_SAVESTATE_H

#include "core/inobject.h"
#include "cg1/statemachine.h"
#include "cg1/savedevice.h"

// The static save-flow owner (0x3F9BA0, vtable 0x3AAE28).
extern CStateMachine g_memCardMaster;        // 0x003F9BA0
// The save device lives in the game object g_game (+0x2A220). Its m_error (+0xC00) is at 0x4D1FC0.
#define g_saveDevice IN_OBJECT(g_game, 0x2a220, CSaveDevice *)  // 0x004D13C0 (g_game+0x2A220)

// The ids of the two owners' states: g_memCardMaster decides what is done, g_memCardSlave does it. Their names in the game are
// MCMASTIDLE__, MCSLAVCRDCHK and so on, in base 40 (cg1/cgsid.h; `python tools/numbernames.py --id` reads them).
#define MCSTATE_MASTER_IDLE             0x93CB4D00AA95607Fui64
#define MCSTATE_MASTER_PRE_SAVE_CHECK   0x93CB4D00D778FCEFui64
#define MCSTATE_MASTER_SAVING           0x93CB4D00E7330B63ui64
#define MCSTATE_MASTER_LOADING          0x93CB4D00BE87CA23ui64
#define MCSTATE_MASTER_BOOT_CHECK       0x93CB4D008244256Fui64
#define MCSTATE_SLAVE_IDLE              0x93D12267889D607Fui64
#define MCSTATE_SLAVE_CARD_CHECK        0x93D12267661960F7ui64
#define MCSTATE_SLAVE_DATA_SIZE_CHECK   0x93D1226773392A6Fui64
#define MCSTATE_SLAVE_FORMATTING        0x93D1226778721623ui64
#define MCSTATE_SLAVE_SAVING            0x93D12267C53B0B63ui64
#define MCSTATE_SLAVE_LOADING           0x93D122679C8FCA23ui64

// Results the state reports to the owner (Notify's first argument).
enum
{
    SAVEFLOW_FAILED = 0xD,
    SAVEFLOW_DONE   = 0xE,
};
enum { SAVESTATE_NOT_FOUND = 9 };    // Poll() result while nothing is found yet

// Save-flow state 0x3F9AE0 (vtable 0x3AADEC; src/gamemodes/savewait.cpp): one job of the save device in three steps.
class CB3MCSlaveFormattingState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x22520

    int m_step;                         // +0x18 0 = waiting for the device, 1 = working, 2 = failed, 3 = done
};

// Save-flow state that polls the device once per update (vtable 0x3AADFC; 0x21D60; profiles.cpp).
class CB3MCSlaveCheckForCardState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x21D60

    int m_pad18;                           // +0x18 (never read; the game's object is 0x20 bytes)
};

// Save-flow state that looks for the profile files one slot at a time (vtable 0x3AADF8; 0x21EB0; profiles.cpp).
class CB3MCSlaveExistingDataSizeCheckState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x21EB0

    int m_step;                         // +0x18 0 = failed, 1 = look for the slot's file, 2 = wait for the answer, 3 = next slot, 4 = done
};

// Save-flow state that writes the current profile slot (vtable 0x3AADF4, slot 0; the
// autosave's worker; 0x22040; profiles.cpp).
class CB3MCSlaveSavingState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x22040

    int m_fileOpen;                           // +0x18 SetState's arg: nonzero = the file is already open
    int m_step;                         // +0x1C 1 = write, 2 = close, 3 = next block / done, 4 = reopen, 5 = failed, 6 = done
};

// Save-flow state that reads the profile slots one at a time (vtable 0x3AADF0, the load flow's
// worker; 0x222C0; profiles.cpp).
class CB3MCSlaveLoadingState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x222C0

    int m_pad18;                           // +0x18
    int m_step;                         // +0x1C 0 = next slot, 1 = open, 2 = read, 3 = close, 4 = validate, 5 = failed, 6 = done
};

#endif
