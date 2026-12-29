// Two blocks of a track's data, loaded by 0x18B250: the traffic description (CTrackScene; world/trafficsystem.h's CTrafficData is
// the same block) and the road splines. All pointers are stored as offsets
// from the block's load address and fixed up once: CTrackScene::Relocate (0x158B70, block at
// [0x6137E0]), CTrackSplines::Relocate (0x158CC0, block at loader+0x570), and
// CTrackSceneItem::Relocate (0x158D10, 0x58-byte items of the scene).
#ifndef CAMERA_TRACKSCENE_H
#define CAMERA_TRACKSCENE_H

// The relocations must stay written out as `p = (T *)((int)p + base);`, not moved into a function taking `T *&`.

// The structures of this file say only where the pointers are. What the fields mean is in the classes that the traffic uses for
// the same data, named in brackets.

// The lanes that one traffic light controls (CLightLanes).
struct CSceneRec18 { char *a, *b, *c, *d; int pad[2]; };               // 0x18
// The lanes that meet at one node of the roads (CNodeLinks).
struct CSceneRec10 { char *a, *b; int pad[2]; };                       // 0x10
// A stretch of the track that has traffic (CTrafficStretch).
struct CSceneRecB18 { char *a; int pad[2]; char *b, *c; int pad2; };   // 0x18
// The lengths of a lane (CDistanceTable, world/distancetable.h).
struct CSceneRec14 { char *a, *b, *c; int pad[2]; };                   // 0x14
// The vehicles that a scripted event sends along one lane (CLinkSchedule).
struct CSceneRec0C { char *a; int pad[2]; };                           // 0x0C

// How much traffic there is, and of what kind, on a part of the track or for a time (CTrafficSettings).
struct CTrackSceneItem                  // 0x58 bytes
{
    char        *p00, *p04, *p08, *p0C, *p10, *p14, *p18;   // +0x00..+0x18
    CSceneRec14 *recs;                  // +0x1C
    char        *p20, *p24, *p28, *p2C, *p30, *p34;         // +0x20..+0x34
    CSceneRec0C *refs;                  // +0x38
    int          numRefs;               // +0x3C
    int          pad40[2];
    int          numRecs;               // +0x48
    int          pad4C[3];

    void Relocate(int base);
};

// The head of the traffic description (CTrafficData): one per event, in the memory lock that g_trafficSystem's m_data points into.
struct CTrackScene
{
    char             pad00[0x2C];
    char            *p2C;               // +0x2C
    int              pad30;
    CSceneRec18     *recsA;             // +0x34
    int              numRecsA;          // +0x38
    CSceneRec10     *recsB;             // +0x3C
    int              numRecsB;          // +0x40
    char            *p44;               // +0x44
    int              pad48;
    CTrackSceneItem *items;             // +0x4C
    int              numItems;          // +0x50
    char            *p54;               // +0x54
    int              pad58[2];
    char            *p60;               // +0x60
    int              pad64[2];
    char            *p6C;               // +0x6C
    int              pad70[2];
    char            *p78;               // +0x78
    int              pad7C[2];
    char            *p84;               // +0x84
    int              pad88[2];
    char            *p90;               // +0x90
    int              pad94[2];
    char            *p9C;               // +0x9C
    int              padA0;
    CSceneRecB18    *recsC;             // +0xA4
    int              numRecsC;          // +0xA8
    char            *pAC;               // +0xAC

    void Relocate(int base);
};

// One lane that traffic drives on (CDistanceTable, world/distancetable.h): a its edges, b its lengths, owner the points.
struct CSplineRec                       // 0x14
{
    char *a, *b, *c;
    char *owner;                        // +0x0C set to the block's p04 after relocation
    int   pad10;
};

// All lanes of the event's track; g_trafficPaths has one entry for each of them.
struct CTrackSplines
{
    CSplineRec *recs;                   // +0x00
    char       *p04;                    // +0x04
    int         numRecs;                // +0x08

    void Relocate(int base);
};

#endif
