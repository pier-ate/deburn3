// p434_mix: non-LTCG CRT/RW library stand-ins for 0xFD830 (compiled without /GL).
static void (*volatile n4_fp)();
static const void *volatile n4_esc, *volatile n4_esc2;
static volatile int n4_sink;

void *__cdecl SocketLookupNew(void *entry, int a, int b, int c)      // 0x2147A0
{
    n4_esc = entry;
    n4_sink = a + b + c;
    n4_fp();
    return (void *)n4_sink;
}

int __cdecl SocketLookupPoll(void *blk, int *outA, int *outB)         // 0x214910
{
    n4_esc = blk;
    n4_esc2 = outA;
    n4_esc2 = outB;
    *outA = n4_sink;
    *outB = n4_sink + 1;
    n4_fp();
    return n4_sink;
}

void __cdecl SocketLookupStart(void *blk, int port, void *entry)       // 0x214840
{
    n4_esc = blk;
    n4_esc2 = entry;
    n4_sink = port;
    n4_fp();
}

void __cdecl OnNetBlockFreed(void *blk)                        // 0x20CD0
{
    n4_esc = blk;
}
