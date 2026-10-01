// vars: entry unit. Calls c, b, a (reverse of link order) and has its own data.
int a_use(int); int b_use(int); int c_use(int);
int m_i1 = 0xD1;
int m_z1;
extern "C" __declspec(dllexport) int HarnessEntry(int i)
{
    m_z1 += i;
    return c_use(i) + b_use(i) + a_use(i) + m_i1 + m_z1;
}
