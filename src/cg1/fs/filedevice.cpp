// What all drives share (CFileDevice) and the hooks through which RenderWare opens files. See include/cg1/filedevice.h. The DVD device
// and its files are in dvddevice.cpp.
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
