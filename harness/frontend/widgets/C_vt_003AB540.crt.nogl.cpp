// Non-LTCG CRT _snprintf (0x243816) stand-in for src/frontend/widgets/C_vt_003AB540.cpp: opaque to the
// caller, pointers escape, out-buffer written.
static void (*volatile g_snp540_Fp)();
static const void *volatile g_snp540_Esc[2];
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_snp540_Esc[0] = buf;
    g_snp540_Esc[1] = fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    g_snp540_Fp();
    return 0;
}

// Constants 0xC1BD0 reads from the game's pool (core/rdataconst.h). Here, without /GL, so that they are not folded (m8w).
extern const float g_k3A7F34 = 10.0f;           // 0x003A7F34 link-opaque (q19x: 0xC1BD0 8 with the value visible)
extern const float g_k3B168C[1] = { 1.0f };     // 0x003B168C
