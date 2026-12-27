// 0x243215 sprintf (CRT; cdecl, outside LTCG): non-/GL stand-in for src/app/appstate.cpp.
// 0x1B35F0 LobbyRequestGetId (i8o): a leaf getter of the DirtySock library, which has no /GL: LTCG cannot see that it
// writes nothing, so the game's callers read the request pointer again after it.
extern "C" int LobbyRequestGetId(void *request) { return *(int *)((char *)request + 0x18); }

static void (*volatile g_spFp)();
static const void *volatile g_spEscape;
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    double align_need_ = 0.0; (void)align_need_;
    g_spEscape = buf;
    g_spEscape = fmt;
    g_spFp();
    buf[0] = 0;
    return 0;
}
