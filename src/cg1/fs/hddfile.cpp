// The file device without a thread (CHddDevice, CHddFile): it reads from the disc and writes to the hard disk.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include "cg1/hddfile.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krCubeCorner  = 0.577f;                                     // 1 / sqrt(3): no reader found
const float krSmallLength = 1e-05f;                                     // no reader found

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants536(float r) { return r * krCubeCorner + r * krSmallLength; }

// FUNCTION: 0x001b3ec0
CFile *CHddDevice::GetFile(int index)
{
    return &m_files[index];
}

// FUNCTION: 0x001b3ed0
int CHddFile::Poll()
{
    if (m_state != FILESTATE_CLOSED)
        Update(0);
    return m_state;
}

// FUNCTION: 0x001b3ef0
// For reading a file on the disc, otherwise a new, empty one on the hard disk. 0, or 2 if it cannot be opened.
int CHddFile::Open(int owner, const char *path, unsigned int flags)
{
    char fullPath[MAX_PATH];
    const char *relative = path;
    if (flags & FILEOPEN_READ) {
        relative = SkipDrive(path);
        MakePath(fullPath, "d:\\", MAX_PATH, relative, '\\');
        m_handle = CreateFile(fullPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_READONLY | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    } else {
        relative = SkipDrive(relative);
        MakePath(fullPath, "t:\\", MAX_PATH, relative, '\\');
        m_handle = CreateFile(fullPath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    }
    if (INVALID_HANDLE_VALUE == m_handle) {
        return 2;
    }
    m_owner = owner;
    m_state = FILESTATE_OPEN;
    m_pos = 0;
    m_size = GetFileSize(m_handle, NULL);
    return 0;
}

// FUNCTION: 0x001b4000
void CHddFile::Close()
{
    CloseHandle(m_handle);
    m_state  = FILESTATE_CLOSED;
    m_handle = INVALID_HANDLE_VALUE;
}

// FUNCTION: 0x001b4020
int CHddFile::Read(void *buffer, DWORD size)
{
    DWORD read = 0;
    if (!ReadFile(m_handle, buffer, size, &read, NULL)) {
        m_error = 2;
        m_state = FILESTATE_ERROR;
        return 0;
    }
    m_pos += read;
    return read;
}

// FUNCTION: 0x001b4080
int CHddFile::Write(const void *buffer, DWORD size)
{
    if (!WriteFile(m_handle, buffer, size, &size, NULL)) {
        m_error = 2;
        m_state = FILESTATE_ERROR;
        return 0;
    }
    m_pos += size;
    m_state = FILESTATE_OPEN;
    return size;
}

// FUNCTION: 0x001b40e0
// The new place in the file. A step of 0 from the current place only asks for it.
// The high-dword test reads the parameter's memory (not the `high` copy): that is what keeps
// offset.hi in ECX and origin in EAX.
__int64 CHddFile::Seek(__int64 offset, int origin)
{
    LONG  high = (LONG)(offset >> 32);
    DWORD method;

    switch (origin) {
    case FILE_BEGIN:
        method = FILE_BEGIN;
        break;
    case FILE_END:
        method = FILE_END;
        break;
    default:
        if ((LONG)offset == 0 && ((LONG *)&offset)[1] == 0)
            return m_pos;
        method = FILE_CURRENT;
        break;
    }
    LONG low = SetFilePointer(m_handle, (LONG)offset, &high, method);
    m_pos = ((__int64)high << 32) | low;
    return m_pos;
}

// FUNCTION: 0x001b4160
// Nothing goes on in the background here, so there is nothing to wait for.
int CHddFile::Update(int)
{
    return m_state;
}

// The vtable (0x3AAD9C) holds 0x24B90 here: the linker made one function of all that only return 0.
int CHddFile::Cancel()
{
    return 0;
}
