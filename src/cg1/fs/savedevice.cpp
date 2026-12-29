// The save-game storage device (CSaveDevice): the include file says how it is used.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include "cg1/savedevice.h"
#include "core/conv.h"

// FUNCTION: 0x001b4310
// At the start of the program: no memory unit has a drive letter (nothing gives them one later), and the hard disk is selected.
BOOL CSaveDevice::Reset()
{
    int i;
    for (i = 0; i < NUM_MU_SLOTS; i++) {
        m_units[i].m_file  = 0;
        m_units[i].m_drive = 0;
        m_units[i].m_port  = (char)((unsigned)i >> 1);
        m_units[i].m_slot  = (char)(i & 1);
        m_units[i].m_state = SAVESTATE_ERROR;
        m_units[i].m_error = SAVEERR_NO_DEVICE;
        m_units[i].m_12C   = 0;
    }
    m_units[HARD_DISK].m_file  = 0;
    m_units[HARD_DISK].m_state = SAVESTATE_IDLE;
    m_units[HARD_DISK].m_error = SAVEERR_NONE;
    m_units[HARD_DISK].m_drive = 'u';
    m_units[HARD_DISK].m_port  = -1;
    m_units[HARD_DISK].m_slot  = -1;
    m_units[i].m_12C = 0;
    m_current = &m_units[HARD_DISK];
    m_freeBytes.HighPart = 0;
    m_freeBytes.LowPart  = 0;
    m_state = 0;
    m_find  = INVALID_HANDLE_VALUE;
    return TRUE;
}

// FUNCTION: 0x001b43c0
// The console's last error as an ESaveError; also remembers it in m_error of the device.
int CSaveDevice::TranslateError()
{
    switch (GetLastError()) {
    case ERROR_INVALID_DRIVE:
    case ERROR_BAD_UNIT:
        m_error = SAVEERR_NO_DEVICE;
        break;
    case ERROR_GEN_FAILURE:
        m_error = SAVEERR_DEVICE;
        break;
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
    case ERROR_NO_MORE_FILES:
    case ERROR_INVALID_NAME:
        m_error = SAVEERR_NOT_FOUND;
        break;
    case ERROR_INVALID_DATA:
    case ERROR_CRC:
    case ERROR_BAD_LENGTH:
    case ERROR_SEEK:
    case ERROR_WRITE_FAULT:
    case ERROR_CANNOT_MAKE:
        m_error = SAVEERR_CORRUPT;
        break;
    case ERROR_HANDLE_DISK_FULL:    // 39, not ERROR_DISK_FULL (112 -> default): the byte table 0x1B446C
        m_error = SAVEERR_FULL;     // of the game's switch says so
        break;
    case ERROR_SUCCESS:
        m_error = SAVEERR_NONE;
        break;
    default:
        m_error = SAVEERR_FAILED;
        break;
    }
    return m_error;
}

// FUNCTION: 0x001b44f0
void CSaveDevice::SelectUnit(int index)
{
    m_currentIndex = index;
    m_current = &m_units[index];
    m_current->m_state = SAVESTATE_IDLE;
}

// FUNCTION: 0x001b4520
// Counts the save games on the current unit, or under `root` when given.
int CSaveDevice::CountSaves(const char *root)
{
    char           path[MAX_PATH];
    XGAME_FIND_DATA find;
    int            count = 0;

    if (root != NULL) {
        strcpy(path, root);
    } else {
        path[0] = m_current->m_drive;
        path[1] = ':';
        path[2] = '\\';
        path[3] = 0;
    }

    m_find = INVALID_HANDLE_VALUE;
    for (;;) {
        if (m_find == INVALID_HANDLE_VALUE)
            m_find = XFindFirstSaveGame(path, &find);
        else
            XFindNextSaveGame(m_find, &find);

        DWORD err = GetLastError();
        if (err == ERROR_NO_MORE_FILES || err != ERROR_SUCCESS)
            break;
        if (m_find != INVALID_HANDLE_VALUE)
            count++;
        m_current->m_error = TranslateError();
    }

    if (m_find != INVALID_HANDLE_VALUE && !XFindClose(m_find))
        GetLastError();
    return count;
}

// FUNCTION: 0x001b45e0
// Looks for the save game called `name` on the current unit and records its file size, which the next Poll hands out. The file in the
// save game's folder has the same name.
BOOL CSaveDevice::FindSave(const char *name)
{
    char            path[MAX_PATH];
    char            title[MAX_PATH];
    WIN32_FIND_DATA fileData;
    XGAME_FIND_DATA find;
    BOOL            found = FALSE;
    DWORD           err;

    path[0] = m_current->m_drive;
    path[1] = ':';
    path[2] = '\\';
    path[3] = 0;

    m_find = INVALID_HANDLE_VALUE;
    do {
        if (m_find == INVALID_HANDLE_VALUE)
            m_find = XFindFirstSaveGame(path, &find);
        else
            XFindNextSaveGame(m_find, &find);

        err = GetLastError();
        if (err != ERROR_NO_MORE_FILES && err != ERROR_SUCCESS)
            break;

        if (m_find != INVALID_HANDLE_VALUE) {
            int len = wcslen(find.szSaveGameName);
            WideCharToMultiByte(CP_ACP, 0, find.szSaveGameName, len, title, MAX_PATH, NULL, NULL);
            if (strcmp(title, name) == 0) {
                found = TRUE;
                strcpy(path, find.szSaveGameDirectory);
                strcat(path, title);
                HANDLE h = FindFirstFile(path, &fileData);
                m_current->m_error = TranslateError();
                if (h == INVALID_HANDLE_VALUE) {
                    m_current->m_error = SAVEERR_CORRUPT;
                    m_current->m_size  = 0;
                } else {
                    m_current->m_size  = fileData.nFileSizeLow;
                    m_current->m_error = TranslateError();
                    CloseHandle(h);
                }
                break;
            }
        }
        m_current->m_error = TranslateError();
    } while (err != ERROR_NO_MORE_FILES);

    if (m_find != INVALID_HANDLE_VALUE)
        XFindClose(m_find);
    m_current->m_state = SAVESTATE_FOUND;
    return found;
}

// FUNCTION: 0x001b47f0
// Opens the file of the save game `name`, or makes both. mode: ESaveMode, the first bit that is set counts. Always on the hard
// disk, but the result goes to the current unit.
BOOL CSaveDevice::CreateSave(const char *name, unsigned char mode)
{
    CONV_STACK(mode);
    DWORD flags    = 0;
    DWORD creation = 0;
    DWORD access      = 0;
    DWORD share       = 0;
    DWORD disposition = 0;
    char  path[MAX_PATH];
    WCHAR wideName[MAX_GAMENAME];

    if (mode & SAVEMODE_READ) {
        creation    = OPEN_EXISTING;
        disposition = OPEN_EXISTING;
        access      = GENERIC_READ;
        share       = FILE_SHARE_READ;
    } else {
        if (mode & SAVEMODE_WRITE) {
            creation    = OPEN_ALWAYS;
            disposition = OPEN_ALWAYS;
            access      = GENERIC_WRITE;
            share       = FILE_SHARE_WRITE;
        } else if (mode & SAVEMODE_RECREATE) {
            creation    = OPEN_ALWAYS;
            disposition = CREATE_ALWAYS;
            access      = GENERIC_READ | GENERIC_WRITE;
            share       = FILE_SHARE_READ | FILE_SHARE_WRITE;
        } else {
            goto create;                // no mode: past the line that both kinds of writing share
        }
        flags = XSAVEGAME_NOCOPY;
    }

create:
    memset(path, 0, sizeof(path));
    MultiByteToWideChar(CP_ACP, 0, name, strlen(name), wideName, MAX_GAMENAME);
    if (XCreateSaveGame("u:\\", wideName, creation, flags, path, MAX_PATH) == ERROR_SUCCESS) {
        strcpy(m_current->m_path, path);
        strcpy(path + strlen(path), name);
        m_current->m_file = CreateFile(path, access, share, NULL, disposition,
                                       FILE_FLAG_OVERLAPPED | FILE_FLAG_NO_BUFFERING, NULL);
        if (m_current->m_file == INVALID_HANDLE_VALUE) {
            GetLastError();
            m_current->m_error = TranslateError();
            m_current->m_file  = 0;
            return FALSE;
        }
        m_current->m_state = SAVESTATE_OPEN;
        return TRUE;
    }
    m_current->m_error = SAVEERR_FAILED;
    m_current->m_state = SAVESTATE_ERROR;
    return FALSE;
}

// FUNCTION: 0x001b49c0
BOOL CSaveDevice::Close()
{
    if (m_current->m_overlapped.hEvent) {
        CloseHandle(m_current->m_overlapped.hEvent);
        m_current->m_overlapped.hEvent = 0;
    }
    if (CloseHandle(m_current->m_file)) {
        m_current->m_state = SAVESTATE_CLOSED;
        return TRUE;
    }
    m_current->m_error = TranslateError();
    return FALSE;
}

// FUNCTION: 0x001b4a30
// Begins to read; Poll says when it is done. The answer is no use: it is not 0 after a failure either; that shows in the unit's
// m_state and m_error, and so in Poll. It always reads from the beginning of the file, since m_overlapped.Offset stays 0 (Write
// sets it); the one caller passes offset 0.
BOOL CSaveDevice::Read(void *buffer, DWORD size, DWORD offset)
{
    DWORD read = (DWORD)-1;

    if (m_current->m_file == 0)
        return TRUE;
    if (offset != 0 && SetFilePointer(m_current->m_file, offset, NULL, FILE_BEGIN) == (DWORD)-1) {
        m_current->m_error = TranslateError();
        return read;
    }

    m_current->m_overlapped.hEvent     = 0;
    m_current->m_overlapped.Offset     = 0;
    m_current->m_overlapped.OffsetHigh = 0;
    m_current->m_state = SAVESTATE_READING;
    BOOL ok = ReadFile(m_current->m_file, buffer, size, &read, &m_current->m_overlapped);
    DWORD err = GetLastError();
    if (ok) {
        SetFilePointer(m_current->m_file, read, NULL, FILE_BEGIN);
        m_current->m_state = SAVESTATE_IDLE;
        return TRUE;
    }
    if (err != ERROR_IO_PENDING && err != ERROR_SUCCESS) {
        m_current->m_error = SAVEERR_FAILED;
        m_current->m_state = SAVESTATE_ERROR;
        return TRUE;
    }
    m_current->m_state = SAVESTATE_READING;
    return TRUE;
}

// FUNCTION: 0x001b4b60
// Begins to write, after cutting the file to `size` bytes, which must be whole sectors: FALSE only when they are not. Poll says when
// it is done.
BOOL CSaveDevice::Write(void *buffer, DWORD size, DWORD offset)
{
    if (size % XGetDiskSectorSize("u:\\") != 0) {
        m_current->m_error = SAVEERR_FAILED;
        m_current->m_state = SAVESTATE_ERROR;
        return FALSE;
    }

    DWORD written = (DWORD)-1;
    m_current->m_state = SAVESTATE_WRITING;
    if (m_current->m_file == 0)
        return TRUE;
    if (offset != 0 && SetFilePointer(m_current->m_file, offset, NULL, FILE_BEGIN) == (DWORD)-1) {
        m_current->m_error = TranslateError();
        return written;
    }

    m_current->m_overlapped.hEvent     = 0;
    m_current->m_overlapped.Offset     = offset;
    m_current->m_overlapped.OffsetHigh = 0;
    SetFilePointer(m_current->m_file, size, NULL, FILE_BEGIN);
    SetEndOfFile(m_current->m_file);
    SetFilePointer(m_current->m_file, 0, NULL, FILE_BEGIN);
    BOOL ok = WriteFile(m_current->m_file, buffer, size, &written, &m_current->m_overlapped);
    DWORD err = GetLastError();
    if (ok) {
        SetFilePointer(m_current->m_file, offset, NULL, FILE_BEGIN);
        return TRUE;
    }
    if (err != ERROR_IO_PENDING && err != ERROR_SUCCESS) {
        m_current->m_error = SAVEERR_FAILED;
        m_current->m_state = SAVESTATE_ERROR;
        return TRUE;
    }
    m_current->m_state = SAVESTATE_WRITING;
    return TRUE;
}

// FUNCTION: 0x001b4cf0
// Advances the current unit's state machine and returns its new state, 13 for a failure (SAVESTATE_ERROR and SAVEERR_FAILED are the same
// number). mode: ESavePoll. outSize: only used after FindSave, for the size of the file. On an idle unit it finds out the free space,
// which takes two calls. READING and WRITING must stay two cases with the same body.
int CSaveDevice::Poll(int mode, DWORD *outSize)
{
    BOOL wait;

    switch (mode) {
    case SAVEPOLL_WAIT:
        wait = TRUE;
        break;
    case SAVEPOLL_LOOK:
        wait = FALSE;
        break;
    default:
        m_current->m_error = SAVEERR_FAILED;
        m_state = SAVEERR_FAILED;
        return SAVEERR_FAILED;
    }

    switch (m_current->m_state) {
    default:
        m_current->m_error = SAVEERR_FAILED;
        m_state = SAVEERR_FAILED;
        return SAVEERR_FAILED;

    case SAVESTATE_OPEN:
        if (GetLastError() == ERROR_IO_INCOMPLETE)
            m_current->m_state = SAVESTATE_OPEN;
        else
            m_current->m_state = SAVESTATE_IDLE;
        m_state = m_current->m_state;
        return m_state;

    case SAVESTATE_READING:
        m_state = WaitIO(wait);
        return m_state;

    case SAVESTATE_WRITING:
        m_state = WaitIO(wait);
        return m_state;

    case SAVESTATE_CLOSED:
        if (GetLastError() == ERROR_IO_INCOMPLETE)
            m_current->m_state = SAVESTATE_CLOSED;
        else
            m_current->m_state = SAVESTATE_IDLE;
        m_state = m_current->m_state;
        return m_state;

    case SAVESTATE_FREESPACE: {
        int cluster = XGetDiskClusterSize("u:\\");
        m_current->m_state = SAVESTATE_IDLE;
        int bytes;
        if (m_freeBytes.HighPart > 0 || m_freeBytes.LowPart > 0x7FFFFFFF) {
            m_current->m_maxSize = 0x7FFFFFFF;
            bytes = 0x7FFFFFFF;
        } else {
            m_current->m_maxSize = m_freeBytes.LowPart;
            bytes = m_current->m_maxSize;
        }
        m_freeClusters = bytes / cluster;
        m_state = m_current->m_state;
        return m_state;
    }

    case SAVESTATE_FOUND:
        m_current->m_state = SAVESTATE_IDLE;
        if (m_current->m_error == SAVEERR_NOT_FOUND || m_current->m_error == SAVEERR_12) {
            m_state = SAVEERR_FAILED;
            return SAVEERR_FAILED;
        }
        *outSize = m_current->m_size;
        m_state = m_current->m_state;
        return m_state;

    case SAVESTATE_IDLE:
        m_current->m_state = SAVESTATE_FREESPACE;
        if (!QueryFreeSpace()) {
            m_current->m_error = SAVEERR_FAILED;
            m_state = SAVEERR_FAILED;
            return SAVEERR_FAILED;
        }
        m_state = m_current->m_state;
        return m_state;
    }
}

// FUNCTION: 0x001b4f00
// Looks whether the reading or writing is done, or waits for it (`wait`), and gives the unit's new state. A look while it still goes
// on counts as a failure: GetOverlappedResult then sets ERROR_IO_INCOMPLETE, which is not among the two errors that are let pass.
int CSaveDevice::WaitIO(BOOL wait)
{
    CONV_STACK(wait);
    if (m_current->m_state == SAVESTATE_WRITING || m_current->m_state == SAVESTATE_READING) {
        DWORD done = 0;
        if (!GetOverlappedResult(m_current->m_file, &m_current->m_overlapped, &done, wait)) {
            DWORD err = GetLastError();
            if (err != ERROR_IO_PENDING && err != ERROR_SUCCESS) {
                m_current->m_state = SAVESTATE_ERROR;
                m_current->m_error = SAVEERR_FAILED;
            }
        } else {
            SetFilePointer(m_current->m_file, done, NULL, FILE_BEGIN);
            m_current->m_state = SAVESTATE_IDLE;
        }
    } else {
        m_current->m_state = SAVESTATE_ERROR;
        m_current->m_error = SAVEERR_FAILED;
    }
    return m_current->m_state;
}

// FUNCTION: 0x001b4fc0
// The free bytes of the current unit into m_freeBytes; Poll makes blocks (clusters) of them, the measure of the screens.
BOOL CSaveDevice::QueryFreeSpace()
{
    char root[] = "x:\\";
    root[0] = m_current->m_drive;
    return GetDiskFreeSpaceEx(root, &m_freeBytes, NULL, NULL) != 0;
}
