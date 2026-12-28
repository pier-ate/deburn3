// Stand-ins for the buddy-library (non-LTCG) and sibling callees used by 0x94690/0x94860/0x94A30.
#include "frontend/online/friendslist.h"
#include "common/pin.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"

static void (*volatile g_pbClob)();
static const void *volatile g_pbEsc;
static volatile int g_pbSink[4];

extern "C" {
BuddyRosterT *BuddyApiFind(BuddyApiRefT *r, const char *n) { g_pbEsc = n; g_pbSink[0] = (int)r; g_pbClob(); return (BuddyRosterT *)g_pbEsc; }
const char *BuddyApiNameAt(BuddyApiRefT *r, int i) { g_pbEsc = r; g_pbSink[0] = i; g_pbClob(); return (const char *)g_pbEsc; }
int BuddyRosterIsAsked(BuddyRosterT *e) { g_pbEsc = e; g_pbClob(); return g_pbSink[1]; }
int BuddyRosterAskedUs(BuddyRosterT *e) { g_pbEsc = e; g_pbSink[3] = 7; g_pbClob(); return g_pbSink[2]; }
int BuddyRosterIsMuted(BuddyRosterT *e) { g_pbEsc = e; g_pbSink[3] = 9; g_pbClob(); return g_pbSink[1]; }
int BuddyApiUnmute(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u)
{ g_pbEsc = n; g_pbEsc = u; g_pbSink[0] = (int)r + 5 + (int)cb; g_pbClob(); return g_pbSink[0]; }
int BuddyApiMute(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u)
{ g_pbEsc = n; g_pbEsc = u; g_pbSink[0] = (int)r + 11 + (int)cb; g_pbClob(); return g_pbSink[0]; }
void BuddyRosterFreeMsgs(BuddyRosterT *e, int mark) { g_pbEsc = e; g_pbSink[3] = mark; g_pbClob(); }
int BuddyApiAnswerFriend(BuddyApiRefT *r, const char *n, int m, BuddyRequestCallbackT cb, void *u)
{ g_pbEsc = n; g_pbEsc = u; g_pbSink[0] = (int)r + m + (int)cb; g_pbClob(); return g_pbSink[0]; }
}
PIN_FUNC(BuddyApiFind);
PIN_FUNC(BuddyApiNameAt);
PIN_FUNC(BuddyRosterIsAsked);
PIN_FUNC(BuddyRosterAskedUs);
PIN_FUNC(BuddyApiAnswerFriend);
PIN_FUNC(BuddyRosterIsMuted);
PIN_FUNC(BuddyApiUnmute);
PIN_FUNC(BuddyApiMute);
PIN_FUNC(BuddyRosterFreeMsgs);
int BuddyTranslateError(int code)
{
    switch (code) {
    case 0:   return 0;
    case -1:  return 1;
    case -2:  return 2;
    case -3:  return 3;
    case -4:  return 4;
    case -5:  return 5;
    case -10: return 6;
    case -11: return 7;
    default:  return 0x12;
    }
}
void CSfxPlayer::PlayBack() { g_pbSink[2] = m_selectStarted; g_pbClob(); }
void FriendRevokedCallback(char flag, void *user) { g_pbSink[1] = flag; g_pbEsc = user; g_pbClob(); }
void BuddyAskFriendCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_pbClob(); g_pbSink[0] = error; }
void BuddyUnmuteCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_pbClob(); g_pbSink[1] = error + 3; }
void BuddyMuteCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_pbClob(); g_pbSink[1] = error + 5; }
