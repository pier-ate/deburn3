// PC port: XAPI (the Xbox's Win32-like system layer) on Windows. Declarations: port/include/xbox/xkernel.h.
//
// Drives: D: is the game disc (an extracted copy: $B3_DVD, else disc/ in the game folder (the exe's), else in the working
// directory); T: U: and the X: Y: Z: caches live under $B3_HDD (else saves/, or an existing hdd/, in the game folder or
// the working directory), one folder per drive. Relative paths are disc paths. See port/include/port/gamefolder.h.
// Settings: an English NTSC console with stereo audio (the defaults the game handles best), North American, or European when the disc
// is the PAL release's.
#include <xtl.h>
#include <port/disc.h>
#include <port/gamefolder.h>
#include <port/region.h>
#include <port/settings.h>
#include <port/testscript.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// the real Win32 functions (xkernel.h maps the game's names onto the Port* versions)
#undef CreateFileA
#undef FindFirstFileA
#undef GetDiskFreeSpaceExA
#undef CreateDirectoryA
#undef DeleteFileA
#undef WideCharToMultiByte
#undef MultiByteToWideChar

// the folders: $B3_DVD / $B3_HDD, else the game folder's disc/ and saves/ (port/platform/gamefolder.cpp)
static const char *Root(const char *var, const char *)
{
    return var[3] == 'D' ? PortDiscDir() : PortSavesDir();
}

extern "C" const char *PortMapPath(const char *in, char *out)
{
    char drive = 0;
    const char *rest = in;
    if (in[0] && in[1] == ':') {
        drive = (char)tolower((unsigned char)in[0]);
        rest = in + 2;
    }
    while (*rest == '\\' || *rest == '/')
        rest++;
    if ((drive == 0 || drive == 'd') && PortDiscIsImage()) {
        // a disc image: a reader that needs a real file path (the XMV decoder) gets a copy under cache/disc/; the
        // game's own reads and the RenderWare file code never come here (PortCreateFileA, PortVfopen)
        const char *ex = PortDiscExtract(in);
        _snprintf(out, MAX_PATH, "%s", ex ? ex : "disc-image-file-not-found");
        out[MAX_PATH - 1] = 0;
        return out;
    }
    if (drive == 0 || drive == 'd') {
        _snprintf(out, MAX_PATH, "%s\\%s", Root("B3_DVD", "disc"), rest);
    } else {
        _snprintf(out, MAX_PATH, "%s\\%c\\%s", Root("B3_HDD", "hdd"), drive, rest);
        char dir[MAX_PATH];
        _snprintf(dir, MAX_PATH, "%s", Root("B3_HDD", "hdd"));
        ::CreateDirectoryA(dir, NULL);
        _snprintf(dir, MAX_PATH, "%s\\%c", Root("B3_HDD", "hdd"), drive);
        ::CreateDirectoryA(dir, NULL);
    }
    out[MAX_PATH - 1] = 0;
    for (char *p = out; *p; p++)
        if (*p == '/')
            *p = '\\';
    return out;
}

extern "C" HANDLE PortDiscCreateHandle(const char *xboxPath, int *handled);   // port/platform/disc.cpp

extern "C" HANDLE WINAPI PortCreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa,
                                         DWORD disposition, DWORD flags, HANDLE templ)
{
    char path[MAX_PATH];
    name = PortRegionFile(name);
    if (!(access & (GENERIC_WRITE | FILE_WRITE_DATA))) {
        // the disc is an image: a virtual handle (port/platform/disc.cpp), else the plain path below
        int handled = 0;
        HANDLE vh = PortDiscCreateHandle(name, &handled);
        if (handled) {
            static int s_vlog = getenv("B3_FILELOG") ? 1 : 0;
            if (s_vlog)
                fprintf(stderr, "deburn3: open %s -> %s (image)\n", name, vh == INVALID_HANDLE_VALUE ? "missing" : "ok");
            PortTestScriptFileOpened(name);
            if (vh == INVALID_HANDLE_VALUE) {
                static int vmisses;
                if (vmisses++ < 64)
                    fprintf(stderr, "deburn3: file not found: %s (in the disc image)\n", name);
            }
            return vh;
        }
    }
    PortMapPath(name, path);
    // the Xbox's overlapped / no-buffering flags have alignment rules the port's readers don't follow
    flags &= ~(FILE_FLAG_NO_BUFFERING | FILE_FLAG_OVERLAPPED);
    HANDLE h = ::CreateFileA(path, access, share, sa, disposition, flags, templ);
    static int s_log = getenv("B3_FILELOG") ? 1 : 0;   // $B3_FILELOG=1: every file the game opens
    if (s_log)
        fprintf(stderr, "deburn3: open %s -> %s\n", name, h == INVALID_HANDLE_VALUE ? "missing" : "ok");
    PortTestScriptFileOpened(name);   // `file:` conditions of $B3_TESTSCRIPT (port/platform/testscript.cpp)
    if (h == INVALID_HANDLE_VALUE) {
        // the files a run misses (the first 64): what to extract from the disc next (tools/xdvdfs.py)
        static int misses;
        if (misses++ < 64)
            fprintf(stderr, "deburn3: file not found: %s (%s)\n", name, path);
    }
    return h;
}

// The Xbox closes a find handle with CloseHandle (its FindClose is NtClose); Win32 needs FindClose, and CloseHandle on a
// Win32 find handle fails and leaks the search's directory handle and buffer. The game's only FindFirstFile,
// CSaveDevice::FindSave 0x1B45E0 (every save-slot lookup: each autosave, the load list), reads the first entry and
// calls CloseHandle (soak test, agent 29: one leaked U:\<save> directory handle per lookup, 21 after ~10 crash
// events). So the search ends here and the caller gets a plain kernel handle for its CloseHandle. FindNextFile on it
// is not supported (no game caller).
extern "C" HANDLE WINAPI PortFindFirstFileA(LPCSTR name, LPWIN32_FIND_DATAA data)
{
    char path[MAX_PATH];
    HANDLE find = ::FindFirstFileA(PortMapPath(name, path), data);
    if (find == INVALID_HANDLE_VALUE)
        return find;
    ::FindClose(find);
    HANDLE token = ::CreateEventA(NULL, TRUE, TRUE, NULL);
    SetLastError(ERROR_SUCCESS);
    return token ? token : INVALID_HANDLE_VALUE;
}

extern "C" BOOL WINAPI PortGetDiskFreeSpaceExA(LPCSTR dir, PULARGE_INTEGER avail, PULARGE_INTEGER total,
                                               PULARGE_INTEGER totalFree)
{
    // the Xbox hard disk's user partition: report a roomy 4 GB, whatever the PC has
    const ULONGLONG size = 4ull << 30;
    if (avail) avail->QuadPart = size;
    if (total) total->QuadPart = size;
    if (totalFree) totalFree->QuadPart = size;
    (void)dir;
    return TRUE;
}

extern "C" BOOL WINAPI PortCreateDirectoryA(LPCSTR name, LPSECURITY_ATTRIBUTES sa)
{
    char path[MAX_PATH];
    return ::CreateDirectoryA(PortMapPath(name, path), sa);
}

extern "C" BOOL WINAPI PortDeleteFileA(LPCSTR name)
{
    char path[MAX_PATH];
    return ::DeleteFileA(PortMapPath(name, path));
}

// ---- character conversions
// CSaveDevice::FindSave 0x1B45E0 converts the found save's name with its counted length (wcslen) into an uninitialised
// 260-byte stack buffer and strcmp's it with the slot name; CreateSave 0x1B47F0 does the same the other way (strlen
// into WCHAR[MAX_GAMENAME], then XCreateSaveGame's wcslen). Win32 does not terminate a counted conversion, so on the
// PC the names carried stack garbage: the saved "Profile 1" was never matched and the load screen listed every slot
// as Empty. On the Xbox the game works, so the port terminates a counted conversion when the buffer has room.
extern "C" int WINAPI PortWideCharToMultiByte(UINT cp, DWORD flags, LPCWCH src, int n, LPSTR dst, int size, LPCCH def,
                                              LPBOOL usedDef)
{
    int r = ::WideCharToMultiByte(cp, flags, src, n, dst, size, def, usedDef);
    if (n != -1 && dst && r >= 0 && r < size)
        dst[r] = 0;
    return r;
}

extern "C" int WINAPI PortMultiByteToWideChar(UINT cp, DWORD flags, LPCCH src, int n, LPWSTR dst, int size)
{
    int r = ::MultiByteToWideChar(cp, flags, src, n, dst, size);
    if (n != -1 && dst && r >= 0 && r < size)
        dst[r] = 0;
    return r;
}

// ---- memory: XPhysicalAlloc / XPhysicalFree are in contiguous.cpp ----

// ---- console settings ----
extern "C" DWORD WINAPI XGetLanguage(VOID) { return XC_LANGUAGE_ENGLISH; }
extern "C" DWORD WINAPI XGetGameRegion(VOID) { return PortIsPal() ? XC_GAME_REGION_RESTOFWORLD : XC_GAME_REGION_NA; }
extern "C" DWORD WINAPI XGetVideoStandard(VOID) { return 1; }   // XC_VIDEO_STANDARD_NTSC_M
// The widescreen setting (deburn3.ini widescreen, $B3_WIDESCREEN=1) is the dashboard's widescreen flag
// (XC_VIDEO_FLAGS_WIDESCREEN = 1). CGraphicsManager::Construct reads it (m_widescreen) and SetView / SetSplitViews then
// project 16:9 into the 640x480 buffer; the graphics backend shows that picture at 16:9 (port/gfx/gfx.h
// WidescreenRequested). The PC SETTINGS screen changes m_widescreen live (port/frontend/pcsettings.cpp).
extern "C" DWORD WINAPI XGetVideoFlags(VOID) { return PortSettingsGet().widescreen ? 0x00000001 : 0; }
extern "C" DWORD WINAPI XGetAVPack(VOID) { return 0; }
extern "C" DWORD WINAPI XGetAudioFlags(VOID) { return XC_AUDIO_FLAGS_STEREO; }

// ---- disks ----
extern "C" DWORD WINAPI XGetDiskSectorSizeA(LPCSTR) { return 512; }
extern "C" DWORD WINAPI XGetDiskClusterSizeA(LPCSTR) { return 16384; }
