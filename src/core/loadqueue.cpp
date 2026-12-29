// CLoadQueue: loads files from the disc one after another while the game runs on. The caller gives a buffer and a flag that
// becomes true when the file is there.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/conv.h"
#include "core/loadqueue.h"
#include <string.h>

#ifdef B3_WHOLE_PROGRAM
// The compiler's helper for arrays of objects (core/vectorconstructor.cpp); only code that the compiler writes itself calls it. The
// export must stay: it keeps the function __stdcall.
#pragma comment(linker, "/EXPORT:?VectorConstructorIterator@@YGXPAXIHP6IPAX0@Z@Z")
#endif

// FUNCTION: 0x00011030 ?Init@CLoadQueue@@
// Empties the queue. Must be a void member, not a constructor.
void CLoadQueue::Init()
{
    m_stream = 0;
    m_head = 0;
    m_tail = 0;
    m_nextId = 1;
    for (int i = 0; i < NUM_REQUESTS; i++) {
        m_req[i].name[0] = '\0';
        m_req[i].done = 0;
        m_req[i].buffer = 0;
        m_req[i].size = 0;
        m_req[i].id = 0;
    }
    m_finished = false;
    m_startRead = false;
}

// FUNCTION: 0x00011080
void CLoadQueue::Abort()
{
    if (m_stream) {
        if (m_stream->Poll() == FILESTATE_BUSY) {
            m_stream->Cancel();
            m_stream->Update(1);
        }
        if (m_stream->Poll() != FILESTATE_CLOSED)
            m_stream->Close();
        m_stream = 0;
    }
}

// FUNCTION: 0x000110e0
// One step, once per frame and at the end of each Load: shows the disc error screen if there is one to show, opens the first file
// in the queue, starts its read, sets its flag when the read is over, and goes on to the next file. The flag is set after a
// failed read too: the asker cannot tell the difference. For a file that Cancel stopped, m_finished is already set and the flag stays false.
void CLoadQueue::Update()
{
    if (g_fileDevice && g_fileDevice->GetStatus() == CFileDevice::STATUS_DISC_ERROR)
        ShowDiscError(g_fileDevice->m_status, 0);

    if (m_req[m_head].id == 0)
        return;

    if (m_stream) {
        if (m_stream->Poll() == FILESTATE_BUSY)
            return;
        if (m_startRead) {
            m_startRead = false;
            m_stream->Read(m_req[m_head].buffer, m_req[m_head].size);
            return;
        }
        m_stream->Close();
        m_stream = 0;
        if (!m_finished) {
            *m_req[m_head].done = true;
            m_finished = true;
        }
        return;
    }

    if (m_finished) {
        m_finished = false;
        m_req[m_head].id = 0;
        while (m_head != m_tail) {
            if (m_req[m_head].id != 0)
                break;
            if (++m_head == NUM_REQUESTS)
                m_head = 0;
        }
    }
    if (m_req[m_head].id != 0) {
        m_stream = g_fileDevice->OpenFile(m_req[m_head].name, FILEOPEN_READ | FILEOPEN_ASYNC);
        m_startRead = true;
    }
}

// FUNCTION: 0x00011240
// Puts a file at the end of the queue; if no place is free behind the end it first closes the gaps that Cancel left between the
// waiting files. Returns the request's number for Cancel, 0 if the queue is full.
// ORIGINAL BUG: when it is full, m_tail is left standing on m_head. Update then takes the queue for empty once the first file is
// done. The files behind it are not loaded any more: a later Load puts its file in the free place at m_head, and that one alone is
// loaded. (No case of 24 waiting files is known.)
int CLoadQueue::Load(const char *name, bool *done, void *buffer, int size)
{
    CONV_STACK_THIS();
    if (m_req[m_tail].id != 0) {
        do {
            if (++m_tail == NUM_REQUESTS)
                m_tail = 0;
        } while (m_req[m_tail].id != 0 && m_tail != m_head);
    }
    if (m_req[m_tail].id != 0) {
        int src = m_head + 1;
        if (src == NUM_REQUESTS)
            src = 0;
        int dst = src;
        while (src != m_head) {
            for (; m_req[src].id == 0;) {
                if (src == m_head)
                    break;
                if (++src == NUM_REQUESTS)
                    src = 0;
            }
            if (dst != src)
                m_req[dst] = m_req[src];
            if (++src == NUM_REQUESTS)
                src = 0;
            if (++dst == NUM_REQUESTS)
                dst = 0;
        }
        if (dst == m_head)
            return 0;
        m_tail = dst;
    }
    strcpy(m_req[m_tail].name, name);
    m_req[m_tail].done = done;
    m_req[m_tail].buffer = buffer;
    m_req[m_tail].size = size;
    m_req[m_tail].id = m_nextId;
    if (++m_nextId == 0)
        m_nextId = 1;
    *m_req[m_tail].done = false;
    Update();
    return m_req[m_tail].id;
}

// FUNCTION: 0x000113f0
// Takes a request out of the queue; false if it is not there. The loop at the end must stay a do-while with a break.
bool CLoadQueue::Cancel(int id)
{
    int i = m_head;
    if (m_req[i].id == id) {
        // The head request is in flight: stop the stream and let Update retire it.
        if (m_stream && (m_stream->Poll() == FILESTATE_BUSY
                         || m_stream->Poll() == FILESTATE_ERROR))
            m_stream->Cancel();
        m_finished = true;
        m_startRead = false;
        return true;
    }
    if (i == m_tail && m_req[i].id == 0)
        return false;

    for (;;) {
        if (++i == NUM_REQUESTS)
            i = 0;
        if (m_req[i].id == id)
            break;
        if (i == m_tail)
            return false;
    }
    m_req[i].id = 0;

    // Pull the tail back over trailing free slots.
    if (i == m_tail && m_req[m_tail].id == 0) {
        do {
            if (m_tail == m_head)
                break;
            if (m_tail == 0)
                m_tail = NUM_REQUESTS;
            m_tail--;
        } while (m_req[m_tail].id == 0);
    }
    return true;
}
