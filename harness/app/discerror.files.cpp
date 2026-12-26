// (q33x) discerror.cpp defines the two file devices and their files, so its harness needs bodies for their class tables; nothing here calls them.
#include "cg1/filedevice.h"

static int volatile g_dfSink;
int CDvdFile::Open(int owner, const char *, unsigned int) { return g_dfSink = owner; }
void CDvdFile::Close() { g_dfSink = 1; }
int CDvdFile::Read(void *, DWORD size) { return g_dfSink = size; }
int CDvdFile::Write(const void *, DWORD size) { return g_dfSink = size + 1; }
__int64 CDvdFile::Seek(__int64 offset, int) { return offset; }
int CDvdFile::Update(int wait) { return g_dfSink = wait; }
int CDvdFile::Cancel() { return 0; }
int CDvdFile::Poll() { return g_dfSink; }
int CHddFile::Open(int owner, const char *, unsigned int) { return g_dfSink = owner + 2; }
void CHddFile::Close() { g_dfSink = 2; }
int CHddFile::Read(void *, DWORD size) { return g_dfSink = size + 2; }
int CHddFile::Write(const void *, DWORD size) { return g_dfSink = size + 3; }
__int64 CHddFile::Seek(__int64 offset, int) { return offset + 1; }
int CHddFile::Update(int wait) { return g_dfSink = wait + 1; }
int CHddFile::Cancel() { return 0; }
int CHddFile::Poll() { return g_dfSink; }
CFile *CHddDevice::GetFile(int index) { g_dfSink = index; return 0; }
