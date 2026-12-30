// The state ids of the two save flows, what they report, and the working states of the slave: finding, reading and writing the player's
// profile. The names speak of a memory card, but on the Xbox only the hard disk is ever selected (CSaveDevice::Reset, SelectUnit).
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

// What a state of the slave reports to the master (Notify's first argument). NOT_FORMATTED passes on the device's error
// SAVEERR_NOT_FORMATTED; 3 passes on error 2, and nobody listens to it. The Xbox's save device never has these two errors. Nobody sends
// NO_ROOM, ROOM, 9, SAVE_NOT_FORMATTED, 0x11 and UNUSABLE_PROFILE: these names say what the master tells the menus then
// (gamemodes/saveflow.cpp). 9 and 0x11 have none: 9 is answered like UNUSABLE_PROFILE, and 0x11 with the event 0x39.
enum
{
    SAVEFLOW_DEVICE_READY   = 0,
    SAVEFLOW_NO_DEVICE      = 1,
    SAVEFLOW_NOT_FORMATTED  = 2,        // probably, see SAVEEVENT_NOT_FORMATTED
    SAVEFLOW_DEVICE_ERROR   = 4,
    SAVEFLOW_SLOTS_CHECKED  = 5,        // the files of the three slots were looked for
    SAVEFLOW_CHECK_FAILED   = 6,
    SAVEFLOW_NO_ROOM        = 7,
    SAVEFLOW_ROOM           = 8,
    SAVEFLOW_SAVE_FAILED    = 0xA,
    SAVEFLOW_SAVE_NOT_FORMATTED = 0xB,  // probably, as NOT_FORMATTED but from the saving
    SAVEFLOW_SAVED          = 0xC,
    SAVEFLOW_FAILED = 0xD,              // formatting
    SAVEFLOW_DONE   = 0xE,
    SAVEFLOW_LOAD_FAILED    = 0xF,
    SAVEFLOW_SLOTS_READ     = 0x10,
    SAVEFLOW_UNUSABLE_PROFILE = 0x12
};
enum { SAVESTATE_FORMATTING = 9 };      // probably: the formatting state waits while Poll() says so. The Xbox's save device never does

// What the save flow tells the menus (NotifyMenuFlow in game/memorymanager.cpp); the menu states get it as a screen's result.
// On the Xbox nothing causes 0x32, 0x37, 0x39 and 0x3A. 0x32 is probably "not formatted": when it comes during a save, the pages for a new
// profile and for saving ask whether to format. With 0x3A the pages show the text TEXT_UNUSABLE_PROFILE. 0x37 and 0x39 have no name:
// most pages take them like SLOTS_READ.
enum ESaveEvent
{
    SAVEEVENT_ROOM          = 0x2E,     // there is room for a save, or three saves exist already; also when the check itself failed
    SAVEEVENT_NO_ROOM       = 0x2F,
    SAVEEVENT_DEVICE_READY  = 0x30,
    SAVEEVENT_NO_DEVICE     = 0x31,
    SAVEEVENT_NOT_FORMATTED = 0x32,     // probably, see above
    SAVEEVENT_DEVICE_ERROR  = 0x33,
    SAVEEVENT_SAVE_FAILED   = 0x34,
    SAVEEVENT_SAVED         = 0x35,
    SAVEEVENT_LOAD_FAILED   = 0x36,
    SAVEEVENT_SLOTS_READ    = 0x38,     // the three slots were read
    SAVEEVENT_UNUSABLE_PROFILE = 0x3A,
    SAVEEVENT_FORMAT_FAILED = 0x3B,
    SAVEEVENT_FORMATTED     = 0x3C
};

// Save-flow state 0x3F9AE0 (vtable 0x3AADEC; src/gamemodes/saveformatstate.cpp): formatting the save device, which on the Xbox always
// ends in STEP_FAILED. No code sets STEP_WORKING.
class CB3MCSlaveFormattingState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x22520

    enum { STEP_WAIT_DEVICE = 0, STEP_WORKING = 1, STEP_FAILED = 2, STEP_DONE = 3 };
    int m_step;                         // +0x18
};

// Save-flow state that polls the device once per update (vtable 0x3AADFC; 0x21D60; profiles.cpp).
class CB3MCSlaveCheckForCardState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x21D60

    int m_pad18;                           // +0x18 (never read; the game's object is 0x20 bytes)
};

// Save-flow state that looks for the profile files one slot at a time and compares their sizes (vtable 0x3AADF8; 0x21EB0; profiles.cpp).
class CB3MCSlaveExistingDataSizeCheckState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x21EB0

    enum
    {
        STEP_FAILED   = 0,
        STEP_LOOK     = 1,              // for the slot's file
        STEP_ANSWER   = 2,              // until the device has found it
        STEP_NEXT     = 3,              // slot
        STEP_DONE     = 4
    };
    int m_step;                         // +0x18
};

// Save-flow state that writes the current profile slot (vtable 0x3AADF4, slot 0; the
// worker of every save, the autosave and those of the menus; 0x22040; profiles.cpp).
class CB3MCSlaveSavingState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x22040

    int m_recreateFile;                     // +0x18 SetState's argument: nonzero = make the file anew (all callers pass 1)
    enum                                // what is done as soon as the device has finished the step before
    {
        STEP_WRITE    = 1,
        STEP_CLOSE    = 2,
        STEP_NEXT     = 3,              // slot, or the end
        STEP_RECREATE = 4,              // create the slot's file, or empty the old one
        STEP_FAILED   = 5,
        STEP_DONE     = 6
    };
    int m_step;                         // +0x1C
};

// Save-flow state that reads the profile slots one at a time (vtable 0x3AADF0, the load flow's
// worker; 0x222C0; profiles.cpp).
class CB3MCSlaveLoadingState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x222C0

    int m_pad18;                           // +0x18
    enum                                // what is done as soon as the device has finished the step before
    {
        STEP_NEXT     = 0,              // slot, or the end
        STEP_OPEN     = 1,
        STEP_READ     = 2,
        STEP_CLOSE    = 3,
        STEP_VALIDATE = 4,
        STEP_FAILED   = 5,
        STEP_DONE     = 6
    };
    int m_step;                         // +0x1C
};

// src/game/memorymanager.cpp
void RestartSave();                     // 0x00018B30: saves again, after formatting
void NotifyMenuFlow(int a, int b);      // 0x00018B90 (a=EDX, b on the stack): a SAVEEVENT_ value for the menus

#endif
