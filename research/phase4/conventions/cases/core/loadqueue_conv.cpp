// Load queue (0x11030-0x114DF).
//
// config/tu_split.csv splits this range between "src/core/vecctor_iter.cpp" (0x11000-0x113F0)
// and "src/core/vec4.cpp" (0x113F0-0x116A0). Neither name fits: 0x11000 is the compiler-generated
// `vector constructor iterator` (not source), 0x11030-0x114DF is this queue, and 0x114E0 onwards
// are out-of-line maths inlines (src/core/vec4.cpp). This is probably the first game TU in link
// order.
#include "core/loadqueue.h"
#include "../../conv.h"

// FUNCTION: 0x00011030 ??0CLoadQueue@@  (NONMATCHING: this in EAX not EDX)
// Same code, but this arrives in EAX instead of EDX (registers shift accordingly).
CLoadQueue::CLoadQueue()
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
        if (m_stream->GetState() == CStream::STATE_BUSY) {
            m_stream->Cancel();
            m_stream->Wait(1);
        }
        if (m_stream->GetState() != CStream::STATE_IDLE)
            m_stream->Close();
        m_stream = 0;
    }
}

// FUNCTION: 0x000110e0  (NONMATCHING: callee conventions)
// This in ESI instead of EDI, and ShowDiscError gets register arguments instead of
// the original's two callee-popped stack arguments; the original also keeps g_fileDevice in ESI
// because CFileDevice::Open takes this in ESI. Needs stand-ins with the real register usage.
void CLoadQueue::Update()
{
    if (g_fileDevice && g_fileDevice->GetStatus() == CFileDevice::STATUS_ERROR)
        ShowDiscError(g_fileDevice->m_drive, 0);

    if (m_req[m_head].id == 0)
        return;

    if (m_stream) {
        if (m_stream->GetState() == CStream::STATE_BUSY)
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
        if (m_head != m_tail) {
            do {
                if (m_req[m_head].id != 0)
                    break;
                if (++m_head == NUM_REQUESTS)
                    m_head = 0;
            } while (m_head != m_tail);
        }
    }
    if (m_req[m_head].id != 0) {
        m_stream = g_fileDevice->Open(m_req[m_head].name, 0x11);
        m_startRead = true;
    }
}

// FUNCTION: 0x00011240  (NONMATCHING: this on stack in original)
// The original takes all five arguments on the stack (this first, ret 0x14); LTCG gives
// this a register here. Declaring Load __stdcall *and* taking its address reproduces the
// convention (the address is never taken in the game, so that isn't the original's reason); the
// body then differs only in where edi is saved and in m_head being re-read in the compaction loop.
int CLoadQueue::Load(const char *name, bool *done, void *buffer, int size)
{
    CONV_STACK_THIS();
    // Find a free slot at the tail.
    if (m_req[m_tail].id != 0) {
        do {
            if (++m_tail == NUM_REQUESTS)
                m_tail = 0;
        } while (m_req[m_tail].id != 0 && m_tail != m_head);
    }

    // Full: squeeze the cancelled (free) slots out of the ring behind the head.
    if (m_req[m_tail].id != 0) {
        int src = m_head + 1;
        if (src == NUM_REQUESTS)
            src = 0;
        int dst = src;
        if (src != m_head) {
            do {
                if (m_req[src].id == 0) {
                    do {
                        if (src == m_head)
                            break;
                        if (++src == NUM_REQUESTS)
                            src = 0;
                    } while (m_req[src].id == 0);
                }
                if (dst != src)
                    m_req[dst] = m_req[src];
                if (++src == NUM_REQUESTS)
                    src = 0;
                if (++dst == NUM_REQUESTS)
                    dst = 0;
            } while (src != m_head);
        }
        if (dst == m_head)
            return 0;
        m_tail = dst;
    }

    char *d = m_req[m_tail].name;
    while ((*d++ = *name++) != '\0')
        ;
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

// FUNCTION: 0x000113f0  (NONMATCHING: id arrives in EAX not EDI)
// Same body, but the harness passes id in EAX and copies it to EDI (push edi /
// mov edi,eax); the original receives it in EDI directly (caller 0x18DD32: mov edi,[ebp+0x19a4]).
bool CLoadQueue::Cancel(int id)
{
    int i = m_head;
    if (m_req[i].id == id) {
        // The head request is in flight: stop the stream and let Update retire it.
        if (m_stream && (m_stream->GetState() == CStream::STATE_BUSY
                         || m_stream->GetState() == CStream::STATE_WAITING))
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
        while (m_tail != m_head) {
            if (m_tail == 0)
                m_tail = NUM_REQUESTS;
            m_tail--;
            if (m_req[m_tail].id != 0)
                break;
        }
    }
    return true;
}
