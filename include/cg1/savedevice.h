// Save-game storage device, src/cg1/fs/savedevice.cpp.
// One instance lives in the game object at +0x2A220 (0x4D13C0). It wraps the XAPI save-game calls
// (XFindFirstSaveGame, XCreateSaveGame) and overlapped file I/O on one of nine storage units: the
// eight memory-unit slots (port = i >> 1, slot = i & 1) and the hard disk ("u:"). The game only ever uses the hard disk.
// The save code in src/profile/profiles.cpp (0x21D60-0x22432) drives it as a polled state machine: FindSave, CreateSave, Read,
// Write or Close begins something and sets the unit's state, and Poll() says what has become of it.
#ifndef CG1_SAVEDEVICE_H
#define CG1_SAVEDEVICE_H

#include <xtl.h>

// Results kept in CSaveUnit::m_error and CSaveDevice::m_error (GetLastError translated).
enum ESaveError
{
    SAVEERR_NONE        = 0,
    SAVEERR_NO_DEVICE   = 1,    // ERROR_INVALID_DRIVE, ERROR_BAD_UNIT
    SAVEERR_NOT_FORMATTED = 3,  // probably: the save flow makes SAVEFLOW_NOT_FORMATTED of it (gamemodes/savestate.h). Nothing sets it
    SAVEERR_DEVICE      = 5,    // ERROR_GEN_FAILURE
    SAVEERR_NOT_FOUND   = 9,    // file/path not found, no more files, bad name
    SAVEERR_CORRUPT     = 10,   // CRC, seek, write fault, ...
    SAVEERR_FULL        = 11,   // ERROR_HANDLE_DISK_FULL (39; ERROR_DISK_FULL 112 is SAVEERR_FAILED)
    SAVEERR_12          = 12,   // Poll asks for it after FindSave; nothing sets it
    SAVEERR_FAILED      = 13,
};

// CSaveUnit::m_state: the unit's I/O state, also returned by CSaveDevice::Poll().
enum ESaveState
{
    SAVESTATE_IDLE      = 0,    // Poll then asks for the free space
    SAVESTATE_FREESPACE = 1,    // the free space is known: Poll sets m_maxSize and m_freeClusters, then IDLE
    SAVESTATE_OPEN      = 4,    // file created / opened
    SAVESTATE_CLOSED    = 5,
    SAVESTATE_READING   = 7,
    SAVESTATE_WRITING   = 8,
    SAVESTATE_FOUND     = 11,   // FindSave finished; m_size holds the file size
    SAVESTATE_ERROR     = 13,
};

// CSaveDevice::CreateSave, how the file is opened (tested bit by bit).
enum ESaveMode
{
    SAVEMODE_READ     = 1,
    SAVEMODE_WRITE    = 2,      // the file is made if there is none
    SAVEMODE_RECREATE = 4       // an existing file is emptied
};

// CSaveDevice::Poll: what to do when the reading or writing still goes on.
enum ESavePoll
{
    SAVEPOLL_WAIT = 0,          // stand still until it is done
    SAVEPOLL_LOOK = 1           // only look, and return at once; it takes what still goes on for a failure (WaitIO), so all who read or write wait
};

// A memory unit in a controller, or the hard disk. One file at a time; reading and writing go on in the background until Poll
// finds them finished.
struct CSaveUnit                    // one storage unit, 0x154 bytes
{
    HANDLE      m_file;             // +0x000
    char        m_drive;            // +0x004 drive letter ('u' for the hard disk)
    char        m_pad05[0x21];
    char        m_path[MAX_PATH];   // +0x026 save-game directory from XCreateSaveGame
    char        m_port;             // +0x12A (-1 for the hard disk)
    char        m_slot;             // +0x12B
    int         m_12C;              // +0x12C no reader found
    int         m_state;            // +0x130 ESaveState
    int         m_error;            // +0x134 ESaveError
    OVERLAPPED  m_overlapped;       // +0x138
    DWORD       m_size;             // +0x14C
    DWORD       m_maxSize;          // +0x150 free bytes, clamped to 0x7FFFFFFF
};

// The device: all nine units.
class CSaveDevice
{
public:
    enum { NUM_MU_SLOTS = 8, HARD_DISK = NUM_MU_SLOTS };

    BOOL  Reset();                                          // 0x1B4310 (this=ESI)
    int   TranslateError();                                 // 0x1B43C0 (this=ESI)
    void  SelectUnit(int index);                            // 0x1B44F0 (this=ECX, index=EAX)
    int   CountSaves(const char *root);                     // 0x1B4520 (this=ECX, root=EAX)
    BOOL  FindSave(const char *name);                       // 0x1B45E0 (this, name on stack; ret 8)
    BOOL  CreateSave(const char *name, unsigned char mode); // 0x1B47F0 (all on stack; ret 0xC)
    BOOL  Close();                                          // 0x1B49C0 (this=EAX)
    BOOL  Read(void *buffer, DWORD size, DWORD offset);     // 0x1B4A30 (this=EAX, offset=ECX; ret 8)
    BOOL  Write(void *buffer, DWORD size, DWORD offset);    // 0x1B4B60 (this=ECX, size=EAX, offset=EBX; ret 4)
    int   Poll(int mode, DWORD *outSize);                   // 0x1B4CF0 (this=ECX, mode=EAX; ret 4)
    int   WaitIO(BOOL wait);                                // 0x1B4F00 (this=ESI; ret 4)
    BOOL  QueryFreeSpace();                                 // 0x1B4FC0 (this=EAX)

public:
    int             m_state;                // +0x000 last Poll() result
    HANDLE          m_find;                 // +0x004 XFindFirstSaveGame handle
    CSaveUnit       m_units[NUM_MU_SLOTS + 1];  // +0x008
    CSaveUnit      *m_current;              // +0xBFC
    int             m_error;                // +0xC00
    int             m_currentIndex;         // +0xC04
    ULARGE_INTEGER  m_freeBytes;            // +0xC08
    int             m_freeClusters;         // +0xC10
};

#endif
