// Stand-ins for WaitDiscReady (0x21790, src/app/discerror.cpp): the file devices, RW file hooks and the
// sound manager it brings up. Polymorphic globals are raw storage (alternatename) so no vtable is needed.
#include <string.h>
#include "cg1/filedevice.h"
#include "audio/soundmgr.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_m5clob)();
static const void *volatile g_m5sink;
static const void *volatile g_m5sink2;
static volatile int g_m5int;

// Real /GL definition of the DVD device (the game's is defined in filedevice.cpp's module). Raw
// storage + alternatename gave the same WaitDiscReady code (&g_dvdDevice kept in ESI either way).
int CFileDevice::Slot0(int) { return 1; }
int CFileDevice::GetStatus() { return m_04; }
CFile *CFileDevice::GetFile(int index) { g_m5int = index; return 0; }
CFile *CDvdDevice::GetFile(int index) { return (CFile *)((char *)m_files + index * sizeof(CDvdFile)); }
CDvdDevice g_dvdDevice;                 // 0x003F9040

extern "C" {
__declspec(align(16)) char g_dvdFilesStorage[5 * sizeof(CDvdFile)];
__declspec(align(16)) char g_rwDeviceStorage[sizeof(CHddDevice)];
__declspec(align(16)) char g_rwFilesStorage[5 * sizeof(CHddFile)];
__declspec(align(16)) char g_soundMgrStorage[sizeof(CSoundMgr)];
}
#pragma comment(linker, "/alternatename:?g_dvdFiles@@3PAVCDvdFile@@A=_g_dvdFilesStorage")
#pragma comment(linker, "/alternatename:?g_rwDevice@@3VCHddDevice@@A=_g_rwDeviceStorage")
#pragma comment(linker, "/alternatename:?g_rwFiles@@3PAVCHddFile@@A=_g_rwFilesStorage")
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")

CFileDevice *g_defaultDevice;           // 0x004A1EAC
CFileDevice *g_driveDevices[2];         // 0x0049C108
char         g_driveNames[2][5];        // 0x0049C110
unsigned int g_numDrives;               // 0x004A1EA4
char        *g_411DC0;                  // 0x00411DC0
int          g_57BB38;                  // 0x0057BB38

// 0x1B3D60 CDvdDevice::Init (this=EAX, three stack args, ret 0xC)
void CDvdDevice::Init(unsigned int numFiles, CDvdFile *files, const char *drive)
{
    CONV_STACK(numFiles);
    CONV_STACK(files);
    CONV_STACK(drive);
    g_m5sink = this;
    g_m5clob();
    g_m5sink2 = files;
    g_m5sink = drive;
    g_m5int = numFiles;
}

// 0x1B3190 InstallRwFileSystem (no args)
int InstallRwFileSystem()
{
    g_m5clob();
    return g_m5int;
}

// 0x1B3320 CFileDevice::Init (this=ESI, numFiles=EAX, drive=ECX): the body of src/cg1/fs/filedevice.cpp.
int CFileDevice::Init(unsigned int numFiles, const char *drive)
{
    m_numFiles = numFiles;
    m_status = 0;
    m_04 = 1;
    if (drive) {
        if (g_numDrives >= 2) {
            m_status = 1;
            return 0;
        }
        g_driveDevices[g_numDrives] = this;
        strncpy(g_driveNames[g_numDrives], drive, 4);
        g_numDrives++;
    }
    for (unsigned int i = 0; i < m_numFiles; i++)
        GetFile(i)->m_state = FILESTATE_CLOSED;
    return 1;
}

// 0x135040 CSoundMgr::Init (this=EDI)
void CSoundMgr::Init()
{
    int *p = (int *)g_m5sink;
    g_m5clob();
    *p = 1;
    g_m5sink = this;
    g_m5clob();
    *p = 2;
    g_m5sink2 = this;
}

// 0x214B0 ShowDiscError as the DVD device's error callback
void ShowDiscErrorCallback(int error, void *user)
{
    g_m5int = error;
    g_m5sink = user;
}

int FileUpdate(IFile *fp, int wait)     // 0x1B3600
{
    g_m5sink = fp;
    return wait;
}

int FileCancel(IFile *fp)               // 0x1B3610
{
    g_m5sink2 = fp;
    return 0;
}
