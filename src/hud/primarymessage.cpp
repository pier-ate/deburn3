// CB3HUDPrimaryMessage (vtable 0x3AB38C): the big message for an award (takedown, near miss, ...). It takes the award the
// score has posted, finds its text and kind in a table and starts the icon that awardmessage.cpp animates and draws.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/screen.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include <xmmintrin.h>
#include "hud/awardmessage.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "core/conv.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "cg1/twod.h"
#include "cg1/twodtext.h"   // DrawRectsRef / Vec2
#include "core/maths.h"
#include "hud/hudscore.h"
#include "cg1/fenode.h"
#include "hud/hudwidget.h"
#include "track/texdict.h"
#include "audio/sfxplayer.h"
#include "core/textbank.h"
#include "hud/timerwidget.h"
#include "hud/takedownswidget.h"
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krMessageCentreX = 0.5f;

// The awards: award number, kind and the two bytes of its text id (FindAward). The kinds, which choose the animation and the sound:
//   1 good news of the race (LAP LEADER, TOOK 1st)      9 bad news (SLAM by another, ELIMINATED); 131 SPEED UP is one too
//   3 the player crashed or was taken out               10, 11, 12 a bronze, silver, gold medal
//   4 a takedown by the player                          13 a boost skill (DRIFT, AIR, ONCOMING, NEAR MISS)
//   5 escapes, 6 stunts of a crash (the texts say so)   14 a target or trophy reached
//   7 hits by the player (SLAM, SHUNT, SIDESWIPE)       15 to 22 what is picked up in a crash event (cash, multipliers,
//   8 RUBBIN', TAILGATING, NUDGE                          HEARTBREAKER, CRASHBREAKER), 23 STEALER
extern const SAwardRow g_awardRowTab[206] = {            // 0x00389160
    { 118, 1, 240, 7 }, { 119, 1, 239, 7 }, { 120, 1, 238, 7 }, { 121, 1, 66, 8 }, { 122, 1, 236, 7 },
    { 123, 1, 235, 7 }, { 124, 1, 234, 7 }, { 125, 1, 233, 7 }, { 126, 1, 232, 7 }, { 1, 6, 69, 8 }, { 2, 6, 70, 8 },
    { 3, 6, 71, 8 }, { 4, 6, 72, 8 }, { 5, 6, 73, 8 }, { 6, 6, 74, 8 }, { 7, 6, 75, 8 }, { 8, 6, 76, 8 },
    { 9, 6, 77, 8 }, { 10, 6, 78, 8 }, { 11, 6, 79, 8 }, { 12, 6, 80, 8 }, { 13, 6, 81, 8 }, { 14, 6, 82, 8 },
    { 15, 6, 83, 8 }, { 16, 6, 84, 8 }, { 17, 6, 85, 8 }, { 18, 6, 86, 8 }, { 19, 6, 87, 8 }, { 20, 6, 88, 8 },
    { 21, 6, 89, 8 }, { 22, 6, 90, 8 }, { 23, 6, 91, 8 }, { 24, 6, 92, 8 }, { 25, 6, 93, 8 }, { 26, 6, 94, 8 },
    { 27, 6, 95, 8 }, { 28, 6, 96, 8 }, { 29, 6, 97, 8 }, { 30, 6, 98, 8 }, { 31, 6, 99, 8 }, { 32, 6, 100, 8 },
    { 33, 6, 101, 8 }, { 34, 6, 102, 8 }, { 35, 6, 103, 8 }, { 36, 6, 104, 8 }, { 37, 6, 105, 8 }, { 38, 6, 106, 8 },
    { 127, 3, 55, 8 }, { 128, 3, 56, 8 }, { 129, 3, 57, 8 }, { 39, 5, 107, 8 }, { 40, 5, 108, 8 }, { 41, 5, 109, 8 },
    { 42, 5, 110, 8 }, { 43, 5, 111, 8 }, { 44, 5, 112, 8 }, { 45, 5, 113, 8 }, { 46, 5, 114, 8 }, { 47, 5, 115, 8 },
    { 48, 5, 116, 8 }, { 49, 5, 118, 8 }, { 50, 5, 117, 8 }, { 51, 5, 119, 8 }, { 52, 5, 120, 8 }, { 53, 1, 52, 8 },
    { 54, 1, 53, 8 }, { 55, 8, 10, 8 }, { 56, 8, 11, 8 }, { 57, 8, 12, 8 }, { 58, 8, 13, 8 }, { 59, 8, 14, 8 },
    { 60, 8, 15, 8 }, { 61, 8, 16, 8 }, { 62, 8, 17, 8 }, { 63, 8, 18, 8 }, { 68, 8, 19, 8 }, { 64, 8, 20, 8 },
    { 65, 8, 21, 8 }, { 66, 9, 20, 8 }, { 67, 9, 21, 8 }, { 69, 7, 242, 7 }, { 70, 7, 243, 7 }, { 71, 7, 244, 7 },
    { 72, 7, 245, 7 }, { 73, 9, 242, 7 }, { 74, 9, 243, 7 }, { 75, 9, 244, 7 }, { 76, 9, 245, 7 }, { 77, 7, 246, 7 },
    { 78, 7, 247, 7 }, { 79, 7, 248, 7 }, { 80, 7, 249, 7 }, { 81, 9, 246, 7 }, { 82, 9, 247, 7 }, { 83, 9, 248, 7 },
    { 84, 9, 249, 7 }, { 85, 7, 250, 7 }, { 86, 7, 251, 7 }, { 87, 7, 252, 7 }, { 88, 7, 253, 7 }, { 89, 9, 250, 7 },
    { 90, 9, 251, 7 }, { 91, 9, 252, 7 }, { 92, 9, 253, 7 }, { 93, 7, 254, 7 }, { 94, 7, 255, 7 }, { 95, 7, 0, 8 },
    { 96, 7, 1, 8 }, { 97, 9, 254, 7 }, { 98, 9, 255, 7 }, { 99, 9, 0, 8 }, { 100, 9, 1, 8 }, { 101, 7, 22, 8 },
    { 102, 7, 23, 8 }, { 103, 7, 24, 8 }, { 104, 7, 25, 8 }, { 105, 7, 2, 8 }, { 106, 9, 8, 8 }, { 107, 7, 3, 8 },
    { 108, 9, 9, 8 }, { 109, 7, 4, 8 }, { 110, 7, 5, 8 }, { 111, 7, 6, 8 }, { 112, 7, 7, 8 }, { 147, 4, 26, 8 },
    { 163, 4, 27, 8 }, { 164, 4, 28, 8 }, { 165, 4, 29, 8 }, { 166, 4, 30, 8 }, { 148, 4, 31, 8 }, { 149, 4, 32, 8 },
    { 150, 4, 33, 8 }, { 151, 4, 34, 8 }, { 152, 4, 35, 8 }, { 153, 4, 36, 8 }, { 154, 4, 38, 8 }, { 155, 4, 37, 8 },
    { 156, 4, 39, 8 }, { 157, 4, 41, 8 }, { 158, 4, 40, 8 }, { 167, 4, 46, 8 }, { 168, 4, 47, 8 }, { 159, 4, 48, 8 },
    { 160, 4, 49, 8 }, { 161, 4, 50, 8 }, { 162, 4, 51, 8 }, { 169, 4, 45, 8 }, { 170, 4, 54, 8 }, { 171, 4, 27, 8 },
    { 172, 4, 28, 8 }, { 173, 4, 29, 8 }, { 174, 4, 30, 8 }, { 195, 4, 67, 8 }, { 196, 4, 141, 8 }, { 175, 4, 42, 8 },
    { 176, 4, 42, 8 }, { 177, 4, 42, 8 }, { 178, 4, 42, 8 }, { 179, 4, 42, 8 }, { 180, 4, 42, 8 }, { 181, 4, 42, 8 },
    { 182, 4, 42, 8 }, { 183, 4, 42, 8 }, { 184, 4, 42, 8 }, { 185, 4, 42, 8 }, { 186, 4, 42, 8 }, { 187, 4, 42, 8 },
    { 188, 4, 42, 8 }, { 189, 4, 42, 8 }, { 190, 4, 42, 8 }, { 191, 4, 42, 8 }, { 192, 4, 42, 8 }, { 193, 4, 42, 8 },
    { 194, 4, 42, 8 }, { 145, 14, 212, 6 }, { 146, 14, 213, 6 }, { 197, 10, 127, 8 }, { 198, 11, 128, 8 },
    { 199, 12, 129, 8 }, { 132, 1, 144, 8 }, { 133, 4, 144, 8 }, { 131, 9, 142, 8 }, { 135, 4, 146, 8 },
    { 134, 9, 58, 8 }, { 137, 4, 170, 12 }, { 138, 4, 171, 12 }, { 139, 4, 172, 12 }, { 140, 4, 173, 12 },
    { 141, 9, 174, 12 }, { 142, 1, 175, 12 }, { 143, 9, 176, 12 }, { 144, 9, 177, 12 }, { 113, 13, 61, 8 },
    { 114, 13, 59, 8 }, { 115, 13, 60, 8 }, { 116, 13, 62, 8 }, { 117, 13, 172, 9 }, { 200, 20, 166, 8 },
    { 201, 15, 167, 8 }, { 202, 16, 167, 8 }, { 203, 17, 167, 8 }, { 204, 22, 169, 8 }, { 205, 18, 168, 8 },
    { 206, 19, 168, 8 }, { 207, 21, 171, 8 }, { 208, 23, 135, 9 },
};

// Must stay a wrapper: a direct call from Refresh changes how FindSound 0x1C9E50 takes its arguments.
static __forceinline void AwardCue(int kind, int award, int extra)
{
    g_sfx.PlayAward(kind, award, extra);
}

// FUNCTION: 0x00054610
// 1 when the message's last stage has begun: from then on the next one may take its place.
int CB3HUDPrimaryMessageHandler::IsDone()
{
    if (duration <= time)
        return 1;
    return 0;
}

// Puts the widget into the player's HUD, with no award posted. `scoreWidget` is the player's score counter, which shows itself when
// an award brings points, or 0 if the game mode has none.
// FUNCTION: 0x00054630 ?Init@CB3HUDPrimaryMessage@@QAE_NHHHPAVCB3HUDScore@@@Z
bool CB3HUDPrimaryMessage::Init(int player, int anchor, int flags, CB3HUDScore *scoreWidget)
{
    CB3HUDComponent::Init(2, player, 3, 0, anchor, flags);     // two pools: the icon's, and in front of it that of the title and the points
    if (m_owner->layoutMode == 2)           // split screen
        m_root->size = CVec2(0.75f, 0.75f);
    AdjustScalingForSplitScreen();
    m_player = player;
    m_scoreWidget = scoreWidget;
    m_progress = &g_raceState.racerPool[player].progress;
    m_2c = 0;
    m_award = 0;
    m_30 = -1;
    m_timer = 0.0f;
    m_icon.Init((CFeSpritePool *)&m_owner->players[CB3HUDComponent::m_player].view, m_poolId + 1, m_poolId);
    return true;
}

// FUNCTION: 0x00054700 ?Refresh@CB3HUDPrimaryMessage@@QAEXXZ
// Called every update: when a new award is posted (CScoreCombo::m_award), starts its message with the animation of its kind, plays its
// sound and clears the post. It stands in the middle of the player's view; while the picture has black bars (a takedown or a
// crash) only crashes, takedowns and medals are shown, and at the left edge. Outside crash events (`crashMode`) a
// new award waits until the last message's time is up.
void CB3HUDPrimaryMessage::Refresh()
{
    int extra = 0;
    bool crashMode = g_game.IsCrashMode();
    bool atLeftEdge = false;
    CRaceProgress *progress = m_progress;
    if (0.01f > progress->time)
        return;
    if (progress->finishReason != FINISH_NONE)
        return;
    CB3HUDManager *manager = m_owner;
    if (!(manager->players[m_player].fade == -1.0f))
        return;
    const SAwardRow *row = FindAward();
    if (!row)
        return;
    CVec2 pos;                          // the share of the safe area, then the place on the screen, then in the scale of the root sprite
    bool centred;
    bool special = manager->letterbox;
    int state = manager->players[m_player].state;
    // Black bars: a crash, takedown or medal goes to the left edge at once, the others wait. No bars: wait for the last message.
    if (special && !crashMode && (state == HUDSTATE_CRASH || state == HUDSTATE_TAKEDOWN)) {
        unsigned char kind = row->kind;
        if (kind != AWARDKIND_TAKEDOWN && kind != AWARDKIND_CRASHED && kind != AWARDKIND_BRONZE_MEDAL &&
            kind != AWARDKIND_SILVER_MEDAL && kind != AWARDKIND_GOLD_MEDAL)
            return;
        centred = false;
    } else {
        if (m_icon.titleSprite) {
            CB3HUDPrimaryMessageHandler *icon = &m_icon;
            // ONLY-MATCHING: Free written in both arms, for the game's places on the stack
            if (crashMode)
                icon->Free();
            else if ((char)icon->IsDone())          // the cast must stay
                icon->Free();
            else
                return;
        }
        centred = true;
    }
    // The message's place in the view.
    if (!centred) {                     // must stay a test of its own: it decides the order of the arms
        if (row->kind == AWARDKIND_TAKEDOWN || row->kind == AWARDKIND_CRASHED) {
            pos = manager->players[m_player].GetAlignPos(HUDANCHOR_TOP_LEFT);
            pos.x += 64.0f;
            pos.y -= 4.0f;
        } else {
            pos = manager->players[m_player].GetAlignPos(HUDANCHOR_TOP_LEFT);
            pos.x += 48.0f;
            pos.y -= 4.0f;
            atLeftEdge = true;
        }
    } else {
        if (m_owner->layoutMode == 2) {
            if (row->kind == AWARDKIND_CRASHED) {
                pos = m_owner->players[m_player].GetAlignPos(HUDANCHOR_TOP_LEFT);
                pos.x += 64.0f;
                pos.y -= 4.0f;
                centred = false;
            } else {
                pos.x = krMessageCentreX;
                pos.y = 0.15f;
                pos = m_owner->players[m_player].PivotPos(pos);
            }
        } else {
            pos.x = krMessageCentreX;
            pos.y = 0.23f;
            pos = m_owner->players[m_player].PivotPos(pos);
        }
    }
    int textId = *(unsigned short *)&row->textLow;  // the two bytes as one number
    int mode;
    // Its look. A boost skill also has its level, and GREAT BOOSTING a text for each.
    switch (row->kind) {
    case AWARDKIND_TAKEDOWN:     mode = AWARDLOOK_TAKEDOWN; break;
    case AWARDKIND_CRASHED:      mode = AWARDLOOK_CRASHED; break;
    case AWARDKIND_BAD_NEWS:     mode = AWARDLOOK_BAD_NEWS; break;
    case AWARDKIND_GOLD_MEDAL:   mode = AWARDLOOK_GOLD_MEDAL; break;
    case AWARDKIND_SILVER_MEDAL: mode = AWARDLOOK_SILVER_MEDAL; break;
    case AWARDKIND_BRONZE_MEDAL: mode = AWARDLOOK_BRONZE_MEDAL; break;
    case AWARDKIND_CASH_1:       mode = AWARDLOOK_CASH_1; break;
    case AWARDKIND_CASH_2:       mode = AWARDLOOK_CASH_2; break;
    case AWARDKIND_CASH_3:       mode = AWARDLOOK_CASH_3; break;
    case AWARDKIND_MULTIPLIER_1: mode = AWARDLOOK_MULTIPLIER_1; break;
    case AWARDKIND_MULTIPLIER_2: mode = AWARDLOOK_MULTIPLIER_2; break;
    case AWARDKIND_BOOST:        mode = AWARDLOOK_BOOST; break;
    case AWARDKIND_CRASHBREAKER: mode = AWARDLOOK_CRASHBREAKER; break;
    case AWARDKIND_HEARTBREAKER: mode = AWARDLOOK_HEARTBREAKER; break;
    case AWARDKIND_STEALER:      mode = AWARDLOOK_STEALER; break;
    case AWARDKIND_BOOST_SKILL:
        extra = m_progress->combo.m_awardLevel;
        mode = AWARDLOOK_BOOST_SKILL;
        if (row->award == AWARD_GREAT_BOOSTING) {
            textId += extra;
            extra++;
        }
        break;
    default:
        mode = AWARDLOOK_GOOD_NEWS;
        break;
    }
    // Holding the points back and giving them free again brings up the score counter. Then the message, its sound, and the post
    // is cleared.
    int points = m_progress->combo.m_awardValue;
    if (m_scoreWidget && points) {
        SetHeldPoints(1, points, m_scoreWidget);
        SetHeldPoints(1, 0, m_scoreWidget);
    } else
        points = 0;
    CHudSprite *root = m_root;
    pos.x = pos.x / root->size.x;
    pos.y = pos.y / root->size.y;
    AwardMessageStart(mode, &m_icon, &pos, root, g_textBank->strings[textId], points, extra, centred, 0, atLeftEdge);
    AwardCue(row->kind, row->award, extra);
    CScoreCombo *combo = &m_progress->combo;
    combo->m_award = 0;
    combo->m_awardValue = 0;
    combo->m_awardTime = 0.0f;
    combo->m_showAward = false;
}

// FUNCTION: 0x00054b20 ?Update@CB3HUDPrimaryMessage@@UAEXM@Z
void CB3HUDPrimaryMessage::Update(float dt)
{
    Tick(dt);
    Refresh();
    m_icon.Advance(dt);
}

// The game calls the header inline CScoreCombo::Post (0x199350) out of line from here.
#pragma inline_depth(0)
// FUNCTION: 0x00054b50 ?Tick@CB3HUDPrimaryMessage@@QAEXM@Z
// While the car is wrecked: half a second into the crash posts CRASHED! (0x7F), TAKEN OUT! (0x80) or TAKEDOWN AVENGED!
// (0x81), each only once a crash and only upwards. Not in crash events.
void CB3HUDPrimaryMessage::Tick(float dt)
{
    CRaceProgress *p = m_progress;
    if (p->racer->progress.crashing && m_owner->players[m_player].state == HUDSTATE_CRASH) {
        m_timer = m_timer - dt;
        if (m_timer <= 0.0f) {
            m_timer = 0.0f;
            int msg;
            if (p->revengeTaken)
                msg = AWARD_TAKEDOWN_AVENGED;
            else
                msg = (p->takenDown ? 1 : 0) + AWARD_CRASHED;
            if (msg > m_award && !g_game.IsCrashMode()) {
                m_award = msg;
                m_progress->combo.Post(msg, 0, -1, false);
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x00054bf0 ?FindAward@CB3HUDPrimaryMessage@@QAEPBUSAwardRow@@XZ
// The table row of the award that is posted and not yet shown, 0 if there is none. Searched from the end of the table.
const SAwardRow *CB3HUDPrimaryMessage::FindAward()
{
    CRaceProgress *p = m_progress;
    if (p->combo.m_showAward) {
        unsigned award = p->combo.m_award;
        if (award) {
            // The +1 inside must stay: the game counts down before it compares.
            int i = NUM_AWARD_ROWS;
            while (i--) {
                if (g_awardRows[i + 1].award == award)
                    return &g_awardRows[i + 1];
            }
        }
    }
    return 0;
}

// FUNCTION: 0x00054c30 ?UpdateTransition@CB3HUDPrimaryMessage@@UAEXM_NHH@Z
// The message does not slide or fade with the HUD: at the end of a transition it is taken away.
void CB3HUDPrimaryMessage::UpdateTransition(float t, bool fadeIn, int state, int prevState)
{
    if (t == 1.0f && m_icon.titleSprite)
        m_icon.Free();
}

// FUNCTION: 0x00054c60 ?StartTransition@CB3HUDPrimaryMessage@@UAEX_NHH@Z
// When the HUD changes its state the message goes on to its last stage at once. A crash starts Tick's half second.
void CB3HUDPrimaryMessage::StartTransition(bool on, int state, int prevState)
{
    if (m_icon.titleSprite && m_icon.duration > m_icon.time)
        m_icon.time = m_icon.duration;
    if (state == HUDSTATE_CRASH) {
        m_timer = 0.5f;
        m_award = 0;
    }
}
