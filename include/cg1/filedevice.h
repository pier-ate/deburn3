// DVD streaming file device, src/cg1/fs/dvddevice.cpp (the drive and its files), and in filedevice.cpp the RenderWare file-system
// hooks that route RW's file I/O through the game's devices. The DVD device (vtable 0x3AAD78, static instance 0x3F9040, g_fileDevice)
// owns five 0x160-byte files (vtable 0x3AAD58, 0x3F9070) and an I/O thread (0x1B3CA0) that services asynchronous
// requests (FILEOPEN_ASYNC, "s" in the RW access mode); the other device and the base classes are in cg1/hddfile.h.
// A read goes past the system's buffers, so its place, size and address must be whole sectors.
#ifndef CG1_FILEDEVICE_H
#define CG1_FILEDEVICE_H

#include "cg1/hddfile.h"
#include "core/conv.h"                  // MATCH_VOLATILE

class CDvdDevice;

// CDvdFile::m_request: the operation the I/O thread has to run.
enum EDvdRequest
{
    DVDREQ_NONE      = 0,
    DVDREQ_OPEN      = 1,
    DVDREQ_READ      = 2,
    DVDREQ_SEEK      = 3,
    DVDREQ_SONG_INFO = 4,       // soundtrack song: look up its id, then
    DVDREQ_SONG_OPEN = 5,       // open it
};

enum { DVD_READ_CHUNK = 0x20000 };      // bytes that the thread reads for one file before it looks at the next

class CDvdFile : public CFile       // a file on the disc, vtable 0x3AAD58, 0x160 bytes
{
public:
    virtual int     Open(int owner, const char *path, unsigned int flags);     // 0x1B3630
    virtual void    Close();                                                // 0x1B36C0
    virtual int     Read(void *buffer, DWORD size);                         // 0x1B36E0
    virtual int     Write(const void *buffer, DWORD size);                  // 0x1B3760
    virtual __int64 Seek(__int64 offset, int origin);                       // 0x1B3770
    virtual int     Update(int wait);                                       // 0x1B3800
    virtual int     Cancel();                                               // 0x1B3830
    virtual int     Poll();                                                 // 0x1B3620

    void    SetPath(const char *path);      // 0x1B3950 (this=EDX, path=ECX)
    int     OpenFailed();                   // 0x1B3850 (this=ESI)
    int     DoOpen();                       // 0x1B3990 (this=EAX)
    DWORD   DoRead(void *buffer, DWORD size, bool last);    // 0x1B39F0 (this=ESI, buffer=ECX, size=EDI)
    __int64 DoSeek(__int64 offset, DWORD method);           // 0x1B3A80 (this=ESI)
    void    FinishCancel();                 // 0x1B3AF0 (this=EAX)
    void    Service();                      // 0x1B3B40 (this=EAX), on the I/O thread

public:
    union {
        char        m_path[MAX_PATH];       // +0x38 for DVDREQ_OPEN
        struct {
            DWORD   m_reqSize;              // +0x38 DVDREQ_READ
            char   *m_reqBuffer;            // +0x3C
        };
        struct {
            __int64 m_reqOffset;            // +0x38 DVDREQ_SEEK
            DWORD   m_reqMethod;            // +0x40
        };
    };
    MATCH_VOLATILE int m_request;           // must stay MATCH_VOLATILE; +0x140 EDvdRequest (shared with the I/O thread)
    bool            m_cancel;               // +0x144 the thread shall drop the request
    CDvdDevice     *m_device;               // +0x148
    DWORD           m_soundtrack;           // +0x14C one of the player's own on the hard disk (CDvdDevice::OpenSong)
    UINT            m_songIndex;            // +0x150
    DWORD           m_songId;               // +0x154
    DWORD           m_songLength;           // +0x158
    int             m_pad15C;
};
typedef char CheckSize_CDvdFile[sizeof(CDvdFile) == 0x160 ? 1 : -1];

// Error callback (the app installs ShowDiscError, 0x214B0): (error, user).
typedef void (*FileErrorCallback)(int error, void *user);

class CDvdDevice : public CFileDevice   // the disc drive, vtable 0x3AAD78
{
public:
    virtual CFile  *GetFile(int index);                                     // 0x1B3E00

    void      Init(unsigned int numFiles, CDvdFile *files, const char *drive);  // 0x1B3D60 (this=EAX, ret 0xc)
    CDvdFile *NextRequest();                                                // 0x1B3CD0 (this=ECX)
    CFile    *OpenSong(DWORD soundtrack, UINT song);                        // 0x1B3E20 (this=EDI, ret 8)

public:
    HANDLE          m_wakeEvent;            // +0x10 set when a request is queued
    HANDLE          m_doneEvent;            // +0x14 set when one completes
    HANDLE          m_thread;               // +0x18
    CDvdFile       *m_files;                // +0x1C
    unsigned int    m_next;                 // +0x20 round-robin position
    FileErrorCallback m_errorCallback;      // +0x24
    void           *m_errorUser;            // +0x28
};

DWORD WINAPI DvdIoThread(LPVOID param);     // 0x1B3CA0

// Drive table (up to two named devices) and the device used for paths without a drive.
extern CFileDevice *g_driveDevices[2];      // 0x0049C108
extern char         g_driveNames[2][5];     // 0x0049C110
extern unsigned int g_numDrives;            // 0x004A1EA4
extern CFileDevice *g_defaultDevice;        // 0x004A1EAC

// RenderWare's file interface (RwOsGetFileInterface, 0x1DEEB0): RW 3.6's RwFileFunctions.
struct RwFileFunctions
{
    int    (*rwfexist)(const char *name);
    void  *(*rwfopen)(const char *name, const char *access);
    int    (*rwfclose)(void *fp);
    size_t (*rwfread)(void *addr, size_t size, size_t count, void *fp);
    size_t (*rwfwrite)(const void *addr, size_t size, size_t count, void *fp);
    char  *(*rwfgets)(char *buffer, int maxLen, void *fp);
    int    (*rwfputs)(const char *buffer, void *fp);
    int    (*rwfeof)(void *fp);
    int    (*rwfseek)(void *fp, long offset, int origin);
    int    (*rwfflush)(void *fp);
    long   (*rwftell)(void *fp);
};
extern "C" RwFileFunctions *RwOsGetFileInterface();

int  InstallRwFileSystem();                 // 0x1B3190
int  FileUpdate(IFile *fp, int wait);       // 0x1B3600 (registered with RW's Xbox driver)
int  FileCancel(IFile *fp);                 // 0x1B3610

#endif
