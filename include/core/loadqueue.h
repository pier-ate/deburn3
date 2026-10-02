// CLoadQueue: a ring of up to 24 pending whole-file loads, serviced one at a time through an
// async stream from the file device. Lives inside the game object (CRaceObj + 0x7C3C, i.e.
// 0x004AEDDC) and is constructed by CRaceObj's constructor (call at 0x15C42).
// Field names are descriptive guesses.
#ifndef CORE_LOADQUEUE_H
#define CORE_LOADQUEUE_H

// Async file stream returned by CFileDevice::Open (src/cg1/fs/filedevice.cpp's range).
// Only the slots used here are named.
class CStream
{
public:
    enum { STATE_IDLE = 0, STATE_BUSY = 2, STATE_WAITING = 3 };

    virtual void Unk00();
    virtual void Close();                           // +0x04
    virtual void Read(void *buffer, int size);      // +0x08
    virtual void Unk0C();
    virtual void Unk10();
    virtual void Wait(int block);                   // +0x14
    virtual void Cancel();                          // +0x18
    virtual int  GetState();                        // +0x1C
};

// The DVD/file device (global pointer 0x004AED9C).
class CFileDevice
{
public:
    enum { STATUS_ERROR = 6 };

    virtual void Unk00();
    virtual int  GetStatus();                       // +0x04

    int      m_unk04;
    int      m_drive;                               // +0x08, passed to the disc-error screen

    CStream *Open(const char *name, int flags);     // 0x001B33A0, this in ESI
};

extern CFileDevice *g_fileDevice;                   // 0x004AED9C
__declspec(noreturn) void ShowDiscError(int drive, int arg); // 0x000214B0, never returns

struct CLoadRequest                                 // 0x50 bytes
{
    char  name[0x40];
    bool *done;                                     // +0x40, set when the load completes
    void *buffer;                                   // +0x44
    int   size;                                     // +0x48
    int   id;                                       // +0x4C, 0 = free slot
};

class CLoadQueue
{
public:
    enum { NUM_REQUESTS = 24 };

    CLoadRequest m_req[NUM_REQUESTS];               // 0x000
    CStream     *m_stream;                          // 0x780, open stream for m_req[m_head]
    bool         m_finished;                        // 0x784, head request done, not yet retired
    bool         m_startRead;                       // 0x785, stream opened, read not issued
    int          m_head;                            // 0x788
    int          m_tail;                            // 0x78C
    int          m_nextId;                          // 0x790

    CLoadQueue();
    void Abort();
    void Update();
    int  Load(const char *name, bool *done, void *buffer, int size);
    bool Cancel(int id);
};

#endif
