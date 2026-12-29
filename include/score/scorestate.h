// The parts of a racer's score record (CRaceProgress, game/racers.h): the finished-race score, the value trackers, the
// award tracker and the combo.
#ifndef SCORE_SCORESTATE_H
#define SCORE_SCORESTATE_H

struct CRacer;
struct CRaceProgress;

// Why a racer's race is over (CB3FinishedScore::finishReason, the argument of CRacer::Retire). Only the certain ones.
enum EFinishReason
{
    FINISH_NONE     = 0,                // still racing
    FINISH_FINISHED = 1,                // crossed the line
    FINISH_OUT      = 2,                // the time was up, put out of an eliminator, the online game left, or not home yet when a
                                        // race of a Grand Prix ended
    FINISH_RETIRED  = 3,                // the player gave up in the pause menu (online)
    FINISH_LOST     = 4,                // Road Rage: the car is wrecked without a medal, or the other side has won
    FINISH_WON      = 5,                // the last one left, or enough takedowns
    FINISH_CRASHED  = 6,                // a crash event is over
};

// CB3FinishedScore::lapTimeMedal, takedownMedal and crashMedal.
enum EMedal
{
    MEDAL_BRONZE = 0,
    MEDAL_SILVER = 1,
    MEDAL_GOLD   = 2,
    MEDAL_NONE   = 4,
};

// CB3FinishedScore::crashPickups: the pickups that a car took in a crash event and that change its total.
enum ECrashPickups
{
    CRASHPICKUP_HALF       = 1,         // the heartbreaker
    CRASHPICKUP_DOUBLE     = 2,
    CRASHPICKUP_FOUR_TIMES = 4,
    CRASHPICKUP_STEALER    = 8,         // the two players exchange their scores (SwapStolenScores)
};

// The score of a race. A racer has two: the running one, which begins its CRaceProgress, and the copy made when its race ends.
struct CB3FinishedScore
{
    short        rank;                  // +0x00 place in the race, 1 is the leader (its slot number before the start)
    short        eliminationOrder;      // +0x02 its number in the order of going out of an eliminator, -1 none
    int          takedownRank;          // +0x04 place by takedowns, then by fewest crashes (vehicle/raceposition.cpp; online)
    int          finishReason;          // +0x08 EFinishReason
    float        time;                  // +0x0C race time, FLT_MAX for a racer that was put out
    float        distanceDriven;        // +0x10 metres
    int          lap;                   // +0x14 current lap, -1 before the start line
    int          lapsCompleted;         // +0x18
    union
    {
        float    lapAndBestTimes[9];    // +0x1C
        struct
        {
            float lapTimes[8];          // +0x1C
            float bestLapTime;          // +0x3C FLT_MAX for none
        };
    };
    int          bestLap;               // +0x40 -1 for none
    int          awardedRank;           // +0x44 best rank that points were paid for
    float        rankAwardTime;         // +0x48
    int          points;                // +0x4C Burnout Points
    union
    {
        float    distances[6];          // +0x50
        struct
        {
            float airTotal, airBest;            // +0x50 metres
            float oncomingTotal, oncomingBest;  // +0x58
            float driftTotal, driftBest;        // +0x60
        };
    };
    int          takedowns;             // +0x68
    int          carsWrecked;           // +0x6C rivals wrecked for good (Road Rage)
    int          lapTimeMedal;          // +0x70 EMedal
    int          takedownMedal;         // +0x74 EMedal
    int          crashMedal;            // +0x78 EMedal
    const float *lapTimeTargets;        // +0x7C three medal times, 0 for none
    const int   *takedownTargets;       // +0x80 three takedown counts, 0 for none
    int          crashDamage;           // +0x84 dollars, -1 before the crash
    int          carsCrashed;           // +0x88 -1 before the crash
    int          crashMultiplier;       // +0x8C ECrashMultiplier (fx/fxtypes.h), 1 = none; 0 while it is not known
    int          cashBonus;             // +0x90
    unsigned char crashPickups;         // +0x94 1 = half, 2 = double, 4 = four times, 8 = score stealer
    bool         scoreStolen;           // +0x95 the racer took a score stealer
    short        pad96;
    int          crashTotal;            // +0x98 the event's result in dollars
    int          crashes;               // +0x9C
    bool         isPursuer;              // +0xA0 online Road Rage: the racer is a pursuer, in the red team (gamemodes/onlineroadrage.cpp)
    bool         retired;               // +0xA1 FINISH_OUT or FINISH_RETIRED; set in the online Road Rage for a car that is wrecked for good
    bool         playerFinished;        // +0xA2 the racer is a player and crossed the line (no pursuer)
    char         padA3;
    int          slams;                 // +0xA4
    unsigned     signatureTakedowns;    // +0xA8 one bit per signature takedown
    union
    {
        int      tallies[7];            // +0xAC
        struct
        {
            int  takedownPoints;        // +0xAC of `points`: takedowns
            int  attackPoints;          // +0xB0 of `points`: slams, rubbing, tailgating, crash escapes
            int  eventPoints;           // +0xB4 of `points`: scoring events (CScoreCombo::ScoreEvent)
            int  drivingPoints;         // +0xB8 of `points`: air, oncoming, drift, near misses, places, laps
            int  numAftertouch;         // +0xBC takedowns by kind: aftertouch,
            int  numSignature;          // +0xC0 signature,
            int  numStandard;           // +0xC4 the rest
        };
    };

    bool Prepare(short id);             // 0x192D70
};
typedef char CheckSize_CB3FinishedScore[sizeof(CB3FinishedScore) == 0xC8 ? 1 : -1];

// The copy made when a racer's race ends (CRaceProgress::finalScore, racer+0x16D0).
struct CRacerEndBlock : public CB3FinishedScore
{
    // 0x00198250 (this=EDI, ret 8): swaps the crash scores with the other racer's if one of them took a score stealer and the
    // session is a crash battle.
    bool SwapStolenScores(bool force, CRacer *racer);
};

// Tracks one value of a racer (metres in the air, seconds of grinding): the latest value, the one before,
// and which of `count` ascending thresholds the value has reached.
struct CThresholdTracker
{
    float          value;               // +0x00
    float          stamp;               // +0x04 owner->time when the value was recorded
    float          prevValue;           // +0x08
    const float   *thresholds;          // +0x0C
    bool           active;              // +0x10
    signed char    level;               // +0x11 highest threshold reached, -1 for none
    signed char    prevLevel;           // +0x12
    signed char    count;               // +0x13
    int            kind;                // +0x14 0 air, 1 oncoming, 2 drift, 3 rubbing, 4 tailgating, 5 grinding, 6 near misses, 7 fast boosting
    CRaceProgress *owner;               // +0x18
};

struct CScoreCombo;

// What caused a racer's crash. Read by Credit (0x1994D0, combo.cpp) for the kind of the takedown, by the crash recorder
// (fx/crashrecorder.cpp) and for the profile's counts (profile/profile.cpp).
struct CAwardTracker
{
    bool    m_hitWall;                  // +0x00 the car hit a wall, no racer (vehicle/playercarphysics.cpp CMvpWallCrash)
    bool    m_byTraffic;                // +0x01 the hit came from a traffic car
    char    m_pad02[2];
    int     m_wallSurface;              // +0x04 the wall's surface when m_hitWall, no reader found
    char   *m_hitter;                   // +0x08 the traffic car's CB3TrafficVehicle record when m_byTraffic
    CRacer *m_racer;                    // +0x0C the other racer

    void Credit(CScoreCombo *combo, CRacer *racer, unsigned char psycheOut, unsigned char aftertouch);
};

// One entry of the history that only ScoreComboReset writes; no reader found.
struct SComboSlot
{
    float    m_00;
    int      m_04;
    unsigned m_08[6];                   // written as floats
};

// ScoreComboStep's kinds of contact.
enum EComboStep
{
    COMBOSTEP_RUBBING      = 0,
    COMBOSTEP_GRINDING     = 1,
    COMBOSTEP_TRADE_PAINT  = 3,
    COMBOSTEP_NUDGE        = 4,         // a nudge from behind (message NUDGE!)
    COMBOSTEP_SLAM         = 5,
    COMBOSTEP_NONE         = 7,
};

// CScoreCombo::m_kind: is this contact with a racer a repeat of the last one (ScoreComboStep, score/combo.cpp)?
enum EComboKind
{
    COMBOKIND_NONE         = 0,         // no combo
    COMBOKIND_FIRST        = 1,         // the first contact
    COMBOKIND_SAME_VICTIM  = 2,
    COMBOKIND_HIT_BACK     = 3,         // the same victim, which has hit us since
    COMBOKIND_OTHER_VICTIM = 4
};

// CScoreCombo::m_award, the messages in the middle of the screen: rows of g_awardRowTab (hud/primarymessage.cpp), which has each
// one's text, and named after it. A higher number replaces a lower one.
enum EAward
{
    AWARD_NONE                  = 0,
    // 0x01 to 0x26 the stunts of a crash (g_scoreEvents, score/combo.cpp)
    AWARD_CRASH_ESCAPE          = 0x27, // another's wreck near this car
    AWARD_JUST_ESCAPED          = 0x28,
    AWARD_EXTREME_ESCAPE        = 0x29,
    AWARD_UNDER_RIVAL           = 0x2A, // a wreck flew over this car
    AWARD_UNDER_CAR             = 0x2B,
    AWARD_UNDER_VAN             = 0x2C,
    AWARD_UNDER_TRUCK           = 0x2D,
    AWARD_UNDER_RIG             = 0x2E,
    AWARD_UNDER_BUS             = 0x2F,
    AWARD_UNDER_L_TRAIN         = 0x30,
    AWARD_UNDER_TRAM            = 0x31,
    AWARD_UNDER_MONORAIL        = 0x32,
    AWARD_UNDER_TRAILER         = 0x33,
    AWARD_TAKEDOWN_DENIED       = 0x35,
    AWARD_LUCKY_ESCAPE          = 0x36,
    // 0x37 to 0x3F rubbing, grinding and tailgating, three each (g_comboEventMsg)
    AWARD_RUBBING               = 0x37,
    AWARD_GREAT_RUBBING         = 0x38,
    AWARD_SUPER_RUBBING         = 0x39,
    AWARD_GRINDING              = 0x3A,
    AWARD_GREAT_GRINDING        = 0x3B,
    AWARD_SUPER_GRINDING        = 0x3C,
    AWARD_TAILGATING            = 0x3D,
    AWARD_GREAT_TAILGATING      = 0x3E,
    AWARD_SUPER_TAILGATING      = 0x3F,
    AWARD_NUDGE                 = 0x40,
    AWARD_BOOST_NUDGE           = 0x41,
    AWARD_NUDGED                = 0x42, // the same for the car that was hit
    AWARD_BOOST_NUDGED          = 0x43,
    // 0x44 trading paint (g_comboEventMsg)
    // 0x45 to 0x64 slams (g_slamMsgOwn, g_slamMsgVictim), 0x65 to 0x70 combos (g_comboRepeatMsg, g_comboRepeatMsgSlam)
    // of each kind of slam the player's own four; the next four are the same for the car that was hit
    AWARD_SLAM                  = 0x45,
    AWARD_EXTREME_SLAM          = 0x46,
    AWARD_BOOST_SLAM            = 0x47,
    AWARD_EXTREME_BOOST_SLAM    = 0x48,
    AWARD_T_BONE                = 0x4D,
    AWARD_EXTREME_T_BONE        = 0x4E,
    AWARD_BOOST_T_BONE          = 0x4F,
    AWARD_EXTREME_BOOST_T_BONE  = 0x50,
    AWARD_SHUNT                 = 0x55,
    AWARD_EXTREME_SHUNT         = 0x56,
    AWARD_BOOST_SHUNT           = 0x57,
    AWARD_EXTREME_BOOST_SHUNT   = 0x58,
    AWARD_SIDESWIPE             = 0x5D,
    AWARD_EXTREME_SIDESWIPE     = 0x5E,
    AWARD_BOOST_SIDESWIPE       = 0x5F,
    AWARD_EXTREME_BOOST_SIDESWIPE = 0x60,
    AWARD_DRIFT                 = 0x71,
    AWARD_AIR                   = 0x72,
    AWARD_ONCOMING              = 0x73,
    AWARD_NEAR_MISS             = 0x74,
    AWARD_GREAT_BOOSTING        = 0x75,
    AWARD_LAP_LEADER            = 0x76,
    AWARD_PERFECT_LAP           = 0x77,
    AWARD_BURNING_LAP           = 0x78,
    AWARD_BOOST_START           = 0x79,
    AWARD_TOOK_5TH              = 0x7A, // to 0x7E, TOOK 1st
    AWARD_TOOK_4TH              = 0x7B,
    AWARD_TOOK_3RD              = 0x7C,
    AWARD_TOOK_2ND              = 0x7D,
    AWARD_TOOK_1ST              = 0x7E,
    AWARD_CRASHED               = 0x7F,
    AWARD_TAKEN_OUT             = 0x80,
    AWARD_TAKEDOWN_AVENGED      = 0x81,
    AWARD_SPEED_UP              = 0x83,
    AWARD_TARGET_ELIMINATED_LOW = 0x84, // the same text as 0x85
    AWARD_TARGET_ELIMINATED     = 0x85,
    AWARD_ELIMINATED            = 0x86,
    AWARD_RAGEBREAKER_AVAILABLE = 0x87,
    AWARD_RACER_ELIMINATED      = 0x88, // probably: the text with this place in the order (0x893) says so; nothing gives it
    AWARD_6TH_ELIMINATED        = 0x89, // to 0x8C, 3rd PLACE ELIMINATED
    AWARD_ON_YOUR_TAIL          = 0x8D,
    AWARD_LOSING_HIM            = 0x8E,
    AWARD_HE_IS_LOSING_YOU      = 0x8F,
    AWARD_TAKE_HIM_DOWN         = 0x90,
    AWARD_TAKEDOWN_TARGET       = 0x91,
    AWARD_DRIVING_SKILL_TROPHY  = 0x92,
    AWARD_TAKEDOWN              = 0x93,
    AWARD_CAR_TAKEDOWN          = 0x94, // to 0x9C: into the traffic, by ETrafficType
    AWARD_VAN_TAKEDOWN          = 0x95,
    AWARD_TRUCK_TAKEDOWN        = 0x96,
    AWARD_BIG_RIG_TAKEDOWN      = 0x97,
    AWARD_BUS_TAKEDOWN          = 0x98,
    AWARD_L_TRAIN_TAKEDOWN      = 0x99,
    AWARD_TRAM_TAKEDOWN         = 0x9A,
    AWARD_MONORAIL_TAKEDOWN     = 0x9B,
    AWARD_TRAILER_TAKEDOWN      = 0x9C,
    AWARD_WALL_TAKEDOWN         = 0x9D,
    AWARD_TAKEDOWNS_IN_A_ROW    = 0x9F, // to 0xA2: 2, 3, HOT STREAK, RAMPAGE
    AWARD_DOUBLE_TAKEDOWN       = 0xA3, // to 0xA6: double, triple, 4-way, total
    AWARD_REVENGE               = 0xA7,
    AWARD_PSYCHE_OUT            = 0xA9,
    AWARD_AFTERTOUCH_TAKEDOWN   = 0xAA, // to 0xAE: this, then double, triple, 4-way, total by aftertouch
    AWARD_SIGNATURE_FIRST       = 0xAF, // one number for each of the 20 signature takedowns, all with the same text
    AWARD_SIGNATURE_LAST        = 0xC2,
    AWARD_BOOST_LOCKED          = 0xC3,
    AWARD_RACEBREAKER_AVAILABLE = 0xC4,
    AWARD_BRONZE_MEDAL          = 0xC5,
    AWARD_SILVER_MEDAL          = 0xC6,
    AWARD_GOLD_MEDAL            = 0xC7,
    AWARD_INSTANT_BOOST         = 0xC8, // from here to 0xD0: what is picked up in a crash event, the only messages shown there
    AWARD_CASH_BONUS            = 0xC9, // to 0xCB
    AWARD_HEARTBREAKER          = 0xCC,
    AWARD_CASH_MULTIPLIER       = 0xCD, // and 0xCE
    AWARD_CRASHBREAKER          = 0xCF,
    AWARD_STEALER               = 0xD0
};

enum
{
    AWARD_NEXT_NONE = 0xD1,             // CScoreCombo::m_nextAward: nothing waits
};

// A racer's scoring combo: the points and the message on the screen for what they just did (drift, near miss, takedown).
// Its functions are declared here and defined in score/combo.h (Post), score.cpp and combo.cpp.
struct CScoreCombo
{
    int     m_slamKind;                 // +0x00 CarsMeeting's answer for the last slam: 0 slam, 1 shunt, 2 sideswipe, 3 T-bone
    bool    m_slamWeakVictim;           // +0x04 the victim was slower than 70 mph or not 3 s back from a crash
    bool    m_slamBoosting;             // +0x05 the attacker was boosting
    bool    m_revenge;                  // +0x06 the last takedown: revenge
    bool    m_psycheOut;                // +0x07 Psyche Out
    bool    m_aftertouch;               // +0x08 aftertouch
    bool    m_hitWall;                  // +0x09 CAwardTracker::m_hitWall
    char    m_pad00A[2];
    char   *m_hitter;                   // +0x0C CAwardTracker::m_hitter
    bool    m_showAward;                // +0x10 set when an award message is posted
    bool    m_forced;                   // +0x11 the award was posted although the racer crashes
    char    m_pad012[2];
    SComboSlot m_history[6];            // +0x14 never read
    CRacer *m_lastVictim;               // +0xD4 the other racer of the last combo step
    float   m_stepTime;                 // +0xD8 race time of the last step
    float   m_lastTime;                 // +0xDC race time at which the count last changed
    int     m_stepKind;                 // +0xE0 EComboStep
    int     m_kind;                     // +0xE4 EComboKind
    int     m_count;                    // +0xE8
    bool    m_slamCombo;                // +0xEC the combo began with a slam
    char    m_pad0ED[0xF0 - 0xED];
    CRacer *m_hitBy;                    // +0xF0 the racer whose combo step hit this one last
    float   m_hitByTime;                // +0xF4
    float   m_takedownTimes[6];         // +0xF8 last takedown of each racer slot, -1 for none
    float   m_doubleEnd;                // +0x110 end of the time for a double takedown, -1 for none
    int     m_doubleCount;              // +0x114
    float   m_spreeEnd;                 // +0x118 the same for a takedown spree
    int     m_spreeCount;               // +0x11C
    float   m_revengeEnd;               // +0x120 probably the same for a double revenge; never set
    int     m_revengeCount;             // +0x124
    int     m_numAftertouch;            // +0x128 aftertouch takedowns in this crash
    int     m_signature;                // +0x12C number of the last signature takedown, -1 for none
    int     m_award;                    // +0x130 award message shown (a row of g_awardRowTab, hud/primarymessage.cpp); a higher one replaces a lower
    int     m_awardValue;               // +0x134
    float   m_awardTime;                // +0x138 race time the award was posted
    int     m_awardLevel;               // +0x13C tracker level of an air, oncoming, drift or near-miss award
    int     m_nextAward;                // +0x140 award to post when m_nextAwardTimer runs out
    float   m_nextAwardTimer;           // +0x144 seconds, -1 for none
    CRacer *m_racer;                    // +0x148
    int     m_unusedAward;                      // +0x14C AWARD_RACEBREAKER_AVAILABLE, in a road rage AWARD_RAGEBREAKER_AVAILABLE; no reader found
    int     m_variant;                  // +0x150 cycles the variant messages of an event (0..1000)

    int  ComboVictim() const;          // 0x19A030 (this=EAX): the last victim (a CRacer *) while a combo runs, else 0
    // 0x199350 (score/combo.h): posts message msg unless one with a higher id is showing (then only
    // the value is merged). mask selects the GetScoreModeFlags() bits that let the value count; force
    // posts even when the racer blocks awards. this=ESI, msg=EDI, three stack arguments (ret 0xC).
    inline bool Post(int msg, int value, int mask, bool force);
    void PostBoostLocked();                 // 0x199D60 (score/combo; this=ESI)
    void ScoreEvent(int event);         // 0x199E10 (score/combo; this=ECX, event=EAX)
    void PostAward(int type, int value);    // 0x199EB0 (combo.cpp; this=ESI, type=EAX, value=ECX)
};
typedef char CheckSize_CScoreCombo[sizeof(CScoreCombo) == 0x154 ? 1 : -1];

#endif
