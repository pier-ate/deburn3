// Who or what moves a body: CCarFields::m_driverKind (vehicle/carfields.h) and SFxCar::m_driverKind (fx/fxtypes.h).
#ifndef VEHICLE_DRIVERKIND_H
#define VEHICLE_DRIVERKIND_H

enum EDriverKind
{
    DRIVERKIND_NONE      = 0,           // the slot is free
    DRIVERKIND_LOCAL     = 1,           // a player at this console
    DRIVERKIND_AI        = 2,
    DRIVERKIND_NETWORK   = 3,           // a player at another console
    DRIVERKIND_TRAFFIC   = 4,           // a crashed traffic car
    DRIVERKIND_TRAFFIC_5 = 5,           // tested together with 4; nothing sets it
    DRIVERKIND_PROP      = 6,
    DRIVERKIND_PART      = 7            // a part that has come off a car
};

#endif
