// The DVD device (CDvdDevice): its reading thread, its files and the opening of songs of the player's own soundtracks.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include <stdio.h>
#include <string.h>
#include "cg1/filedevice.h"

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
