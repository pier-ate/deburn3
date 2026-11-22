// Load queue (0x11030-0x114DF).
//
// config/tu_split.csv splits this range between "src/core/vecctor_iter.cpp" (0x11000-0x113F0)
// and "src/core/vec4.cpp" (0x113F0-0x116A0). Neither name fits: 0x11000 is the compiler-generated
// `vector constructor iterator` (not source), 0x11030-0x114DF is this queue, and 0x114E0 onwards
// are out-of-line maths inlines (src/core/vec4.cpp). This is probably the first game TU in link
// order.
#include "core/conv.h"
#include "core/loadqueue.h"
#include <string.h>


// FUNCTION: 0x00011000 VectorConstructorIterator (MATCH w58a: the loop advances the `first` parameter itself; a copy `char *p = first` loads first before the js and shifts the saved-register order, score 16)
// The compiler's `vector constructor iterator` (??_H@YGXPAXIHP6EPAX0@Z@Z): runs the element constructor over `count`
// elements of `size` bytes. In the game it is a COMDAT kept from the first object in link order (callers in game and
// non-/GL code), so it keeps the standard stdcall convention (four pushes, ret 0x10); tools/finallink.py generates
// the original for the whole-program link, this body only documents it and scores against the bytes.
typedef void *(__fastcall *PFNELEMENTCTOR)(void *);   // the element constructor: `this` in ECX (a __thiscall pointer type does not compile)
void __stdcall VectorConstructorIterator(void *first, unsigned size, int count, PFNELEMENTCTOR ctor)
{
    while (--count >= 0) {
        ctor(first);
        first = (char *)first + size;
    }
}

#ifdef B3_WHOLE_PROGRAM
// No decompiled caller references it (the compiler emits its own copy per object; the game's non-/GL RenderWare and
// CRT code call this one). Without a reference LTCG gives it a register convention; the export keeps stdcall.
#pragma comment(linker, "/EXPORT:?VectorConstructorIterator@@YGXPAXIHP6IPAX0@Z@Z")
#endif

// FUNCTION: 0x00011030 ?Init@CLoadQueue@@
// A void method, not a constructor (esc285): written as CLoadQueue() the implicit `return this`
// put `this` in EAX instead of the game's EDX (score 14 with every body form tried).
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
// this=EDI. Matching needed the real callee conventions in the harness (ShowDiscError noreturn,
// CFileDevice::OpenFile this=ESI) and g_fileDevice being address-taken (it is reloaded after the
// retire loop's stores).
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
// Convention, frame and control flow match (all five arguments on the stack, ret 0x14). Left:
// the original re-reads m_head in the inner compaction loop (it uses ECX as the index temp where
// this build uses ESI), and loads each stored value into ECX before the index (this build: EAX).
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
// this=ESI, id=EDI. The tail-trim loop has to be a do-while with the head test as a break: the
// while form uses EDI as its temp, which made id arrive in EAX and be copied to EDI.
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
