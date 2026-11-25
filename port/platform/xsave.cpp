// PC port: XAPI save games, save signatures, user soundtracks and XLaunchNewImage.
// - Save games live in the mapped user drive (U: = $B3_HDD/U, port/platform/xapi.cpp): one folder per save, named
//   like the Xbox's (12 hex digits, here a hash of the save's name), with the port's own SaveName.port file holding
//   the UTF-16 name (the Xbox keeps it in SaveMeta.xbx).
// - Signatures: a deterministic 20-byte digest of the data (the game recomputes and compares on load; there is no
//   console key to match).
// - User soundtracks: none.
#include <xtl.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

namespace {
const char kNameFile[] = "SaveName.port";

unsigned long long Fnv64(const void *p, size_t n, unsigned long long h = 0xCBF29CE484222325ull)
{
    const unsigned char *b = (const unsigned char *)p;
    for (size_t i = 0; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001B3ull;
    }
    return h;
}

void JoinRoot(char *out, size_t n, const char *root, const char *leaf)
{
    size_t l = strlen(root);
    snprintf(out, n, "%s%s%s", root, l && (root[l - 1] == '\\' || root[l - 1] == '/') ? "" : "\\", leaf);
}

struct SaveFind {
    HANDLE h;
    char root[MAX_PATH];
};

bool FillSave(SaveFind *f, const WIN32_FIND_DATAA &w, PXGAME_FIND_DATA out)
{
    if (!(w.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || w.cFileName[0] == '.')
        return false;
    char dir[MAX_PATH], file[MAX_PATH], pc[MAX_PATH];
    JoinRoot(dir, sizeof dir, f->root, w.cFileName);
    JoinRoot(file, sizeof file, dir, kNameFile);
    FILE *fp = fopen(PortMapPath(file, pc), "rb");
    if (!fp)
        return false;
    memset(out, 0, sizeof *out);
    size_t n = fread(out->szSaveGameName, sizeof(WCHAR), MAX_GAMENAME - 1, fp);
    fclose(fp);
    out->szSaveGameName[n] = 0;
    out->wfd = w;
    snprintf(out->szSaveGameDirectory, MAX_PATH, "%s\\", dir);
    return true;
}
}

extern "C" {
DWORD WINAPI XCreateSaveGame(LPCSTR root, LPCWSTR name, DWORD disposition, DWORD, LPSTR pathBuffer, UINT size)
{
    char leaf[16], dir[MAX_PATH], file[MAX_PATH], pc[MAX_PATH];
    snprintf(leaf, sizeof leaf, "%012llX", Fnv64(name, wcslen(name) * sizeof(WCHAR)) & 0xFFFFFFFFFFFFull);
    JoinRoot(dir, sizeof dir, root, leaf);
    DWORD attr = GetFileAttributesA(PortMapPath(dir, pc));
    bool exists = attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
    if (disposition == CREATE_NEW && exists)
        return ERROR_ALREADY_EXISTS;
    if (disposition == OPEN_EXISTING && !exists)
        return ERROR_PATH_NOT_FOUND;
    if (!exists) {
        if (!PortCreateDirectoryA(dir, 0))
            return GetLastError();
        JoinRoot(file, sizeof file, dir, kNameFile);
        FILE *fp = fopen(PortMapPath(file, pc), "wb");
        if (!fp)
            return ERROR_ACCESS_DENIED;
        fwrite(name, sizeof(WCHAR), wcslen(name), fp);
        fclose(fp);
    }
    if (pathBuffer && size)
        snprintf(pathBuffer, size, "%s\\", dir);
    return ERROR_SUCCESS;
}

HANDLE WINAPI XFindFirstSaveGame(LPCSTR root, PXGAME_FIND_DATA out)
{
    char pattern[MAX_PATH], pc[MAX_PATH];
    JoinRoot(pattern, sizeof pattern, root, "*");
    WIN32_FIND_DATAA w;
    HANDLE h = FindFirstFileExA(PortMapPath(pattern, pc), FindExInfoStandard, &w, FindExSearchLimitToDirectories, 0, 0);
    if (h == INVALID_HANDLE_VALUE) {
        SetLastError(ERROR_NO_MORE_FILES);
        return INVALID_HANDLE_VALUE;
    }
    SaveFind *f = new SaveFind();
    f->h = h;
    snprintf(f->root, sizeof f->root, "%s", root);
    do {
        if (FillSave(f, w, out)) {
            // The game reads GetLastError() after a successful find and stops unless it is ERROR_SUCCESS
            // (CSaveDevice::CountSaves 0x1B4520 / FindSave 0x1B45E0); FillSave's failed fopen on "." / ".."
            // left ERROR_FILE_NOT_FOUND, so a saved profile was never found (the load list showed "Empty").
            SetLastError(ERROR_SUCCESS);
            return (HANDLE)f;
        }
    } while (FindNextFileA(h, &w));
    FindClose(h);
    delete f;
    SetLastError(ERROR_NO_MORE_FILES);
    return INVALID_HANDLE_VALUE;
}

BOOL WINAPI XFindNextSaveGame(HANDLE hf, PXGAME_FIND_DATA out)
{
    SaveFind *f = (SaveFind *)hf;
    WIN32_FIND_DATAA w;
    while (FindNextFileA(f->h, &w))
        if (FillSave(f, w, out)) {
            SetLastError(ERROR_SUCCESS);
            return TRUE;
        }
    SetLastError(ERROR_NO_MORE_FILES);
    return FALSE;
}

// shared by save-game and soundtrack enumerations (no soundtrack handle is ever returned)
BOOL WINAPI XFindClose(HANDLE hf)
{
    SaveFind *f = (SaveFind *)hf;
    if (!f || hf == INVALID_HANDLE_VALUE)
        return FALSE;
    FindClose(f->h);
    delete f;
    return TRUE;
}

// ---- signatures
struct PortSig { unsigned long long a, b, c; };

HANDLE WINAPI XCalculateSignatureBegin(DWORD flags)
{
    PortSig *s = new PortSig();
    s->a = Fnv64(&flags, 4);
    s->b = 0x84222325CBF29CE4ull;
    s->c = 0;
    return (HANDLE)s;
}

DWORD WINAPI XCalculateSignatureUpdate(HANDLE h, const BYTE *data, ULONG n)
{
    PortSig *s = (PortSig *)h;
    s->a = Fnv64(data, n, s->a);
    s->b = Fnv64(data, n, s->b ^ s->a);
    s->c += n;
    return ERROR_SUCCESS;
}

DWORD WINAPI XCalculateSignatureEnd(HANDLE h, PVOID sig)
{
    PortSig *s = (PortSig *)h;
    unsigned char out[XCALCSIG_SIGNATURE_SIZE];
    memcpy(out, &s->a, 8);
    memcpy(out + 8, &s->b, 8);
    unsigned c = (unsigned)s->c;
    memcpy(out + 16, &c, 4);
    if (sig)
        memcpy(sig, out, sizeof out);
    delete s;
    return ERROR_SUCCESS;
}

// ---- user soundtracks: none
HANDLE WINAPI XFindFirstSoundtrack(PXSOUNDTRACK_DATA)
{
    SetLastError(ERROR_NO_MORE_FILES);
    return INVALID_HANDLE_VALUE;
}
BOOL WINAPI XFindNextSoundtrack(HANDLE, PXSOUNDTRACK_DATA) { return FALSE; }
BOOL WINAPI XGetSoundtrackSongInfo(DWORD, UINT, PDWORD, PDWORD, PWSTR, UINT) { return FALSE; }
HANDLE WINAPI XOpenSoundtrackSong(DWORD, BOOL) { return INVALID_HANDLE_VALUE; }

// ---- launching another image (the dashboard, a reboot): the port ends
DWORD WINAPI XLaunchNewImageA(LPCSTR path, PLAUNCH_DATA)
{
    fprintf(stderr, "deburn3: XLaunchNewImage(%s): exiting\n", path ? path : "(dashboard)");
    fflush(stderr);
    ExitProcess(0);
    return ERROR_SUCCESS;
}
}
