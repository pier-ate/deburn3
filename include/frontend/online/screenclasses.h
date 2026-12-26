// (p5x) The online screens' real classes under the names CScreenMgr uses for them. Included by frontend/screenmgr.h in front of CScreenMgr
// when SCREENMGR_REAL_SCREENS is defined, which only src/frontend/screenmgr.cpp does: it constructs g_screenMgr and so writes the vtables, and
// their slots must be the functions the screens' own files define (COnlineScreen3ABDEC::Slot0 0xAF610, not a second name C_vt_003ABDEC::Slot0
// that no file defines). Every other file keeps screenmgr.h's opaque classes of the same sizes.
// MERGE ITEM (screenmgr.h owner): give CScreenMgr's members these types everywhere.
#ifndef FRONTEND_ONLINE_SCREENCLASSES_H
#define FRONTEND_ONLINE_SCREENCLASSES_H

#include "frontend/online/onlinescreens.h"
#include "frontend/online/screens_online_004.h"
#include "frontend/online/screens_C_vt_003ABE04.h"
#include "frontend/online/screens_C_vt_003ABE14.h"
#include "frontend/online/screens_C_vt_003ABE34.h"
#include "frontend/online/screens_xblserver.h"
#include "frontend/online/screens_C_vt_003ABE54.h"
// Three of these headers use the same names for different row records of their own.
#define SOnlineCell  SOnlineCellE74
#define SOnlineLabel SOnlineLabelE74
#define SOnlineRow   SOnlineRowE74
#include "frontend/online/screens_C_vt_003ABE74.h"
#undef SOnlineCell
#undef SOnlineLabel
#undef SOnlineRow
#define SOnlineCell  SOnlineCellE7C
#define SOnlineLabel SOnlineLabelE7C
#define SOnlineRow   SOnlineRowE7C
#include "frontend/online/screens_C_vt_003ABE7C.h"
#undef SOnlineCell
#undef SOnlineLabel
#undef SOnlineRow
#include "frontend/online/screens_C_vt_003ABE84.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/screens_eatos.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "frontend/online/screens_C_vt_003ABF94.h"
#include "frontend/online/screens_C_vt_003ABF9C.h"
#include "frontend/online/screens_C_vt_003ABFA4.h"
#include "frontend/online/screens_C_vt_003ABFAC.h"
#include "frontend/online/screens_C_vt_003AC08C.h"
#include "frontend/online/screens_C_vt_003AC094.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "frontend/online/screens_C_vt_003AC0F0.h"

// The second instance (g_screenMgr+0x9500) is a class of its own without overrides (see C_vt_003AC084_2 in screenmgr.h).
class COnlineScreen3AC084_2 : public COnlineScreen3AC084
{
};

#define C_vt_003ABDEC   COnlineScreen3ABDEC
#define C_vt_003ABDF4   COnlineScreen3ABDF4
#define C_vt_003ABDFC   COnlineScreen3ABDFC
#define C_vt_003ABE04   COnlineScreen3ABE04
#define C_vt_003ABE14   COnlineScreen3ABE14
#define C_vt_003ABE34   COnlineScreen3ABE34
#define C_vt_003ABE44   COnlineScreen3ABE44
#define C_vt_003ABE54   COnlineScreen3ABE54
#define C_vt_003ABE74   COnlineScreen3ABE74
#define C_vt_003ABE7C   COnlineScreen3ABE7C
#define C_vt_003ABE84   COnlineScreen3ABE84
#define C_vt_003ABE8C   COnlineScreen3ABE8C
#define C_vt_003ABECC   COnlineScreen3ABECC
#define C_vt_003ABF34   CB3OnlineLobbyPage
#define C_vt_003ABF3C   COnlineScreen3ABF3C
#define C_vt_003ABF84   COnlineScreen3ABF84
#define C_vt_003ABF94   COnlineScreen3ABF94
#define C_vt_003ABF9C   COnlineScreen3ABF9C
#define C_vt_003ABFA4   COnlineScreen3ABFA4
#define C_vt_003ABFAC   COnlineScreen3ABFAC
#define C_vt_003AC02C   COnlineScreen3AC02C
#define C_vt_003AC084   COnlineScreen3AC084
#define C_vt_003AC084_2 COnlineScreen3AC084_2
#define C_vt_003AC08C   COnlineScreen3AC08C
#define C_vt_003AC094   COnlineScreen3AC094
#define C_vt_003AC0C0   COnlineScreen3AC0C0
#define C_vt_003AC0F0   COnlineScreen3AC0F0

#endif
