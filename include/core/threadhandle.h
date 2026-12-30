// The game's table of threads. CB3Game::Init enters only the main thread, and nothing reads the table.
#ifndef CORE_THREADHANDLE_H
#define CORE_THREADHANDLE_H

struct SThreadHandle
{
    void    *handle;                    // +0x00 duplicated from the pseudo-handle of the thread
    unsigned id;                        // +0x04
};

extern SThreadHandle g_threads[4];      // 0x0049FA54

#endif
