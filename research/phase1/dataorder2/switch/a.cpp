// switch/a: a dense switch (jump table) and a sparse-ish one (byte index table + jump table),
// plus a const table so we can see what sits around them.
extern int sink(int);
const int sw_tab[4] = {0x5A1, 0x5A2, 0x5A3, 0x5A4};
__declspec(noinline) int sw_dense(int i)
{
    switch (i) {
    case 0: return sink(10); case 1: return sink(11); case 2: return sink(12); case 3: return sink(13);
    case 4: return sink(14); case 5: return sink(15); case 6: return sink(16); case 7: return sink(17);
    default: return sw_tab[i & 3];
    }
}
__declspec(noinline) int sw_sparse(int i)
{
    switch (i) {
    case 0: case 3: case 9: return sink(20);
    case 1: case 12: return sink(21);
    case 2: case 20: return sink(22);
    case 5: case 30: return sink(23);
    case 31: return sink(24);
    default: return 0;
    }
}
__declspec(noinline) int sink(int i) { return i * 3; }
