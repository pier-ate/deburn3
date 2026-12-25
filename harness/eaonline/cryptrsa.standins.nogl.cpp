// Stand-ins for src/eaonline/cryptrsa.cpp (non-/GL): the CRT seed generator at 0x243210.
extern "C" {

unsigned int NetTick(void);      // 0x243210
unsigned int NetTick(void)
{
    static unsigned int s_uSeed = 1;
    s_uSeed = s_uSeed * 0x343FD + 0x269EC3;
    return s_uSeed;
}

}
