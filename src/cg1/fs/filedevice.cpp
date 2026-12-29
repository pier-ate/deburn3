// What all drives share (CFileDevice), the hooks through which RenderWare opens files, and the files of the DVD device (CDvdFile). See
// include/cg1/filedevice.h. The DVD device itself is in dvddevice.cpp.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include <stdio.h>
#include <string.h>
#include "cg1/filedevice.h"

CFileDevice    *g_driveDevices[2];          // 0x0049C108
char            g_driveNames[2][5];         // 0x0049C110
unsigned int    g_numDrives = 0;            // 0x004A1EA4
static BOOL     s_rwFileSystemInstalled = { 0 }; // 0x004A1EA8
CFileDevice    *g_defaultDevice = 0;        // 0x004A1EAC
static RwFileFunctions s_rwFileFunctions;   // 0x0049C0DC, RW's own functions

// The RW file hooks have external linkage (not static) so that the final link's /ORDER can place them
// (LNK4037: LTCG output names no static function); their code is the same either way.
void  *DvdFOpen(const char *name, const char *access);
int    DvdFClose(void *fp);
size_t DvdFRead(void *addr, size_t size, size_t count, void *fp);
size_t DvdFWrite(const void *addr, size_t size, size_t count, void *fp);
char  *DvdFGets(char *buffer, int maxLen, void *fp);
int    DvdFPuts(const char *buffer, void *fp);
int    DvdFEof(void *fp);
int    DvdFSeek(void *fp, long offset, int origin);
int    DvdFFlush(void *fp);
int    DvdFExist(const char *name);
long   DvdFTell(void *fp);

// FUNCTION: 0x001b3190
// Once, at the start of the program: RenderWare's file functions become the ones below. FALSE if they are already.
int InstallRwFileSystem()
{
    if (s_rwFileSystemInstalled)
        return FALSE;
    RwFileFunctions *functions = RwOsGetFileInterface();
    s_rwFileFunctions = *functions;
    functions->rwfopen  = DvdFOpen;
    functions->rwfclose = DvdFClose;
    functions->rwfread  = DvdFRead;
    functions->rwfwrite = DvdFWrite;
    functions->rwfgets  = DvdFGets;
    functions->rwfputs  = DvdFPuts;
    functions->rwfeof   = DvdFEof;
    functions->rwfseek  = DvdFSeek;
    functions->rwfflush = DvdFFlush;
    functions->rwfexist = DvdFExist;
    functions->rwftell  = DvdFTell;
    s_rwFileSystemInstalled = TRUE;
    return TRUE;
}

// FUNCTION: 0x001b3210
// The device registered for the path's prefix ("dvd:" or "rw:"), or the default device. There must be one
// exit, which both loops reach by `break`.
CFileDevice *FindDevice(const char *path)
{
    CFileDevice *device = g_defaultDevice;
    for (unsigned int i = 0; i < 4; i++) {
        if (path[i] == ':') {
            char drive[8];
            strncpy(drive, path, i + 1);
            drive[i + 1] = 0;
            for (unsigned int j = 0; j < g_numDrives; j++) {
                if (_strnicmp(drive, g_driveNames[j], 4) == 0) {
                    device = g_driveDevices[j];
                    break;
                }
            }
            break;
        }
    }
    return device;
}

// FUNCTION: 0x001b32a0
int MakePath(char *dst, const char *root, int size, const char *path, char sep)
{
    int rootLen = strlen(root);
    int pathLen = strlen(path);
    if (rootLen + pathLen > size - 1)
        return 0;
    strcpy(dst, root);
    for (int i = 0; i <= pathLen; i++) {
        char c = path[i];
        if (c == '/' || c == '\\')
            c = sep;
        dst[rootLen + i] = c;
    }
    return (int)dst;
}

// FUNCTION: 0x001b3320
// Enters the drive under its name, if it has one (status 1: there is room for two only), and marks its files as free.
int CFileDevice::Init(unsigned int numFiles, const char *drive)
{
    m_numFiles = numFiles;
    m_status = 0;
    m_deviceStatus = 1;
    if (drive) {
        if (g_numDrives >= 2) {
            m_status = 1;
            return 0;
        }
        g_driveDevices[g_numDrives] = this;
        strncpy(g_driveNames[g_numDrives], drive, 4);
        g_numDrives++;
    }
    for (unsigned int i = 0; i < m_numFiles; i++)
        GetFile(i)->m_state = FILESTATE_CLOSED;
    return 1;
}

// FUNCTION: 0x001b33a0
// Takes a free file object and opens `path` with it; NULL (status 3) when none is free. An asynchronous file is not open yet then: Poll
// says BUSY, later OPEN, or CLOSED if it could not be opened.
CFile *CFileDevice::OpenFile(const char *path, unsigned int flags)
{
    CFile *none;
    memset(&none, 0, sizeof(none));     // ONLY-MATCHING: a NULL that the compiler does not see as a constant
    for (unsigned int i = 0; i < m_numFiles; i++) {
        CFile *file = GetFile(i);
        if (file->Poll() == FILESTATE_CLOSED) {
            m_status = file->Open((int)this, path, flags);
            if (m_status != 0)
                return NULL;
            file->m_priority = 2;
            return file;
        }
    }
    m_status = 3;
    return none;
}

// FUNCTION: 0x001b3410
// RenderWare's fopen. `access` as for the C function, and "s" for reading in the background: such a file's read and seek return 0 at
// once, and RenderWare Audio asks FileUpdate whether it is done.
void *DvdFOpen(const char *name, const char *access)
{
    unsigned int flags = 0;
    if (strstr(access, "r"))
        flags = FILEOPEN_READ;
    // 2 = write, 4 and 8 probably a new file and at the end of an old one: no device looks at these three. The 3 of "+" has
    // FILEOPEN_READ in it, with which "rw:" opens a file of the disc and cannot write to it.
    if (strstr(access, "w"))
        flags |= 6;
    if (strstr(access, "a"))
        flags |= 10;
    if (strstr(access, "+"))
        flags |= 3;
    if (strstr(access, "s"))
        flags |= FILEOPEN_ASYNC;
    CFileDevice *device = FindDevice(name);
    if (device == NULL)
        return NULL;
    return device->OpenFile(name, flags);
}

// FUNCTION: 0x001b34b0
int DvdFClose(void *fp)
{
    ((IFile *)fp)->Close();
    return 0;
}

// FUNCTION: 0x001b34c0
size_t DvdFRead(void *addr, size_t size, size_t count, void *fp)
{
    return (size_t)((IFile *)fp)->Read(addr, size * count) / size;
}

// FUNCTION: 0x001b34f0
size_t DvdFWrite(const void *addr, size_t size, size_t count, void *fp)
{
    return (size_t)((IFile *)fp)->Write(addr, size * count) / size;
}

char *DvdFGets(char *buffer, int maxLen, void *fp)
{
    return NULL;
}

// FUNCTION: 0x001b3520
int DvdFPuts(const char *buffer, void *fp)
{
    return ((IFile *)fp)->Write(buffer, strlen(buffer));
}

// FUNCTION: 0x001b3550
int DvdFEof(void *fp)
{
    CFile *file = (CFile *)fp;
    if ((__int64)file->m_pos >= (__int64)file->m_size)
        return 1;
    return 0;
}

// FUNCTION: 0x001b3570
int DvdFSeek(void *fp, long offset, int origin)
{
    switch (origin) {
    case SEEK_SET:
        ((IFile *)fp)->Seek(offset, FILE_BEGIN);
        return 0;
    case SEEK_CUR:
        ((IFile *)fp)->Seek(offset, FILE_CURRENT);
        return 0;
    case SEEK_END:
        ((IFile *)fp)->Seek(offset, FILE_END);
        return 0;
    }
    return -1;
}

int DvdFFlush(void *fp)
{
    return 0;
}

// FUNCTION: 0x001b35d0
int DvdFExist(const char *name)
{
    CFileDevice *device = FindDevice(name);
    if (device == NULL)
        return 0;
    return device->Exists((int)name);
}

// FUNCTION: 0x001b35f0
long DvdFTell(void *fp)
{
    return (long)((CFile *)fp)->m_pos;
}

// FUNCTION: 0x001b3600
int FileUpdate(IFile *fp, int wait)
{
    return fp->Update(wait);
}

// FUNCTION: 0x001b3610
int FileCancel(IFile *fp)
{
    return fp->Cancel();
}

// FUNCTION: 0x001b3620
int CDvdFile::Poll()
{
    return m_state;
}

// FUNCTION: 0x001b3630
// Always for reading. An asynchronous file is opened by the thread, and an error of that is told to nobody; else an error leads to the
// error callback, the screen "disc error" (app/discerror.cpp).
int CDvdFile::Open(int owner, const char *path, unsigned int flags)
{
    SetPath(path);
    m_owner = owner;
    m_error = 0;
    m_pos = 0;
    m_async = flags & FILEOPEN_ASYNC;
    if (m_async) {
        m_request = DVDREQ_OPEN;
        SetEvent(m_device->m_wakeEvent);
        return 0;
    }
    int error = DoOpen();
    if (error && m_device->m_errorCallback)
        m_device->m_errorCallback(error, m_device->m_errorUser);
    return error;
}

// FUNCTION: 0x001b36c0
void CDvdFile::Close()
{
    CloseHandle(m_handle);
    m_handle = INVALID_HANDLE_VALUE;
    m_request = DVDREQ_NONE;
    m_state = FILESTATE_CLOSED;
}

// FUNCTION: 0x001b36e0
// The bytes read, or 0 at once for an asynchronous file, whose thread then fills `buffer` until Poll is no longer BUSY.
int CDvdFile::Read(void *buffer, DWORD size)
{
    m_state = FILESTATE_BUSY;
    m_cancel = false;
    if (m_async) {
        m_reqBuffer = (char *)buffer;
        m_request = DVDREQ_READ;
        m_reqSize = size;
        SetEvent(m_device->m_wakeEvent);
        return 0;
    }
    int read = DoRead(buffer, size, true);
    // ORIGINAL BUG: DoRead sets m_error to 2 (3 is FILESTATE_ERROR, its m_state), so this error is never reported from here.
    if (m_error == 3 && m_device->m_errorCallback)
        if (m_device->m_errorCallback) {
            m_device->m_errorCallback(6, m_device->m_errorUser);
        }
    return read;
}

// FUNCTION: 0x001b3760
int CDvdFile::Write(const void *buffer, DWORD size)
{
    return 0;
}

// FUNCTION: 0x001b3770
// The new place in the file (0 at once for an asynchronous one). A step of 0 from the current place only asks for it.
__int64 CDvdFile::Seek(__int64 offset, int origin)
{
    DWORD method;
    switch (origin) {
    case FILE_BEGIN:
        method = FILE_BEGIN;
        break;
    case FILE_END:
        method = FILE_END;
        break;
    default:
        if (((LARGE_INTEGER *)&offset)->LowPart == 0 && ((LARGE_INTEGER *)&offset)->HighPart == 0)
            return m_pos;
        method = FILE_CURRENT;
        break;
    }
    m_state = FILESTATE_BUSY;
    m_cancel = false;
    if (m_async) {
        m_reqMethod = method;
        m_reqOffset = offset;
        m_request = DVDREQ_SEEK;
        SetEvent(m_device->m_wakeEvent);
        return 0;
    }
    return DoSeek(offset, method);
}

// FUNCTION: 0x001b3800
// The file's state; with `wait` it first stands still until the thread has done its request.
int CDvdFile::Update(int wait)
{
    if (wait) {
        while (m_state == FILESTATE_BUSY)
            WaitForSingleObject(m_device->m_doneEvent, INFINITE);
    }
    return m_state;
}

// FUNCTION: 0x001b3830
// Asks the I/O thread to drop the pending request.
int CDvdFile::Cancel()
{
    if (m_async && m_state == FILESTATE_BUSY) {
        m_cancel = true;
        return 1;
    }
    return 0;
}

// FUNCTION: 0x001b3850
// The console's last error as one of the numbers in cg1/hddfile.h; the file is free again. For any other error than these the
// result is not set (so in the game).
int CDvdFile::OpenFailed()
{
    int error;
    switch (GetLastError()) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
    case ERROR_INVALID_DRIVE:
    case ERROR_GEN_FAILURE:
    case ERROR_INVALID_NAME:
        error = 2;
        break;
    case ERROR_BUFFER_OVERFLOW:
        error = 5;
        break;
    case ERROR_NO_MORE_FILES:
        error = 3;
        break;
    case ERROR_SUCCESS:
        error = 0;
        break;
    }
    m_request = DVDREQ_NONE;
    m_state = FILESTATE_CLOSED;
    return error;
}

// FUNCTION: 0x001b3950
void CDvdFile::SetPath(const char *path)
{
    m_state = FILESTATE_BUSY;
    m_cancel = false;
    MakePath(m_path, "D:\\", MAX_PATH, SkipDrive(path), '\\');
}

// FUNCTION: 0x001b3990
int CDvdFile::DoOpen()
{
    m_handle = CreateFile(m_path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                          FILE_FLAG_NO_BUFFERING | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (m_handle == INVALID_HANDLE_VALUE)
        return OpenFailed();
    m_size = GetFileSize(m_handle, NULL);
    m_request = DVDREQ_NONE;
    m_state = FILESTATE_OPEN;
    return 0;
}

// FUNCTION: 0x001b39f0
// Reads the next `size` bytes. The request is done with the `last` piece or at the end of the file. A failed read marks the whole drive
// (STATUS_DISC_ERROR): CLoadQueue::Update then shows the screen "disc error".
DWORD CDvdFile::DoRead(void *buffer, DWORD size, bool last)
{
    DWORD read = 0;
    if (!ReadFile(m_handle, buffer, size, &read, NULL)) {
        m_device->m_status = 6;
        m_device->m_deviceStatus = 6;
        m_request = DVDREQ_NONE;
        m_error = 2;
        m_state = FILESTATE_ERROR;
        return read;
    }
    m_pos += read;
    if (last || read < size) {
        m_state = FILESTATE_OPEN;
        m_request = DVDREQ_NONE;
    }
    return read;
}

// FUNCTION: 0x001b3a80
// Seeking to the end of a file whose size isn't a whole number of sectors (of 0x800 bytes) is done by hand.
__int64 CDvdFile::DoSeek(__int64 offset, DWORD method)
{
    if (method == FILE_END && offset == 0 && (__int64)m_size % 0x800 != 0) {
        m_pos = m_size;
    } else {
        LARGE_INTEGER distance;
        distance.QuadPart = offset;
        SetFilePointerEx(m_handle, distance, (PLARGE_INTEGER)&m_pos, method);
    }
    m_request = DVDREQ_NONE;
    m_state = FILESTATE_OPEN;
    return m_pos;
}

// FUNCTION: 0x001b3af0
// The thread drops the request: a file that was to be opened is free again, any other stays open.
void CDvdFile::FinishCancel()
{
    if (m_request != DVDREQ_OPEN && m_request != DVDREQ_SONG_INFO && m_request != DVDREQ_SONG_OPEN) {
        m_state = FILESTATE_OPEN;
        m_request = DVDREQ_NONE;
        m_cancel = false;
    } else {
        m_state = FILESTATE_CLOSED;
        m_request = DVDREQ_NONE;
        m_cancel = false;
    }
}

// FUNCTION: 0x001b3b40
// Runs one step of the file's pending request on the I/O thread; reads go in 128 KB chunks.
void CDvdFile::Service()
{
    if (m_cancel) {
        FinishCancel();
        SetEvent(m_device->m_doneEvent);
        return;
    }
    switch (m_request) {
    case DVDREQ_OPEN:
        DoOpen();
        break;
    case DVDREQ_READ: {
        DWORD size = m_reqSize;
        bool last;
        if (size <= DVD_READ_CHUNK) {
            last = true;
        } else {
            size = DVD_READ_CHUNK;
            last = false;
        }
        DWORD read = DoRead(m_reqBuffer, size, last);
        if (Poll() != FILESTATE_ERROR) {
            m_reqSize -= DVD_READ_CHUNK;
            m_reqBuffer += read;
        }
        break;
    }
    case DVDREQ_SEEK:
        DoSeek(m_reqOffset, m_reqMethod);
        break;
    case DVDREQ_SONG_INFO:
        XGetSoundtrackSongInfo(m_soundtrack, m_songIndex, &m_songId, &m_songLength, NULL, 0);
        m_request = DVDREQ_SONG_OPEN;
    case DVDREQ_SONG_OPEN:
        m_handle = XOpenSoundtrackSong(m_songId, TRUE);
        if (m_handle == INVALID_HANDLE_VALUE) {
            OpenFailed();
        } else {
            m_size = GetFileSize(m_handle, NULL);
            m_request = DVDREQ_NONE;
            m_state = FILESTATE_OPEN;
        }
        break;
    }
    if (m_request == DVDREQ_NONE)
        SetEvent(m_device->m_doneEvent);
}
