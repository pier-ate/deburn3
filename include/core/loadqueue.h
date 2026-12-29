// CLoadQueue: a ring of up to 24 pending whole-file loads, serviced one at a time through an
// async stream from the file device. Lives inside the game object (CB3Game + 0x7C3C, i.e.
// 0x004AEDDC). Field names are guesses from their use.
#ifndef CORE_LOADQUEUE_H
#define CORE_LOADQUEUE_H

// The file device and its files are cg1/hddfile.h's CFileDevice and IFile (the DVD device,
// cg1/filedevice.h, in practice). The queue uses IFile's Read (slot 2), Close (1), Update(wait) (5),
// Cancel (6) and Poll (7, the EFileState), and the device's GetStatus/m_status.
#include "core/inobject.h"
#include "cg1/hddfile.h"

#define g_fileDevice IN_OBJECT(g_game, 0x7bfc, CFileDevice **)  // 0x004AED9C (g_game+0x7BFC)
__declspec(noreturn) void ShowDiscError(int error, int user); // 0x000214B0, never returns; reads neither argument

// One file to load into memory that the asker has already taken. The asker waits by looking at *done each frame.
struct CLoadRequest                                 // 0x50 bytes
{
    char  name[0x40];
    bool *done;                                     // +0x40, set when the read is over, also a failed one; not after Cancel
    void *buffer;                                   // +0x44
    int   size;                                     // +0x48
    int   id;                                       // +0x4C, 0 = free slot
};

// The files are loaded in the order in which they were asked for, a step per frame, so that the game keeps running meanwhile.
class CLoadQueue
{
public:
    enum { NUM_REQUESTS = 24 };

    CLoadRequest m_req[NUM_REQUESTS];               // 0x000
    IFile       *m_stream;                          // 0x780, open file for m_req[m_head]
    bool         m_finished;                        // 0x784, head request done, not yet retired
    bool         m_startRead;                       // 0x785, stream opened, read not issued
    int          m_head;                            // 0x788 the request that is being loaded
    int          m_tail;                            // 0x78C the last request, not the place behind it
    int          m_nextId;                          // 0x790 the number the next request gets

    // 0x11030. Not a constructor: CB3Game::Init (0x15C42) calls it on its member.
    void Init();
    void Abort();
    void Update();
    int  Load(const char *name, bool *done, void *buffer, int size);
    bool Cancel(int id);
};

#endif
