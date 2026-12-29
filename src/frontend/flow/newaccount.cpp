// Menu-flow state of making an EA account (CB3OnlineCreateAccountState, g_menuFlow+0x830): the account form (0x564284), the details with
// the date of birth (0x564350) and the entry of the name (0x564438). The account record they edit is at +0x18 of the
// state (g_menuFlow+0x848).
// On the Xbox this state is never entered: "create new account" leaves for the Dashboard (online/signin.cpp). It is also not
// complete: SCREEN_MESSAGE opens no screen, so nothing would send the result that ends it.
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
#include "frontend/online/createaccount.h"
#include "frontend/online/nameentry.h"
#include "audio/musicplayerdata.h"

// g_screenMgr only keeps the room for these screens (CScreenPlace, frontend/screenmgr.h); here they are as their classes.
#define FORMSCREEN  (reinterpret_cast<CB3CreateAccount1MenuPage *>(&g_screenMgr.m_createAccount1Menu))    // 0x564284
#define DOBSCREEN   (reinterpret_cast<CB3CreateAccount2MenuPage *>(&g_screenMgr.m_createAccount2Menu))    // 0x564350
#define NAMESCREEN  (reinterpret_cast<CB3OnlineDupNameMenuPage *>(&g_screenMgr.m_onlineDupNameMenu))    // 0x564438

// FUNCTION: 0x0006cc60
// Entering empties the form, sets the country and language codes from the game's language and opens the first page. A finished
// account's name and password are copied for the sign-in.
void CB3OnlineCreateAccountState::OnMessage(int msg, int a, int b, int c)
{
    CB3OnlineCreateAccountState *s = this;
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (b) {
        case CFrontEndShared::RESULT_DONE:      // on to the next screen
            switch (s->m_screen) {
            case SCREEN_FIRST_PAGE:
                s->m_screen = SCREEN_SECOND_PAGE;
                EaDobShow(DOBSCREEN);
                break;
            case SCREEN_SECOND_PAGE:
                s->m_screen = SCREEN_MESSAGE;
                break;
            case SCREEN_OTHER_NAME:
                s->m_screen = SCREEN_MESSAGE;
                break;
            case SCREEN_MESSAGE:
                // The account is made: sign in with it.
                {
                    s->m_created = 1;
                    const char *src = s->m_name;
                    char *dst = g_menuFlow.m_onlineLoginToLobby.m_name;
                    char ch;
                    do {
                        ch = *src;
                        *dst = ch;
                        src++;
                        dst++;
                    } while (ch != 0);
                    dst = g_menuFlow.m_onlineLoginToLobby.m_password;
                    src = s->m_password;
                    do {
                        ch = *src;
                        *dst = ch;
                        src++;
                        dst++;
                    } while (ch != 0);
                    g_menuFlow.SetState(kMenuStateOnlineLoginToLobby, 0);
                }
                break;
            }
            break;

        case CFrontEndShared::RESULT_BACK:
            switch (s->m_screen) {
            case SCREEN_FIRST_PAGE:
                g_menuFlow.SetState(kMenuStateOnlineLoginToLobby, 0);
                break;
            case SCREEN_SECOND_PAGE:
                s->m_screen = SCREEN_FIRST_PAGE;
                EaFormShow(FORMSCREEN, false);
                break;
            case SCREEN_OTHER_NAME:
                s->m_screen = SCREEN_FIRST_PAGE;
                EaFormShow(FORMSCREEN, false);
                break;
            }
            break;

        case CFrontEndShared::RESULT_OPEN_KEYBOARD:
            return;

        case CFrontEndShared::RESULT_NAME_TAKEN:
            s->m_screen = SCREEN_OTHER_NAME;
            NAMESCREEN->Activate(true, false);
            break;

        case CFrontEndShared::RESULT_KEYBOARD_DONE:
            switch (s->m_screen) {
            case SCREEN_OTHER_NAME:
                NAMESCREEN->ConfirmName();
                break;
            case SCREEN_SECOND_PAGE:
                DOBSCREEN->OnKeyboardDone();
                break;
            case SCREEN_FIRST_PAGE:
                FORMSCREEN->OnKeyboardDone();
                break;
            }
            break;

        case CFrontEndShared::RESULT_KEYBOARD_LEFT:
            switch (s->m_screen) {
            case SCREEN_OTHER_NAME:
                NAMESCREEN->CloseKeyboard();
                break;
            case SCREEN_SECOND_PAGE:
                DOBSCREEN->FinishEmail();
                break;
            case SCREEN_FIRST_PAGE:
                FORMSCREEN->OnKeyboardCancel();
                break;
            }
            break;
        }
        break;

    case STATEMSG_ENTER:
        s->m_screen = SCREEN_FIRST_PAGE;
        s->m_created = 0;
        s->m_name[0] = 0;
        s->m_password[0] = 0;
        s->m_email[0] = 0;
        switch (g_language) {
        case LANGUAGE_ENGLISH_UK:
            strcpy(s->m_country, "uk");
            strcpy(s->m_language, "en");
            break;
        case LANGUAGE_JAPANESE:
            strcpy(s->m_country, "ja");
            strcpy(s->m_language, "ja");
            break;
        case LANGUAGE_GERMAN:
            strcpy(s->m_country, "de");
            strcpy(s->m_language, "de");
            break;
        case LANGUAGE_FRENCH:
            strcpy(s->m_country, "fr");
            strcpy(s->m_language, "fr");
            break;
        case LANGUAGE_SPANISH:
            strcpy(s->m_country, "es");
            strcpy(s->m_language, "es");
            break;
        case LANGUAGE_ITALIAN:
            strcpy(s->m_country, "it");
            strcpy(s->m_language, "it");
            break;
        case LANGUAGE_KOREAN:
            strcpy(s->m_country, "ko");
            strcpy(s->m_language, "ko");
            break;
        case LANGUAGE_PORTUGUESE:
            strcpy(s->m_country, "pt");
            strcpy(s->m_language, "pt");
            break;
        case LANGUAGE_DUTCH:
            strcpy(s->m_country, "nl");
            strcpy(s->m_language, "nl");
            break;
        case LANGUAGE_SWEDISH:
            strcpy(s->m_country, "sv");
            strcpy(s->m_language, "sv");
            break;
        default:
            strcpy(s->m_country, "us");
            strcpy(s->m_language, "en");
            break;
        }
        // The date of birth to start from, 1 January 1992; no mails, a man, the terms not accepted.
        s->m_month = 1;
        s->m_day = 1;
        s->m_year = 1992;
        s->m_contactMe = 0;
        s->m_shareInfo = 0;
        s->m_male = 1;
        s->m_termsAccepted = 0;
        EaFormShow(FORMSCREEN, false);
        break;
    }
}
