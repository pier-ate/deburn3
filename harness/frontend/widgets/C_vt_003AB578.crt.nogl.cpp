// esc350: the CRT's _stricmp (0x244C51, outside LTCG) was unresolved in this TU's link (tools/unresaudit.py
// MISSING, called by 0xBEC10). Library code: compiled without /GL, cdecl, a leaf.
extern "C" int __cdecl _stricmp(const char *a, const char *b)
{
    for (;; a++, b++) {
        int ca = (unsigned char)*a, cb = (unsigned char)*b;
        if (ca >= 'A' && ca <= 'Z') ca += 'a' - 'A';
        if (cb >= 'A' && cb <= 'Z') cb += 'a' - 'A';
        if (ca != cb || !ca)
            return ca - cb;
    }
}
