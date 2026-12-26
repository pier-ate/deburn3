// DVD streaming file device and the RenderWare file-system hooks, config/tu_split.csv tu 524.
// The TU starts at 0x1B3190: 0x1B3150 (a UTF-16 compare) is the end of the string TU before it.
// It ends at 0x1B3EC0 and includes 0x1B3E00/0x1B3E20 (DVD device methods). See
// include/cg1/filedevice.h.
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
// The device registered for the path's "x:" prefix, or the default device. esc86: one exit, the
// hit assigns `device` and both loops `break` (inner returns gave `push edi` before strncpy).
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
int CFileDevice::Init(unsigned int numFiles, const char *drive)
{
    m_numFiles = numFiles;
    m_status = 0;
    m_04 = 1;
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

// FUNCTION: 0x001b33a0  (m8h 10 -> MATCH in one build: the not-found NULL set with memset, so that `return file` in the loop no longer folds it
// (plain NULL, int, __int64, array, equal arms, x - x, x ^ x: all fold, 50-56). What follows is the history. m7c 10 unchanged, 29 forms with BLOCK_BORDER: a border between the m_2C store and `result = file` gives 5 (only `mov ebp,edi; pop edi; mov eax,ebp` for the game's `mov eax,edi; pop edi` is left), not kept; every `return file` 50-56. m3c 10 unchanged, 19 forms (every `return file` folds the NULL, 56; an index test 77). h19c: 10 after 33 forms (arrays, structs, search / open helpers, a switch). success tail: ours copies file into EBP (`mov ebp,edi` + `mov eax,ebp`), game returns EDI directly; tried: plain early returns 56, result var returned in loop 35, if/else or early-return tails after the loop 10/37; suspect: success path written as a direct `return file` the game keeps apart from the result web; esc276: every form where the not-found NULL is visible (early returns, goto, `file = NULL` on the back edge, result reset in the loop, Open after the loop with `if (!result) {status=3; return result;}`) folds EBP away, 56; `if (result) {Open..} else status=3; return result;` 27 (this moves to EDI); esc574: `return file` in the loop with a never-assigned `result` returned after it (56: the NULL folds, EBP gone, so the game's EBP=0 is a real phi), a `found` flag tested after the loop (10), `if (i == m_numFiles)` (43), while loop (10), `&& !found` loop condition (120), permuter 600 s mix (10); f7c: the game's success tail is `mov [edi+0x2c],2; mov eax,edi; pop edi` (its own return of the file) while ours is a clone of the not-found epilogue (`pop edi; mov eax,ebp`), so the game's result copy died after the phi was built; `result = file` before the m_2C store, `result->m_2C = 2`, `goto done` past the status store 10; result set before Open 27 (through file or result); `result = file; return file`, the loop variable itself as result with a NULL reset, `return file` + plain `m_status = 3; return result`, Open after the loop through `file`, `if (result != NULL) return result;` 56; an index test after the loop 63; one `return result` per arm of the Open test 35; driver object first 10; f38i (build/agent_f38i/p4.py, p11.py, p12.py): `file` declared outside the loop with an `else return file;` / `if (!result) {..; return result;} return file;` / `if (result) return file;` tail 56, `result = file; result->m_2C = 2; return result;` in the loop 56, a `found` flag with `if (found) return result; m_status = 3; return result;` 56 (VC folds the NULL through the flag too: constant propagation runs after the jump threading), `for (;;)` / `while (true)` with the bound test and `m_status = 3; break;` inside 10 (same code), do-while forms 59-69; so the game's return block is still joined when constants are propagated and is split before register allocation, ours after it; best score 10)
// esc326 class: return-value web (the success path's result coalesced with the NULL in EBP; one extra mov), score 10.
CFile *CFileDevice::OpenFile(const char *path, unsigned int flags)
{
    CFile *none;
    memset(&none, 0, sizeof(none));     // matching: a NULL the compiler does not see as a constant (m8h)
    for (unsigned int i = 0; i < m_numFiles; i++) {
        CFile *file = GetFile(i);
        if (file->Poll() == FILESTATE_CLOSED) {
            m_status = file->Open((int)this, path, flags);
            if (m_status != 0)
                return NULL;
            file->m_2C = 2;
            return file;
        }
    }
    m_status = 3;
    return none;
}

// FUNCTION: 0x001b3410
void *DvdFOpen(const char *name, const char *access)
{
    unsigned int flags = 0;
    if (strstr(access, "r"))
        flags = FILEOPEN_READ;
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
    return device->Slot0((int)name);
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
DWORD CDvdFile::DoRead(void *buffer, DWORD size, bool last)
{
    DWORD read = 0;
    if (!ReadFile(m_handle, buffer, size, &read, NULL)) {
        m_device->m_status = 6;
        m_device->m_04 = 6;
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
// Seeking to the end of a file whose size isn't a whole number of sectors is done by hand.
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
int CFileDevice::Slot0(int)
{
    return 1;
}

// FUNCTION: 0x001b3d50
int CFileDevice::GetStatus()
{
    return m_04;
}

// FUNCTION: 0x001b3d60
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
// Opens a soundtrack song asynchronously on the first idle file.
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
            file->m_2C = 2;
            return file;
        }
    }
    m_status = 3;
    return NULL;
}
