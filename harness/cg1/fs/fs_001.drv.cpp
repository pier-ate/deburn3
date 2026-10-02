// Harness driver for src/cg1/fs/fs_001.cpp.
#include "cg1/hddfile.h"
#include "common/pin.h"
#include "common/conv.h"

typedef void (*Hook)();
volatile int g_sink;
static void Nop() { g_sink++; }
Hook volatile g_hook = Nop;
// Library calls may keep the pointers they get: escape them (see wave2-cg1-b.md).
const void *volatile g_escape;
#define ESC(p) (g_escape = (const void *)(p))

HANDLE WINAPI CreateFileA(LPCSTR a, DWORD b, DWORD c, LPSECURITY_ATTRIBUTES d, DWORD e, DWORD f, HANDLE g)
{ ESC(a); g_hook(); return (HANDLE)(b + c + (int)d + e + f + (int)g); }
DWORD WINAPI GetFileSize(HANDLE h, LPDWORD hi) { ESC(hi); g_hook(); return (DWORD)h + 7; }
BOOL WINAPI CloseHandle(HANDLE h) { g_hook(); return (BOOL)h + 3; }
BOOL WINAPI ReadFile(HANDLE h, LPVOID b, DWORD n, LPDWORD r, LPOVERLAPPED o)
{ ESC(b); ESC(r); ESC(o); g_hook(); *r = n; return (BOOL)h; }
BOOL WINAPI WriteFile(HANDLE h, LPCVOID b, DWORD n, LPDWORD r, LPOVERLAPPED o)
{ ESC(b); ESC(r); ESC(o); g_hook(); *r = n + 1; return (BOOL)h; }
DWORD WINAPI SetFilePointer(HANDLE h, LONG d, PLONG hi, DWORD m) { ESC(hi); g_hook(); *hi = m; return (DWORD)h + d; }
PIN_FUNC(CreateFileA);
PIN_FUNC(GetFileSize);
PIN_FUNC(CloseHandle);
PIN_FUNC(ReadFile);
PIN_FUNC(WriteFile);
PIN_FUNC(SetFilePointer);

// filedevice.cpp 0x1B32A0: dst=EAX, root=ECX, size/path/sep on the stack, caller-pop.
char g_mp0;
char *g_mpDst;
const char *g_mpRoot;
const char *g_mp1;
int MakePath(char *dst, const char *root, int size, const char *path, char sep)
{
    CONV_STACK(size);
    CONV_STACK(path);
    CONV_STACK(sep);
    g_mpDst = dst;
    g_mpRoot = root;
    g_hook();
    g_mp1 = path;
    g_mp0 = (char)(size + sep);
    return 1;
}

// Base-class virtuals (filedevice.cpp); distinct bodies so ICF keeps them apart.
int g_base;
int CHddFile::Cancel() { return 0; }
int CFileDevice::Slot0(int) { return 1; }
int CFileDevice::GetStatus() { return m_04; }
CFile *CFileDevice::GetFile(int) { g_base = 9; return 0; }

CHddFile   g_files[4];
CHddDevice g_device;
CFile     *g_file;
CFileDevice *g_dev;
char       g_buffer[0x800];
int        g_result;
__int64    g_pos;

extern "C" __declspec(dllexport) void HarnessEntry(int which, const char *path, unsigned int flags)
{
    switch (which) {
    case 0: g_file = g_dev->GetFile(flags); break;
    case 1: g_result = g_file->Poll(); break;
    case 2: g_result = g_file->Open(1, path, flags); break;
    case 3: g_file->Close(); break;
    case 4: g_result = g_file->Read(g_buffer, flags); break;
    case 5: g_result = g_file->Write(g_buffer, flags); break;
    case 6: g_pos = g_file->Seek(g_pos, flags); break;
    case 7: g_result = g_file->Update(flags); break;
    }
}
