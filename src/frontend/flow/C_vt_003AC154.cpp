// Menu-flow state C_vt_003AC154 (g_menuFlow+0x830) (config/tu_split.csv tu 164, 0x6CC60-0x6D100,
// .CRT$XCU segment 157: headers H1 H2 H3 H5 H4 H6 H7). The online account-creation flow: the EA
// terms-of-service screens (date of birth 0x564350, account form 0x564284, name entry 0x564438).
// The account record that the screens edit sits at +0x18 of the state (EaFormShow/EaDobShow take
// g_menuFlow+0x848).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include <string.h>
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_eatos.h"
#include "frontend/online/screens_C_vt_003ABFAC.h"
#include "audio/musicplayerdata.h"

struct SFlowState154 : CState
{
    int           m_18;                 // +0x18 (set to 1 on entry: SEaAccount's first words)
    int           m_1c;                 // +0x1C
    int           m_20;                 // +0x20 0x7C8
    char          m_name[0x20];         // +0x24 account name
    char          m_password[0x20];     // +0x44
    char          m_email[0x80];        // +0x64
    char          m_country[3];         // +0xE4 e.g. "us"
    char          m_language[3];        // +0xE7 e.g. "en"
    char          m_ea;                 // +0xEA
    char          m_eb;                 // +0xEB
    char          m_ec;                 // +0xEC
    char          m_ed;                 // +0xED
    char          m_pad_ee[2];
    char          m_f0;                 // +0xF0 account was created
    char          m_pad_f1[3];
    int           m_f4;                 // +0xF4 which of the three screens is up
};
typedef char CheckSize_SFlowState154[sizeof(SFlowState154) == 0xF8 ? 1 : -1];

static inline SFlowState154 *View(C_vt_003AC154 *s)
{
    return static_cast<SFlowState154 *>(static_cast<CState *>(s));
}

// The screen slots of g_screenMgr hold the opaque C_vt_* types; these are the account screen views.
#define FORMSCREEN  (reinterpret_cast<COnlineScreen3AC02C *>(&g_screenMgr.m_sAEF4))    // 0x564284
#define DOBSCREEN   (reinterpret_cast<COnlineScreen3ABF3C *>(&g_screenMgr.m_sAFC0))    // 0x564350
#define NAMESCREEN  (reinterpret_cast<COnlineScreen3ABFAC *>(&g_screenMgr.m_sB0A8))    // 0x564438

// FUNCTION: 0x0006cc60
// OnMessage (slot 0, ret 0x10). msg 3 = enter (sets the locale codes from g_language and opens the
// form), msg 5 = a result of the shown screen (b), dispatched on the screen in s->m_f4.
void C_vt_003AC154::OnMessage(int msg, int a, int b, int c)
{
    SFlowState154 *s = View(this);
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (b) {
        case 1:
            switch (s->m_f4) {
            case 0:
                s->m_f4 = 1;
                EaDobShow(DOBSCREEN);
                break;
            case 1:
                s->m_f4 = 3;
                break;
            case 2:
                s->m_f4 = 3;
                break;
            case 3:
                {
                    s->m_f0 = 1;
                    const char *p = s->m_name;
                    char *dst = (char *)&g_menuFlow + 0x648;
                    char ch;
                    do {
                        ch = *p;
                        *dst = ch;
                        p++;
                        dst++;
                    } while (ch != 0);
                    dst = (char *)&g_menuFlow + 0x67A;
                    p = s->m_password;
                    do {
                        ch = *p;
                        *dst = ch;
                        p++;
                        dst++;
                    } while (ch != 0);
                    g_menuFlow.SetState(kState_630, 0);
                }
                break;
            }
            break;

        case 3:
            switch (s->m_f4) {
            case 0:
                g_menuFlow.SetState(kState_630, 0);
                break;
            case 1:
                s->m_f4 = 0;
                EaFormShow(FORMSCREEN, false);
                break;
            case 2:
                s->m_f4 = 0;
                EaFormShow(FORMSCREEN, false);
                break;
            }
            break;

        case 0x19:
            return;

        case 0x22:
            s->m_f4 = 2;
            NAMESCREEN->Activate(true, false);
            break;

        case 0x1B:
            switch (s->m_f4) {
            case 2:
                NAMESCREEN->ConfirmName();
                break;
            case 1:
                DOBSCREEN->Func_90C50();
                break;
            case 0:
                FORMSCREEN->Func_8E8D0();
                break;
            }
            break;

        case 0x1A:
            switch (s->m_f4) {
            case 2:
                NAMESCREEN->CloseCursor();
                break;
            case 1:
                DOBSCREEN->FinishEmail();
                break;
            case 0:
                FORMSCREEN->FinishForm();
                break;
            }
            break;
        }
        break;

    case STATEMSG_ENTER:
        s->m_f4 = 0;
        s->m_f0 = 0;
        s->m_name[0] = 0;
        s->m_password[0] = 0;
        s->m_email[0] = 0;
        switch (g_language) {
        case 0:
            strcpy(s->m_country, "uk");
            strcpy(s->m_language, "en");
            break;
        case 2:
            strcpy(s->m_country, "ja");
            strcpy(s->m_language, "ja");
            break;
        case 3:
            strcpy(s->m_country, "de");
            strcpy(s->m_language, "de");
            break;
        case 4:
            strcpy(s->m_country, "fr");
            strcpy(s->m_language, "fr");
            break;
        case 5:
            strcpy(s->m_country, "es");
            strcpy(s->m_language, "es");
            break;
        case 6:
            strcpy(s->m_country, "it");
            strcpy(s->m_language, "it");
            break;
        case 7:
            strcpy(s->m_country, "ko");
            strcpy(s->m_language, "ko");
            break;
        case 9:
            strcpy(s->m_country, "pt");
            strcpy(s->m_language, "pt");
            break;
        case 10:
            strcpy(s->m_country, "nl");
            strcpy(s->m_language, "nl");
            break;
        case 11:
            strcpy(s->m_country, "sv");
            strcpy(s->m_language, "sv");
            break;
        default:
            strcpy(s->m_country, "us");
            strcpy(s->m_language, "en");
            break;
        }
        s->m_18 = 1;
        s->m_1c = 1;
        s->m_20 = 0x7C8;
        s->m_ea = 0;
        s->m_eb = 0;
        s->m_ec = 1;
        s->m_ed = 0;
        EaFormShow(FORMSCREEN, false);
        break;
    }
}
