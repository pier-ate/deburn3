// The files of the DVD device (CDvdFile) and the device itself (CDvdDevice): its reading thread and the opening of songs of the player's
// own soundtracks. One file, as GtFileSystemPS2DVD.cpp in the PS2 version; the place of the text "D:\" (0x3B12E4) shows it here.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include <stdio.h>
#include <string.h>
#include "cg1/filedevice.h"

int MakePath(char *dst, const char *root, int size, const char *path, char sep);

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

// FUNCTION: 0x001b3ca0
// The thread: one step of work for each file that wants something, in turn, and asleep while none does.
DWORD WINAPI DvdIoThread(LPVOID param)
{
    CDvdDevice *device = (CDvdDevice *)param;
    for (;;) {
        CDvdFile *file = device->NextRequest();
        if (file)
            file->Service();
        else
            WaitForSingleObject(device->m_wakeEvent, INFINITE);
    }
}

// FUNCTION: 0x001b3cd0
// The next file with a pending request, round robin from the last one served.
CDvdFile *CDvdDevice::NextRequest()
{
    unsigned int i;
    for (i = m_next; i < m_numFiles; i++) {
        CDvdFile *file = &m_files[i];
        if (file->m_request) {
            m_next = i + 1;
            return file;
        }
    }
    for (i = 0; i < m_next; i++) {
        CDvdFile *file = &m_files[i];
        if (file->m_request) {
            m_next = i + 1;
            return file;
        }
    }
    return NULL;
}

// FUNCTION: 0x001b3d40
int CFileDevice::Exists(int)
{
    return 1;
}

// FUNCTION: 0x001b3d50
int CFileDevice::GetStatus()
{
    return m_deviceStatus;
}

// FUNCTION: 0x001b3d60
// Starts the thread, one step more urgent than the game's own, and takes over the caller's `numFiles` file objects.
void CDvdDevice::Init(unsigned int numFiles, CDvdFile *files, const char *drive)
{
    m_wakeEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
    m_doneEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
    m_thread = CreateThread(NULL, 0, DvdIoThread, this, 0, NULL);
    int priority = GetThreadPriority(GetCurrentThread());
    if (priority < THREAD_PRIORITY_HIGHEST)
        priority++;
    SetThreadPriority(m_thread, priority);
    m_files = files;
    m_next = 0;
    for (unsigned int i = 0; i < numFiles; i++) {
        CDvdFile *file = &m_files[i];
        file->m_device = this;
        file->m_handle = INVALID_HANDLE_VALUE;
        file->m_request = DVDREQ_NONE;
        file->m_cancel = false;
    }
    m_errorCallback = NULL;
    m_errorUser = NULL;
    CFileDevice::Init(numFiles, drive);
}

// FUNCTION: 0x001b3e00
CFile *CDvdDevice::GetFile(int index)
{
    return &m_files[index];
}

// FUNCTION: 0x001b3e20
// Opens a song of one of the player's own soundtracks (from the console's hard disk) on the first file that is free; NULL if none is.
// The thread does the work: Poll until the file is no longer BUSY. For CMusicStream (audio/musicstream.cpp).
CFile *CDvdDevice::OpenSong(DWORD soundtrack, UINT song)
{
    for (unsigned int i = 0; i < m_numFiles; i++) {
        CDvdFile *file = (CDvdFile *)GetFile(i);
        if (file->Poll() == FILESTATE_CLOSED) {
            file->m_state = FILESTATE_BUSY;
            file->m_cancel = false;
            file->m_owner = (int)this;
            file->m_error = 0;
            file->m_pos = 0;
            file->m_async = 1;
            file->m_soundtrack = soundtrack;
            file->m_songIndex = song;
            file->m_songId = 0;
            file->m_request = DVDREQ_SONG_INFO;
            SetEvent(file->m_device->m_wakeEvent);
            m_status = 0;
            file->m_priority = 2;
            return file;
        }
    }
    m_status = 3;
    return NULL;
}
