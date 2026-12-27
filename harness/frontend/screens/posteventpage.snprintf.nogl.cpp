// Non-LTCG CRT stand-in for CB3RaceResultsPage::AddRow 0x88CF0 (src/frontend/screens/posteventpage.cpp): _snprintf 0x243816
// (cdecl, pointers escape, out-buffer written, clobbers).
static const void *volatile g_s26Esc[2];
static void (*volatile g_s26Clob)();
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_s26Esc[0] = buf;
    g_s26Esc[1] = fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    g_s26Clob();
    return 0;
}
