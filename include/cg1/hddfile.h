// CFile and CFileDevice, the file and the drive as the game's loaders see them, and the simpler of the two drives:
// the file device "rw:", src/cg1/fs/hddfile.cpp. It reads from the game's disc (D:) and writes to the hard disk (T:), with
// synchronous Win32 file I/O. The start of the program sets it up (app/discerror.cpp), but no path with "rw:" in front was found:
// the game reads everything through the other, the DVD streaming device (cg1/filedevice.h, which includes this header).
#ifndef CG1_HDDFILE_H
#define CG1_HDDFILE_H

#include <xtl.h>

enum EFileState
{
    FILESTATE_CLOSED = 0,
    FILESTATE_OPEN   = 1,
    FILESTATE_BUSY   = 2,
    FILESTATE_ERROR  = 3,
};

enum EFileOpenFlags
{
    FILEOPEN_READ  = 0x01,      // otherwise create for read/write
    FILEOPEN_ASYNC = 0x10,      // DVD device only: opening, reading and seeking go on in its thread; Poll until it is not BUSY
};

// The errors, in CFileDevice::m_status and as the result of Open: 0 none, 1 too many drives, 2 not found, 3 no file free, 5 path too
// long, 6 the disc cannot be read (then in m_deviceStatus too).

// An open file: vtables 0x3AAD58 (DVD file) and 0x3AAD84 (hard-disk file). Must stay a base class without data: with its
// virtual functions in CFile, m_owner would not be at +8.
class IFile
{
public:
    virtual int     Open(int owner, const char *path, unsigned int flags) = 0;     // slot 0
    virtual void    Close() = 0;                                            // slot 1
    virtual int     Read(void *buffer, DWORD size) = 0;                     // slot 2
    virtual int     Write(const void *buffer, DWORD size) = 0;              // slot 3
    virtual __int64 Seek(__int64 offset, int origin) = 0;                   // slot 4
    virtual int     Update(int wait) = 0;                                   // slot 5
    virtual int     Cancel() = 0;                                           // slot 6 (0x24B90 on the HDD, returns 0)
    virtual int     Poll() = 0;                                             // slot 7
};

// An open file wherever it lies. On the DVD, Read only starts the reading: m_state is BUSY until the data is there.
class CFile : public IFile
{
public:
    int             m_pad04;
    int             m_owner;        // +0x08 its CFileDevice
    int             m_pad0C;
    unsigned __int64 m_size;        // +0x10
    unsigned __int64 m_pos;         // +0x18
    int             m_state;        // +0x20 EFileState
    int             m_error;        // +0x24
    int             m_async;        // +0x28 (DVD)
    int             m_priority;           // +0x2C 2 once it is opened; no reader found
    HANDLE          m_handle;       // +0x30
};

class CHddFile : public CFile       // a file of CHddDevice, vtable 0x3AAD84, 0x38 bytes: opened for reading it is on the disc
{
public:
    virtual int     Open(int owner, const char *path, unsigned int flags);     // 0x1B3EF0
    virtual void    Close();                                                // 0x1B4000
    virtual int     Read(void *buffer, DWORD size);                         // 0x1B4020
    virtual int     Write(const void *buffer, DWORD size);                  // 0x1B4080
    virtual __int64 Seek(__int64 offset, int origin);                       // 0x1B40E0
    virtual int     Update(int wait);                                       // 0x1B4160
    virtual int     Cancel();                                               // 0x24B90 (shared, returns 0)
    virtual int     Poll();                                                 // 0x1B3ED0

};

// A drive with a fixed number of files that can be open at once: vtables 0x3AAD78 (DVD device) and 0x3AADA4 (hard-disk device).
class CFileDevice
{
public:
    enum { STATUS_DISC_ERROR = 6 };                 // GetStatus() after a failed DVD read

    virtual int     Exists(int);                    // 0x1B3D40: always 1, whether there is such a file or not
    virtual int     GetStatus();                    // 0x1B3D50 (returns m_deviceStatus)
    virtual CFile  *GetFile(int index) = 0;         // slot 2

    // filedevice.cpp 0x1B33A0 (this=ESI, ret 8): opens `path` on the first idle file; 0 if none.
    CFile          *OpenFile(const char *path, unsigned int flags);
    // filedevice.cpp 0x1B3320 (this=ESI, numFiles=EAX, drive=ECX): registers the device under
    // `drive` ("dvd:" or "rw:") when given, and marks every file closed.
    int             Init(unsigned int numFiles, const char *drive);

public:
    int             m_deviceStatus; // +0x04 1, or STATUS_DISC_ERROR from the first failed read on (CLoadQueue::Update looks at it)
    int             m_status;       // +0x08 last open/read error, see above; given to the disc-error screen, which does not use it
    unsigned int    m_numFiles;     // +0x0C
};

class CHddDevice : public CFileDevice   // "rw:", without a thread; reads the disc, writes the hard disk, vtable 0x3AADA4
{
public:
    virtual CFile  *GetFile(int index);             // 0x1B3EC0

public:
    CHddFile       *m_files;        // +0x10
};

// filedevice.cpp, 0x1B32A0: dst = root + path with '/' and '\\' replaced by `sep`.
// dst=EAX, root=ECX, the rest on the stack (caller-pop). Returns 0 if it doesn't fit.
int MakePath(char *dst, const char *root, int size, const char *path, char sep);

// Skips a device's prefix ("dvd:", "rw:"): up to a ':' among the first four characters.
inline const char *SkipDrive(const char *path)
{
    for (unsigned int i = 0; i < 4; i++) {
        if (path[i] == ':')
            return path + i + 1;
    }
    return path;
}

#endif
