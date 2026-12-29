// From the end of a race to the front-end: fills in the request (CFrontEndRequest, g_frontEndRequest) with the result
// screen's texts and rows per game mode, credits the race to the profile and lists what is newly unlocked. It starts with
// OnRaceFinished, near the end.
// g_localFinishedScore, the player's final score, begins with the finishing place, 1 to 6, a short; the texts of the places follow their base,
// which is why `TEXT_TOTAL_POINTS + place` is "1st PLACE" ... Texts from TEXT_NONE on are not shown.
// Also the manager of the front-end's widgets (CWidgetMgr) and their set-up.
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants122(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/raceresults.h"
#include "frontend/fesprite.h"
#include "hud/hudwidget.h"
#include "game/savegame.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "game/eventrequest.h"
#include "frontend/screenmgr.h"
#include "frontend/feheap.h"
#include "frontend/fetext.h"
#include "game/racers.h"
#include "frontend/fecommon.h"
#include "frontend/online/lobbypage.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "gamemodes/onlinemodeglobals.h"
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"           // FindTrackIndex
#include "gamemodes/gamemode.h"
#include "app/racetask.h"
#include "cg1/cgsid.h"
#include "fx/fxtypes.h"
#include "cg1/packedtexture.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"                // g_fileDevice
#include "game/memoryblock.h"
#include "cg1/spheretree.h"               // CPackedTable
#include "app/feloadtask.h"               // FixupTextureTable
#include "frontend/online/gameoptions.h"
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "frontend/randomunlock.h"         // g_feRandom
#include <string.h>
#include <float.h>
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"
#include "profile/records.h"
#include "track/series.h"
#include "game/twoplayerwins.h"

#define g_series (*(CB3ChampionshipChallenge *)&g_game.series)

// ONLY-MATCHING: takes these addresses, so that the compiler reads the globals again after stores through pointers. The
// linker drops the array.
__declspec(selectany) void *volatile g_linkEscapeSession[] = { &g_session, &g_textBank, &g_localFinishState };

#include "app/appstate.h"
#include "frontend/menuflow.h"

#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"
#include "core/vec4init.h"

#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"

#ifndef B3_MVP
CWidgetMgr g_widgetMgr;                 // 0x0054FF30
#else
// Playable test build: g_widgetMgr stays where the original has it (0x54FF30), because it must be 16-aligned: the
// widgets' Inits store CVec4 members with movaps (0xC2360 at +0x4B70). Only the constructor runs here.
#include <new>
static struct SWidgetMgrMvpInit
{
    SWidgetMgrMvpInit() { new (&g_widgetMgr) CWidgetMgr; }
} s_widgetMgrMvpInit;
#endif

// FUNCTION: 0x000603a0 ??0CWidgetMgr@@
// Only installs the member vtables; called from the dynamic initialiser 0x269510.
CWidgetMgr::CWidgetMgr()
{
}

// The widgets' empty virtuals. In the game the linker folded all empty functions into 0x249B0 (one argument) and
// 0x20CD0 (none), so which file they were in is not known.
void CB3PageTextComponent::UpdateFrame(int) {}
void CB3TableComponent::UpdateFrame(int) {}
void CB3ControllerRemovedComponent::Release() {}
void CB3PassCodeComponent::UpdateFrame(int) {}
void CB3BuddyReadMailComponent::UpdateFrame(int) {}
void CB3VListComponent::UpdateFrame(int) {}
void CB3ChatDisplayComponent::UpdateFrame(int) {}
void CB3TipComponent::UpdateFrame(int) {}
void CB3TextComponent::UpdateFrame(int) {}
void CB3HSelectComponent::UpdateFrame(int) {}
void CB3RewardImageComponent::UpdateFrame(int) {}
void CB3MultiplayerWinsComponent::UpdateFrame(int) {}
void CB3ImageRowComponent::UpdateFrame(int) {}
void CB3ProgressComponent::UpdateFrame(int) {}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
// The addresses 0x550E8C, 0x553F44, 0x554948..0x55495C, 0x554968..0x554994, 0x555994..0x5559A4, 0x556094 and 0x55609E have no
// definition here: they are fields of g_widgetMgr's widgets.
// ==== end datadefs ====

// Links a widget into the front-end widget list and gives it `layers` sprite layers (CFeWidget::Register, always
// expanded).
static __forceinline void FeRegisterWidget(CFeWidget *w, int layers)
{
    w->m_active = false;
    w->m_0B = false;
    w->m_layer = (short)g_frontEndShared.m_nextLayer;
    g_frontEndShared.m_nextLayer += layers;
    w->m_next = g_frontEndShared.m_widgets;
    g_frontEndShared.m_widgets = w;
}
void InitFrontEndWidgets(CWidgetMgr *mgr);              // 0x00060570

// FUNCTION: 0x00060570 InitFrontEndWidgets
// Initialises the 45 front-end widgets of g_widgetMgr: each one is linked into g_frontEndShared.m_widgets (0x557A58) with its run of
// sprite layers from g_frontEndShared.m_nextLayer (0x557A54), either by its own Init or inline here, and its handles are cleared.
// Without it every widget has layer 0 and CFrontEndShared::Reset (0x63670) finds no widget to release.
void InitFrontEndWidgets(CWidgetMgr *mgr)
{
    mgr->m_background.Init();
    FeRegisterWidget(&mgr->m_credits, 1);
    mgr->m_satNav.Init();
    CB3GlobeComponent *globe = &mgr->m_globe;
    FeRegisterWidget(globe, 3);
    globe->m_sprite = 0;
    globe->m_strip[0] = 0;
    globe->m_strip[1] = 0;
    globe->m_strip[2] = 0;
    globe->m_strip[3] = 0;
    globe->m_strip[4] = 0;
    globe->m_strip[5] = 0;
    globe->m_strip[6] = 0;
    globe->m_strip[7] = 0;
    globe->m_strip[8] = 0;
    mgr->m_carView.Init();
    CB3EventFinishedComponent *eventFinished = &mgr->m_eventFinished;
    FeRegisterWidget(eventFinished, 1);
    eventFinished->m_headingText = 0;
    eventFinished->m_root = 0;
    eventFinished->m_captionText = 0;
    CB3PromptBarComponent *promptBar = &mgr->m_promptBar;
    FeRegisterWidget(promptBar, 2);
    promptBar->m_upperPanel = 0;
    promptBar->m_upperPanelCopy = 0;
    promptBar->m_lowerPanel = 0;
    promptBar->m_root = 0;
    CB3ChatDisplayComponent *chatDisplay = &mgr->m_chatDisplay;
    FeRegisterWidget(chatDisplay, 2);
    chatDisplay->m_panel = 0;
    chatDisplay->m_tableSprite = 0;
    chatDisplay->m_root = 0;
    mgr->m_carousel.Init();
    CB3HeadingComponent *heading = &mgr->m_heading;
    FeRegisterWidget(heading, 3);
    heading->m_text = 0;
    heading->m_backdrop = 0;
    heading->m_icon = 0;
    heading->m_textNode = 0;
    mgr->m_tabbedDisplay.Init();
    CB3ImageRowComponent *imageRow = &mgr->m_imageRow;
    FeRegisterWidget(imageRow, 1);
    imageRow->m_sprites[0] = 0;
    imageRow->m_sprites[1] = 0;
    imageRow->m_sprites[2] = 0;
    imageRow->m_sprites[3] = 0;
    mgr->m_vSelect.Init();
    mgr->m_scrollVSelect.Init();
    mgr->m_vOptionsSelect.Init();
    FeRegisterWidget(&mgr->m_itemName, 1);
    CB3HelpBarComponent *helpBar = &mgr->m_helpBar;
    FeRegisterWidget(helpBar, 1);
    helpBar->m_sprites[0] = 0;
    helpBar->m_sprites[3] = 0;
    helpBar->m_sprites[1] = 0;
    helpBar->m_sprites[2] = 0;
    helpBar->m_list = 0;
    helpBar->m_texts = 0;
    FeRegisterWidget(&mgr->m_loadingBar, 2);
    CB3VListComponent *vList = &mgr->m_vList;
    vList->m_count = 0;
    vList->m_10 = 0;
    FeRegisterWidget(vList, 1);
    mgr->m_connectionAnimation.Init();
    CB3ProfileMessageBoxComponent *profileMessageBox = &mgr->m_profileMessageBox;
    FeRegisterWidget(profileMessageBox, 2);
    profileMessageBox->m_panel = 0;
    profileMessageBox->m_text = 0;
    CB3TableComponent *table = &mgr->m_table;
    FeRegisterWidget(table, 2);
    table->m_text = 0;
    CB3TableSelectComponent *tableSelect = &mgr->m_tableSelect;
    FeRegisterWidget(tableSelect, 1);
    tableSelect->m_bar = 0;
    CB3BuddyReadMailComponent *buddyReadMail = &mgr->m_buddyReadMail;
    FeRegisterWidget(buddyReadMail, 3);
    buddyReadMail->m_panel = 0;
    CB3BuddyDisplayComponent *buddyDisplay = &mgr->m_buddyDisplay;
    FeRegisterWidget(buddyDisplay, 3);
    buddyDisplay->m_panel = 0;
    buddyDisplay->m_tableSprite = 0;
    CB3TextComponent *text = &mgr->m_text;
    FeRegisterWidget(text, 2);
    text->m_text = 0;
    text->m_panel = 0;
    CB3PageTextComponent *pageText = &mgr->m_pageText;
    pageText->m_text = 0;
    pageText->m_clip = 0;
    FeRegisterWidget(pageText, 2);
    FeRegisterWidget(&mgr->m_scrollBar, 1);
    mgr->m_eventSummary.Init();
    mgr->m_carStats.Init();
    CB3ProgressComponent *progress = &mgr->m_progress;
    FeRegisterWidget(progress, 3);
    progress->m_current = 1;
    progress->m_darkFields[0] = 0;
    progress->m_topLines[0] = 0;
    progress->m_bottomLines[0] = 0;
    progress->m_darkFields[1] = 0;
    progress->m_topLines[1] = 0;
    progress->m_bottomLines[1] = 0;
    progress->m_darkFields[2] = 0;
    progress->m_topLines[2] = 0;
    progress->m_bottomLines[2] = 0;
    mgr->m_postEvent.Init();
    CB3RewardImageComponent *rewardImage = &mgr->m_rewardImage;
    FeRegisterWidget(rewardImage, 2);
    rewardImage->m_text = 0;
    rewardImage->m_image = 0;
    rewardImage->m_milestoneTexts[0] = 0;
    CB3OnScreenKeyboardComponent *keyboard = &mgr->m_onScreenKeyboard;
    FeRegisterWidget(keyboard, 3);
    keyboard->m_panel = 0;
    keyboard->m_tableSprite = 0;
    CB3TitleScreenComponent *titleScreen = &mgr->m_titleScreen;
    FeRegisterWidget(titleScreen, 2);
    titleScreen->m_root = 0;
    titleScreen->m_promptClip = 0;
    titleScreen->m_criterionText = 0;
    titleScreen->m_eaText = 0;
    titleScreen->m_promptText = 0;
    titleScreen->m_bottomTextLeft = 0;
    titleScreen->m_bottomTextRight = 0;
    titleScreen->m_logo = 0;
    FeRegisterWidget(&mgr->m_tip, 2);
    CB3TipComponent *tip = &mgr->m_tip; // must stand here, after the call
    tip->m_lines.first = 0;
    tip->m_pairs[0].first = 0;
    tip->m_pairs[0].second = 0;
    tip->m_lines.second = 0;
    tip->m_pairs[1].first = 0;
    tip->m_pairs[1].second = 0;
    tip->m_title = 0;
    tip->m_bar = 0;
    tip->m_cap = 0;
    CB3ReplaySymbolComponent *replaySymbol = &mgr->m_replaySymbol;
    FeRegisterWidget(replaySymbol, 2);
    replaySymbol->m_circle = 0;
    replaySymbol->m_letter = 0;
    replaySymbol->m_topBar = 0;
    replaySymbol->m_bottomBar = 0;
    mgr->m_prompts.Init();
    FeRegisterWidget(&mgr->m_aftermath, 2);
    FeRegisterWidget(&mgr->m_multiplayerWins, 1);
    FeRegisterWidget(&mgr->m_awardText, 2);
    CB3HSelectComponent *hSelect = &mgr->m_hSelect;
    FeRegisterWidget(hSelect, 1);
    hSelect->m_left = 0;
    hSelect->m_right = 0;
    hSelect->m_name = 0;
    CB3PassCodeComponent *passCode = &mgr->m_passCode;
    FeRegisterWidget(passCode, 2);
    passCode->m_panel = 0;
    CB3MessageBoxComponent *messageBox = &mgr->m_messageBox;
    FeRegisterWidget(messageBox, 2);
    messageBox->m_panel = 0;
    messageBox->m_text = 0;
    mgr->m_controllerRemoved.Init();
}

// FUNCTION: 0x00060dc0
// The results of one turn of a crash party: which round of how many it was, whose turn, whether the round and the whole game
// are over, and which rows and titles that needs ("ROUND 1 OF 3 STANDINGS" or "FINAL STANDINGS").
void FillCrashPartyResults(CFrontEndRequest *block)
{
    block->m_canReplay = true;
    if (block->m_online) {
        CB3StageLogic *mode = g_game.current->mode;
        block->m_round = (signed char)mode->GetNumRoundsPlayed();
        signed char total = (signed char)g_game.current->GetNumLaps();
        block->m_numRounds = total;
        block->m_roundOver = true;
        block->m_moreRounds = block->m_round < total;
    } else {
        if (g_game.crashTournament.IsLastTurn()) {
            block->m_roundOver = true;
            block->m_moreRounds = g_game.crashTournament.current[0] + 1 < g_game.crashTournament.count[0];
        } else {
            block->m_moreRounds = true;
        }
        block->m_round = g_game.crashTournament.current[0] + 1;
        block->m_numRounds = g_game.crashTournament.count[0];
        block->m_player = g_game.crashTournament.current[1];
    }
    block->m_statsTextId = TEXT_ROUND_RESULTS;
    block->m_statRows = STATROW_VEHICLE_DAMAGE | STATROW_CASH_BONUSES | STATROW_MULTIPLIER;
    block->m_resultTextId = TEXT_FINAL_STANDINGS + (block->m_moreRounds ? TEXT_ROUND_STANDINGS - TEXT_FINAL_STANDINGS : 0);
    if (block->m_teams) {
        // The turns are counted by team here; m_player becomes the first player of the team.
        unsigned char doubled = block->m_player;
        doubled <<= 1;
        block->m_statRows = STATROW_VEHICLE_DAMAGE | STATROW_CASH_BONUSES | STATROW_MULTIPLIER | STATROW_COMBINED_CASH;
        block->m_player = doubled;
    } else {
        block->m_statRows = STATROW_VEHICLE_DAMAGE | STATROW_CASH_BONUSES | STATROW_MULTIPLIER | STATROW_CRASH_CASH;
    }
    if (block->m_moreRounds || !block->m_roundOver)
        block->m_promptRows = 0;
}

// FUNCTION: 0x00060ee0
// A crash event for one player: the rows, and in the World Tour the heading and the medal by the player's crash medal.
void FillCrashResults(CFrontEndRequest *block)
{
    block->m_canReplay = true;
    block->m_recordRows = RECORDROW_CRASH_CASH;
    block->m_statRows = STATROW_CARS_CRASHED;
    block->m_statsTextId = TEXT_CRASH_RESULTS;
    if (block->m_inSeries) {
        switch (g_raceState.racerPool[0].progress.finalScore.crashMedal) {
        case MEDAL_BRONZE:
            block->m_headingStyle = REQUESTHEADING_BRONZE;
            block->m_medal = REQUESTMEDAL_BRONZE;
            break;
        case MEDAL_SILVER:
            block->m_headingStyle = REQUESTHEADING_SILVER;
            block->m_medal = REQUESTMEDAL_SILVER;
            break;
        case MEDAL_GOLD:
            block->m_headingStyle = REQUESTHEADING_GOLD;
            block->m_medal = REQUESTMEDAL_GOLD;
            break;
        default:
            block->m_headingStyle = REQUESTHEADING_PLAIN;
            break;
        }
    }
}

// FUNCTION: 0x00060f60
// A crash event of two players. Against each other: who won (m_wins, added to the two sides' win counters) and the title won,
// lost or draw; online the title waits for the other's result (FillOnlineTeamResult). As a team: only the rows.
void FillTwoPlayerCrashResults(CFrontEndRequest *block)
{
    CRacerEndBlock *opponentResult = 0;
    block->m_statRows = STATROW_VEHICLE_DAMAGE | STATROW_CASH_BONUSES | STATROW_MULTIPLIER;
    if (block->m_online) {
        int otherId = -1;               // the local player has no entry in m_players
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            if (g_netSession.m_players[i])
                otherId = g_netSession.m_players[i]->id;
        }
        int slot = 0;                   // the other player's, not used
        for (; slot < g_netSession.m_numResults; slot++) {
            if (otherId == g_netSession.m_results[slot].id)
                break;
        }
        if (block->m_teams)
            block->m_statRows = STATROW_VEHICLE_DAMAGE | STATROW_CASH_BONUSES | STATROW_MULTIPLIER | STATROW_COMBINED_CASH;
    } else {
        opponentResult = &g_raceState.racerPool[1].progress.finalScore;
        if (!block->m_teams) {
            int myScore = g_localCrashScore;
            int theirScore = g_raceState.racerPool[1].progress.finalScore.crashTotal;
            if (myScore > theirScore) {
                block->m_wins[0] = 1;
                block->m_wins[1] = 0;
            } else if (myScore < theirScore) {
                block->m_wins[0] = 0;
                block->m_wins[1] = 1;
            } else {
                block->m_wins[0] = 1;
                block->m_wins[1] = 1;
            }
            g_twoPlayerWins[0] += block->m_wins[0];
            g_twoPlayerWins[1] += block->m_wins[1];
        }
        if (block->m_teams)
            block->m_recordRows = RECORDROW_COMBINED_CASH;
    }
    block->m_canReplay = true;
    if (block->m_teams) {
        block->m_statsTextId = TEXT_TEAM_CRUSH_RESULTS;
        return;
    }
    block->m_statsTextId = TEXT_DOUBLE_IMPACT_RESULTS;
    if (block->m_online) {
        if (!block->m_moreRounds) {
            block->m_titleStyle = HEADING_WINNER_LATER;
            FillOnlineTeamResult(block);
        }
    } else {
        int theirScore = opponentResult->crashTotal;
        if (g_localCrashScore > theirScore)
            block->m_titleStyle = HEADING_PLAYER1_WINS;
        else
            block->m_titleStyle = (g_localCrashScore < theirScore) ? HEADING_PLAYER2_WINS : HEADING_DRAW;
    }
    int flags = block->m_statRows;
    block->m_statRows = flags | STATROW_CRASH_CASH;
}

// FUNCTION: 0x000610d0
// The results of a burning lap: in the World Tour (m_inSeries) the heading, the caption and the medal follow the medal won
// with the lap time; in a single event they say whether the best lap beats the last of the track's five records, so that it
// comes into the list.
void FillLapResults(CFrontEndRequest *screen)
{
    screen->m_recordRows = RECORDROW_BEST_LAP | RECORDROW_DRIFT | RECORDROW_ONCOMING;
    screen->m_statRows = STATROW_POINTS;
    screen->m_pointRows[0] = false;
    screen->m_pointRows[1] = false;
    int headingId;
    int captionId;
    if (screen->m_inSeries) {
        screen->m_statsTextId = TEXT_BURNING_LAP_RESULTS;
        switch (g_raceState.racerPool[0].progress.finalScore.lapTimeMedal) {
        default:
            headingId = TEXT_DID_NOT_QUALIFY_343;
            captionId = TEXT_NO_MEDAL;
            screen->m_headingStyle = REQUESTHEADING_PLAIN;
            break;
        case MEDAL_GOLD:
            headingId = TEXT_CONGRATULATIONS_340;
            captionId = TEXT_WON_GOLD;
            screen->m_headingStyle = REQUESTHEADING_GOLD;
            screen->m_medal = REQUESTMEDAL_GOLD;
            break;
        case MEDAL_SILVER:
            headingId = TEXT_GREAT_341;
            captionId = TEXT_WON_SILVER;
            screen->m_headingStyle = REQUESTHEADING_SILVER;
            screen->m_medal = REQUESTMEDAL_SILVER;
            break;
        case MEDAL_BRONZE:
            headingId = TEXT_NICE_WORK_342;
            captionId = TEXT_WON_BRONZE;
            screen->m_headingStyle = REQUESTHEADING_BRONZE;
            screen->m_medal = REQUESTMEDAL_BRONZE;
            break;
        }
    } else {
        float timeToBeat = FLT_MAX;
        screen->m_statsTextId = TEXT_TIME_ATTACK_RESULTS;
        CgsID track = *(CgsID *)&g_raceState.trackIdLo;
        STrackRecords *trackRecord = &((SRecords *)&g_progress)->tracks[FindTrackIndex(track)];
        if (trackRecord)
            timeToBeat = *(float *)&trackRecord->tables[RECORDTABLE_LAP_TIME].rows[4].value;
        if (timeToBeat > g_raceState.racerPool[0].progress.finalScore.bestLapTime) {
            headingId = TEXT_CONGRATULATIONS_346;
            captionId = TEXT_NEW_LAP_RECORD;
            screen->m_headingStyle = REQUESTHEADING_GOLD;
        } else {
            headingId = TEXT_UNLUCKY_347;
            captionId = TEXT_NO_NEW_LAP_RECORD;
            screen->m_headingStyle = REQUESTHEADING_PLAIN;
        }
    }
    screen->m_heading = g_textBank->strings[headingId];
    if (captionId < TEXT_NONE)
        screen->m_caption = g_textBank->strings[captionId];
}

// A finishing place in a race. (The place in a Grand Prix counts from 0 below.)
enum { PLACE_1ST = 1, PLACE_2ND = 2, PLACE_3RD = 3 };

// FUNCTION: 0x000611f0
// The results of one race of a Grand Prix: the place and the points it brought. After the last race also the place in the
// whole Grand Prix and its medal.
void FillGrandPrixResults(CFrontEndRequest *block)
{
    block->m_roundOver = true;
    block->m_round = (signed char)g_series.m_stage + 1;
    int stageCount = g_series.m_info->numStages;
    block->m_numRounds = stageCount;
    block->m_moreRounds = block->m_round < block->m_numRounds;
    block->m_recordRows = RECORDROW_BEST_LAP | RECORDROW_DRIFT | RECORDROW_ONCOMING;
    int headingId;
    if (*(short *)&g_localFinishedScore == 6) {
        headingId = TEXT_UNLUCKY;
        block->m_headingStyle = REQUESTHEADING_PLAIN;
    } else {
        headingId = TEXT_CONGRATULATIONS_34A;
        block->m_headingStyle = REQUESTHEADING_GOLD;
    }
    int place = *(short *)&g_localFinishedScore;
    int titleId = g_localFinishState;
    int captionId = place + TEXT_NICE_WORK_34E;
    if (titleId == FINISH_OUT)
        titleId = TEXT_TIMED_OUT;
    else
        titleId = place + TEXT_TOTAL_POINTS;
    if (block->m_moreRounds) {
        block->m_promptRows = PROMPTROW_CONTINUE | PROMPTROW_RETRY | PROMPTROW_RESTART | PROMPTROW_QUIT;
        block->m_statsTextId = TEXT_RACE_N_OF_M;
    } else {
        int racerCount = g_raceState.numRacers;
        int seriesPlace = 0;
        block->m_statsTextId = TEXT_GP_RESULTS;
        block->m_resultTextId = TEXT_FINAL_STANDINGS;
        block->m_promptRows = PROMPTROW_CONTINUE;
        block->m_statRows = STATROW_POINTS | STATROW_TAKEDOWNS;
        for (; seriesPlace < racerCount; seriesPlace++) {
            if (!g_series.m_order[seriesPlace])     // racer 0 is the player
                break;
        }
        switch (seriesPlace) {
        case PLACE_1ST - 1:
            block->m_seriesMedal = REQUESTMEDAL_GOLD;
            break;
        case PLACE_2ND - 1:
            block->m_seriesMedal = REQUESTMEDAL_SILVER;
            break;
        case PLACE_3RD - 1:
            block->m_seriesMedal = REQUESTMEDAL_BRONZE;
            break;
        default:
            block->m_seriesMedal = REQUESTMEDAL_NONE;
            break;
        }
        block->m_placeTextId = seriesPlace + TEXT_1ST_PLACE;
        block->m_titleStyle = HEADING_MEDAL_LATER;
    }
    if (titleId < TEXT_NONE)
        block->m_title = g_textBank->strings[titleId];
    if (headingId < TEXT_NONE)
        block->m_heading = g_textBank->strings[headingId];
    if (captionId < TEXT_NONE)
        block->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x00061370
// The results of a Face-Off, a race with only a winner and a loser: they depend on the
// finishing place (g_localFinishedScore's first word). Must stay a switch, although it has one case.
void FillFaceOffResults(CFrontEndRequest *block)
{
    block->m_recordRows = RECORDROW_BEST_LAP | RECORDROW_DRIFT | RECORDROW_ONCOMING;
    block->m_statRows = STATROW_POINTS | STATROW_TAKEDOWNS;
    block->m_statsTextId = TEXT_FACE_OFF_RESULTS;
    SRaceSetupData *setup = &g_session->setup;
    if (setup)
        block->m_carColour = (char)setup->colours[2];
    int titleId, headingId, captionId;
    switch (*(short *)&g_localFinishedScore) {
    case PLACE_1ST:
        titleId = TEXT_YOU_WON_FACE_OFF; headingId = TEXT_CONGRATULATIONS_FACE_OFF; captionId = TEXT_CAPTION_WON_FACE_OFF;
        block->m_headingStyle = REQUESTHEADING_GOLD;
        block->m_medal = REQUESTMEDAL_GOLD;
        break;
    default:
        titleId = TEXT_YOU_LOST_FACE_OFF; headingId = TEXT_UNLUCKY_FACE_OFF; captionId = TEXT_CAPTION_LOST_FACE_OFF;
        block->m_headingStyle = REQUESTHEADING_PLAIN;
        break;
    }
    block->m_title = g_textBank->strings[titleId];
    if (headingId < TEXT_NONE)
        block->m_heading = g_textBank->strings[headingId];
    if (captionId < TEXT_NONE)
        block->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x00061420
// The results of a normal race, also online: the title, heading, caption and medal by how it ended (g_localFinishState:
// time up or retired) or by the finishing place in g_localFinishedScore.
void FillRaceResults(CFrontEndRequest *block)
{
    block->m_recordRows = RECORDROW_BEST_LAP | RECORDROW_DRIFT | RECORDROW_ONCOMING;
    block->m_statRows = STATROW_POINTS | STATROW_TAKEDOWNS;
    block->m_statsTextId = TEXT_RACE_RESULTS;
    int titleId;
    int headingId;
    int captionId;
    if (g_localFinishState == FINISH_OUT) {
        headingId = TEXT_TIMED_OUT;
        block->m_medal = REQUESTMEDAL_NONE;
        captionId = TEXT_NO_MEDAL;
        block->m_headingStyle = REQUESTHEADING_PLAIN;
        titleId = headingId;
    } else if (g_localFinishState == FINISH_RETIRED) {
        headingId = TEXT_RETIRED;
        block->m_medal = REQUESTMEDAL_NONE;
        captionId = TEXT_NO_MEDAL;
        block->m_headingStyle = REQUESTHEADING_PLAIN;
        titleId = headingId;
    } else {
        short place = *(short *)&g_localFinishedScore;
        switch (place) {
        case PLACE_1ST:
            headingId = TEXT_CONGRATULATIONS_ROAD_RAGE;
            captionId = TEXT_WON_GOLD;
            block->m_headingStyle = REQUESTHEADING_GOLD;
            block->m_medal = REQUESTMEDAL_GOLD;
            break;
        case PLACE_2ND:
            headingId = TEXT_GREAT_ROAD_RAGE;
            captionId = TEXT_WON_SILVER;
            block->m_headingStyle = REQUESTHEADING_SILVER;
            block->m_medal = REQUESTMEDAL_SILVER;
            break;
        case PLACE_3RD:
            headingId = TEXT_NICE_WORK_ROAD_RAGE;
            captionId = TEXT_WON_BRONZE;
            block->m_headingStyle = REQUESTHEADING_BRONZE;
            block->m_medal = REQUESTMEDAL_BRONZE;
            break;
        default:
            headingId = TEXT_UNLUCKY;
            captionId = TEXT_NO_MEDAL;
            block->m_headingStyle = REQUESTHEADING_PLAIN;
            break;
        }
        if (!block->m_inSeries) {
            block->m_medal = REQUESTMEDAL_NONE;
            captionId = *(short *)&g_localFinishedScore + TEXT_NO_MEDAL;
        }
        titleId = *(short *)&g_localFinishedScore + TEXT_TOTAL_POINTS;
        if (titleId >= TEXT_NONE)
            goto skipTitle;
    }
    block->m_title = g_textBank->strings[titleId];
skipTitle:
    if (headingId < TEXT_NONE)
        block->m_heading = g_textBank->strings[headingId];
    if (captionId < TEXT_NONE)
        block->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x00061570
// The name of the racer with the smallest race time among those who have crossed the line themselves (playerFinished; the
// pursuers of an online Road Rage never have it); racers[0]'s when there is none.
void *FindWinnerName()
{
    CRacer *found = g_raceState.racers[0];
    float best = 3.4028235e+38f;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *racer = g_raceState.racers[i];
        const CRacerEndBlock &score = racer->progress.finalScore;
        if (score.finishReason != FINISH_NONE && score.playerFinished && best > score.time) {
            best = score.time;
            found = racer;
        }
    }
    return found->progress.name;
}

// The body of FormatWithText (0x62B00) for a plain text pointer: expands `fmt` with `text` (an empty string when null).
static __forceinline void FormatCaption(const UTF16 *text, const UTF16 *fmt, UTF16 *dst)
{
    struct { UTF16 empty[0x1E]; const UTF16 *str; } arg;
    arg.empty[0] = 0;
    arg.str = text;
    WStrFormat(dst, fmt, arg.str ? arg.str : arg.empty, 0, 0, 0);
}

// FUNCTION: 0x000615d0
// The results of an online Road Rage, the blue team (the runners) against the red (the pursuers, whose `isPursuer` is true in
// this mode): the three texts and the heading's style by how the race ended for the local player (g_localFinishState) and
// whether it is over for all runners; the heading "%1 FINISHED" is filled in with a racer's name.
// Each arm at the end must call FormatCaption itself.
void FillOnlineRoadRageResults(CFrontEndRequest *block)
{
    block->m_recordRows = RECORDROW_TAKEDOWNS | RECORDROW_DRIFT | RECORDROW_ONCOMING;
    block->m_statRows = STATROW_POINTS | STATROW_TAKEDOWNS;
    bool redWins = false;
    bool ownName = false;
    int titleId, headingId, captionId;
    // The time was up, or the player has given up.
    if (g_localFinishState == FINISH_OUT) {
        headingId = TEXT_TIMED_OUT;
        block->m_medal = REQUESTMEDAL_NONE;
        captionId = TEXT_NONE;
        block->m_headingStyle = REQUESTHEADING_PLAIN;
        titleId = headingId;
    } else if (g_localFinishState == FINISH_RETIRED) {
        headingId = TEXT_RETIRED;
        block->m_medal = REQUESTMEDAL_NONE;
        captionId = TEXT_NO_MEDAL;
        block->m_headingStyle = REQUESTHEADING_PLAIN;
        titleId = headingId;
    } else {
        bool allDone = true;            // no runner still races
        {
            int i = 0;
            while (i < g_raceState.numRacers) {
                CRacer *racer = g_raceState.racers[i];
                if (!racer->progress.isPursuer) {
                    if (racer->progress.finalScore.finishReason == FINISH_NONE) {
                        allDone = false;
                    }
                }
                i++;
            }
        }
        // A pursuer at the end of the course, or a runner who is wrecked while others still race: no winner is named. Otherwise
        // the side that has won.
        if ((g_localFinishState == FINISH_FINISHED) && g_raceState.racerPool[0].progress.finalScore.isPursuer) {
            block->m_headingStyle = REQUESTHEADING_PLAIN;
            titleId = TEXT_RESULTS;
            headingId = TEXT_PLAYER_FINISHED;
            captionId = TEXT_NONE;
            ownName = true;
        } else if (!(g_localFinishState == FINISH_LOST && !g_raceState.racerPool[0].progress.finalScore.isPursuer && !allDone)) {
            switch (g_localFinishState) {
            case FINISH_FINISHED :
                redWins = false;
                break;
            case FINISH_LOST :
                redWins = !g_raceState.racerPool[0].progress.finalScore.isPursuer;
                break;
            case FINISH_WON :
                redWins = g_raceState.racerPool[0].progress.finalScore.isPursuer;
                break;
            }
            if (g_raceState.racerPool[0].progress.finalScore.isPursuer != redWins) {
                titleId = TEXT_YOU_LOST;
                block->m_headingStyle = REQUESTHEADING_PLAIN;
            } else {
                titleId = TEXT_YOU_WON;
                block->m_headingStyle = REQUESTHEADING_GOLD;
            }
            if (redWins) {
                headingId = TEXT_BLUE_TEAM_ELIMINATED;
                captionId = TEXT_RED_TEAM_WIN;
            } else {
                headingId = TEXT_PLAYER_FINISHED;
                captionId = TEXT_BLUE_TEAM_WIN;
            }
        } else {
            block->m_headingStyle = REQUESTHEADING_PLAIN;
            titleId = TEXT_RESULTS;
            headingId = TEXT_YOU_WERE_ELIMINATED;
            captionId = TEXT_NONE;
            ownName = true;
        }
    }
    // The texts of these numbers.
    if (titleId < TEXT_NONE) {
        block->m_title = g_textBank->strings[titleId];
    }
    if (headingId < TEXT_NONE) {
        block->m_heading = g_textBank->strings[headingId];
    }
    if (TEXT_NONE > captionId) {
        block->m_caption = g_textBank->strings[captionId];
    }
    if (headingId == TEXT_PLAYER_FINISHED) {
        if (ownName)
            FormatCaption(g_raceState.racerPool[0].progress.name, block->m_heading, block->m_headingText);
        else
            FormatCaption((const UTF16 *) FindWinnerName(), block->m_heading, block->m_headingText);
        block->m_heading = block->m_headingText;
    }
}

// FUNCTION: 0x000617d0
// The results of a Road Rage for one player: the title by how it ended (g_localFinishState), "TOTALED!", "NICE WORK!" or "OUT
// OF TIME!"; then in the World Tour (m_inSeries) heading, caption and medal by the medal won, in a single event by whether
// the takedowns beat the last of the track's five records.
void FillRoadRageResults(CFrontEndRequest *block)
{
    block->m_recordRows = RECORDROW_TAKEDOWNS;
    block->m_statRows = STATROW_POINTS | STATROW_TAKEDOWNS;
    block->m_statsTextId = TEXT_ROAD_RAGE_RESULTS;
    block->m_pointRows[1] = false;
    block->m_pointRows[2] = false;
    block->m_pointRows[3] = false;
    int titleId;
    switch (g_localFinishState) {
    case FINISH_LOST:
    case FINISH_WON:
        titleId = TEXT_TOTALED;
        break;
    case FINISH_FINISHED:
        titleId = TEXT_NICE_WORK_ROAD_RAGE;
        break;
    default:
        titleId = TEXT_OUT_OF_TIME;
        break;
    }
    int headingId;
    int captionId;
    // World Tour: the medal. Single event: a new record of takedowns, or none.
    if (block->m_inSeries) {
        switch (g_raceState.racerPool[0].progress.finalScore.takedownMedal) {
        case MEDAL_BRONZE:
            headingId = TEXT_NICE_WORK_334;
            captionId = TEXT_WON_BRONZE;
            block->m_headingStyle = REQUESTHEADING_BRONZE;
            block->m_medal = REQUESTMEDAL_BRONZE;
            break;
        case MEDAL_SILVER:
            headingId = TEXT_GREAT_333;
            captionId = TEXT_WON_SILVER;
            block->m_headingStyle = REQUESTHEADING_SILVER;
            block->m_medal = REQUESTMEDAL_SILVER;
            break;
        case MEDAL_GOLD:
            headingId = TEXT_CONGRATULATIONS_332;
            captionId = TEXT_WON_GOLD;
            block->m_headingStyle = REQUESTHEADING_GOLD;
            block->m_medal = REQUESTMEDAL_GOLD;
            break;
        default:
            headingId = TEXT_DID_NOT_QUALIFY_335;
            captionId = TEXT_NO_MEDAL;
            block->m_headingStyle = REQUESTHEADING_PLAIN;
            break;
        }
    } else {
        int takedownsToBeat = 0x7FFFFFFF;
        CgsID track = *(CgsID *)&g_raceState.trackIdLo;
        STrackRecords *record = &((SRecords *)&g_progress)->tracks[FindTrackIndex(track)];
        if (record)
            takedownsToBeat = record->tables[RECORDTABLE_TAKEDOWNS].rows[4].value;
        if (g_raceState.racerPool[0].progress.finalScore.takedowns > takedownsToBeat) {
            headingId = TEXT_CONGRATULATIONS_337;
            captionId = TEXT_NEW_TAKEDOWN_RECORD;
            block->m_headingStyle = REQUESTHEADING_GOLD;
        } else {
            headingId = TEXT_UNLUCKY_338;
            captionId = TEXT_NO_NEW_TAKEDOWN_RECORD;
            block->m_headingStyle = REQUESTHEADING_PLAIN;
        }
    }
    if (titleId < TEXT_NONE)
        block->m_title = g_textBank->strings[titleId];
    if (headingId < TEXT_NONE)
        block->m_heading = g_textBank->strings[headingId];
    if (captionId < TEXT_NONE)
        block->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x00061930
// The results of an Eliminator: the place (racers put out earlier are further down; 1 for who was never put out) picks the
// medal and the three texts, "CONGRATULATIONS!" for the winner and "ELIMINATED!" for the others.
void FillEliminatorResults(CFrontEndRequest *block)
{
    block->m_recordRows = RECORDROW_BEST_LAP | RECORDROW_DRIFT | RECORDROW_ONCOMING;
    block->m_statRows = STATROW_POINTS | STATROW_TAKEDOWNS;
    block->m_statsTextId = TEXT_ELIMINATOR_RESULTS;
    short place = g_raceState.racerPool[0].progress.finalScore.eliminationOrder;
    int rank = 1;
    if (place != -1)
        rank = g_raceState.numRacers - place + 1;
    int headingId, captionId;
    switch (rank) {
    case PLACE_1ST:
        headingId = TEXT_CONGRATULATIONS_ELIMINATOR;
        captionId = TEXT_WON_GOLD;
        block->m_headingStyle = REQUESTHEADING_GOLD;
        block->m_medal = REQUESTMEDAL_GOLD;
        break;
    case PLACE_2ND:
        headingId = TEXT_YOU_ARE_ELIMINATED;
        captionId = TEXT_WON_SILVER;
        block->m_headingStyle = REQUESTHEADING_SILVER;
        block->m_medal = REQUESTMEDAL_SILVER;
        break;
    case PLACE_3RD:
        headingId = TEXT_YOU_ARE_ELIMINATED;
        captionId = TEXT_WON_BRONZE;
        block->m_headingStyle = REQUESTHEADING_BRONZE;
        block->m_medal = REQUESTMEDAL_BRONZE;
        break;
    default:
        headingId = TEXT_YOU_ARE_ELIMINATED;
        captionId = TEXT_NO_MEDAL;
        block->m_headingStyle = REQUESTHEADING_PLAIN;
        break;
    }
    int titleId = rank + TEXT_TOTAL_POINTS;
    if (titleId < TEXT_NONE)
        block->m_title = g_textBank->strings[titleId];
    if (headingId < TEXT_NONE)
        block->m_heading = g_textBank->strings[headingId];
    if (captionId < TEXT_NONE)
        block->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x00061a20
// The results of a race of two players on one console: the better (lower) place wins.
void FillTwoPlayerRaceResults(CFrontEndRequest *block)
{
    block->m_recordRows = RECORDROW_BEST_LAP | RECORDROW_DRIFT | RECORDROW_ONCOMING;
    block->m_statRows = STATROW_POSITION | STATROW_TIME | STATROW_TAKEDOWNS;
    block->m_statsTextId = TEXT_RACE_RESULTS;
    // ONLY-MATCHING: volatile keeps the 16-bit loads
    MATCH_VOLATILE short *rank1 = &g_raceState.racerPool[0].progress.finalScore.rank;
    MATCH_VOLATILE short *rank2 = &g_raceState.racerPool[1].progress.finalScore.rank;
    short place1 = *rank1, place2 = *rank2;
    if (place1 < place2) {
        block->m_wins[0] = 1;
        block->m_titleStyle = HEADING_PLAYER1_WINS;
    } else if (place1 > place2) {
        block->m_wins[1] = 1;
        block->m_titleStyle = HEADING_PLAYER2_WINS;
    } else {
        block->m_wins[0] = 1;
        block->m_wins[1] = 1;
        block->m_titleStyle = HEADING_DRAW;
    }
    g_twoPlayerWins[0] += block->m_wins[0];
    g_twoPlayerWins[1] += block->m_wins[1];
}

// FUNCTION: 0x00061aa0
// The results of a Road Rage of two players: a side has won when its race ended with FINISH_WON.
void FillTwoPlayerRoadRageResults(CFrontEndRequest *block)
{
    block->m_recordRows = RECORDROW_DRIFT | RECORDROW_ONCOMING;
    block->m_statRows = STATROW_TAKEDOWNS;
    block->m_statsTextId = TEXT_ROAD_RAGE_RESULTS;
    if (g_raceState.racerPool[0].progress.finalScore.finishReason == FINISH_WON)
        block->m_wins[0] = 1;
    if (g_raceState.racerPool[1].progress.finalScore.finishReason == FINISH_WON)
        block->m_wins[1] = 1;
    if (block->m_wins[0] == block->m_wins[1])
        block->m_titleStyle = HEADING_DRAW;
    else
        block->m_titleStyle = (block->m_wins[1] < block->m_wins[0]) ? HEADING_PLAYER1_WINS : HEADING_PLAYER2_WINS;
    g_twoPlayerWins[0] += block->m_wins[0];
    g_twoPlayerWins[1] += block->m_wins[1];
}

// FUNCTION: 0x00061b20
// Resets the request to its start-up values.
void ResetFrontEndRequest(CFrontEndRequest *request)
{
    request->m_title = 0;
    request->m_heading = 0;
    request->m_caption = 0;
    request->m_headingStyle = REQUESTHEADING_PLAIN;
    request->m_resultTextId = TEXT_STANDINGS;
    request->m_statsTextId = TEXT_RESULTS;
    request->m_placeTextId = TEXT_NO_GP_POINTS;
    request->m_recordRows = 0;
    request->m_statRows = 0;
    request->m_promptRows = 0;
    request->m_medal = REQUESTMEDAL_NONE;
    request->m_seriesMedal = REQUESTMEDAL_NONE;
    request->m_recordResult = RECORDSKIND_NONE;
    request->m_inSeries = false;
    request->m_grandPrix = false;
    request->m_moreRounds = false;
    request->m_onlinePending = false;
    request->m_canReplay = false;
    request->m_twoPlayers = false;
    request->m_online = false;
    request->m_crashParty = false;
    request->m_crashEvent = false;
    request->m_teams = false;
    request->m_roundOver = false;
    request->m_round = 1;
    request->m_numRounds = 1;
    request->m_player = 0;
    request->m_numNewEvents = 0;
    request->m_titleStyle = HEADING_PLAIN;
    request->m_carColour = 0;
    *(short *)request->m_wins = 0;                      // the two and the four below in one store each, as the game
    *(int *)request->m_pointRows = 0x01010101;
    request->m_regionMovie = -1;
    request->m_creditPending = false;
}

// FUNCTION: 0x00061bf0
// Empties the lists of what was won, once the award screens have shown them (m_awardsShown, +0x39D), and the totals of a match
// of several races, and notes the profile's counts as they are before the next race.
void ResetAwardState(CFrontEndRequest *request)
{
    if (!request->m_awardsShown)
        return;
    SProfileRecord *profile = g_profile;
    int *entry = request->m_prevTotals;             // [-7] = the same entry of m_totals
    for (char count = 4; count; count--, entry++) {
        entry[-7] = 0;
        entry[0] = 0;
    }
    entry = request->m_prevTotals + 4;
    for (char count = 3; count; count--, entry++) {
        entry[-7] = 0;
        entry[0] = 0;
    }
    request->m_vehicleDamage = 0;
    request->m_cashBonuses = 0;
    if (profile == 0) {
        request->m_prevPoints = 0;
        request->m_prevTakedowns = 0;
        request->m_prevCrashTotal = 0;
    } else {
        request->m_prevPoints = profile->burnoutPoints;
        request->m_prevTakedowns = profile->onlineTakedowns + g_calculatedData.m_offlineTakedowns;
        request->m_prevCrashTotal = profile->crashDamage;
    }
    request->m_newTargets[0] = -1;
    request->m_newTargetGroups[0] = -1;
    request->m_newSignatures[0] = -1;
    request->m_newSpecialEvents[0] = -1;
    request->m_newSpecialGolds[0] = -1;
    request->m_newCars[0] = -1;
    request->m_newHeadlines[0] = -1;
    request->m_newSeries[0] = -1;
    request->m_newVideos[0] = -1;
    request->m_crashFactor = CRASHFACTOR_NONE;
    request->m_totalsRound = 1;
    request->m_countsForProfile = false;
    request->m_newRecord = false;
    request->m_onlineRaceDone = false;
    request->m_onlineCrashDone = false;
    request->m_awardsShown = false;
    for (int slot = 0; slot < 12; slot++) {
        request->m_count[slot] = 1;
        request->m_used[slot] = 1;
    }
}

// FUNCTION: 0x00061cf0
// Takes the player's score into the request. After a crash event (`isCrashEvent`): the damage, the cash bonuses and the factor of
// the multipliers picked up. After a race: adds the points and takedowns to the totals of the rounds so far.
void UpdateResultTotals(bool isCrashEvent, CFrontEndRequest *block)
{
    if (isCrashEvent) {
        unsigned char flags = g_raceState.racerPool[0].progress.finalScore.crashPickups;
        int factor;
        if (CRASHPICKUP_HALF & flags) {
            factor = CRASHFACTOR_HALF;
        } else if (g_crashScore.m_cooperative) {
            factor = CRASHFACTOR_NONE;
        } else if (flags & CRASHPICKUP_FOUR_TIMES) {
            factor = CRASHFACTOR_FOUR;
        } else {
            if ((flags & CRASHPICKUP_DOUBLE) != CRASHPICKUP_DOUBLE)
                factor = CRASHFACTOR_NONE;
            else
                factor = ((flags & CRASHPICKUP_DOUBLE) != CRASHPICKUP_DOUBLE) ? CRASHFACTOR_NONE : CRASHFACTOR_DOUBLE;
        }
        block->m_crashFactor = factor;
        block->m_vehicleDamage = g_raceState.racerPool[0].progress.finalScore.crashDamage;
        block->m_cashBonuses = g_raceState.racerPool[0].progress.finalScore.cashBonus;
        block->m_onlineCrashDone = block->m_online;
    } else {
        // The first round starts from nothing; a round that is run again starts from the totals before it.
        if (block->m_round == 1) {
            for (char slot = 0; slot < 4; slot++)
                block->m_totals[slot] = 0;
            for (char slot = 4; slot < 7; slot++)
                block->m_totals[slot] = 0;
        } else if (block->m_totalsRound == block->m_round) {
            {
                char slot = 0;
                while (slot < 4) {
                    block->m_totals[slot] = block->m_prevTotals[slot];
                    slot++;
                }
            }
            {
                char slot = 4;
                while (slot < 7) {
                    block->m_totals[slot] = block->m_prevTotals[slot];
                    slot++;
                }
            }
        }
        // Adds this round's points and takedowns.
        const int *increments = g_raceState.racerPool[0].progress.finalScore.tallies;
        for (char slot = 0; slot < 4; slot++) {
            int *totals = block->m_totals;
            int previous = totals[slot];
            block->m_prevTotals[slot] = previous;
            block->m_totals[slot] = previous + increments[slot];
        }
        for (char slot = 4; slot < 7; slot++) {
            int previous = block->m_totals[slot];
            block->m_prevTotals[slot] = previous;
            block->m_totals[slot] = previous + increments[slot];
        }
        block->m_totalsRound = block->m_round;
        block->m_onlineRaceDone = block->m_online;
    }
}


// FUNCTION: 0x00061e00
// Credits an online crash event for two to the profile, if that is still to be done (m_creditPending): it had to wait for the other
// player's result (net/eventhandlers.cpp), because partners get the sum of both.
void __stdcall ApplyPendingProfile(CFrontEndRequest *req, int delta, int trackLow, int trackHigh)
{
    CONV_STACK(trackLow);
    if (req->m_creditPending) {
        req->m_creditPending = false;
        SProfileRecord *profile = g_profile;
        AddCrashDamage(delta, profile, trackLow, trackHigh);
        ApplyProfile(profile);
        FindNewAwards(req);
    }
}

// The rules objects of the crash events with teams and with two players (the names of game/eventrecords.cpp).
#define g_teamCrashLogic IN_OBJECT(g_game, 0x2db54, CB3StageLogic *)  // 0x004D4CF4 (g_game+0x2DB54)
#define g_crashParty1PLogic IN_OBJECT(g_game, 0x2dbac, CB3StageLogic *)  // 0x004D4D4C (g_game+0x2DBAC)
#define g_crashParty2PLogic IN_OBJECT(g_game, 0x2dc04, CB3StageLogic *)  // 0x004D4DA4
#define g_crashBattleLogic IN_OBJECT(g_game, 0x2dc5c, CB3StageLogic *)  // 0x004D4DFC (g_game+0x2DC5C)

static inline bool IsTeamSession()
{
    if (!g_game.current)
        return false;
    CB3StageLogic *mode = g_game.current->mode;
    if (mode == &g_teamCrashLogic || mode == &g_crashParty2PLogic || mode == (CB3StageLogic *)g_onlineCoOpCrash)
        return true;
    return false;
}

// FUNCTION: 0x00061e40
// Notes in the request what kind of event is running: World Tour, two players, online, crash party, teams.
void CFrontEndRequest::CacheSessionFlags()
{
    CB3StageLogic *mode = g_game.current->mode;
    m_inSeries = g_game.current->owner == (CChallenge *)&g_game.series;
    m_twoPlayers = ((g_game.current && g_game.current == &g_splitScreenStage) || mode->IsCooperative() || mode->IsCrashBattle()) ? 1 : 0;
    m_online = g_onlineStage;
    m_onlinePending = m_online;
    bool turnBased;
    if (!g_game.current)
        turnBased = false;
    else {
        CB3StageLogic *rules = g_game.current->mode;
        if (!rules)
            turnBased = false;
        else
            turnBased = rules->IsTurnBased();
    }
    m_crashParty = turnBased;
    m_teams = IsTeamSession();
    m_totalsOnly = 1;
}

// FUNCTION: 0x00061f20
// The title of an online crash event for two (HEADING_WINNER_LATER until now): won, lost or a draw, by comparing the local racer's
// score with the other player's, once the mode has all results.
void FillOnlineTeamResult(CFrontEndRequest *request)
{
    if (request->m_titleStyle == HEADING_WINNER_LATER &&request->m_crashEvent && !request->m_crashParty && request->m_twoPlayers) {
        int id = -1;
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            if (g_netSession.m_players[i])
                id = g_netSession.m_players[i]->id;
        }
        SNetPlayerResult *slot = g_netSession.FindResult(id);
        if (slot && ((COnlineJointCrashMode *)g_game.current->mode)->m_resultsSent) {
            int other = slot->crashTotal;
            if (g_localCrashScore > other)
                request->m_titleStyle = HEADING_PLAYER1_WINS;
            else
                request->m_titleStyle = (g_localCrashScore < other) ? HEADING_PLAYER2_WINS : HEADING_DRAW;
        }
    }
}

// ---- The end-of-race request (race finish, then results screen) ----
struct SRecords;
bool __stdcall SubmitRaceRecords(SRecords *records, int flags, bool twoPlayers);       // 0x1EE80 (profile/records)
void SetChallengeMedalPending(int level, SProfileRecord *record);                          // 0x1DFC0 (profile/profile)
void __stdcall IncreaseTakeDownTotal(int amount, SProfileRecord *record, CgsID car, CgsID track, bool flag);  // 0x1B820
void IncreaseBurnoutPointTotal(SProfileRecord *record, int amount);                                   // 0x1B6F0
void MarkSignatureTakedowns(SProfileRecord *record, const unsigned *mask);                          // 0x1BC90
extern int g_recordsKind;                    // 0x0044D670 (SubmitRaceRecords' result code)
void __stdcall FindNewAwards(CFrontEndRequest *request);

// FUNCTION: 0x00061fc0
// The race is over (called by the Update of the race modes, request = g_frontEndRequest):
// clears the request, fills in the results by the kind of page
// and enters the race in the records. Unless the event doesn't count (m_countsForProfile) it adds what the first racer
// did to the profile. Last it lists what that has won (FindNewAwards).
// `track` must be declared before `before`.
void __stdcall OnRaceFinished(const void *request)
{
    CFrontEndRequest *req = (CFrontEndRequest *)request;
    CStageBase *cur = g_game.current;
    CB3StageLogic *mode = cur->mode;
    ResetFrontEndRequest(req);
    req->CacheSessionFlags();
    req->m_totalsOnly = false;
    int kind = mode->GetResultsPageType();
    if (req->m_online)
        req->m_promptRows = PROMPTROW_CONTINUE | PROMPTROW_QUIT;
    else
        req->m_promptRows = PROMPTROW_CONTINUE | PROMPTROW_RETRY;
    // The texts and rows of the results page.
    switch (kind) {
    case RESULTSPAGE_CRASH:
        req->m_crashEvent = true;
        if (req->m_crashParty)
            FillCrashPartyResults(req);
        else if (req->m_twoPlayers)
            FillTwoPlayerCrashResults(req);
        else
            FillCrashResults(req);
        break;
    case RESULTSPAGE_LAPS:
        FillLapResults(req);
        break;
    case RESULTSPAGE_RACE:
        if (req->m_inSeries) {
            int seriesKind = g_series.m_info->kind;
            switch (seriesKind) {
            case EVENTTYPE_RACE:
                FillRaceResults(req);
                break;
            case EVENTTYPE_GRAND_PRIX:
                req->m_grandPrix = true;
                FillGrandPrixResults(req);
                break;
            case EVENTTYPE_FACE_OFF:
                FillFaceOffResults(req);
                break;
            }
        } else if (req->m_twoPlayers)
            FillTwoPlayerRaceResults(req);
        else
            FillRaceResults(req);
        break;
    case RESULTSPAGE_ROAD_RAGE:
        if (req->m_online)
            FillOnlineRoadRageResults(req);
        else if (req->m_twoPlayers)
            FillTwoPlayerRoadRageResults(req);
        else
            FillRoadRageResults(req);
        break;
    case RESULTSPAGE_ELIMINATOR:
        FillEliminatorResults(req);
        break;
    }
    // Records, and in the World Tour the medal of the event.
    bool submitted = SubmitRaceRecords((SRecords *)&g_progress, req->m_recordRows, req->m_twoPlayers);
    req->m_newRecord = (submitted || req->m_newRecord) ? 1 : 0;
    req->m_recordResult = g_recordsKind;
    if (req->m_inSeries) {
        int medal = req->m_grandPrix ? req->m_seriesMedal : req->m_medal;
        int level;
        switch (medal) {
        case REQUESTMEDAL_GOLD:
            level = PROFILEMEDAL_GOLD;
            break;
        case REQUESTMEDAL_SILVER:
            level = PROFILEMEDAL_SILVER;
            break;
        case REQUESTMEDAL_BRONZE:
            level = PROFILEMEDAL_BRONZE;
            break;
        default:
            level = PROFILEMEDAL_NONE;
            break;
        }
        SetChallengeMedalPending(level, g_profile);
    }
    SProfileRecord *prof = g_profile;
    CStageBase *link = g_game.current;
    CB3StageLogic *rules = link->mode;
    // Events of several players on one console don't count for the profile.
    bool counted = !(link == &g_splitScreenStage || rules == &g_teamCrashLogic || rules == &g_crashParty1PLogic
                     || rules == &g_crashBattleLogic);
    req->m_countsForProfile = counted;
    // Adds what the player did to the profile.
    if (counted) {
        CgsID track = cur->setup.track;
        int before = g_calculatedData.m_numEventsUnlocked + g_calculatedData.m_numCrashesUnlocked;
        CRacer *racer = &g_raceState.racerPool[0];
        const CRacerEndBlock *score = &racer->progress.finalScore;
        if (req->m_crashEvent) {
            if (req->m_online && req->m_twoPlayers)
                req->m_creditPending = true;
            else
                AddCrashDamage(score->crashTotal, prof, (int)track, (int)(track >> 32));
            if (req->m_online)
                ++prof->onlineCrashes;
            else
                ++prof->offlineCrashes;
        } else {
            CgsID car = racer->progress.CarId();
            int idx = FindCarIndex(car);
            if (idx != -1)
                ++prof->carUses[idx];
            if (req->m_online)
                prof->onlineSlams += score->slams;
            else
                prof->offlineSlams += score->slams;
            prof->UpdateLongestDrift(score->driftBest, car, track);
            if (req->m_online)
                ++prof->onlineRaces;
            else
                ++prof->offlineRaces;
            IncreaseTakeDownTotal(score->takedowns, prof, car, track, req->m_online);
            prof->UpdateLongestOncoming(score->oncomingBest, car, track);
            IncreaseBurnoutPointTotal(prof, score->points);
            MarkSignatureTakedowns(prof, (const unsigned *)score);
            if (req->m_grandPrix) {
                g_game.series.totalPoints += score->points;
                g_game.series.totalTakedowns += score->takedowns;
            }
        }
        ApplyProfile(prof);
        req->m_numNewEvents = (signed char)(g_calculatedData.m_numEventsUnlocked - before + g_calculatedData.m_numCrashesUnlocked);
        UpdateResultTotals(req->m_crashEvent, req);
    } else
        memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
    for (int i = 0; i < 12; i++)
        req->m_used[i] = req->m_count[i];
    // What is new; the end mark of each list is not counted. When something was won the player can't run the event again at once.
    FindNewAwards(req);
    int numNew = 0;
    for (int i = 0; i < 12; i++) {
        numNew += req->m_count[i];
        if (i <= NEWLIST_VIDEOS)
            numNew--;
    }
    if ((!req->m_grandPrix || !req->m_moreRounds) && numNew > 0)
        req->m_promptRows &= ~(PROMPTROW_RETRY | PROMPTROW_RESTART);
}

// The new awards: what g_calculatedData has open and g_profileCopyB, its copy from before the race, has not.
int __fastcall FindNewTargetGroup(int cup, int unusedEdx, int unusedStack);    // 0x1BDB0 (profile.cpp)
bool __stdcall RegionHasNewEvent(bool crashEvents, SProfileRecord *record, int region);   // 0x1E3D0 (profile.cpp)
bool __stdcall RegionHasJustUnlockedEvent(bool crashEvents, SProfileRecord *record, int region);   // 0x1E4C0 (profile.cpp)

// The first index after `cur` set in the first table but not in the second (-1 = none).
static __forceinline int NextUnset(const bool *now, const bool *before, int count, int cur)
{
    int i = cur + 1;
    for (; i < count; i++) {
        if (now[i] && !before[i])
            return i;
    }
    return -1;
}

// The last event was a crash event: then a region's new crash events count, else its new races.
static __forceinline bool LastWasCrash(const SProfileRecord *profile)
{
    if (profile->lastWasRace)
        return false;
    return true;
}

// FUNCTION: 0x00062470
// Works out what the race just won: one list for each kind of award (their order is in frontendrequest.h). Then it looks
// for another region that has a new event, whose movie the award screens show last (m_regionMovie, -1 = none).
void __stdcall FindNewAwards(CFrontEndRequest *request)
{
    SProfileRecord *profile = g_profile;
    for (int listIdx = 0; listIdx < 12; listIdx++) {
        int entry = -1;
        request->m_count[listIdx] = 0;
        do {
            switch (listIdx) {
            case NEWLIST_TARGETS:
                entry = NextUnset(g_calculatedData.m_targetMet, g_profileCopyB.m_targetMet, 20, entry);
                request->m_newTargets[request->m_count[NEWLIST_TARGETS]++] = entry;
                break;
            case NEWLIST_TARGET_GROUPS:
                entry = FindNewTargetGroup(entry, 0, (int)profile);
                request->m_newTargetGroups[request->m_count[NEWLIST_TARGET_GROUPS]++] = entry;
                break;
            case NEWLIST_SIGNATURES:
                entry = NextUnset(g_calculatedData.m_signatureDone, g_profileCopyB.m_signatureDone, 20, entry);
                request->m_newSignatures[request->m_count[NEWLIST_SIGNATURES]++] = entry;
                break;
            case NEWLIST_SPECIAL_EVENTS:
                entry = NextUnset(g_calculatedData.m_specialUnlocked, g_profileCopyB.m_specialUnlocked, 10, entry);
                request->m_newSpecialEvents[request->m_count[NEWLIST_SPECIAL_EVENTS]++] = entry;
                break;
            case NEWLIST_SPECIAL_GOLDS:
                entry = NextUnset(g_calculatedData.m_specialGold, g_profileCopyB.m_specialGold, 10, entry);
                request->m_newSpecialGolds[request->m_count[NEWLIST_SPECIAL_GOLDS]++] = entry;
                break;
            case NEWLIST_CARS:
                entry = NextUnset(g_calculatedData.m_carUnlocked, g_profileCopyB.m_carUnlocked, 0x43, entry);
                request->m_newCars[request->m_count[NEWLIST_CARS]++] = entry;
                break;
            case NEWLIST_SERIES:
                entry = NextUnset(g_calculatedData.m_seriesOpen, g_profileCopyB.m_seriesOpen, 5, entry);
                request->m_newSeries[request->m_count[NEWLIST_SERIES]++] = entry;
                break;
            case NEWLIST_HEADLINES:
                entry = NextUnset(g_calculatedData.m_headlineDone, g_profileCopyB.m_headlineDone, 10, entry);
                request->m_newHeadlines[request->m_count[NEWLIST_HEADLINES]++] = entry;
                break;
            case NEWLIST_VIDEOS:
                entry = NextUnset(g_calculatedData.m_videoOpen, g_profileCopyB.m_videoOpen, 3, entry);
                request->m_newVideos[request->m_count[NEWLIST_VIDEOS]++] = entry;
                break;
            case 9:                     // nothing fills these three
            case 10:
            case 11:
                entry = -1;
                break;
            }
        } while (entry != -1);
    }
    // Another region with a new event, for its movie.
    request->m_regionMovie = -1;
    int currentRegion = g_eventRequest.m_region;
    for (int region = 0; region < 3; region++) {
        if (region != currentRegion && RegionHasNewEvent(LastWasCrash(profile), profile, region)) {
            if (currentRegion != REGION_US && RegionHasJustUnlockedEvent(LastWasCrash(profile), profile, REGION_US)) {
                request->m_regionMovie = REGION_US;
                return;
            }
            if (currentRegion != REGION_EU && RegionHasJustUnlockedEvent(LastWasCrash(profile), profile, REGION_EU)) {
                request->m_regionMovie = REGION_EU;
                return;
            }
            if (currentRegion != REGION_AS && RegionHasJustUnlockedEvent(LastWasCrash(profile), profile, REGION_AS))
                request->m_regionMovie = REGION_AS;
            return;
        }
    }
}
