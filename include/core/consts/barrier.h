// Only for checking one file on its own (harness/); the game has nothing here. In the game g_game's constructor, which the
// linker cannot run in advance, stands in front of every file, so the derived constants (`= krA - krB`) of the files behind it are
// worked out at start-up and read from memory. A file linked without g_game needs this object in its place, in front of the
// header constants; otherwise the compiler folds those constants into the functions that read them.
#ifndef CORE_CONSTS_BARRIER_H
#define CORE_CONSTS_BARRIER_H

#if defined(_M_IX86) && _MSC_VER < 1400 && !defined(B3_WHOLE_PROGRAM) && !defined(B3_HEADER_CONSTS)
// It has a constructor and a destructor so that the compiler has to run something at start-up; `v` is never used.
struct SHarnessBarrier
{
    SHarnessBarrier() { v = 1; }
    ~SHarnessBarrier() { v = 0; }

    int v;
};

static SHarnessBarrier s_harnessBarrier;
#endif

#endif
